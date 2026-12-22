/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_ENGINE_SCRIPTING_H
#define UNISCOPE_ENGINE_SCRIPTING_H

// Script driving: the engine's own view of the .cdlg and .pv runtimes.
//
// The two formats are separate libraries with separate sessions, and a host
// that runs both has to keep them in step: a .pv says `dialogue <id>` and
// stops until the host has run that dialogue and reported back. That handover
// is the same in every host, so it lives here.
//
// Nothing in this header touches the renderer: the engine drives the scripts
// and the host decides what a shot or a line means on screen.

#include "cdlg/cdlg.h"
#include "pv/pv.h"

#include "uniscope/engine/Localization.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace uniscope::engine {

// The dialogue and timeline packages one project ships.
//
// Both formats are collections of named scripts that live side by side under
// the content root, so the engine holds them as one object: a host loads the
// directory once instead of keeping two databases and two loaders in step.
class ScriptLibrary {
public:
    // What a directory load found, including the files it could not read.
    struct LoadReport {
        int dialoguesLoaded = 0;
        int timelinesLoaded = 0;
        // One line per failure, in the order the files were read.
        std::vector<std::string> errors;

        bool ok() const { return errors.empty(); }
    };

    void clear();

    // Parses every .cdlg and .pv file directly under `directoryPath`. A file
    // that fails to parse is reported and does not stop the others; a missing
    // directory is reported as a single error.
    LoadReport loadDirectory(const std::string& directoryPath);

    // Adds an already parsed package - how a host keeps the parse off the
    // frame it starts a scene on. A later package overrides an earlier script
    // with the same id, which is what makes a staging directory work.
    void addDialogues(cdlg::Database database);
    void addTimelines(pv::Database database);

    const cdlg::Database& dialogues() const { return dialogues_; }
    const pv::Database& timelines() const { return timelines_; }

    bool hasAnyScript() const;

    bool hasDialogue(const std::string& dialogueId) const;
    bool hasTimeline(const std::string& scriptId) const;

    // Every script id, sorted, so that a content audit reads the same list
    // twice.
    std::vector<std::string> dialogueIds() const;
    std::vector<std::string> timelineIds() const;

    // Called right before the library's contents are dropped (clear) or
    // replaced (loadDirectory), so a borrower that holds pointers INTO the
    // packages - a live cdlg::Session's script pointer - can let go first.
    // Without this, clearing a library under a paused conversation leaves the
    // session dereferencing freed database nodes. One borrower per library:
    // ScriptRuntime registers itself in setLibrary() and unregisters in its
    // destructor. Passing an empty callback unregisters.
    void setInvalidateCallback(std::function<void()> callback) const;

private:
    cdlg::Database dialogues_;
    pv::Database timelines_;
    // Mutable because the library is handed around as const& while the
    // callback itself does not change what the packages contain.
    mutable std::function<void()> invalidate_;
};

// Runs one timeline and the dialogue it hands over to.
//
// The library and the two sessions are owned here; the host owns the meaning
// of the events. While a dialogue is up it owns the player's confirm: the
// timeline is parked in InDialogue, and this releases it the frame the
// conversation ends.
class ScriptRuntime {
public:
    ScriptRuntime() = default;
    explicit ScriptRuntime(const ScriptLibrary* library);
    // Unregisters the invalidation callback from the borrowed library, so a
    // library that outlives its runtime never calls into a dead one.
    ~ScriptRuntime();

    ScriptRuntime(const ScriptRuntime&) = delete;
    ScriptRuntime& operator=(const ScriptRuntime&) = delete;

    // The library is borrowed, not owned, and must outlive the runtime.
    void setLibrary(const ScriptLibrary* library);
    const ScriptLibrary* library() const { return library_; }

    // ---- the timeline ----
    // Starts a timeline by id. False when the library does not have it, which
    // leaves the timeline that was running alone.
    bool startTimeline(const std::string& scriptId);
    void stopTimeline();
    bool timelineActive() const;
    // A timeline was started and has run to its end.
    bool timelineFinished() const;
    const std::string& timelineId() const { return timelineId_; }
    const pv::Session& timeline() const { return timeline_; }
    // Reports that the music a `wait_music` instruction is waiting on has
    // ended. The forward is the only exit: timeline() hands out a const
    // session, so without it a host driving the runtime through the engine
    // can never release the wait and the timeline parks forever.
    void releaseMusicWait();
    void setFlag(const std::string& key, const std::string& value);
    void clearFlag(const std::string& key);
    std::string flagValue(const std::string& key) const;

    // ---- the dialogue ----
    // The localization table the conversation reads its text from. nullptr (the
    // default) draws the authored script. Setting it re-resolves the line the
    // conversation is paused on, and every update() picks up a table whose
    // language changed in the meantime.
    void setTexts(const Localization* texts);
    const Localization* texts() const { return texts_; }

    // Starts a conversation on its own, outside a timeline. False when the id
    // is unknown.
    bool startDialogue(const std::string& dialogueId);
    // Ends the conversation early and releases the timeline waiting for it.
    void endDialogue();
    bool dialogueActive() const;
    const cdlg::Session& dialogue() const { return dialogue_; }
    // The player picked an option. False when there is nothing to pick.
    bool choose(std::size_t choiceIndex);

    // ---- the frame ----
    // Steps whatever is running by dt and returns this step's events.
    //
    // `advance` is the edge-triggered "the player confirmed" signal. While a
    // dialogue is up it advances the line - a choice still needs choose(),
    // because only the host knows which option was pressed - and otherwise it
    // goes to the timeline. The returned reference is valid until the next
    // call.
    const std::vector<pv::PvEvent>& update(float deltaSeconds, bool advance);

    // The flags and signals the dialogue raised during the last update, in
    // that update's order. The flags have already been applied to the timeline,
    // so a choice made in a dialogue changes what a later branch reads.
    const std::vector<cdlg::FlagAssignment>& dialogueFlags() const { return dialogueFlags_; }
    const std::vector<cdlg::DialogueSignal>& dialogueSignals() const { return dialogueSignals_; }

private:
    void collectDialogueOutput();
    void releaseTimeline();

    const ScriptLibrary* library_ = nullptr;
    const Localization* texts_ = nullptr;
    cdlg::Session dialogue_;
    pv::Session timeline_;
    std::vector<pv::PvEvent> events_;
    std::vector<cdlg::FlagAssignment> dialogueFlags_;
    std::vector<cdlg::DialogueSignal> dialogueSignals_;
    std::string timelineId_;
    bool timelineStarted_ = false;
};

} // namespace uniscope::engine

#endif
