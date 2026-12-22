/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

// Engine self-checks.
//
// The engine facade is mostly glue, and glue is where the bugs are: what
// happens on the frame a timeline hands a dialogue over, what happens when the
// dialogue it asked for is not there, and whether a choice made in the dialogue
// is visible to the branch the timeline takes next. None of that needs a GL
// context, so none of it needs a window.

#include "uniscope/engine/UniscopeEngine.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace {

int gFailures = 0;

bool check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "engine check failed: %s\n", message);
        ++gFailures;
    }
    return condition;
}

bool hasKind(const std::vector<pv::PvEvent>& events, pv::EventKind kind) {
    for (const pv::PvEvent& event : events) {
        if (event.kind == kind) {
            return true;
        }
    }
    return false;
}

const pv::PvEvent* findEvent(const std::vector<pv::PvEvent>& events, pv::EventKind kind) {
    for (const pv::PvEvent& event : events) {
        if (event.kind == kind) {
            return &event;
        }
    }
    return nullptr;
}

const char* const kShrineDialogue =
    "dialogue shrine\n"
    "  entry start\n"
    "  node start\n"
    "    speaker Keeper\n"
    "    line The stone remembers\n"
    "    choice Ask about it -> asked\n"
    "    choice Say nothing -> leave\n"
    "  node asked\n"
    "    set asked_about_shrine true\n"
    "    emit shrine.intro asked\n"
    "    line It is older than the road\n"
    "    end\n"
    "  node leave\n"
    "    line Farewell\n"
    "    end\n"
    "end\n";

// The dialogue sets a flag on one of its branches, so where the timeline goes
// after the handover says whether the flag crossed over.
const char* const kBranchingTimeline =
    "pv opening\n"
    "  entry first\n"
    "  beat first\n"
    "    dialogue shrine\n"
    "    if asked_about_shrine == true -> told\n"
    "    music untold\n"
    "    end\n"
    "  beat told\n"
    "    music told\n"
    "    end\n"
    "end\n";

const char* const kOrphanTimeline =
    "pv orphan\n"
    "  entry a\n"
    "  beat a\n"
    "    dialogue nowhere\n"
    "    music after\n"
    "    end\n"
    "end\n";

uniscope::engine::ScriptLibrary makeLibrary(const char* dialogue, const char* timeline) {
    uniscope::engine::ScriptLibrary library;

    cdlg::ParseResult dialogues = cdlg::parseString(dialogue, "<test>.cdlg");
    if (check(dialogues.success(), "the test dialogue parses")) {
        library.addDialogues(std::move(dialogues.database));
    } else {
        for (const cdlg::ParseError& error : dialogues.errors) {
            std::fprintf(stderr, "  %s:%d: %s\n", error.source.c_str(), error.line, error.message.c_str());
        }
    }

    pv::ParseResult timelines = pv::parseString(timeline, "<test>.pv");
    if (check(timelines.success(), "the test timeline parses")) {
        library.addTimelines(std::move(timelines.database));
    } else {
        for (const pv::ParseError& error : timelines.errors) {
            std::fprintf(stderr, "  %s:%d: %s\n", error.source.c_str(), error.line, error.message.c_str());
        }
    }

    return library;
}

void checkHandover() {
    const uniscope::engine::ScriptLibrary library = makeLibrary(kShrineDialogue, kBranchingTimeline);

    check(library.hasAnyScript(), "the library reports that it holds scripts");
    check(library.hasDialogue("shrine"), "the dialogue is found by id");
    check(library.hasTimeline("opening"), "the timeline is found by id");
    check(!library.hasDialogue("opening"), "a timeline is not a dialogue");
    const std::vector<std::string> dialogueIds = library.dialogueIds();
    check(dialogueIds.size() == 1 && dialogueIds.front() == "shrine", "the ids are listed sorted");

    uniscope::engine::ScriptRuntime runtime(&library);
    check(!runtime.timelineActive(), "a runtime that has not started is not running");
    check(!runtime.startTimeline("missing"), "an unknown timeline does not start");
    check(runtime.startTimeline("opening"), "the timeline starts");
    check(runtime.timelineId() == "opening", "the running timeline is named");

    // The timeline asks for the dialogue and parks; the engine runs it.
    const std::vector<pv::PvEvent>& requested = runtime.update(1.0f / 60.0f, false);
    check(hasKind(requested, pv::EventKind::DialogueRequested), "the dialogue is requested");
    check(runtime.dialogueActive(), "the engine starts the dialogue it was handed");
    check(runtime.dialogue().dialogueId() == "shrine", "the dialogue is the one asked for");
    check(runtime.dialogue().line() == "The stone remembers", "the first line is up");
    check(runtime.timelineActive(), "the timeline is still running");

    // One confirm turns the line into the choice.
    runtime.update(1.0f / 60.0f, true);
    check(runtime.dialogue().isWaitingForChoice(), "the confirm reaches the choice");
    check(runtime.dialogue().choices().size() == 2, "both options are offered");

    // A confirm cannot pick an option: only the host knows which one was hit.
    runtime.update(1.0f / 60.0f, true);
    check(runtime.dialogue().isWaitingForChoice(), "a confirm does not pick an option");
    check(!runtime.choose(5), "an out-of-range choice is refused");

    // The host picks. The branch sets a flag and raises a signal.
    check(runtime.choose(0), "the choice is taken");
    check(runtime.dialogue().line() == "It is older than the road", "the branch's line is up");
    check(
        runtime.dialogueFlags().size() == 1
            && runtime.dialogueFlags().front().key == "asked_about_shrine",
        "the choice's flag reaches the host");
    check(
        !runtime.dialogueSignals().empty() && runtime.dialogueSignals().front().id == "shrine.intro",
        "the choice's signal reaches the host");
    check(
        runtime.flagValue("asked_about_shrine") == "true",
        "the choice's flag reaches the timeline");

    // The last confirm ends the dialogue, which releases the timeline.
    const std::vector<pv::PvEvent>& resumed = runtime.update(1.0f / 60.0f, true);
    check(!runtime.dialogueActive(), "the dialogue is over");
    check(hasKind(resumed, pv::EventKind::DialogueFinished), "the end is reported to the timeline");
    const pv::PvEvent* cue = findEvent(resumed, pv::EventKind::MusicCue);
    check(cue != nullptr && cue->id == "told", "the flag the dialogue set chose the branch");
    check(hasKind(resumed, pv::EventKind::Finished), "the timeline runs to its end");
    check(runtime.timelineFinished(), "a spent timeline reports itself finished");
    check(!runtime.timelineActive(), "a spent timeline is not active");

    // Nothing else is raised once everything has stopped.
    check(runtime.update(1.0f / 60.0f, true).empty(), "a stopped runtime raises nothing");
}

void checkMissingDialogueDoesNotStrand() {
    const uniscope::engine::ScriptLibrary library = makeLibrary(kShrineDialogue, kOrphanTimeline);
    uniscope::engine::ScriptRuntime runtime(&library);
    check(runtime.startTimeline("orphan"), "the orphan timeline starts");

    const std::vector<pv::PvEvent>& requested = runtime.update(1.0f / 60.0f, false);
    check(hasKind(requested, pv::EventKind::DialogueRequested), "the missing dialogue is requested");
    check(!runtime.dialogueActive(), "a dialogue that is not there does not start");

    const std::vector<pv::PvEvent>& resumed = runtime.update(1.0f / 60.0f, false);
    const pv::PvEvent* cue = findEvent(resumed, pv::EventKind::MusicCue);
    check(cue != nullptr && cue->id == "after", "a missing dialogue does not strand the timeline");
}

void writeFile(const std::filesystem::path& path, const std::string& contents) {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream << contents;
}

void checkDirectoryLoading() {
    std::error_code error;
    const std::filesystem::path root =
        std::filesystem::temp_directory_path(error) / "uniscope2d-engine-script-check";
    std::filesystem::remove_all(root, error);
    std::filesystem::create_directories(root, error);
    if (!check(!error, "the temporary content root is created")) {
        return;
    }

    writeFile(
        root / "intro.cdlg",
        "dialogue intro\n"
        "  entry start\n"
        "  node start\n"
        "    line Hello\n"
        "    end\n"
        "end\n");
    writeFile(
        root / "opening.pv",
        "pv opening\n"
        "  entry first\n"
        "  beat first\n"
        "    music theme\n"
        "    end\n"
        "end\n");
    writeFile(
        root / "broken.cdlg",
        "dialogue broken\n"
        "  entry node\n"
        "  node node\n"
        "    bogus instruction\n"
        "    end\n"
        "end\n");
    // Not a script: the loader must look at the extension before the file.
    writeFile(root / "notes.txt", "dialogue not-a-script\n");

    uniscope::engine::ScriptLibrary library;
    const uniscope::engine::ScriptLibrary::LoadReport report = library.loadDirectory(root.string());
    check(report.dialoguesLoaded == 1, "one dialogue is loaded");
    check(report.timelinesLoaded == 1, "one timeline is loaded");
    check(report.errors.size() == 1, "the unreadable script is reported once");
    check(!report.ok(), "a load with a failure is not ok");
    check(library.hasDialogue("intro"), "the readable dialogue is in the library");
    check(library.hasTimeline("opening"), "the readable timeline is in the library");
    check(!library.hasDialogue("broken"), "a script that did not parse is not in the library");
    check(!library.hasDialogue("not-a-script"), "a file that is not a script is ignored");

    // A second load merges rather than replaces: that is what makes a staging
    // directory able to override one script.
    const uniscope::engine::ScriptLibrary::LoadReport again = library.loadDirectory(root.string());
    check(again.dialoguesLoaded == 1, "a second load reads the same directory");

    const uniscope::engine::ScriptLibrary::LoadReport missing =
        library.loadDirectory((root / "no-such-directory").string());
    check(missing.errors.size() == 1, "a missing directory is one error");
    check(missing.dialoguesLoaded == 0, "a missing directory loads nothing");

    std::filesystem::remove_all(root, error);
}

struct RecordingScreen final : uniscope::engine::UiScreen {
    RecordingScreen(
        const char* screenName,
        int screenLayer,
        bool screenVisible,
        std::vector<std::string>* log)
        : name_(screenName), layer_(screenLayer), visible_(screenVisible), log_(log) {
    }

    const char* name() const override { return name_; }
    int layer() const override { return layer_; }
    bool visible() const override { return visible_; }

    void layout(const uniscope::engine::UiFrame&) override {
        log_->push_back(std::string("layout:") + name_);
    }
    void update(const uniscope::engine::UiFrame&) override {
        log_->push_back(std::string("update:") + name_);
    }
    void draw(const uniscope::engine::UiFrame&) override {
        log_->push_back(std::string("draw:") + name_);
    }

private:
    const char* name_;
    int layer_;
    bool visible_;
    std::vector<std::string>* log_;
};

void checkUiStack() {
    using uniscope::engine::UiFrame;
    using uniscope::engine::UiLayer;
    using uniscope::engine::UiStack;

    std::vector<std::string> log;
    RecordingScreen chrome("chrome", static_cast<int>(UiLayer::Chrome), true, &log);
    RecordingScreen hudA("hudA", static_cast<int>(UiLayer::Content), true, &log);
    RecordingScreen hudB("hudB", static_cast<int>(UiLayer::Content), true, &log);
    RecordingScreen modal("modal", static_cast<int>(UiLayer::Modal), true, &log);
    RecordingScreen hidden("hidden", static_cast<int>(UiLayer::Tooltip), false, &log);

    UiStack stack;
    // Mounted out of layer order on purpose: the stack sorts by layer and keeps
    // the mount order inside one layer.
    stack.push(&modal);
    stack.push(&hudA);
    stack.push(&hidden);
    stack.push(&hudB);
    stack.push(&chrome);
    stack.push(nullptr);

    check(stack.size() == 5, "a null screen is not mounted");
    check(
        stack.screens().size() == 5 && stack.screens()[0] == &chrome && stack.screens()[1] == &hudA
            && stack.screens()[2] == &hudB && stack.screens()[3] == &modal
            && stack.screens()[4] == &hidden,
        "the stack is in draw order");
    check(stack.top() == &modal, "the top of the stack skips what is not visible");

    const UiFrame frame;
    stack.layoutAll(frame);
    stack.updateAll(frame);
    stack.drawAll(frame);

    const std::vector<std::string> expected{
        "layout:chrome", "layout:hudA", "layout:hudB", "layout:modal",
        "update:chrome", "update:hudA", "update:hudB", "update:modal",
        "draw:chrome", "draw:hudA", "draw:hudB", "draw:modal"};
    check(log == expected, "the three passes run in draw order and skip hidden screens");

    check(stack.remove(&hudA), "a screen can be unmounted");
    check(!stack.remove(&hudA), "unmounting twice is refused");
    check(stack.size() == 4, "the unmounted screen is gone");

    stack.clear();
    check(stack.empty(), "clearing empties the stack");
    check(stack.top() == nullptr, "an empty stack has no top");
}

} // namespace

int main() {
    checkHandover();
    checkMissingDialogueDoesNotStrand();
    checkDirectoryLoading();
    checkUiStack();

    if (gFailures != 0) {
        std::fprintf(stderr, "engine checks failed: %d\n", gFailures);
        return 1;
    }

    std::fprintf(stdout, "engine checks passed\n");
    return 0;
}
