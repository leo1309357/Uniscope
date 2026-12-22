/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_ENGINE_LOCALIZATION_H
#define UNISCOPE_ENGINE_LOCALIZATION_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace uniscope::engine {

// The languages a shipped table carries, in column order. Chinese is the
// SOURCE language: the fiction and content are written in it, and every key
// lands there first. A translation that is missing falls back to this column,
// never to an empty string.
enum class Language : std::uint8_t {
    ChineseSimplified = 0,
    English,
    Japanese,
    Count,
};

inline constexpr std::size_t kLanguageCount = static_cast<std::size_t>(Language::Count);
inline constexpr Language kSourceLanguage = Language::ChineseSimplified;

// "zh-CN" / "en-US" / "ja-JP": the canonical code written to settings and used
// as the table's column headers.
const char* languageCode(Language language);

// The language's own name ("简体中文" / "English" / "日本語"), for a picker that
// has to read the same to everyone.
const char* languageNativeName(Language language);

// A settings / system code to a shipped language. Accepts the canonical codes,
// a bare primary subtag ("zh", "en-GB", "ja"), and the spellings players
// actually write ("jp"). Anything unrecognised resolves to the source language,
// so an unknown code never leaves the UI with nothing to draw.
Language resolveLanguage(std::string_view code);

// Strict form of the above: true only when the code names a shipped language.
bool parseLanguageCode(std::string_view code, Language* out);

// What a table load found. `problems` is never silently dropped: content that
// does not parse is reported, and the rows around it still load.
struct LocalizationReport {
    std::size_t keys = 0;
    // Rows that left a cell empty. The UI draws the source string instead,
    // but the translation is outstanding.
    std::size_t untranslated = 0;
    std::vector<std::string> problems;
};

// The key -> per-language string table plus the language the UI draws in.
//
// The table itself is host-agnostic: the host owns the singleton, resolves
// where its file lives, and may merge generated strings through setText().
// Constructible so a self-check can hold a table of its own without touching
// the host's.
class Localization {
public:
    // One row's cells, indexed by Language. The host builds these when it
    // merges generated strings into the table.
    using Entry = std::array<std::string, kLanguageCount>;

    // Parse a table and replace whatever was loaded before. A table with no
    // usable row returns false and leaves this instance empty.
    bool loadFromText(std::string_view text, LocalizationReport* report = nullptr);
    bool loadFromFile(const std::string& path, LocalizationReport* report = nullptr);

    bool empty() const { return entries_.empty(); }
    std::size_t keyCount() const { return entries_.size(); }
    bool hasKey(std::string_view key) const;
    bool hasTranslation(Language language, std::string_view key) const;

    // Inserts a row or replaces an existing one. A host uses this to place
    // strings generated at build time after loadFromFile/loadFromText; an
    // unshaped key is refused and leaves the table untouched. Every accepted
    // row bumps epoch().
    bool setText(std::string_view key, Entry values);

    void setLanguage(Language language);
    Language language() const { return language_; }

    // Bumped on every language change and every table change. A caller that
    // caches measured text (wrapped lines, glyph runs) compares this to know
    // its cache belongs to another language or another table.
    std::uint32_t epoch() const { return epoch_; }

    // The string for a key in the current language.
    //
    // A key the table does not carry comes back as the key itself, and an empty
    // cell falls back to the source language: the UI always has something to
    // draw, and a missing string is visible on screen instead of being an empty
    // panel. Keys are short enough to fit the small-string buffer, so the
    // lookup behind a per-frame label does not allocate.
    //
    // The reference stays valid until the next loadFrom*() or setText() - the
    // table owns the strings, and a reload replaces every one of them.
    const std::string& text(std::string_view key) const;
    const std::string& text(Language language, std::string_view key) const;

    // The same lookup with the caller's own source text as the fallback.
    //
    // Content that carries its own authored string - a dialogue script, a data
    // table row - uses this: a key the table does not have comes back as what
    // the content says, not as the key. `text()` echoes the key instead, which
    // is what a UI label wants (a missing row should be visible on screen).
    const std::string& textOr(std::string_view key, const std::string& fallback) const;
    const std::string& textOr(
        Language language, std::string_view key, const std::string& fallback) const;

    // Every string in every language. This is what the font bake consumes: the
    // SDF atlas is content-driven, so a language whose characters never reach
    // it draws those characters as blanks.
    std::vector<std::string> allTexts() const;

    // Every string of ONE language. The baker bakes per script, so the Chinese
    // face is not asked to rasterise Japanese kana and the Japanese face is not
    // asked for Han it will never draw.
    std::vector<std::string> allTexts(Language language) const;

private:
    using Values = Entry;

    const Values* findEntry(std::string_view key) const;

    // The cell a language draws for a row: its own, or the source column when
    // its own is empty. nullptr when there is no row, the language is out of
    // range, or the row has no source either - which is what lets textOr()
    // hand back the caller's authored text instead.
    static const std::string* cellOf(const Values* values, Language language);

    // The memoised echo of a key the table does not carry. Held because the
    // reference has to outlive the call.
    const std::string& missingEcho(std::string_view key) const;

    std::unordered_map<std::string, Values> entries_;
    // Keys the table does not have, kept alive so text() can hand back a
    // reference. Bounded so a runtime-provided key cannot grow it without
    // limit; past the cap an empty fallback is returned instead.
    mutable std::unordered_map<std::string, std::string> missing_;
    mutable std::mutex missingMutex_;
    Language language_ = kSourceLanguage;
    std::uint32_t epoch_ = 0;
};

} // namespace uniscope::engine

#endif
