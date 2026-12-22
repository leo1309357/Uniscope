/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef CDLG_SESSION_H
#define CDLG_SESSION_H

#include "Database.h"
#include "Types.h"

#include "uniscope/engine/Localization.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cdlg {

enum class SessionState {
    Inactive,
    ShowingLine,
    WaitingChoice,
    Ended
};

class Session {
public:
    // `texts` is the table the script's lines, choices and speaker names are
    // looked up through; nullptr (the default) draws the authored text.
    bool start(
        const Database& database,
        const std::string& dialogueId,
        const uniscope::engine::Localization* texts = nullptr);
    void reset();

    bool isActive() const;
    bool isWaitingForChoice() const;
    SessionState state() const;
    // True when the last run stopped because the instruction budget was
    // exceeded (a goto loop with no reachable pause) rather than reaching End.
    bool instructionLimitHit() const { return instructionLimitHit_; }

    const std::string& dialogueId() const;
    const std::string& currentNodeId() const;
    // What to draw: the translated speaker name, or the authored one when the
    // table has no row for it.
    const std::string& speaker() const;
    // The speaker as the script wrote it: the id that binds them to a portrait,
    // and what a line is quoted back as. Never translated.
    const std::string& speakerId() const;
    const std::string& line() const;
    const std::vector<ChoiceOption>& choices() const;

    // The portrait of the current speaker, or nullptr when the session is not
    // active or the speaker has none.
    const PortraitDef* portrait() const;
    // The expression to show: the one the script asked for with 'expr', or the
    // portrait's default when it asked for none (or for an unknown one).
    // nullptr whenever portrait() is nullptr.
    const PortraitExpression* portraitExpression() const;

    // The table text is resolved through, and the two ways to change it:
    // setTexts() switches to another table (or to none), syncTexts() picks up a
    // table that changed under the session - a language switch, a reload. Both
    // re-resolve the line and the choices the conversation is paused on.
    //
    // syncTexts() compares the table's epoch, so calling it every frame is one
    // integer compare when nothing happened.
    void setTexts(const uniscope::engine::Localization* texts);
    const uniscope::engine::Localization* texts() const { return texts_; }
    void syncTexts();

    bool advanceLine();
    bool choose(std::size_t choiceIndex);

    std::vector<FlagAssignment> takePendingFlags();
    std::vector<DialogueSignal> takePendingSignals();

private:
    void enterNode(const std::string& nodeId);
    void processUntilPause();
    void resolvePausedText();
    void finish();

    const Database* database_ = nullptr;
    const DialogueScript* script_ = nullptr;
    const uniscope::engine::Localization* texts_ = nullptr;
    // The table epoch the paused strings were taken from. 0 with no table, so a
    // table arriving (or being taken away) always counts as a change.
    std::uint32_t textEpoch_ = 0;
    SessionState state_ = SessionState::Inactive;
    std::string dialogueId_;
    std::string currentNodeId_;
    // The speaker: as written (the portrait binding), translated (what to draw),
    // and the row the second came from.
    std::string speakerId_;
    std::string speakerKey_;
    std::string speaker_;
    std::string lineAuthored_;
    std::string lineKey_;
    std::string line_;
    std::string expression_;
    std::vector<ChoiceOption> choices_;
    std::vector<FlagAssignment> pendingFlags_;
    std::vector<DialogueSignal> pendingSignals_;
    std::size_t stepIndex_ = 0;
    bool instructionLimitHit_ = false;
};

} // namespace cdlg

#endif
