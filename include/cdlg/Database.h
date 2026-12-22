/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef CDLG_DATABASE_H
#define CDLG_DATABASE_H

#include "Types.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace cdlg {

class Database {
public:
    void clear();

    void addScript(DialogueScript script);
    void addPortrait(PortraitDef portrait);
    void merge(Database other);

    bool hasScript(const std::string& dialogueId) const;
    const DialogueScript* findScript(const std::string& dialogueId) const;
    const DialogueNode* findNode(const std::string& dialogueId, const std::string& nodeId) const;

    bool hasPortrait(const std::string& portraitId) const;
    const PortraitDef* findPortrait(const std::string& portraitId) const;
    // The portrait bound to a speaker name, or nullptr.
    const PortraitDef* findPortraitBySpeaker(const std::string& speaker) const;

    const std::unordered_map<std::string, DialogueScript>& scripts() const;
    const std::unordered_map<std::string, PortraitDef>& portraits() const;

private:
    std::unordered_map<std::string, DialogueScript> scripts_;
    std::unordered_map<std::string, PortraitDef> portraits_;
};

} // namespace cdlg

#endif
