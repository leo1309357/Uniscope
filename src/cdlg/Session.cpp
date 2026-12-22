/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "cdlg/Session.h"

#include "cdlg/Localization.h"

namespace cdlg {

bool Session::start(
        const Database& database,
        const std::string& dialogueId,
        const uniscope::engine::Localization* texts) {
    reset();

    const DialogueScript* script = database.findScript(dialogueId);
    if (script == nullptr || script->entryNodeId.empty()) {
        return false;
    }

    database_ = &database;
    script_ = script;
    dialogueId_ = dialogueId;
    texts_ = texts;
    textEpoch_ = texts != nullptr ? texts->epoch() : 0;
    state_ = SessionState::ShowingLine;
    enterNode(script->entryNodeId);
    return state_ == SessionState::ShowingLine || state_ == SessionState::WaitingChoice;
}

void Session::reset() {
    database_ = nullptr;
    script_ = nullptr;
    texts_ = nullptr;
    textEpoch_ = 0;
    state_ = SessionState::Inactive;
    dialogueId_.clear();
    currentNodeId_.clear();
    speakerId_.clear();
    speakerKey_.clear();
    speaker_.clear();
    lineAuthored_.clear();
    lineKey_.clear();
    line_.clear();
    expression_.clear();
    choices_.clear();
    pendingFlags_.clear();
    pendingSignals_.clear();
    stepIndex_ = 0;
    instructionLimitHit_ = false;
}

bool Session::isActive() const {
    return state_ == SessionState::ShowingLine || state_ == SessionState::WaitingChoice;
}

bool Session::isWaitingForChoice() const {
    return state_ == SessionState::WaitingChoice;
}

SessionState Session::state() const {
    return state_;
}

const std::string& Session::dialogueId() const {
    return dialogueId_;
}

const std::string& Session::currentNodeId() const {
    return currentNodeId_;
}

const std::string& Session::speaker() const {
    return speaker_;
}

const std::string& Session::speakerId() const {
    return speakerId_;
}

const std::string& Session::line() const {
    return line_;
}

const std::vector<ChoiceOption>& Session::choices() const {
    return choices_;
}

const PortraitDef* Session::portrait() const {
    if (!isActive() || database_ == nullptr) {
        return nullptr;
    }
    // The binding is the authored name: a translated speaker keeps their face.
    return database_->findPortraitBySpeaker(speakerId_);
}

const PortraitExpression* Session::portraitExpression() const {
    const PortraitDef* def = portrait();
    if (def == nullptr) {
        return nullptr;
    }
    if (const PortraitExpression* requested = def->findExpression(expression_)) {
        return requested;
    }
    return def->findExpression(def->defaultExpression);
}

void Session::setTexts(const uniscope::engine::Localization* texts) {
    texts_ = texts;
    textEpoch_ = texts != nullptr ? texts->epoch() : 0;
    resolvePausedText();
}

void Session::syncTexts() {
    const std::uint32_t epoch = texts_ != nullptr ? texts_->epoch() : 0;
    if (epoch == textEpoch_) {
        return;
    }
    textEpoch_ = epoch;
    resolvePausedText();
}

void Session::resolvePausedText() {
    if (state_ == SessionState::ShowingLine) {
        speaker_ = localizedText(texts_, speakerKey_, speakerId_);
        line_ = localizedText(texts_, lineKey_, lineAuthored_);
        return;
    }
    if (state_ == SessionState::WaitingChoice) {
        speaker_ = localizedText(texts_, speakerKey_, speakerId_);
        for (ChoiceOption& choice : choices_) {
            choice.label = localizedText(texts_, choice.key, choice.authored);
        }
    }
}

bool Session::advanceLine() {
    if (state_ != SessionState::ShowingLine || script_ == nullptr) {
        return false;
    }

    stepIndex_++;
    processUntilPause();
    return isActive();
}

bool Session::choose(std::size_t choiceIndex) {
    if (state_ != SessionState::WaitingChoice || choiceIndex >= choices_.size()) {
        return false;
    }

    const std::string targetNode = choices_[choiceIndex].targetNodeId;
    choices_.clear();
    enterNode(targetNode);
    return isActive();
}

std::vector<FlagAssignment> Session::takePendingFlags() {
    std::vector<FlagAssignment> flags = std::move(pendingFlags_);
    pendingFlags_.clear();
    return flags;
}

std::vector<DialogueSignal> Session::takePendingSignals() {
    std::vector<DialogueSignal> signals = std::move(pendingSignals_);
    pendingSignals_.clear();
    return signals;
}

void Session::enterNode(const std::string& nodeId) {
    if (script_ == nullptr) {
        finish();
        return;
    }

    const DialogueNode* node = script_->nodes.count(nodeId) > 0 ? &script_->nodes.at(nodeId) : nullptr;
    if (node == nullptr) {
        finish();
        return;
    }

    currentNodeId_ = nodeId;
    stepIndex_ = 0;
    // A node starts from the portrait's default expression, whichever way it
    // was reached; the speaker, by contrast, carries over.
    expression_.clear();
    processUntilPause();
}

void Session::processUntilPause() {
    constexpr std::size_t kMaxInstructionsPerResume = 100000;
    std::size_t instructionsRun = 0;

    for (;;) {
        if (script_ == nullptr) {
            finish();
            return;
        }

        const DialogueNode* node = script_->nodes.count(currentNodeId_) > 0
            ? &script_->nodes.at(currentNodeId_) : nullptr;
        if (node == nullptr) {
            finish();
            return;
        }

        bool changedNode = false;
        while (stepIndex_ < node->instructions.size()) {
            const Instruction& instruction = node->instructions[stepIndex_];

            switch (instruction.kind) {
            case InstructionKind::Speaker:
                if (speakerId_ != instruction.speaker) {
                    // Another character talking: their face starts neutral.
                    expression_.clear();
                }
                speakerId_ = instruction.speaker;
                speakerKey_ = textLookupKey(
                    instruction.speakerKey, dialogueId_, currentNodeId_,
                    TextSlot::Speaker, stepIndex_);
                speaker_ = localizedText(texts_, speakerKey_, speakerId_);
                stepIndex_++;
                break;

            case InstructionKind::Expression:
                expression_ = instruction.expression;
                stepIndex_++;
                break;

            case InstructionKind::SetFlag:
                pendingFlags_.push_back({instruction.flagKey, instruction.flagValue, false});
                stepIndex_++;
                break;

            case InstructionKind::ClearFlag:
                pendingFlags_.push_back({instruction.flagKey, {}, true});
                stepIndex_++;
                break;

            case InstructionKind::EmitSignal:
                pendingSignals_.push_back({instruction.signalId, instruction.signalPayload});
                stepIndex_++;
                break;

            case InstructionKind::Line:
                lineAuthored_ = instruction.text;
                lineKey_ = textLookupKey(
                    instruction.textKey, dialogueId_, currentNodeId_,
                    TextSlot::Line, stepIndex_);
                line_ = localizedText(texts_, lineKey_, lineAuthored_);
                state_ = SessionState::ShowingLine;
                return;

            case InstructionKind::Choice: {
                choices_.clear();
                while (stepIndex_ < node->instructions.size()
                       && node->instructions[stepIndex_].kind == InstructionKind::Choice) {
                    const Instruction& choiceInstruction = node->instructions[stepIndex_];
                    ChoiceOption option;
                    option.authored = choiceInstruction.text;
                    option.key = textLookupKey(
                        choiceInstruction.textKey, dialogueId_, currentNodeId_,
                        TextSlot::Choice, stepIndex_);
                    option.label = localizedText(texts_, option.key, option.authored);
                    option.targetNodeId = choiceInstruction.targetNode;
                    choices_.push_back(std::move(option));
                    stepIndex_++;
                }
                state_ = SessionState::WaitingChoice;
                return;
            }

            case InstructionKind::Goto:
                currentNodeId_ = instruction.targetNode;
                stepIndex_ = 0;
                expression_.clear();
                changedNode = true;
                break;

            case InstructionKind::End:
                finish();
                return;
            }

            if (++instructionsRun > kMaxInstructionsPerResume) {
                // A goto loop with no pause would otherwise spin forever.
                // Stop the session, but keep flags/signals already queued:
                // the host drains them after this call and the effects of
                // instructions before the cutoff still belong to the player.
                instructionLimitHit_ = true;
                finish();
                return;
            }
            if (changedNode) {
                break;
            }
        }

        if (!changedNode) {
            finish();
            return;
        }
    }
}

void Session::finish() {
    state_ = SessionState::Ended;
    choices_.clear();
    line_.clear();
    lineAuthored_.clear();
    lineKey_.clear();
    expression_.clear();
}

} // namespace cdlg
