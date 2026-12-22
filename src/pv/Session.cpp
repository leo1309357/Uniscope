/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "pv/Session.h"

#include <utility>

namespace pv {

Session::Session(Database database, std::string scriptId)
    : database_(std::move(database)),
      scriptId_(std::move(scriptId)) {}

Session::Session(Session&& other) noexcept {
    *this = std::move(other);
}

Session& Session::operator=(Session&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    database_ = std::move(other.database_);
    scriptId_ = std::move(other.scriptId_);
    state_ = other.state_;
    beatIndex_ = other.beatIndex_;
    instructionIndex_ = other.instructionIndex_;
    beatId_ = std::move(other.beatId_);
    currentDialogueId_ = std::move(other.currentDialogueId_);
    holdRemaining_ = other.holdRemaining_;
    pendingCard_ = std::move(other.pendingCard_);
    flags_ = std::move(other.flags_);
    events_ = std::move(other.events_);
    pendingEvents_ = std::move(other.pendingEvents_);
    // Re-find rather than copy the pointer: unordered_map's move CONSTRUCTOR
    // keeps element addresses, but move ASSIGNMENT makes no such guarantee,
    // and script_ must always point into THIS session's own database_.
    script_ = state_ != SessionState::Finished
        ? database_.findScript(scriptId_)
        : nullptr;
    if (script_ == nullptr) {
        state_ = SessionState::Finished;
    }
    other.reset();
    return *this;
}

bool Session::start() {
    reset();
    script_ = database_.findScript(scriptId_);
    if (script_ == nullptr || script_->beats.empty()) {
        state_ = SessionState::Finished;
        return false;
    }

    const std::size_t entryIndex = script_->beatIndexById.count(script_->entryBeatId) != 0
        ? script_->beatIndexById.at(script_->entryBeatId)
        : 0;
    beatIndex_ = entryIndex;
    instructionIndex_ = 0;
    beatId_ = script_->beats[entryIndex].id;
    state_ = SessionState::Playing;
    return true;
}

void Session::reset() {
    script_ = nullptr;
    state_ = SessionState::Finished;
    beatIndex_ = 0;
    instructionIndex_ = 0;
    beatId_.clear();
    currentDialogueId_.clear();
    holdRemaining_ = 0.0f;
    pendingCard_ = PvEvent{};
    events_.clear();
    pendingEvents_.clear();
}

const std::vector<PvEvent>& Session::update(float deltaSeconds, bool advance) {
    // Events raised outside update() (a dialogue that ended) are handed over
    // here, so the host always reads one list.
    events_ = std::move(pendingEvents_);
    pendingEvents_.clear();
    if (state_ == SessionState::Finished || state_ == SessionState::InDialogue
        || state_ == SessionState::WaitingForMusic) {
        return events_;
    }

    if (state_ == SessionState::Holding) {
        holdRemaining_ -= deltaSeconds;
        if (holdRemaining_ > 0.0f) {
            return events_;
        }
        holdRemaining_ = 0.0f;
        emit(EventKind::WaitElapsed);
        state_ = SessionState::Playing;
    }

    if (state_ == SessionState::AwaitingInput) {
        if (!advance) {
            return events_;
        }
        emit(EventKind::CardAdvanced);
        pendingCard_ = PvEvent{};
        state_ = SessionState::Playing;
    }

    if (state_ == SessionState::ShowingCaption) {
        // A caption is on its own clock: it goes when its time is up, not
        // when the player says so.
        holdRemaining_ -= deltaSeconds;
        if (holdRemaining_ > 0.0f) {
            return events_;
        }
        holdRemaining_ = 0.0f;
        emit(EventKind::CardAdvanced);
        pendingCard_ = PvEvent{};
        state_ = SessionState::Playing;
    }

    runInstructions();
    return events_;
}

void Session::finishDialogue() {
    if (state_ != SessionState::InDialogue) {
        return;
    }
    currentDialogueId_.clear();
    PvEvent event;
    event.kind = EventKind::DialogueFinished;
    pendingEvents_.push_back(std::move(event));
    state_ = SessionState::Playing;
    // The host reported the dialogue ended: the cursor already moved past the
    // dialogue instruction, so the timeline carries on with the next one.
}

void Session::skipDialogue() {
    if (state_ != SessionState::InDialogue) {
        return;
    }
    currentDialogueId_.clear();
    PvEvent event;
    event.kind = EventKind::DialogueFinished;
    pendingEvents_.push_back(std::move(event));
    state_ = SessionState::Playing;
    // The host could not find the dialogue: the cursor already moved past it,
    // so the timeline carries on rather than stranding.
}

void Session::releaseMusicWait() {
    if (state_ != SessionState::WaitingForMusic) {
        return;
    }
    emit(EventKind::WaitElapsed);
    state_ = SessionState::Playing;
    // The host reported the music ended: the cursor already moved past the
    // wait, so the timeline carries on with the next instruction.
}

void Session::setFlag(const std::string& key, const std::string& value) {    if (key.empty()) {
        return;
    }
    flags_[key] = value;
}

void Session::clearFlag(const std::string& key) {
    flags_.erase(key);
}

std::string Session::flagValue(const std::string& key) const {
    const auto found = flags_.find(key);
    if (found == flags_.end()) {
        return {};
    }
    return found->second;
}

const PvInstruction* Session::currentInstruction() const {
    if (script_ == nullptr || beatIndex_ >= script_->beats.size()) {
        return nullptr;
    }
    const PvBeat& beat = script_->beats[beatIndex_];
    if (instructionIndex_ >= beat.instructions.size()) {
        return nullptr;
    }
    return &beat.instructions[instructionIndex_];
}

void Session::runInstructions() {
    if (script_ == nullptr) {
        return;
    }

    constexpr int kMaxInstructionsPerUpdate = 10000;
    int instructionsRun = 0;
    while (true) {
        if (++instructionsRun > kMaxInstructionsPerUpdate) {
            // A branch loop with no exit would otherwise stall the frame.
            // Report why the timeline stopped before the usual Finished event.
            emit(EventKind::InstructionLimit);
            finish();
            return;
        }

        const PvInstruction* instruction = currentInstruction();
        if (instruction == nullptr) {
            // The beat ran out. Fall through to the next one, or finish.
            if (!advanceToNextBeat()) {
                finish();
                return;
            }
            continue;
        }

        switch (instruction->kind) {
        case PvInstructionKind::Shot: {
            PvEvent event;
            event.kind = EventKind::Shot;
            event.x = instruction->x;
            event.y = instruction->y;
            event.halfHeight = instruction->halfHeight;
            event.seconds = instruction->seconds;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::FollowPlayer: {
            emit(EventKind::FollowPlayer);
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::Time: {
            PvEvent event;
            event.kind = EventKind::TimeSet;
            event.x = instruction->x;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::Weather: {
            PvEvent event;
            event.kind = EventKind::WeatherSet;
            event.value = instruction->value;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::Letterbox:
        case PvInstructionKind::Fade: {
            PvEvent event;
            event.kind = instruction->kind == PvInstructionKind::Letterbox
                ? EventKind::Letterbox
                : EventKind::Fade;
            event.enabled = instruction->enabled;
            event.seconds = instruction->seconds;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::Narrate:
        case PvInstructionKind::Say: {
            PvEvent event;
            event.kind = EventKind::CardShown;
            event.text = instruction->text;
            event.speaker = instruction->speaker;
            pendingCard_ = event;
            events_.push_back(std::move(event));
            // The card waits for the player. The cursor moves past the card
            // NOW, not when the card is dismissed: the dismissal resumes the
            // timeline at the NEXT instruction, and leaving the cursor on the
            // card would show it again.
            ++instructionIndex_;
            state_ = SessionState::AwaitingInput;
            return;
        }
        case PvInstructionKind::Caption: {
            // The card goes up and starts its own clock. The cursor moves
            // past it now: the caption's end resumes the timeline at the
            // NEXT instruction.
            PvEvent event;
            event.kind = EventKind::CardShown;
            event.text = instruction->text;
            event.seconds = instruction->seconds;
            pendingCard_ = event;
            events_.push_back(std::move(event));
            holdRemaining_ = instruction->seconds;
            ++instructionIndex_;
            state_ = SessionState::ShowingCaption;
            return;
        }
        case PvInstructionKind::Advance: {            PvEvent event;
            event.kind = EventKind::CardShown;
            pendingCard_ = event;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            state_ = SessionState::AwaitingInput;
            return;
        }
        case PvInstructionKind::Hold: {
            holdRemaining_ = instruction->seconds;
            PvEvent event;
            event.kind = EventKind::WaitStarted;
            event.seconds = instruction->seconds;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            state_ = SessionState::Holding;
            return;
        }
        case PvInstructionKind::Goto: {
            emit(EventKind::Branch);
            jumpToBeat(instruction->target);
            break;
        }
        case PvInstructionKind::If: {
            if (flagMatches(*instruction)) {
                emit(EventKind::Branch);
                jumpToBeat(instruction->target);
            }
            else {
                ++instructionIndex_;
            }
            break;
        }
        case PvInstructionKind::Set: {
            flags_[instruction->id] = instruction->value;
            PvEvent event;
            event.kind = EventKind::FlagChanged;
            event.id = instruction->id;
            event.value = instruction->value;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::Clear: {
            flags_.erase(instruction->id);
            PvEvent event;
            event.kind = EventKind::FlagChanged;
            event.id = instruction->id;
            event.value.clear();
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::Dialogue: {
            PvEvent event;
            event.kind = EventKind::DialogueRequested;
            event.id = instruction->id;
            events_.push_back(std::move(event));
            currentDialogueId_ = instruction->id;
            // The cursor moves past the dialogue now; when the host reports it
            // ended, the timeline resumes at the next instruction.
            ++instructionIndex_;
            state_ = SessionState::InDialogue;
            return;
        }
        case PvInstructionKind::Music:
        case PvInstructionKind::Sound: {
            PvEvent event;
            event.kind = instruction->kind == PvInstructionKind::Music
                ? EventKind::MusicCue
                : EventKind::SoundCue;
            event.id = instruction->id;
            event.loops = instruction->loops;
            events_.push_back(std::move(event));
            ++instructionIndex_;
            break;
        }
        case PvInstructionKind::WaitMusic: {
            // The timeline parks here until the host says the music ended.
            // The cursor moves past the instruction now, so the release
            // resumes at the next one.
            emit(EventKind::WaitStarted);
            ++instructionIndex_;
            state_ = SessionState::WaitingForMusic;
            return;
        }
        case PvInstructionKind::WhiteOut: {
            // The light takes the screen, and the timeline waits for it: the
            // sequence is not over until the light has faded back out.
            PvEvent event;
            event.kind = EventKind::WhiteOut;
            event.seconds = instruction->seconds;
            events_.push_back(std::move(event));
            holdRemaining_ = instruction->seconds;
            ++instructionIndex_;
            state_ = SessionState::Holding;
            return;
        }
        case PvInstructionKind::End: {
            finish();
            return;
        }
        }
    }
}

bool Session::advanceToNextBeat() {
    if (script_ == nullptr) {
        return false;
    }
    if (beatIndex_ + 1 >= script_->beats.size()) {
        return false;
    }
    ++beatIndex_;
    instructionIndex_ = 0;
    beatId_ = script_->beats[beatIndex_].id;
    return true;
}

void Session::jumpToBeat(const std::string& beatId) {
    if (script_ == nullptr) {
        return;
    }
    const auto found = script_->beatIndexById.find(beatId);
    if (found == script_->beatIndexById.end()) {
        // The parser rejects a branch to a beat that does not exist, so this can
        // only be reached by a script assembled by hand. Stepping to the next
        // beat keeps the timeline moving instead of stranding it.
        ++instructionIndex_;
        return;
    }
    beatIndex_ = found->second;
    instructionIndex_ = 0;
    beatId_ = script_->beats[beatIndex_].id;
}

bool Session::flagMatches(const PvInstruction& instruction) const {
    const auto found = flags_.find(instruction.id);
    if (found == flags_.end()) {
        return false;
    }
    if (!instruction.hasValue) {
        // No value named: any value at all counts as set.
        return !found->second.empty();
    }
    return found->second == instruction.value;
}

void Session::finish() {
    emit(EventKind::Finished);
    state_ = SessionState::Finished;
    pendingCard_ = PvEvent{};
}

void Session::emit(EventKind kind) {
    PvEvent event;
    event.kind = kind;
    events_.push_back(std::move(event));
}

} // namespace pv
