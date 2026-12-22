/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/engine/Localization.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace uniscope::engine {

namespace {

// A UTF-8 byte order mark on the first line. Editors on Windows like to add
// one, and a BOM on the header would make the "key" column unrecognised.
constexpr char kUtf8Bom[] = "\xEF\xBB\xBF";
// Upper bound on memoised missing-key echoes. Missing keys are a content bug,
// not runtime data, so a full cache means something is generating keys.
constexpr std::size_t kMaxMissingEchoEntries = 256;

std::string toLowerAscii(std::string_view text) {
    std::string lowered;
    lowered.reserve(text.size());
    for (char character : text) {
        const bool upper = character >= 'A' && character <= 'Z';
        lowered.push_back(upper ? static_cast<char>(character - 'A' + 'a') : character);
    }
    return lowered;
}

// Decodes one byte of a UTF-8 sequence. Returns the sequence length (1..4) or
// 0 for an invalid / truncated / overlong / surrogate / out-of-range sequence.
std::size_t decodeUtf8(std::string_view text, std::size_t offset, std::uint32_t* codepoint) {
    const auto byte = [&](std::size_t index) {
        return static_cast<std::uint8_t>(text[offset + index]);
    };
    const std::uint8_t lead = byte(0);
    std::size_t length = 0;
    std::uint32_t value = 0;
    std::uint32_t minimum = 0;
    if (lead < 0x80) {
        if (codepoint != nullptr) {
            *codepoint = lead;
        }
        return 1;
    }
    if ((lead & 0xE0) == 0xC0) {
        length = 2;
        value = lead & 0x1Fu;
        minimum = 0x80;
    } else if ((lead & 0xF0) == 0xE0) {
        length = 3;
        value = lead & 0x0Fu;
        minimum = 0x800;
    } else if ((lead & 0xF8) == 0xF0) {
        length = 4;
        value = lead & 0x07u;
        minimum = 0x10000;
    } else {
        return 0;
    }
    if (offset + length > text.size()) {
        return 0;
    }
    for (std::size_t index = 1; index < length; ++index) {
        const std::uint8_t continuation = byte(index);
        if ((continuation & 0xC0) != 0x80) {
            return 0;
        }
        value = (value << 6) | (continuation & 0x3Fu);
    }
    if (value < minimum || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF)) {
        return 0;
    }
    if (codepoint != nullptr) {
        *codepoint = value;
    }
    return length;
}

bool isValidUtf8(std::string_view text) {
    std::size_t offset = 0;
    while (offset < text.size()) {
        const std::size_t length = decodeUtf8(text, offset, nullptr);
        if (length == 0) {
            return false;
        }
        offset += length;
    }
    return true;
}

// The ordered conversion characters of a printf-style format: "%d %02d:%02d"
// gives "ddd" and "%%" contributes nothing. A translation has to keep the same
// sequence or the string will read the wrong argument.
std::string formatSpecifiers(std::string_view text) {
    std::string specifiers;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] != '%') {
            continue;
        }
        if (index + 1 < text.size() && text[index + 1] == '%') {
            ++index;
            continue;
        }
        std::size_t cursor = index + 1;
        while (cursor < text.size()) {
            const char cell = text[cursor];
            const bool alphabetic = (cell >= 'a' && cell <= 'z') || (cell >= 'A' && cell <= 'Z');
            if (alphabetic) {
                specifiers.push_back(cell);
                break;
            }
            ++cursor;
        }
        index = cursor;
    }
    return specifiers;
}

// `\t`, `\n` and `\\` are escapes; any other backslash is kept as written so a
// value never loses a character the author meant. Whitespace is NOT trimmed:
// the main menu's subtitle deliberately ends in a space.
std::string decodeCell(std::string_view cell) {
    std::string decoded;
    decoded.reserve(cell.size());
    for (std::size_t index = 0; index < cell.size(); ++index) {
        const char character = cell[index];
        if (character != '\\' || index + 1 >= cell.size()) {
            decoded.push_back(character);
            continue;
        }
        const char escaped = cell[index + 1];
        ++index;
        switch (escaped) {
        case 't': decoded.push_back('\t'); break;
        case 'n': decoded.push_back('\n'); break;
        case '\\': decoded.push_back('\\'); break;
        default:
            decoded.push_back('\\');
            decoded.push_back(escaped);
            break;
        }
    }
    return decoded;
}

std::vector<std::string_view> splitTabs(std::string_view line) {
    std::vector<std::string_view> cells;
    std::size_t start = 0;
    for (std::size_t index = 0; index <= line.size(); ++index) {
        if (index == line.size() || line[index] == '\t') {
            cells.push_back(line.substr(start, index - start));
            start = index + 1;
        }
    }
    return cells;
}

bool isBlankOrComment(std::string_view line) {
    std::size_t index = 0;
    while (index < line.size() && (line[index] == ' ' || line[index] == '\t')) {
        ++index;
    }
    return index == line.size() || line[index] == '#';
}

// The language a column header names. Headers must be the canonical code:
// a prefix like "zh" would leave which Chinese variant is meant to a guess.
bool canonicalLanguage(std::string_view code, Language* out) {
    const std::string lowered = toLowerAscii(code);
    for (std::size_t index = 0; index < kLanguageCount; ++index) {
        const Language language = static_cast<Language>(index);
        if (lowered == toLowerAscii(languageCode(language))) {
            if (out != nullptr) {
                *out = language;
            }
            return true;
        }
    }
    return false;
}

std::string_view trimView(std::string_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t' || text[begin] == '\r')) {
        ++begin;
    }
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool isKeyShaped(std::string_view key) {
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

} // namespace

const char* languageCode(Language language) {
    switch (language) {
    case Language::ChineseSimplified: return "zh-CN";
    case Language::English: return "en-US";
    case Language::Japanese: return "ja-JP";
    case Language::Count: break;
    }
    return "zh-CN";
}

const char* languageNativeName(Language language) {
    switch (language) {
    case Language::ChineseSimplified: return "简体中文";
    case Language::English: return "English";
    case Language::Japanese: return "日本語";
    case Language::Count: break;
    }
    return "简体中文";
}

bool parseLanguageCode(std::string_view code, Language* out) {
    const std::string normalized = toLowerAscii(trimView(code));
    if (normalized.empty()) {
        return false;
    }
    if (canonicalLanguage(normalized, out)) {
        return true;
    }
    // A bare primary subtag ("en", "en-GB", "zh-Hans") and the one colloquial
    // spelling players write ("jp"): the shipped set has a single variant per
    // language, so the sub-tag is enough to pick it.
    const std::size_t separator = normalized.find('-');
    const std::string primary =
        separator == std::string::npos ? normalized : normalized.substr(0, separator);
    if (primary == "zh" || primary == "cn") {
        if (out != nullptr) {
            *out = Language::ChineseSimplified;
        }
        return true;
    }
    if (primary == "en") {
        if (out != nullptr) {
            *out = Language::English;
        }
        return true;
    }
    if (primary == "ja" || primary == "jp") {
        if (out != nullptr) {
            *out = Language::Japanese;
        }
        return true;
    }
    return false;
}

Language resolveLanguage(std::string_view code) {
    Language language = kSourceLanguage;
    parseLanguageCode(code, &language);
    return language;
}

bool Localization::loadFromText(std::string_view text, LocalizationReport* report) {
    LocalizationReport collected;
    entries_.clear();
    {
        std::lock_guard<std::mutex> lock(missingMutex_);
        missing_.clear();
    }

    if (text.substr(0, 3) == kUtf8Bom) {
        text.remove_prefix(3);
    }

    std::vector<Language> columns;
    bool headerSeen = false;
    unsigned lineNumber = 0;

    std::size_t position = 0;
    while (position <= text.size()) {
        const std::size_t newline = text.find('\n', position);
        const std::size_t lineEnd = newline == std::string_view::npos ? text.size() : newline;
        std::string_view line = text.substr(position, lineEnd - position);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        position = lineEnd == text.size() ? text.size() + 1 : lineEnd + 1;
        ++lineNumber;

        if (isBlankOrComment(line)) {
            continue;
        }

        const std::vector<std::string_view> cells = splitTabs(line);
        if (!headerSeen) {
            if (toLowerAscii(trimView(cells.front())) != "key") {
                collected.problems.push_back(
                    "line " + std::to_string(lineNumber) + ": the table has to start with a 'key' column");
                break;
            }
            if (cells.size() < 2) {
                collected.problems.push_back(
                    "line " + std::to_string(lineNumber) + ": no language columns");
                break;
            }
            bool headerValid = true;
            for (std::size_t index = 1; index < cells.size(); ++index) {
                Language language = Language::Count;
                if (!canonicalLanguage(trimView(cells[index]), &language)) {
                    collected.problems.push_back(
                        "line " + std::to_string(lineNumber) + ": unknown language column '"
                        + std::string(trimView(cells[index])) + "'");
                    headerValid = false;
                    continue;
                }
                if (std::find(columns.begin(), columns.end(), language) != columns.end()) {
                    collected.problems.push_back(
                        "line " + std::to_string(lineNumber) + ": the language column '"
                        + languageCode(language) + "' appears twice");
                    headerValid = false;
                    continue;
                }
                columns.push_back(language);
            }
            if (!headerValid) {
                break;
            }
            headerSeen = true;
            continue;
        }

        if (cells.size() != columns.size() + 1) {
            collected.problems.push_back(
                "line " + std::to_string(lineNumber) + ": " + std::to_string(cells.size())
                + " cells, expected " + std::to_string(columns.size() + 1));
            continue;
        }

        const std::string key(cells.front());
        if (!isKeyShaped(key)) {
            collected.problems.push_back(
                "line " + std::to_string(lineNumber) + ": '" + key
                + "' is not a key (letters, digits, '.', '_' and '-' only)");
            continue;
        }

        Values values;
        bool rowValid = true;
        for (std::size_t index = 0; index < columns.size(); ++index) {
            std::string value = decodeCell(cells[index + 1]);
            if (!isValidUtf8(value)) {
                collected.problems.push_back(
                    "key '" + key + "': the " + languageCode(columns[index])
                    + " cell is not valid UTF-8");
                rowValid = false;
                break;
            }
            values[static_cast<std::size_t>(columns[index])] = std::move(value);
        }
        if (!rowValid) {
            continue;
        }

        const std::string& sourceText = values[static_cast<std::size_t>(kSourceLanguage)];
        if (sourceText.empty()) {
            collected.problems.push_back(
                "key '" + key + "': the source column (" + languageCode(kSourceLanguage) + ") is empty");
        }
        // A translated format string has to consume the same arguments in the
        // same order. A dropped %d here would print the wrong number, so it is
        // reported at load time rather than found on screen.
        const std::string sourceSpecifiers = formatSpecifiers(sourceText);
        if (!sourceSpecifiers.empty()) {
            for (std::size_t index = 0; index < kLanguageCount; ++index) {
                if (static_cast<Language>(index) == kSourceLanguage) {
                    continue;
                }
                const std::string& translated = values[index];
                if (translated.empty()) {
                    continue;
                }
                if (formatSpecifiers(translated) != sourceSpecifiers) {
                    collected.problems.push_back(
                        "key '" + key + "': the " + languageCode(static_cast<Language>(index))
                        + " format does not match the source's placeholders");
                }
            }
        }

        bool fullyTranslated = !sourceText.empty();
        for (std::size_t index = 0; index < kLanguageCount; ++index) {
            if (static_cast<Language>(index) == kSourceLanguage) {
                continue;
            }
            if (values[index].empty()) {
                fullyTranslated = false;
            }
        }

        if (!entries_.emplace(key, std::move(values)).second) {
            collected.problems.push_back(
                "line " + std::to_string(lineNumber) + ": key '" + key
                + "' is already defined (the first one wins)");
            continue;
        }
        if (!fullyTranslated) {
            ++collected.untranslated;
        }
    }

    if (!headerSeen) {
        if (collected.problems.empty()) {
            collected.problems.push_back("the table has no 'key' header");
        }
    }

    collected.keys = entries_.size();
    if (collected.keys != 0) {
        ++epoch_;
    }
    if (report != nullptr) {
        *report = std::move(collected);
    }
    return !entries_.empty();
}

bool Localization::loadFromFile(const std::string& path, LocalizationReport* report) {
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file.is_open()) {
        if (report != nullptr) {
            LocalizationReport failed;
            failed.problems.push_back("cannot open '" + path + "'");
            *report = std::move(failed);
        }
        entries_.clear();
        {
            std::lock_guard<std::mutex> lock(missingMutex_);
            missing_.clear();
        }
        return false;
    }
    std::string contents((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return loadFromText(contents, report);
}

bool Localization::setText(std::string_view key, Entry values) {
    if (!isKeyShaped(key)) {
        return false;
    }
    std::string owned(key);
    {
        std::lock_guard<std::mutex> lock(missingMutex_);
        missing_.erase(owned);
    }
    entries_.insert_or_assign(std::move(owned), std::move(values));
    ++epoch_;
    return true;
}

const Localization::Values* Localization::findEntry(std::string_view key) const {
    // A key is short enough to sit in the small-string buffer, so this lookup
    // does not allocate on the per-frame label path.
    const auto found = entries_.find(std::string(key));
    return found == entries_.end() ? nullptr : &found->second;
}

bool Localization::hasKey(std::string_view key) const {
    return findEntry(key) != nullptr;
}

bool Localization::hasTranslation(Language language, std::string_view key) const {
    const Values* values = findEntry(key);
    if (values == nullptr) {
        return false;
    }
    if (static_cast<std::size_t>(language) >= kLanguageCount) {
        return false;
    }
    return !(*values)[static_cast<std::size_t>(language)].empty();
}

void Localization::setLanguage(Language language) {
    if (language == language_ || static_cast<std::size_t>(language) >= kLanguageCount) {
        return;
    }
    language_ = language;
    ++epoch_;
}

const std::string& Localization::text(std::string_view key) const {
    return text(language_, key);
}

const std::string& Localization::text(Language language, std::string_view key) const {
    const std::string* cell = cellOf(findEntry(key), language);
    return cell != nullptr ? *cell : missingEcho(key);
}

const std::string& Localization::textOr(std::string_view key, const std::string& fallback) const {
    return textOr(language_, key, fallback);
}

const std::string& Localization::textOr(
        Language language, std::string_view key, const std::string& fallback) const {
    const std::string* cell = cellOf(findEntry(key), language);
    return cell != nullptr ? *cell : fallback;
}

const std::string* Localization::cellOf(const Values* values, Language language) {
    if (values == nullptr || static_cast<std::size_t>(language) >= kLanguageCount) {
        return nullptr;
    }
    const std::string& translated = (*values)[static_cast<std::size_t>(language)];
    if (!translated.empty()) {
        return &translated;
    }
    const std::string& source = (*values)[static_cast<std::size_t>(kSourceLanguage)];
    return source.empty() ? nullptr : &source;
}

const std::string& Localization::missingEcho(std::string_view key) const {
    // Neither a translation nor a source string: echo the key, so the screen
    // shows which entry is missing instead of going blank.
    static const std::string kOverflowFallback;
    std::lock_guard<std::mutex> lock(missingMutex_);
    const auto cached = missing_.find(std::string(key));
    if (cached != missing_.end()) {
        return cached->second;
    }
    if (missing_.size() >= kMaxMissingEchoEntries) {
        return kOverflowFallback;
    }
    return missing_.emplace(std::string(key), std::string(key)).first->second;
}

std::vector<std::string> Localization::allTexts() const {
    std::vector<std::string> texts;
    texts.reserve(entries_.size() * kLanguageCount);
    for (const auto& entry : entries_) {
        for (const std::string& value : entry.second) {
            if (!value.empty()) {
                texts.push_back(value);
            }
        }
    }
    return texts;
}

std::vector<std::string> Localization::allTexts(Language language) const {
    std::vector<std::string> texts;
    if (static_cast<std::size_t>(language) >= kLanguageCount) {
        return texts;
    }
    const std::size_t column = static_cast<std::size_t>(language);
    texts.reserve(entries_.size());
    for (const auto& entry : entries_) {
        const std::string& value = entry.second[column];
        if (!value.empty()) {
            texts.push_back(value);
        }
    }
    return texts;
}

} // namespace uniscope::engine
