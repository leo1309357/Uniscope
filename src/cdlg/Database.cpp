/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "cdlg/Database.h"

#include <utility>

namespace cdlg {

void Database::clear() {
    scripts_.clear();
    portraits_.clear();
}

void Database::addScript(DialogueScript script) {
    scripts_[script.id] = std::move(script);
}

void Database::addPortrait(PortraitDef portrait) {
    portraits_[portrait.id] = std::move(portrait);
}

void Database::merge(Database other) {
    for (auto& entry : other.scripts_) {
        scripts_[entry.first] = std::move(entry.second);
    }
    for (auto& entry : other.portraits_) {
        portraits_[entry.first] = std::move(entry.second);
    }
}

bool Database::hasScript(const std::string& dialogueId) const {
    return scripts_.find(dialogueId) != scripts_.end();
}

const DialogueScript* Database::findScript(const std::string& dialogueId) const {
    const auto it = scripts_.find(dialogueId);
    if (it == scripts_.end()) {
        return nullptr;
    }
    return &it->second;
}

const DialogueNode* Database::findNode(const std::string& dialogueId, const std::string& nodeId) const {
    const DialogueScript* script = findScript(dialogueId);
    if (script == nullptr) {
        return nullptr;
    }
    const auto it = script->nodes.find(nodeId);
    if (it == script->nodes.end()) {
        return nullptr;
    }
    return &it->second;
}

bool Database::hasPortrait(const std::string& portraitId) const {
    return portraits_.find(portraitId) != portraits_.end();
}

const PortraitDef* Database::findPortrait(const std::string& portraitId) const {
    const auto it = portraits_.find(portraitId);
    if (it == portraits_.end()) {
        return nullptr;
    }
    return &it->second;
}

const PortraitDef* Database::findPortraitBySpeaker(const std::string& speaker) const {
    if (speaker.empty()) {
        return nullptr;
    }
    // A handful of portraits at most: a scan is cheaper than keeping an index
    // in step with merge().
    for (const auto& entry : portraits_) {
        if (entry.second.speaker == speaker) {
            return &entry.second;
        }
    }
    return nullptr;
}

const std::unordered_map<std::string, DialogueScript>& Database::scripts() const {
    return scripts_;
}

const std::unordered_map<std::string, PortraitDef>& Database::portraits() const {
    return portraits_;
}

} // namespace cdlg
