/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef CDLG_TYPES_H
#define CDLG_TYPES_H

#include <string>
#include <unordered_map>
#include <vector>

namespace cdlg {

enum class InstructionKind {
    Speaker,
    Line,
    Choice,
    Goto,
    SetFlag,
    ClearFlag,
    EmitSignal,
    Expression,
    End
};

struct Instruction {
    InstructionKind kind = InstructionKind::Line;
    // What a player reads, as the script wrote it: a speaker's name, a line, a
    // choice label. The authored speaker name is also the id that binds a line
    // to its portrait, so it is never replaced - the translation is looked up
    // beside it (see cdlg/Localization.h), and these are what draws when the
    // host's table has no row for it.
    std::string speaker;
    std::string text;
    // The table row '@key' each of those two named, if it named one. Empty
    // otherwise, and the row is then derived from where the value was written.
    std::string speakerKey;
    std::string textKey;
    std::string targetNode;
    std::string flagKey;
    std::string flagValue;
    std::string signalId;
    std::string signalPayload;
    std::string expression;
    // Where the instruction was written, for diagnostics found after parsing
    // (0 = not recorded).
    int sourceLine = 0;
};

struct DialogueNode {
    std::string id;
    std::vector<Instruction> instructions;
};

struct DialogueScript {
    std::string id;
    std::string entryNodeId;
    std::unordered_map<std::string, DialogueNode> nodes;
};

struct ChoiceOption {
    // What the host draws. The other two say where it came from: `authored` is
    // the label the script was written with, `key` the table row it was taken
    // from, so re-resolving after a language change needs no second pass over
    // the script.
    std::string label;
    std::string authored;
    std::string key;
    std::string targetNodeId;
};

struct FlagAssignment {
    std::string key;
    std::string value;
    bool clear = false;
};

struct DialogueSignal {
    std::string id;
    std::string payload;
};

enum class PortraitSide {
    Left,
    Right
};

struct PortraitExpression {
    std::string name;
    std::string file;
};

// A character's portrait, declared by a top-level 'portrait' block and bound
// to a speaker name: whenever that speaker talks, this portrait is shown.
struct PortraitDef {
    std::string id;
    std::string speaker;
    std::string directory;
    PortraitSide side = PortraitSide::Right;
    float scale = 1.0f;

    // The crop, as normalised UVs into the sheet (the whole sheet when the
    // portrait has no 'crop' line).
    float cropU0 = 0.0f;
    float cropV0 = 0.0f;
    float cropU1 = 1.0f;
    float cropV1 = 1.0f;
    // Width / height of the crop in pixels. Always > 0 for a portrait that
    // parsed without errors.
    float cropAspect = 0.0f;

    std::string defaultExpression;
    std::vector<PortraitExpression> expressions;

    const PortraitExpression* findExpression(const std::string& name) const {
        for (const PortraitExpression& expression : expressions) {
            if (expression.name == name) {
                return &expression;
            }
        }
        return nullptr;
    }

    // The expression's file, resolved against the portrait's directory
    // (still relative: the host resolves it against its resource root).
    std::string pathOf(const PortraitExpression& expression) const {
        if (directory.empty()) {
            return expression.file;
        }
        return directory + "/" + expression.file;
    }
};

} // namespace cdlg

#endif
