/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "cdlg/Localization.h"

#include <algorithm>

namespace cdlg {

const char* textSlotName(TextSlot slot) {
    switch (slot) {
    case TextSlot::Speaker: return "speaker";
    case TextSlot::Line: return "line";
    case TextSlot::Choice: return "choice";
    }
    return "line";
}

bool isLocalizationKey(std::string_view key) {
    if (key.empty()) {
        return false;
    }
    for (char character : key) {
        const bool digit = character >= '0' && character <= '9';
        const bool lower = character >= 'a' && character <= 'z';
        const bool upper = character >= 'A' && character <= 'Z';
        const bool separator = character == '.' || character == '_' || character == '-';
        if (!digit && !lower && !upper && !separator) {
            return false;
        }
    }
    return true;
}

std::string derivedTextKey(
        std::string_view dialogueId,
        std::string_view nodeId,
        TextSlot slot,
        std::size_t stepIndex) {
    std::string key = "cdlg.";
    key.append(dialogueId);
    key.push_back('.');
    key.append(nodeId);
    key.push_back('.');
    key += textSlotName(slot);
    key.push_back('.');
    key += std::to_string(stepIndex);
    return key;
}

std::string textLookupKey(
        std::string_view named,
        std::string_view dialogueId,
        std::string_view nodeId,
        TextSlot slot,
        std::size_t stepIndex) {
    if (!named.empty() && isLocalizationKey(named)) {
        return std::string(named);
    }
    return derivedTextKey(dialogueId, nodeId, slot, stepIndex);
}

std::vector<TextEntry> collectTextEntries(const Database& database) {
    std::vector<TextEntry> entries;
    for (const auto& scriptEntry : database.scripts()) {
        const DialogueScript& script = scriptEntry.second;
        for (const auto& nodeEntry : script.nodes) {
            const DialogueNode& node = nodeEntry.second;
            for (std::size_t index = 0; index < node.instructions.size(); ++index) {
                const Instruction& instruction = node.instructions[index];
                TextSlot slot = TextSlot::Line;
                const std::string* named = nullptr;
                const std::string* authored = nullptr;
                switch (instruction.kind) {
                case InstructionKind::Speaker:
                    slot = TextSlot::Speaker;
                    named = &instruction.speakerKey;
                    authored = &instruction.speaker;
                    break;
                case InstructionKind::Line:
                    slot = TextSlot::Line;
                    named = &instruction.textKey;
                    authored = &instruction.text;
                    break;
                case InstructionKind::Choice:
                    slot = TextSlot::Choice;
                    named = &instruction.textKey;
                    authored = &instruction.text;
                    break;
                default:
                    // Flags, signals, gotos and expressions are ids and values,
                    // not words on screen.
                    continue;
                }
                if (authored->empty()) {
                    continue;
                }
                TextEntry entry;
                entry.key = textLookupKey(*named, script.id, node.id, slot, index);
                entry.named = !named->empty();
                entry.authored = *authored;
                entry.dialogueId = script.id;
                entry.nodeId = node.id;
                entry.slot = slot;
                entry.stepIndex = index;
                entries.push_back(std::move(entry));
            }
        }
    }

    // The maps are unordered, so the list is sorted before it is handed out: a
    // coverage report or a translation template has to come out the same twice.
    std::sort(entries.begin(), entries.end(), [](const TextEntry& a, const TextEntry& b) {
        if (a.dialogueId != b.dialogueId) {
            return a.dialogueId < b.dialogueId;
        }
        if (a.nodeId != b.nodeId) {
            return a.nodeId < b.nodeId;
        }
        if (a.stepIndex != b.stepIndex) {
            return a.stepIndex < b.stepIndex;
        }
        return static_cast<int>(a.slot) < static_cast<int>(b.slot);
    });
    return entries;
}

} // namespace cdlg
