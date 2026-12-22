/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTheme.h"

#include <algorithm>
#include <array>

namespace uniscope::complexui {

namespace {

Color clampColor(Color color) {
    return {
        std::clamp(color.r, 0.0f, 1.0f),
        std::clamp(color.g, 0.0f, 1.0f),
        std::clamp(color.b, 0.0f, 1.0f),
    };
}

Color lerp(Color from, Color to, float t) {
    return clampColor({
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    });
}

constexpr Color kBlack{0.0f, 0.0f, 0.0f};

struct ThemeSeed {
    Color background;
    Color accent;
    Color textPrimary;
};

CxSurface bakeSurface(const ThemeSeed& seed, Color body, float outlineWeight) {
    return {
        body,
        lerp(body, seed.textPrimary, 0.28f),
        lerp(body, kBlack, 0.42f),
        lerp(body, seed.textPrimary, outlineWeight),
    };
}

Theme bakeTheme(const ThemeSeed& seed) {
    constexpr Color graphite{0.078f, 0.091f, 0.110f};
    const Color plateBody = lerp(graphite, seed.background, 0.28f);
    const Color wellBody = lerp(plateBody, seed.background, 0.45f);
    const Color hudBody = lerp(graphite, plateBody, 0.35f);
    const Color hudInsetBody = lerp(hudBody, kBlack, 0.38f);
    const Color panelInner = lerp(plateBody, seed.background, 0.30f);
    const Color panelOuter = plateBody;
    const Color panelHighlight = lerp(plateBody, seed.textPrimary, 0.13f);
    const Color accentDim = lerp(seed.background, seed.accent, 0.62f);
    const Color textInactive = lerp(seed.textPrimary, panelInner, 0.32f);
    const Color textDim = lerp(textInactive, seed.background, 0.20f);
    const Color textOnAccent = lerp(kBlack, seed.background, 0.34f);
    const Color sliderTrack = lerp(panelInner, seed.background, 0.42f);
    const Color sliderFill = lerp(seed.accent, seed.textPrimary, 0.10f);
    constexpr Color statusGood{0.38f, 0.84f, 0.58f};
    constexpr Color statusWarning{0.96f, 0.76f, 0.32f};
    constexpr Color statusDanger{1.0f, 0.36f, 0.28f};

    return Theme{
        seed.background,
        panelOuter,
        panelInner,
        panelHighlight,
        seed.accent,
        accentDim,
        seed.textPrimary,
        textInactive,
        textDim,
        textOnAccent,
        sliderTrack,
        sliderFill,
        hudBody,
        statusGood,
        statusWarning,
        statusDanger,
        bakeSurface(seed, plateBody, 0.22f),
        bakeSurface(seed, wellBody, 0.15f),
        bakeSurface(seed, hudBody, 0.19f),
        bakeSurface(seed, hudInsetBody, 0.13f),
    };
}

constexpr ThemeSeed kThemeSeeds[] = {
    // Amber - night-dial default: warm shadow, clean gold pointer
    {{0.022f, 0.018f, 0.012f}, {0.98f, 0.80f, 0.14f}, {0.93f, 0.91f, 0.86f}},
    // Aqua - teal instrument glass: crisp cyan on deep ocean black
    {{0.015f, 0.045f, 0.065f}, {0.18f, 0.78f, 0.88f}, {0.86f, 0.95f, 0.98f}},
    // Crimson - emergency console: deep burgundy shell, alarm scarlet
    {{0.055f, 0.015f, 0.02f}, {0.95f, 0.32f, 0.36f}, {0.98f, 0.90f, 0.88f}},
    // Mono - archival terminal: cool neutral steel paper
    {{0.03f, 0.03f, 0.035f}, {0.78f, 0.80f, 0.82f}, {0.92f, 0.93f, 0.94f}},
    // Jade - emerald garden relay: lush green on forest floor
    {{0.015f, 0.055f, 0.035f}, {0.22f, 0.88f, 0.58f}, {0.88f, 0.97f, 0.90f}},
    // Violet - twilight signal chamber: luminous violet haze
    {{0.045f, 0.025f, 0.075f}, {0.72f, 0.48f, 0.98f}, {0.93f, 0.88f, 0.98f}},
    // Slate - machined workshop: gunmetal frame, ice-blue readout
    {{0.035f, 0.042f, 0.055f}, {0.58f, 0.68f, 0.82f}, {0.88f, 0.92f, 0.96f}},
    // Sunset - ember horizon: coral flare, not golden brass
    {{0.06f, 0.02f, 0.025f}, {1.0f, 0.42f, 0.22f}, {0.98f, 0.90f, 0.84f}},
    // Moss - bunker moss: olive patina, yellow-green decay
    {{0.025f, 0.045f, 0.022f}, {0.58f, 0.72f, 0.28f}, {0.90f, 0.94f, 0.82f}},
    // DeepSea - sonar deck: abyssal navy, royal blue ping
    {{0.015f, 0.028f, 0.075f}, {0.35f, 0.55f, 0.95f}, {0.84f, 0.90f, 0.98f}},
    // Blush - rose parlor: dusty mauve room, magenta bloom
    {{0.065f, 0.035f, 0.045f}, {0.95f, 0.45f, 0.62f}, {0.97f, 0.90f, 0.92f}},
    // Brass - oxidized copper gallery: verdigris shadow, copper patina
    {{0.04f, 0.048f, 0.038f}, {0.68f, 0.44f, 0.24f}, {0.86f, 0.80f, 0.72f}},
};

static_assert(
    sizeof(kThemeSeeds) / sizeof(kThemeSeeds[0]) == static_cast<std::size_t>(CxThemeId::Count),
    "ThemeId and kThemeSeeds must stay in sync");

} // namespace

// Baked-once palette table: themeFor() used to re-derive ~40 colors on every
// call, and RenderContext construction calls it per component per frame.
// Magic statics make the one-time bake thread-safe.
const Theme& cachedThemeFor(CxThemeId id) {
    static const auto baked = [] {
        std::array<Theme, sizeof(kThemeSeeds) / sizeof(kThemeSeeds[0])> table{};
        for (std::size_t index = 0; index < table.size(); ++index) {
            table[index] = bakeTheme(kThemeSeeds[index]);
        }
        return table;
    }();
    const std::size_t index = static_cast<std::size_t>(id);
    if (index >= baked.size()) {
        return baked[static_cast<std::size_t>(CxThemeId::Mono)];
    }
    return baked[index];
}

Theme themeFor(CxThemeId id) {
    return cachedThemeFor(id);
}

} // namespace uniscope::complexui
