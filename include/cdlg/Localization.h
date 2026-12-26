/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef CDLG_LOCALIZATION_H
#define CDLG_LOCALIZATION_H

// CDLG text and the localization table.
//
// Three values of a script are text a player reads: a speaker's display name, a
// line, and a choice label. Each of them can be translated, and the row the
// translation lives on is either named in the script or derived from where the
// value was written:
//
//   speaker @chars.alice Alice
//   line @alice.wake.one Good morning.
//   choice @answers.plaza 去广场 -> plaza
//
//   line 没有命名的一行。        # row: cdlg.<dialogue>.<node>.line.<index>
//
// A named key is what a translated script should use: it survives re-ordering
// the lines. A derived key exists so a translation pass can be written against a
// script that has none, without editing the script at all.
//
// Either way the authored text is the fallback: a table with no row leaves the
// dialogue exactly as written, so a conversation never draws a key on screen.

#include "Database.h"
#include "Types.h"

#include "uniscope/engine/Localization.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace cdlg {

// Which text-typed value a row addresses. The words are the parts of a derived
// key, so they are part of what a translation table is written against.
enum class TextSlot {
    Speaker,
    Line,
    Choice,
};

const char* textSlotName(TextSlot slot);

// The key shape the localization table accepts: [A-Za-z0-9._-]+. A '@key' that
// is not shaped like this cannot be a row, so the parser refuses it instead of
// writing a script that silently never matches a translation.
bool isLocalizationKey(std::string_view key);

// "cdlg.<dialogue>.<node>.<slot>.<step>" - the row an unkeyed value is looked up
// under. Stable while a script keeps the order of its text; re-ordering lines
// moves the rows, which is why a script meant to be translated names them.
std::string derivedTextKey(
    std::string_view dialogueId,
    std::string_view nodeId,
    TextSlot slot,
    std::size_t stepIndex);

// The row a value resolves through: `named` (the script's '@key'), or the
// derived one when the script named nothing.
std::string textLookupKey(
    std::string_view named,
    std::string_view dialogueId,
    std::string_view nodeId,
    TextSlot slot,
    std::size_t stepIndex);

// The string to draw for one authored value: the table's row when the table
// carries one, the authored text otherwise. A null table draws the authored text.
//
// The reference belongs to the table and stays valid until the table is reloaded
// or its language changes - the same contract as the table's own text().
inline const std::string& localizedText(
    const uniscope::engine::Localization* texts,
    std::string_view key,
    const std::string& authored) {
    return texts != nullptr ? texts->textOr(key, authored) : authored;
}

// One text-typed value of a script, with the row it resolves through.
struct TextEntry {
    std::string key;
    // The text as written in the script, which is what draws when the table has
    // no row (and, for the source language, what the row is meant to repeat).
    std::string authored;
    std::string dialogueId;
    std::string nodeId;
    TextSlot slot = TextSlot::Line;
    std::size_t stepIndex = 0;
    // True when the script named the row itself with '@key'.
    bool named = false;
};

// Every text-typed value in the database, sorted by (dialogue, node, step,
// slot) so two runs read the same list. This is what a translation pass writes
// against, what a coverage check compares the table to, and what a font bake has
// to cover in both the authored and the translated strings.
std::vector<TextEntry> collectTextEntries(const Database& database);

} // namespace cdlg

#endif
