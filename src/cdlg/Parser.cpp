/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "cdlg/Parser.h"

#include "cdlg/Localization.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <cmath>
#include <fstream>
#include <locale>
#include <sstream>
#include <utility>
#include <vector>

namespace cdlg {

namespace {

struct SourceLine {
    int lineNumber = 0;
    int indent = 0;
    std::string text;
};

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        begin++;
    }
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        end--;
    }
    return value.substr(begin, end - begin);
}

bool isValidUtf8(const std::string& value) {
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(value.data());
    std::size_t index = 0;
    while (index < value.size()) {
        const unsigned char c = bytes[index];
        std::size_t length = 0;
        if (c <= 0x7F) {
            ++index;
            continue;
        }
        if ((c & 0xE0) == 0xC0) {
            length = 2;
            if (c < 0xC2) {
                return false;
            }
        } else if ((c & 0xF0) == 0xE0) {
            length = 3;
        } else if ((c & 0xF8) == 0xF0) {
            length = 4;
            if (c > 0xF4) {
                return false;
            }
        } else {
            return false;
        }

        if (index + length > value.size()) {
            return false;
        }
        for (std::size_t offset = 1; offset < length; ++offset) {
            if ((bytes[index + offset] & 0xC0) != 0x80) {
                return false;
            }
        }

        if (length == 3) {
            const unsigned char c1 = bytes[index + 1];
            if ((c == 0xE0 && c1 < 0xA0) || (c == 0xED && c1 >= 0xA0)) {
                return false;
            }
        } else if (length == 4) {
            const unsigned char c1 = bytes[index + 1];
            if ((c == 0xF0 && c1 < 0x90) || (c == 0xF4 && c1 >= 0x90)) {
                return false;
            }
        }
        index += length;
    }
    return true;
}

std::string normalizeSourceText(const std::string& source) {
    std::string normalized = source;
    if (normalized.size() >= 3
        && static_cast<unsigned char>(normalized[0]) == 0xEF
        && static_cast<unsigned char>(normalized[1]) == 0xBB
        && static_cast<unsigned char>(normalized[2]) == 0xBF) {
        normalized.erase(0, 3);
    }
    normalized.erase(
        std::remove(normalized.begin(), normalized.end(), '\r'),
        normalized.end());
    return normalized;
}

std::string unescapeText(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] != '\\' || index + 1 >= text.size()) {
            out.push_back(text[index]);
            continue;
        }

        const char escaped = text[++index];
        switch (escaped) {
        case 'n': out.push_back('\n'); break;
        case 't': out.push_back('\t'); break;
        case 'r': out.push_back('\r'); break;
        case '\\': out.push_back('\\'); break;
        case '"': out.push_back('"'); break;
        default:
            out.push_back('\\');
            out.push_back(escaped);
            break;
        }
    }
    return out;
}

std::vector<SourceLine> splitSourceLines(const std::string& source) {
    std::vector<SourceLine> lines;
    std::istringstream stream(source);
    std::string rawLine;
    int lineNumber = 0;

    while (std::getline(stream, rawLine)) {
        lineNumber++;

        int indent = 0;
        while (indent < static_cast<int>(rawLine.size())
               && rawLine[static_cast<std::size_t>(indent)] == ' ') {
            indent++;
        }

        std::string text = trim(rawLine.substr(static_cast<std::size_t>(indent)));
        if (text.empty() || text[0] == '#') {
            continue;
        }

        lines.push_back({lineNumber, indent, text});
    }

    return lines;
}

std::string commandToken(const std::string& text) {
    const std::size_t space = text.find(' ');
    if (space == std::string::npos) {
        return text;
    }
    return text.substr(0, space);
}

std::string argumentText(const std::string& text) {
    const std::size_t space = text.find(' ');
    if (space == std::string::npos) {
        return {};
    }
    return trim(text.substr(space + 1));
}

bool splitChoice(const std::string& text, std::string& label, std::string& target) {
    const std::size_t arrow = text.find("->");
    const std::size_t pipe = text.find('|');
    const std::size_t separator = arrow != std::string::npos ? arrow : pipe;
    if (separator == std::string::npos) {
        return false;
    }

    label = unescapeText(trim(text.substr(0, separator)));
    target = trim(text.substr(separator + (arrow != std::string::npos ? 2 : 1)));
    return !label.empty() && !target.empty();
}

// A text-typed value may name the row its translation lives on with a leading
// '@key' (`line @deanna.wake.one 早安。`). This splits the key off and hands back
// the authored text. A value with no '@' is left whole.
//
// Returns false when the sigil is there but what follows it is not a key the
// table could ever hold: writing a row that no translation can land on is a
// script bug, not something to discover mid-conversation.
bool splitTextKey(const std::string& value, std::string& key, std::string& authored) {
    if (value.empty() || value[0] != '@') {
        authored = value;
        return true;
    }
    const std::size_t space = value.find(' ');
    const std::string named = value.substr(1, space == std::string::npos ? std::string::npos : space - 1);
    authored = space == std::string::npos ? std::string() : trim(value.substr(space + 1));
    if (!isLocalizationKey(named)) {
        return false;
    }
    key = named;
    return true;
}

void splitFirstArgument(const std::string& args, std::string& first, std::string& rest) {
    const std::size_t space = args.find(' ');
    if (space == std::string::npos) {
        first = trim(args);
        rest.clear();
        return;
    }
    first = trim(args.substr(0, space));
    rest = trim(args.substr(space + 1));
}

std::vector<std::string> splitWords(const std::string& text) {
    std::vector<std::string> words;
    std::istringstream stream(text);
    std::string word;
    while (stream >> word) {
        words.push_back(word);
    }
    return words;
}

// Locale-independent, whole-token number parsing (std::stof follows the C
// locale, and std::from_chars for floating point is not available on every
// standard library the game ships with).
bool parseNumber(const std::string& text, float& out) {
    if (text.empty()) {
        return false;
    }
    std::istringstream stream(text);
    stream.imbue(std::locale::classic());
    float value = 0.0f;
    stream >> value;
    if (stream.fail() || !stream.eof() || !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

void stripTrailingSlashes(std::string& path) {
    while (!path.empty() && (path.back() == '/' || path.back() == '\\')) {
        path.pop_back();
    }
}

class Parser {
public:
    Parser(std::vector<SourceLine> lines, std::string sourceName)
        : lines_(std::move(lines)),
          sourceName_(std::move(sourceName)) {}

    ParseResult run() {
        while (cursor_ < lines_.size()) {
            const SourceLine& line = lines_[cursor_];
            const std::string command = commandToken(line.text);
            if (line.indent == 0 && command == "dialogue") {
                parseDialogue();
                continue;
            }
            if (line.indent == 0 && command == "portrait") {
                parsePortrait();
                continue;
            }
            if (line.indent == 0 && command == "end") {
                cursor_++;
                continue;
            }
            error(line, "expected top-level 'dialogue <id>' or 'portrait <id>' block");
            cursor_++;
        }

        // Portraits and dialogues may come in any order, so 'expr' names are
        // checked once everything has been read.
        validateExpressions();

        ParseResult result;
        result.database = std::move(database_);
        result.errors = std::move(errors_);
        return result;
    }

private:
    void parseDialogue() {
        const SourceLine& header = lines_[cursor_];
        const std::string dialogueId = argumentText(header.text);
        if (dialogueId.empty()) {
            error(header, "dialogue id is required");
            cursor_++;
            return;
        }

        DialogueScript script;
        script.id = dialogueId;
        cursor_++;

        const int bodyIndent = header.indent + 2;
        while (cursor_ < lines_.size()) {
            const SourceLine& line = lines_[cursor_];
            if (line.indent == 0) {
                if (commandToken(line.text) == "end") {
                    cursor_++;
                }
                break;
            }
            if (line.indent != bodyIndent) {
                error(line, "unexpected indentation inside dialogue block");
                cursor_++;
                continue;
            }

            const std::string command = commandToken(line.text);
            if (command == "entry") {
                script.entryNodeId = argumentText(line.text);
                if (script.entryNodeId.empty()) {
                    error(line, "entry node id is required");
                }
                cursor_++;
                continue;
            }

            if (command == "node") {
                parseNode(script, bodyIndent);
                continue;
            }

            if (command == "end") {
                cursor_++;
                break;
            }

            error(line, "expected 'entry', 'node', or 'end' inside dialogue block");
            cursor_++;
        }

        validateScript(script);
        database_.addScript(std::move(script));
    }

    void parseNode(DialogueScript& script, int dialogueIndent) {
        const SourceLine& header = lines_[cursor_];
        const std::string nodeId = argumentText(header.text);
        if (nodeId.empty()) {
            error(header, "node id is required");
            cursor_++;
            return;
        }

        DialogueNode node;
        node.id = nodeId;
        cursor_++;

        const int bodyIndent = dialogueIndent + 2;
        while (cursor_ < lines_.size()) {
            const SourceLine& line = lines_[cursor_];
            if (line.indent <= dialogueIndent) {
                break;
            }
            if (line.indent != bodyIndent) {
                error(line, "unexpected indentation inside node block");
                cursor_++;
                continue;
            }

            const std::string command = commandToken(line.text);
            if (command == "speaker") {
                Instruction instruction;
                instruction.kind = InstructionKind::Speaker;
                std::string key;
                std::string authored;
                if (!splitTextKey(argumentText(line.text), key, authored)) {
                    error(line, "speaker names a '@key' that is not a table row");
                } else {
                    instruction.speakerKey = std::move(key);
                    instruction.speaker = unescapeText(authored);
                    if (instruction.speaker.empty()) {
                        error(line, "speaker name is required");
                    } else {
                        node.instructions.push_back(std::move(instruction));
                    }
                }
                cursor_++;
                continue;
            }

            if (command == "line") {
                Instruction instruction;
                instruction.kind = InstructionKind::Line;
                std::string key;
                std::string authored;
                if (!splitTextKey(argumentText(line.text), key, authored)) {
                    error(line, "line names a '@key' that is not a table row");
                } else {
                    instruction.textKey = std::move(key);
                    instruction.text = unescapeText(authored);
                    if (instruction.text.empty()) {
                        error(line, "line text is required");
                    } else {
                        node.instructions.push_back(std::move(instruction));
                    }
                }
                cursor_++;
                continue;
            }

            if (command == "choice") {
                Instruction instruction;
                instruction.kind = InstructionKind::Choice;
                std::string key;
                std::string choiceText;
                if (!splitTextKey(argumentText(line.text), key, choiceText)) {
                    error(line, "choice names a '@key' that is not a table row");
                } else if (!splitChoice(choiceText, instruction.text, instruction.targetNode)) {
                    error(line, "choice must use '<label> -> <node>' or '<label> | <node>'");
                } else {
                    instruction.textKey = std::move(key);
                    node.instructions.push_back(std::move(instruction));
                }
                cursor_++;
                continue;
            }

            if (command == "expr") {
                Instruction instruction;
                instruction.kind = InstructionKind::Expression;
                instruction.expression = argumentText(line.text);
                instruction.sourceLine = line.lineNumber;
                if (instruction.expression.empty()) {
                    error(line, "expr requires '<expression>'");
                } else {
                    node.instructions.push_back(std::move(instruction));
                }
                cursor_++;
                continue;
            }

            if (command == "goto") {
                Instruction instruction;
                instruction.kind = InstructionKind::Goto;
                instruction.targetNode = argumentText(line.text);
                if (instruction.targetNode.empty()) {
                    error(line, "goto target node is required");
                } else {
                    node.instructions.push_back(std::move(instruction));
                }
                cursor_++;
                continue;
            }

            if (command == "set") {
                Instruction instruction;
                instruction.kind = InstructionKind::SetFlag;
                const std::string args = argumentText(line.text);
                splitFirstArgument(args, instruction.flagKey, instruction.flagValue);
                instruction.flagValue = unescapeText(instruction.flagValue);
                if (instruction.flagKey.empty() || instruction.flagValue.empty()) {
                    error(line, "set requires '<flag> <value>'");
                } else {
                    node.instructions.push_back(std::move(instruction));
                }
                cursor_++;
                continue;
            }

            if (command == "clear") {
                Instruction instruction;
                instruction.kind = InstructionKind::ClearFlag;
                instruction.flagKey = argumentText(line.text);
                if (instruction.flagKey.empty()) {
                    error(line, "clear requires '<flag>'");
                } else {
                    node.instructions.push_back(std::move(instruction));
                }
                cursor_++;
                continue;
            }

            if (command == "emit") {
                Instruction instruction;
                instruction.kind = InstructionKind::EmitSignal;
                splitFirstArgument(argumentText(line.text), instruction.signalId, instruction.signalPayload);
                instruction.signalPayload = unescapeText(instruction.signalPayload);
                if (instruction.signalId.empty()) {
                    error(line, "emit requires '<signal_id> [payload]'");
                } else {
                    node.instructions.push_back(std::move(instruction));
                }
                cursor_++;
                continue;
            }

            if (command == "end") {
                Instruction instruction;
                instruction.kind = InstructionKind::End;
                node.instructions.push_back(std::move(instruction));
                cursor_++;
                break;
            }

            error(line, "unknown node instruction");
            cursor_++;
        }

        if (script.nodes.count(node.id) > 0) {
            error(header, "duplicate node id '" + node.id + "'");
        } else {
            script.nodes.emplace(node.id, std::move(node));
        }
    }

    void parsePortrait() {
        const SourceLine& header = lines_[cursor_];
        const std::string portraitId = argumentText(header.text);
        if (portraitId.empty()) {
            error(header, "portrait id is required");
            cursor_++;
            return;
        }

        PortraitDef def;
        def.id = portraitId;
        cursor_++;

        bool hasSheet = false;
        bool hasCrop = false;
        float sheetWidth = 0.0f;
        float sheetHeight = 0.0f;
        float crop[4] = {0.0f, 0.0f, 0.0f, 0.0f};

        const int bodyIndent = header.indent + 2;
        while (cursor_ < lines_.size()) {
            const SourceLine& line = lines_[cursor_];
            if (line.indent == 0) {
                if (commandToken(line.text) == "end") {
                    cursor_++;
                }
                break;
            }
            if (line.indent != bodyIndent) {
                error(line, "unexpected indentation inside portrait block");
                cursor_++;
                continue;
            }

            const std::string command = commandToken(line.text);
            const std::string args = argumentText(line.text);

            if (command == "end") {
                cursor_++;
                break;
            }

            if (command == "speaker") {
                def.speaker = unescapeText(args);
                if (def.speaker.empty()) {
                    error(line, "speaker name is required");
                }
            } else if (command == "dir") {
                def.directory = args;
                stripTrailingSlashes(def.directory);
            } else if (command == "sheet") {
                const std::vector<std::string> words = splitWords(args);
                if (words.size() != 2 || !parseNumber(words[0], sheetWidth)
                    || !parseNumber(words[1], sheetHeight) || sheetWidth <= 0.0f || sheetHeight <= 0.0f) {
                    error(line, "sheet requires '<width> <height>' in pixels");
                } else {
                    hasSheet = true;
                }
            } else if (command == "crop") {
                const std::vector<std::string> words = splitWords(args);
                bool ok = words.size() == 4;
                for (std::size_t i = 0; ok && i < 4; ++i) {
                    ok = parseNumber(words[i], crop[i]);
                }
                if (!ok) {
                    error(line, "crop requires '<left> <top> <right> <bottom>' in pixels");
                } else {
                    hasCrop = true;
                }
            } else if (command == "scale") {
                float scale = 0.0f;
                if (!parseNumber(args, scale) || scale <= 0.0f) {
                    error(line, "scale must be a number greater than 0");
                } else {
                    def.scale = scale;
                }
            } else if (command == "side") {
                if (args == "left") {
                    def.side = PortraitSide::Left;
                } else if (args == "right") {
                    def.side = PortraitSide::Right;
                } else {
                    error(line, "side must be 'left' or 'right'");
                }
            } else if (command == "default") {
                def.defaultExpression = args;
                if (args.empty()) {
                    error(line, "default requires an expression name");
                }
            } else if (command == "expression") {
                std::string name;
                std::string file;
                splitFirstArgument(args, name, file);
                if (name.empty() || file.empty()) {
                    error(line, "expression requires '<name> <file>'");
                } else if (def.findExpression(name) != nullptr) {
                    error(line, "duplicate expression '" + name + "' in portrait '" + def.id + "'");
                } else {
                    def.expressions.push_back({name, file});
                }
            } else {
                error(line, "unknown portrait instruction");
            }
            cursor_++;
        }

        if (def.speaker.empty()) {
            error(header, "portrait '" + def.id + "' is missing a speaker");
        }
        if (def.expressions.empty()) {
            error(header, "portrait '" + def.id + "' has no expressions");
        } else if (def.defaultExpression.empty()) {
            def.defaultExpression = def.expressions.front().name;
        } else if (def.findExpression(def.defaultExpression) == nullptr) {
            error(header,
                "portrait '" + def.id + "' default expression '" + def.defaultExpression + "' is not declared");
        }

        // The sheet size is required: the host lays the conversation out from
        // the crop's aspect before any picture is loaded, so a missing or slow
        // file cannot make the box jump.
        if (!hasSheet) {
            error(header, "portrait '" + def.id + "' needs 'sheet <width> <height>'");
        } else {
            if (!hasCrop) {
                crop[0] = 0.0f;
                crop[1] = 0.0f;
                crop[2] = sheetWidth;
                crop[3] = sheetHeight;
            }
            if (crop[0] < 0.0f || crop[1] < 0.0f || crop[2] > sheetWidth || crop[3] > sheetHeight
                || crop[2] <= crop[0] || crop[3] <= crop[1]) {
                error(header, "portrait '" + def.id + "' crop does not fit inside its sheet");
            } else {
                def.cropU0 = crop[0] / sheetWidth;
                def.cropV0 = crop[1] / sheetHeight;
                def.cropU1 = crop[2] / sheetWidth;
                def.cropV1 = crop[3] / sheetHeight;
                def.cropAspect = (crop[2] - crop[0]) / (crop[3] - crop[1]);
            }
        }

        if (database_.hasPortrait(def.id)) {
            error(header, "duplicate portrait id '" + def.id + "'");
            return;
        }
        if (!def.speaker.empty()) {
            if (const PortraitDef* other = database_.findPortraitBySpeaker(def.speaker)) {
                error(header,
                    "speaker '" + def.speaker + "' is already bound to portrait '" + other->id + "'");
                return;
            }
        }
        database_.addPortrait(std::move(def));
    }

    // 'expr' names are checked against the portrait of the speaker the node
    // itself names. A node that inherits its speaker from the node before it,
    // or whose speaker has no portrait in this source, is left to the session,
    // which falls back to the portrait's default expression.
    void validateExpressions() {
        for (const auto& scriptEntry : database_.scripts()) {
            const DialogueScript& script = scriptEntry.second;
            for (const auto& nodeEntry : script.nodes) {
                const DialogueNode& node = nodeEntry.second;
                const PortraitDef* portrait = nullptr;
                for (const Instruction& instruction : node.instructions) {
                    if (instruction.kind == InstructionKind::Speaker) {
                        portrait = database_.findPortraitBySpeaker(instruction.speaker);
                    } else if (instruction.kind == InstructionKind::Expression && portrait != nullptr
                               && portrait->findExpression(instruction.expression) == nullptr) {
                        errors_.push_back(
                            {instruction.sourceLine,
                             1,
                             sourceName_,
                             "unknown expression '" + instruction.expression + "' for portrait '" + portrait->id
                                 + "'"});
                    }
                }
            }
        }
    }

    void validateScript(const DialogueScript& script) {
        if (script.entryNodeId.empty()) {
            errors_.push_back({0, 0, sourceName_, "dialogue '" + script.id + "' is missing entry node"});
            return;
        }
        if (script.nodes.count(script.entryNodeId) == 0) {
            errors_.push_back(
                {0, 0, sourceName_, "dialogue '" + script.id + "' entry '" + script.entryNodeId + "' not found"});
        }

        for (const auto& nodeEntry : script.nodes) {
            const DialogueNode& node = nodeEntry.second;
            for (const Instruction& instruction : node.instructions) {
                if (instruction.kind == InstructionKind::Goto || instruction.kind == InstructionKind::Choice) {
                    const std::string& target = instruction.targetNode;
                    if (script.nodes.count(target) == 0) {
                        errors_.push_back(
                            {0,
                             0,
                             sourceName_,
                             "dialogue '" + script.id + "' node '" + node.id + "' references missing node '" + target
                                 + "'"});
                    }
                }
            }
            if (node.instructions.empty()) {
                errors_.push_back(
                    {0, 0, sourceName_, "dialogue '" + script.id + "' node '" + node.id + "' has no instructions"});
            }
        }
    }

    void error(const SourceLine& line, const std::string& message) {
        errors_.push_back({line.lineNumber, 1, sourceName_, message});
    }

    std::vector<SourceLine> lines_;
    std::string sourceName_;
    std::size_t cursor_ = 0;
    Database database_;
    std::vector<ParseError> errors_;
};

} // namespace

bool ParseResult::success() const {
    return errors.empty();
}

ParseResult parseString(const std::string& source, const std::string& sourceName) {
    const std::string normalized = normalizeSourceText(source);
    if (!isValidUtf8(normalized)) {
        ParseResult result;
        result.errors.push_back({0, 0, sourceName, "source is not valid UTF-8"});
        return result;
    }

    Parser parser(splitSourceLines(normalized), sourceName);
    return parser.run();
}

ParseResult parseFile(const std::string& path) {
    std::ifstream input(std::filesystem::u8path(path), std::ios::binary);
    if (!input) {
        ParseResult result;
        result.errors.push_back({0, 0, path, "failed to open file"});
        return result;
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    // A read that failed mid-file (I/O error, lock, truncation) must not be
    // parsed as a complete source: a cut right after a whole block would
    // otherwise load half a database and report success.
    if (input.bad()) {
        ParseResult result;
        result.errors.push_back({0, 0, path, "failed to read file"});
        return result;
    }
    return parseString(buffer.str(), path);
}

} // namespace cdlg
