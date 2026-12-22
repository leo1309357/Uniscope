/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef PV_SESSION_H
#define PV_SESSION_H

#include "Database.h"
#include "Types.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace pv {

// What the timeline tells its host.
//
// The library knows nothing about cameras, lights or renderers: it says what
// should happen and the host decides how. That is what keeps this layer
// testable without a graphics context, and it is what lets the same timeline
// drive a cutscene on one platform and a preview in the editor on another.
enum class EventKind {
    Shot,            // the camera should move to (x, y) at halfHeight
    FollowPlayer,    // the camera should go back to the player
    TimeSet,         // the world clock should be set to hours
    WeatherSet,      // the weather should be set
    Letterbox,       // the cinematic bars should go in or out
    Fade,            // the screen should fade to black or back
    CardShown,       // a card appeared (empty text = a bare "advance" prompt)
    CardAdvanced,    // the card was dismissed
    WaitStarted,     // a timed hold began
    WaitElapsed,     // the timed hold is over
    DialogueRequested, // the host should run a .cdlg dialogue
    DialogueFinished, // the host reported the dialogue ended
    MusicCue,
    SoundCue,
    WhiteOut,      // the screen should bloom white from its centre
    FlagChanged,
    Branch,          // the timeline jumped
    Finished,
    InstructionLimit, // the per-update instruction budget was exceeded; the timeline stopped
};

struct PvEvent {
    EventKind kind = EventKind::Finished;
    // The card's speaker and text, the cue's id, the flag's key and value.
    std::string speaker;
    std::string text;
    // The shot's world position and zoom, the hour, the seconds.
    float x = 0.0f;
    float y = 0.0f;
    float halfHeight = 0.0f;
    float seconds = 0.0f;
    // The beat jumped to, the flag's key, the dialogue's id, the cue's id.
    std::string id;
    // The flag's value, the weather kind.
    std::string value;
    // The letterbox/fade direction.
    bool enabled = false;
    // Whether a music cue loops.
    bool loops = false;
};

enum class SessionState {
    Playing,       // running through the current beat
    Holding,       // a timed hold is running
    AwaitingInput, // a card is up, waiting for the player
    ShowingCaption, // a card is up, on its own clock
    InDialogue,    // handed over to a .cdlg dialogue
    WaitingForMusic, // waiting for the music to end
    Finished,
};

class Session {
public:
    Session() = default;
    Session(Database database, std::string scriptId);

    // The session points script_ into a node of its OWN database_, so a
    // plain copy would leave the copy's script_ pointing into the SOURCE's
    // database - a dangling self-reference the moment the source dies.
    // Copies are deleted; a move re-finds the script inside the moved-in
    // database so the invariant holds on the new owner.
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
    Session(Session&& other) noexcept;
    Session& operator=(Session&& other) noexcept;

    // Starts the script from its entry beat. False when the id is unknown.
    bool start();
    void reset();

    // Advances the timeline by dt. `advance` is the edge-triggered "the player
    // confirmed" signal. The events this step produced are returned, and stay
    // valid until the next call.
    const std::vector<PvEvent>& update(float deltaSeconds, bool advance);

    // The host reports the dialogue it was handed has ended. The timeline
    // carries on with the next instruction.
    void finishDialogue();

    // The host reports the dialogue could not be found or was cancelled. The
    // timeline carries on as if it had ended - a missing dialogue must not
    // strand the cutscene.
    void skipDialogue();

    // The host reports that the music has ended. The timeline carries on
    // with the next instruction.
    //
    // The wait is on the music, not on a timer: a scene that says "when the
    // music ends" means the music, and a track that is re-cut or re-mixed
    // moves the moment with it.
    void releaseMusicWait();

    SessionState state() const { return state_; }
    bool isActive() const { return state_ != SessionState::Finished; }
    bool isAwaitingInput() const { return state_ == SessionState::AwaitingInput; }
    bool isShowingCaption() const { return state_ == SessionState::ShowingCaption; }
    bool isHolding() const { return state_ == SessionState::Holding; }
    bool isInDialogue() const { return state_ == SessionState::InDialogue; }
    bool isWaitingForMusic() const { return state_ == SessionState::WaitingForMusic; }
    const std::string& scriptId() const { return scriptId_; }
    const std::string& beatId() const { return beatId_; }
    const std::string& currentDialogueId() const { return currentDialogueId_; }
    const PvEvent& pendingCard() const { return pendingCard_; }

    // The flags the timeline branches on. The host may set them too - a
    // choice made in a dialogue can change what a later PV does.
    void setFlag(const std::string& key, const std::string& value);
    void clearFlag(const std::string& key);
    std::string flagValue(const std::string& key) const;

private:
    const PvInstruction* currentInstruction() const;
    void runInstructions();
    bool advanceToNextBeat();
    void jumpToBeat(const std::string& beatId);
    bool flagMatches(const PvInstruction& instruction) const;
    void finish();
    void emit(EventKind kind);

    Database database_;
    std::string scriptId_;
    const PvScript* script_ = nullptr;
    SessionState state_ = SessionState::Finished;
    std::size_t beatIndex_ = 0;
    std::size_t instructionIndex_ = 0;
    std::string beatId_;
    std::string currentDialogueId_;
    float holdRemaining_ = 0.0f;
    PvEvent pendingCard_{};
    std::unordered_map<std::string, std::string> flags_;
    std::vector<PvEvent> events_;
    // Events raised between updates (a dialogue that ended) wait here and are
    // handed over by the next update, so the host reads one list.
    std::vector<PvEvent> pendingEvents_;
};

} // namespace pv

#endif
