/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/engine/Scripting.h"

#include <algorithm>
#include <filesystem>
#include <utility>

namespace uniscope::engine {

namespace {

std::string describeFailure(const std::string& path, int line, const std::string& message) {
    std::string text = path;
    if (line > 0) {
        text += ":";
        text += std::to_string(line);
    }
    text += ": ";
    text += message;
    return text;
}

// The ids of a script map, sorted. Both databases are unordered, so without
// this a content audit would read a different order every run.
template <typename ScriptMap>
std::vector<std::string> sortedIds(const ScriptMap& scripts) {
    std::vector<std::string> ids;
    ids.reserve(scripts.size());
    for (const auto& entry : scripts) {
        ids.push_back(entry.first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

} // namespace

void ScriptLibrary::setInvalidateCallback(std::function<void()> callback) const {
    invalidate_ = std::move(callback);
}

void ScriptLibrary::clear() {
    // Tell the borrower (a ScriptRuntime with a live cdlg::Session) to let go
    // of its pointers into the packages BEFORE the nodes they point at die.
    if (invalidate_) {
        invalidate_();
    }
    dialogues_.clear();
    timelines_.clear();
}

ScriptLibrary::LoadReport ScriptLibrary::loadDirectory(const std::string& directoryPath) {
    LoadReport report;

    std::error_code error;
    const std::filesystem::path root(directoryPath);
    if (!std::filesystem::is_directory(root, error)) {
        report.errors.push_back(describeFailure(directoryPath, 0, "not a directory"));
        return report;
    }

    // A reload replaces script contents under any live session; end those
    // sessions first rather than let them run against swapped-out nodes.
    if (invalidate_) {
        invalidate_();
    }

    // The names are collected before anything is parsed, so an open directory
    // iterator is never held across a parse, and so the files can be read in a
    // fixed order.
    std::vector<std::filesystem::path> files;
    std::filesystem::directory_iterator iterator(root, error);
    if (!error) {
        const std::filesystem::directory_iterator end;
        while (iterator != end) {
            std::error_code entryError;
            if (iterator->is_regular_file(entryError)) {
                files.push_back(iterator->path());
            }
            iterator.increment(error);
            if (error) {
                break;
            }
        }
    }
    if (error) {
        report.errors.push_back(describeFailure(directoryPath, 0, error.message()));
        return report;
    }

    // Sorted, so that two files defining the same script resolve the same way
    // on every machine.
    std::sort(files.begin(), files.end());

    for (const std::filesystem::path& file : files) {
        const std::string path = file.string();
        const std::string extension = file.extension().string();

        if (extension == ".cdlg") {
            cdlg::ParseResult result = cdlg::parseFile(path);
            if (!result.success()) {
                for (const cdlg::ParseError& parseError : result.errors) {
                    report.errors.push_back(
                        describeFailure(path, parseError.line, parseError.message));
                }
                continue;
            }
            dialogues_.merge(std::move(result.database));
            ++report.dialoguesLoaded;
        } else if (extension == ".pv") {
            pv::ParseResult result = pv::parseFile(path);
            if (!result.success()) {
                for (const pv::ParseError& parseError : result.errors) {
                    report.errors.push_back(
                        describeFailure(path, parseError.line, parseError.message));
                }
                continue;
            }
            for (const auto& entry : result.database.scripts()) {
                timelines_.addScript(entry.second);
            }
            ++report.timelinesLoaded;
        }
    }

    return report;
}

void ScriptLibrary::addDialogues(cdlg::Database database) {
    dialogues_.merge(std::move(database));
}

void ScriptLibrary::addTimelines(pv::Database database) {
    for (const auto& entry : database.scripts()) {
        timelines_.addScript(entry.second);
    }
}

bool ScriptLibrary::hasAnyScript() const {
    return !dialogues_.scripts().empty() || !timelines_.scripts().empty();
}

bool ScriptLibrary::hasDialogue(const std::string& dialogueId) const {
    return dialogues_.hasScript(dialogueId);
}

bool ScriptLibrary::hasTimeline(const std::string& scriptId) const {
    return timelines_.hasScript(scriptId);
}

std::vector<std::string> ScriptLibrary::dialogueIds() const {
    return sortedIds(dialogues_.scripts());
}

std::vector<std::string> ScriptLibrary::timelineIds() const {
    return sortedIds(timelines_.scripts());
}

ScriptRuntime::ScriptRuntime(const ScriptLibrary* library) {
    setLibrary(library);
}

ScriptRuntime::~ScriptRuntime() {
    if (library_ != nullptr) {
        library_->setInvalidateCallback({});
    }
}

void ScriptRuntime::setLibrary(const ScriptLibrary* library) {
    if (library_ == library) {
        return;
    }
    // Both sessions point into the library's packages, so they must not
    // outlive the change.
    stopTimeline();
    endDialogue();
    if (library_ != nullptr) {
        library_->setInvalidateCallback({});
    }
    library_ = library;
    if (library_ != nullptr) {
        // Register for the library's own mutations: a host clear() or a
        // second loadDirectory() must end the sessions first, or a paused
        // cdlg::Session keeps dereferencing freed database nodes. One
        // runtime per library; a second registration replaces the first.
        library_->setInvalidateCallback([this]() {
            stopTimeline();
            endDialogue();
        });
    }
}

bool ScriptRuntime::startTimeline(const std::string& scriptId) {
    if (library_ == nullptr || !library_->hasTimeline(scriptId)) {
        return false;
    }

    // A pv session takes its own copy of the database and points at the script
    // inside that copy, so it is rebuilt rather than reused. start() then
    // re-finds the script, which is what keeps the pointer valid.
    timeline_ = pv::Session(library_->timelines(), scriptId);
    if (!timeline_.start()) {
        timelineStarted_ = false;
        timelineId_.clear();
        return false;
    }

    timelineId_ = scriptId;
    timelineStarted_ = true;
    events_.clear();
    return true;
}

void ScriptRuntime::stopTimeline() {
    timeline_.reset();
    timelineId_.clear();
    timelineStarted_ = false;
    events_.clear();
}

bool ScriptRuntime::timelineActive() const {
    return timelineStarted_ && timeline_.isActive();
}

bool ScriptRuntime::timelineFinished() const {
    return timelineStarted_ && !timeline_.isActive();
}

void ScriptRuntime::setFlag(const std::string& key, const std::string& value) {
    timeline_.setFlag(key, value);
}

void ScriptRuntime::clearFlag(const std::string& key) {
    timeline_.clearFlag(key);
}

std::string ScriptRuntime::flagValue(const std::string& key) const {
    return timeline_.flagValue(key);
}

void ScriptRuntime::releaseMusicWait() {
    timeline_.releaseMusicWait();
}

void ScriptRuntime::setTexts(const Localization* texts) {
    texts_ = texts;
    dialogue_.setTexts(texts);
}

bool ScriptRuntime::startDialogue(const std::string& dialogueId) {
    if (library_ == nullptr || dialogueId.empty()) {
        return false;
    }
    if (!dialogue_.start(library_->dialogues(), dialogueId, texts_)) {
        return false;
    }
    // The entry node may set flags or raise signals before its first line.
    collectDialogueOutput();
    return true;
}

void ScriptRuntime::endDialogue() {
    const bool wasActive = dialogue_.isActive();
    collectDialogueOutput();
    dialogue_.reset();
    if (wasActive) {
        releaseTimeline();
    }
}

bool ScriptRuntime::dialogueActive() const {
    return dialogue_.isActive();
}

bool ScriptRuntime::choose(std::size_t choiceIndex) {
    if (!dialogue_.isWaitingForChoice() || choiceIndex >= dialogue_.choices().size()) {
        return false;
    }

    // cdlg::Session::choose reports whether the session is still active, so a
    // choice that ends the dialogue would read as a failure. Whether the
    // option was taken is checked here instead.
    dialogue_.choose(choiceIndex);
    collectDialogueOutput();
    if (!dialogue_.isActive()) {
        releaseTimeline();
    }
    return true;
}

const std::vector<pv::PvEvent>& ScriptRuntime::update(float deltaSeconds, bool advance) {
    events_.clear();
    dialogueFlags_.clear();
    dialogueSignals_.clear();

    bool timelineGetsAdvance = advance;

    if (dialogue_.isActive()) {
        // The line on screen follows the table: a language picked while the
        // conversation was up is applied here, not on the next line.
        dialogue_.syncTexts();
        // A conversation owns the frame: the timeline is parked in InDialogue
        // and pv::Session::update only hands over what was raised while the
        // host was away. Advancing the line needs no hit test, so the engine
        // does it; picking an option does, so that stays with the host.
        if (advance && !dialogue_.isWaitingForChoice()) {
            dialogue_.advanceLine();
            // The press was the dialogue's. The timeline must not read the
            // same edge again on the frame it resumes.
            timelineGetsAdvance = false;
        }
        collectDialogueOutput();
        if (!dialogue_.isActive()) {
            releaseTimeline();
        }
    }

    if (!timelineStarted_) {
        return events_;
    }

    // pv::Session returns its own list, which is only valid until the next
    // call, so the events a host reads are this runtime's copy.
    events_ = timeline_.update(deltaSeconds, timelineGetsAdvance);
    for (const pv::PvEvent& event : events_) {
        if (event.kind != pv::EventKind::DialogueRequested) {
            continue;
        }
        // A dialogue the library does not have must not strand the cutscene:
        // the timeline carries on as if it had ended.
        if (!startDialogue(event.id)) {
            timeline_.skipDialogue();
        }
    }
    return events_;
}

void ScriptRuntime::collectDialogueOutput() {
    const std::vector<cdlg::FlagAssignment> flags = dialogue_.takePendingFlags();
    for (const cdlg::FlagAssignment& flag : flags) {
        if (!timelineStarted_) {
            continue;
        }
        // A choice made in a dialogue changes what a later branch in the
        // timeline reads, which is why the flags go both to the timeline and to
        // the host.
        if (flag.clear) {
            timeline_.clearFlag(flag.key);
        } else {
            timeline_.setFlag(flag.key, flag.value);
        }
    }
    dialogueFlags_.insert(dialogueFlags_.end(), flags.begin(), flags.end());

    const std::vector<cdlg::DialogueSignal> signals = dialogue_.takePendingSignals();
    dialogueSignals_.insert(dialogueSignals_.end(), signals.begin(), signals.end());
}

void ScriptRuntime::releaseTimeline() {
    if (timelineStarted_ && timeline_.isInDialogue()) {
        timeline_.finishDialogue();
    }
}

} // namespace uniscope::engine
