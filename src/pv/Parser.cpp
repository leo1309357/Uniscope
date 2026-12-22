/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "pv/Parser.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace pv {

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

// A quoted argument: "..." with \\ escapes.
//
// The text of a card is prose, so it needs a delimiter of its own - the rest
// of the line would otherwise swallow anything after it. Nothing but
// whitespace may follow the closing quote, so a missing quote is an error
// rather than a silently truncated line.
bool parseQuotedArgument(const std::string& text, std::string& out) {
    if (text.size() < 2 || text.front() != '"') {
        return false;
    }

    std::string raw;
    bool closed = false;
    for (std::size_t index = 1; index < text.size(); ++index) {
        if (text[index] == '\\' && index + 1 < text.size()) {
            raw.push_back(text[index]);
            raw.push_back(text[index + 1]);
            ++index;
            continue;
        }
        if (text[index] == '"') {
            closed = true;
            if (!trim(text.substr(index + 1)).empty()) {
                return false;
            }
            break;
        }
        raw.push_back(text[index]);
    }
    if (!closed) {
        return false;
    }
    out = unescapeText(raw);
    return true;
}

// Splits "a b c" into whitespace-separated tokens.
std::vector<std::string> splitTokens(const std::string& text) {
    std::vector<std::string> tokens;
    std::istringstream stream(text);
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

// Splits "a b c" into the first token and the rest.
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

// Splits "flag == value -> beat" into its three parts. The value is optional,
// and so is the "==": "if flag -> beat" asks whether the flag is set to
// anything at all.
bool splitCondition(
    const std::string& text,
    std::string& flag,
    std::string& value,
    std::string& target,
    bool& hasValue) {
    const std::size_t arrow = text.find("->");
    if (arrow == std::string::npos) {
        return false;
    }
    target = trim(text.substr(arrow + 2));

    std::string condition = trim(text.substr(0, arrow));
    const std::size_t equals = condition.find("==");
    hasValue = equals != std::string::npos;
    if (hasValue) {
        flag = trim(condition.substr(0, equals));
        value = trim(condition.substr(equals + 2));
    }
    else {
        flag = condition;
        value.clear();
    }
    return !flag.empty() && !target.empty();
}

bool parseFloat(const std::string& text, float& out) {
    if (text.empty()) {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const float value = std::strtof(text.c_str(), &end);
    // strtof accepts the "inf"/"nan" literals and saturates an overflow to
    // HUGE_VALF with ERANGE. Any of those poisons a duration or a coordinate
    // downstream (`hold inf` parks the session forever, `shot nan` ships NaN
    // to the host camera), so only finite in-range values parse - the same
    // standard cdlg's parseNumber already holds.
    if (end == nullptr || *end != '\0' || errno == ERANGE || !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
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
            if (line.indent != 0 || command != "pv") {
                if (line.indent == 0 && command == "end") {
                    cursor_++;
                    continue;
                }
                error(line, "expected top-level 'pv <id>' block");
                cursor_++;
                continue;
            }
            parseScript();
        }

        ParseResult result;
        result.database = std::move(database_);
        result.errors = std::move(errors_);
        return result;
    }

private:
    void parseScript() {
        const SourceLine& header = lines_[cursor_];
        const std::string scriptId = argumentText(header.text);
        if (scriptId.empty()) {
            error(header, "pv id is required");
            cursor_++;
            return;
        }

        PvScript script;
        script.id = scriptId;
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
                error(line, "unexpected indentation inside pv block");
                cursor_++;
                continue;
            }

            const std::string command = commandToken(line.text);
            if (command == "entry") {
                script.entryBeatId = argumentText(line.text);
                if (script.entryBeatId.empty()) {
                    error(line, "entry beat id is required");
                }
                cursor_++;
                continue;
            }

            if (command == "trigger") {
                parseTrigger(script, line);
                cursor_++;
                continue;
            }

            if (command == "beat") {
                parseBeat(script, bodyIndent);
                continue;
            }

            if (command == "end") {
                cursor_++;
                break;
            }

            error(line, "expected 'entry', 'trigger', 'beat', or 'end' inside pv block");
            cursor_++;
        }

        validateScript(script);
        database_.addScript(std::move(script));
    }

    void parseTrigger(PvScript& script, const SourceLine& line) {
        const std::vector<std::string> tokens = splitTokens(argumentText(line.text));
        if (tokens.empty()) {
            error(line, "trigger needs a kind");
            return;
        }

        PvTrigger trigger;
        if (tokens[0] == "walk") {
            trigger.kind = PvTriggerKind::Walk;
            if (tokens.size() != 3) {
                error(line, "trigger walk needs <thing_id> <radius_tiles>");
                return;
            }
            trigger.sourceId = tokens[1];
            if (!parseFloat(tokens[2], trigger.radiusTiles) || trigger.radiusTiles <= 0.0f) {
                error(line, "trigger walk needs a radius in tiles");
                return;
            }
        }
        else if (tokens[0] == "interact") {
            trigger.kind = PvTriggerKind::Interact;
            if (tokens.size() != 2) {
                error(line, "trigger interact needs <thing_id>");
                return;
            }
            trigger.sourceId = tokens[1];
        }
        else {
            error(line, "trigger needs 'walk' or 'interact'");
            return;
        }
        script.triggers.push_back(std::move(trigger));
    }

    void parseBeat(PvScript& script, int bodyIndent) {
        const SourceLine& header = lines_[cursor_];
        const std::string beatId = argumentText(header.text);
        if (beatId.empty()) {
            error(header, "beat id is required");
            cursor_++;
            return;
        }
        if (script.beatIndexById.count(beatId) != 0) {
            error(header, "duplicate beat id '" + beatId + "'");
            cursor_++;
            return;
        }

        PvBeat beat;
        beat.id = beatId;
        cursor_++;

        const int instructionIndent = bodyIndent + 2;
        while (cursor_ < lines_.size()) {
            const SourceLine& line = lines_[cursor_];
            if (line.indent == 0) {
                break;
            }
            if (line.indent == bodyIndent) {
                // The next beat starts.
                break;
            }
            if (line.indent != instructionIndent) {
                error(line, "unexpected indentation inside beat");
                cursor_++;
                continue;
            }

            PvInstruction instruction;
            if (!parseInstruction(line, instruction)) {
                cursor_++;
                continue;
            }
            beat.instructions.push_back(std::move(instruction));
            cursor_++;
        }

        if (beat.instructions.empty()) {
            errors_.push_back(
                {header.lineNumber, 1, sourceName_, "beat '" + beatId + "' has no instructions"});
        }

        script.beatIndexById[beatId] = script.beats.size();
        script.beats.push_back(std::move(beat));
    }

    bool parseInstruction(const SourceLine& line, PvInstruction& instruction) {
        const std::string command = commandToken(line.text);
        const std::string args = argumentText(line.text);

        if (command == "shot") {
            instruction.kind = PvInstructionKind::Shot;
            const std::vector<std::string> tokens = splitTokens(args);
            if (tokens.size() < 3 || tokens.size() > 4) {
                error(line, "shot needs <x> <y> <half_height> [seconds]");
                return false;
            }
            if (!parseFloat(tokens[0], instruction.x)
                || !parseFloat(tokens[1], instruction.y)
                || !parseFloat(tokens[2], instruction.halfHeight)) {
                error(line, "shot needs <x> <y> <half_height> [seconds]");
                return false;
            }
            instruction.hasDuration = tokens.size() == 4;
            if (instruction.hasDuration && !parseFloat(tokens[3], instruction.seconds)) {
                error(line, "shot duration is not a number");
                return false;
            }
            return true;
        }

        if (command == "follow_player") {
            instruction.kind = PvInstructionKind::FollowPlayer;
            return true;
        }

        if (command == "time") {
            instruction.kind = PvInstructionKind::Time;
            if (!parseFloat(args, instruction.x)) {
                error(line, "time needs an hour");
                return false;
            }
            return true;
        }

        if (command == "weather") {
            instruction.kind = PvInstructionKind::Weather;
            instruction.value = args;
            if (instruction.value.empty()) {
                error(line, "weather needs a kind");
                return false;
            }
            return true;
        }

        if (command == "letterbox" || command == "fade") {
            instruction.kind = command == "letterbox"
                ? PvInstructionKind::Letterbox
                : PvInstructionKind::Fade;
            std::string direction;
            std::string seconds;
            splitFirstArgument(args, direction, seconds);
            if (direction == "in") {
                instruction.enabled = true;
            }
            else if (direction == "out") {
                instruction.enabled = false;
            }
            else {
                error(line, command + " needs 'in' or 'out'");
                return false;
            }
            instruction.hasDuration = !seconds.empty();
            if (instruction.hasDuration && !parseFloat(seconds, instruction.seconds)) {
                error(line, command + " duration is not a number");
                return false;
            }
            return true;
        }

        if (command == "narrate") {
            instruction.kind = PvInstructionKind::Narrate;
            if (!parseQuotedArgument(args, instruction.text) || instruction.text.empty()) {
                error(line, "narrate needs a quoted text");
                return false;
            }
            return true;
        }

        if (command == "say") {
            instruction.kind = PvInstructionKind::Say;
            std::string speaker;
            std::string text;
            splitFirstArgument(args, speaker, text);
            instruction.speaker = unescapeText(speaker);
            if (instruction.speaker.empty()
                || !parseQuotedArgument(text, instruction.text)
                || instruction.text.empty()) {
                error(line, "say needs <speaker> \"<text>\"");
                return false;
            }
            return true;
        }

        if (command == "caption") {
            // A caption is a card the player does not advance: it shows for
            // its own length and then goes. A line of a film does not wait
            // for the reader.
            instruction.kind = PvInstructionKind::Caption;
            std::string seconds;
            std::string text;
            splitFirstArgument(args, seconds, text);
            if (!parseFloat(seconds, instruction.seconds) || instruction.seconds <= 0.0f) {
                error(line, "caption needs a duration in seconds");
                return false;
            }
            if (!parseQuotedArgument(text, instruction.text) || instruction.text.empty()) {
                error(line, "caption needs a quoted text");
                return false;
            }
            return true;
        }

        if (command == "hold") {            instruction.kind = PvInstructionKind::Hold;
            if (!parseFloat(args, instruction.seconds) || instruction.seconds < 0.0f) {
                error(line, "hold needs a duration in seconds");
                return false;
            }
            return true;
        }

        if (command == "advance") {
            instruction.kind = PvInstructionKind::Advance;
            return true;
        }

        if (command == "goto") {
            instruction.kind = PvInstructionKind::Goto;
            instruction.target = args;
            if (instruction.target.empty()) {
                error(line, "goto needs a beat id");
                return false;
            }
            return true;
        }

        if (command == "if") {
            instruction.kind = PvInstructionKind::If;
            bool hasValue = false;
            if (!splitCondition(
                    args, instruction.id, instruction.value, instruction.target, hasValue)) {
                error(line, "if needs <flag> [== <value>] -> <beat>");
                return false;
            }
            instruction.hasValue = hasValue;
            return true;
        }

        if (command == "set") {
            instruction.kind = PvInstructionKind::Set;
            std::string key;
            splitFirstArgument(args, key, instruction.value);
            instruction.id = key;
            if (instruction.id.empty() || instruction.value.empty()) {
                error(line, "set needs <flag> <value>");
                return false;
            }
            return true;
        }

        if (command == "clear") {
            instruction.kind = PvInstructionKind::Clear;
            instruction.id = args;
            if (instruction.id.empty()) {
                error(line, "clear needs a flag");
                return false;
            }
            return true;
        }

        if (command == "dialogue") {
            instruction.kind = PvInstructionKind::Dialogue;
            instruction.id = args;
            if (instruction.id.empty()) {
                error(line, "dialogue needs an id");
                return false;
            }
            return true;
        }

        if (command == "music" || command == "sound") {
            instruction.kind = command == "music"
                ? PvInstructionKind::Music
                : PvInstructionKind::Sound;
            std::string id;
            std::string rest;
            splitFirstArgument(args, id, rest);
            instruction.id = id;
            if (instruction.id.empty()) {
                error(line, command + " needs an id");
                return false;
            }
            if (command == "music") {
                // "loop" is optional and means the track repeats under the
                // scene. A cue that does not say it plays once: a scene that
                // waits for the music to end needs a music that ends.
                if (!rest.empty()) {
                    if (rest != "loop") {
                        error(line, "music takes an id and optionally 'loop'");
                        return false;
                    }
                    instruction.loops = true;
                }
            }
            else if (!rest.empty()) {
                error(line, "sound takes an id and nothing else");
                return false;
            }
            return true;
        }

        if (command == "wait_music") {
            instruction.kind = PvInstructionKind::WaitMusic;
            if (!args.empty()) {
                error(line, "wait_music takes no arguments");
                return false;
            }
            return true;
        }

        if (command == "whiteout") {
            instruction.kind = PvInstructionKind::WhiteOut;
            if (!parseFloat(args, instruction.seconds) || instruction.seconds <= 0.0f) {
                error(line, "whiteout needs a duration in seconds");
                return false;
            }
            return true;
        }

        if (command == "end") {
            instruction.kind = PvInstructionKind::End;
            return true;
        }

        error(line, "unknown instruction '" + command + "'");
        return false;
    }

    void validateScript(const PvScript& script) {
        if (script.beats.empty()) {
            errors_.push_back({0, 0, sourceName_, "pv '" + script.id + "' has no beats"});
            return;
        }
        if (script.entryBeatId.empty()) {
            errors_.push_back({0, 0, sourceName_, "pv '" + script.id + "' is missing an entry beat"});
        }
        else if (script.beatIndexById.count(script.entryBeatId) == 0) {
            errors_.push_back(
                {0, 0, sourceName_, "pv '" + script.id + "' entry beat '" + script.entryBeatId + "' not found"});
        }

        for (const PvBeat& beat : script.beats) {
            for (const PvInstruction& instruction : beat.instructions) {
                if (instruction.kind != PvInstructionKind::Goto
                    && instruction.kind != PvInstructionKind::If) {
                    continue;
                }
                if (script.beatIndexById.count(instruction.target) == 0) {
                    errors_.push_back(
                        {0,
                         0,
                         sourceName_,
                         "pv '" + script.id + "' beat '" + beat.id + "' references missing beat '"
                             + instruction.target + "'"});
                }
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

} // namespace pv
