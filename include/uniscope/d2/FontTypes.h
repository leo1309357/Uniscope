/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_FONT_TYPES_H
#define UNISCOPE_D2_FONT_TYPES_H

// The font vocabulary shared by the renderer, the font registry and the UI
// framework. Kept in a public header so UI headers can name a font role
// without pulling in the registry or the renderer.

namespace uniscope::d2 {

// Which writing system a face is drawn for. It is NOT the language of the
// label: English UI running in a Chinese session still draws its punctuation,
// digits and Latin words with the Chinese face, because that face carries a
// Latin set designed next to the Han glyphs and mixing two families inside one
// sentence reads worse than either alone.
enum class FontScript {
    Latin = 0,
    Chinese,
    Japanese,
    Count,
};

// What the text is FOR. A role is a slot in the typographic hierarchy, not a
// weight: the registry decides which weight fills it.
enum class FontRole {
    Body = 0,
    Emphasis,
    Display,
    Mono,
    // Registered and loadable, but no role claims it yet. Kept so an extra
    // weight or italic is one manifest row away from being usable.
    Spare,
    Count,
};

} // namespace uniscope::d2

#endif
