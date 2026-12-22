#include "CxIconDraw.h"

#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace uniscope::complexui {

namespace {

struct IconPattern {
    std::array<std::uint8_t, 5> rows{};
};

constexpr IconPattern pattern(std::uint8_t a, std::uint8_t b, std::uint8_t c, std::uint8_t d, std::uint8_t e) {
    return {{{a, b, c, d, e}}};
}

constexpr IconPattern kPatterns[] = {
    pattern(0b01000, 0b01100, 0b01110, 0b01100, 0b01000), // Play
    pattern(0b11011, 0b11011, 0b11011, 0b11011, 0b11011), // Pause
    pattern(0b11111, 0b11111, 0b11111, 0b11111, 0b11111), // Stop
    pattern(0b00101, 0b01101, 0b11101, 0b01101, 0b00101), // Previous
    pattern(0b10100, 0b10110, 0b10111, 0b10110, 0b10100), // Next
    pattern(0b00101, 0b01101, 0b11111, 0b01101, 0b00101), // Rewind
    pattern(0b10100, 0b10110, 0b11111, 0b10110, 0b10100), // FastForward
    pattern(0b11110, 0b00010, 0b01110, 0b01000, 0b01111), // Loop
    pattern(0b10001, 0b01010, 0b00100, 0b01010, 0b10001), // Shuffle
    pattern(0b00100, 0b01100, 0b11101, 0b01100, 0b00100), // Volume
    pattern(0b10101, 0b01110, 0b11111, 0b01110, 0b10101), // Mute
    pattern(0b00111, 0b00101, 0b00101, 0b11101, 0b11100), // Music
    pattern(0b00001, 0b00010, 0b10100, 0b01000, 0b00000), // Check
    pattern(0b10001, 0b01010, 0b00100, 0b01010, 0b10001), // Close
    pattern(0b00100, 0b00100, 0b11111, 0b00100, 0b00100), // Plus
    pattern(0b00000, 0b00000, 0b11111, 0b00000, 0b00000), // Minus
    pattern(0b00100, 0b01110, 0b10101, 0b00100, 0b00100), // ArrowUp
    pattern(0b00100, 0b00100, 0b10101, 0b01110, 0b00100), // ArrowDown
    pattern(0b00100, 0b01000, 0b11111, 0b01000, 0b00100), // ArrowLeft
    pattern(0b00100, 0b00010, 0b11111, 0b00010, 0b00100), // ArrowRight
    pattern(0b00110, 0b01100, 0b11111, 0b01100, 0b00110), // Back
    pattern(0b01100, 0b00110, 0b11111, 0b00110, 0b01100), // Forward
    pattern(0b00100, 0b01110, 0b11111, 0b10101, 0b10101), // Home
    pattern(0b11111, 0b10001, 0b11111, 0b10101, 0b11111), // Save
    pattern(0b11000, 0b10111, 0b11111, 0b10001, 0b11111), // Folder
    pattern(0b11111, 0b10001, 0b11111, 0b11011, 0b11111), // Archive
    pattern(0b01110, 0b11111, 0b01110, 0b01010, 0b01110), // Trash
    pattern(0b01100, 0b10010, 0b10110, 0b01100, 0b00011), // Search
    pattern(0b10101, 0b01110, 0b11111, 0b01110, 0b10101), // Settings
    pattern(0b01110, 0b00100, 0b00100, 0b00000, 0b00100), // Info
    pattern(0b00100, 0b01110, 0b10101, 0b11111, 0b00100), // Warning
    pattern(0b01110, 0b01010, 0b11111, 0b11011, 0b11111), // Lock
    pattern(0b01110, 0b01000, 0b11111, 0b11011, 0b11111), // Unlock
};

constexpr const char* kNames[] = {
    "play",
    "pause",
    "stop",
    "previous",
    "next",
    "rewind",
    "fast-forward",
    "loop",
    "shuffle",
    "volume",
    "mute",
    "music",
    "check",
    "close",
    "plus",
    "minus",
    "arrow-up",
    "arrow-down",
    "arrow-left",
    "arrow-right",
    "back",
    "forward",
    "home",
    "save",
    "folder",
    "archive",
    "trash",
    "search",
    "settings",
    "info",
    "warning",
    "lock",
    "unlock",
};

static_assert(static_cast<int>(CxIcon::Count) == static_cast<int>(sizeof(kPatterns) / sizeof(kPatterns[0])));
static_assert(static_cast<int>(CxIcon::Count) == static_cast<int>(sizeof(kNames) / sizeof(kNames[0])));

const IconPattern& iconPattern(CxIcon icon) {
    const int index = std::clamp(static_cast<int>(icon), 0, static_cast<int>(CxIcon::Count) - 1);
    return kPatterns[index];
}

void drawIconCell(
    const RenderContext& ctx,
    float centerX,
    float centerY,
    float halfSize,
    const Color& color,
    float alpha) {
    if (alpha >= 0.999f) {
        ctx.renderer.drawRect(centerX, centerY, halfSize, halfSize, ctx.aspect, color.r, color.g, color.b);
        return;
    }
    ctx.renderer.drawRectAlpha(centerX, centerY, halfSize, halfSize, ctx.aspect, color.r, color.g, color.b, alpha);
}

} // namespace

const char* cxIconName(CxIcon icon) {
    const int index = std::clamp(static_cast<int>(icon), 0, static_cast<int>(CxIcon::Count) - 1);
    return kNames[index];
}

void drawCxIcon(
    const RenderContext& ctx,
    CxIcon icon,
    const LayoutRect& bounds,
    const Color& color,
    float alpha) {
    if (bounds.halfWidth <= 0.0f || bounds.halfHeight <= 0.0f || alpha <= 0.0f) {
        return;
    }

    constexpr int kGrid = 5;
    const IconPattern& data = iconPattern(icon);
    const float side = std::min(bounds.halfWidth * 2.0f, bounds.halfHeight * 2.0f);
    const float cell = side / static_cast<float>(kGrid);
    const float cellHalf = cell * 0.42f;
    const float left = bounds.centerX - side * 0.5f;
    const float top = bounds.centerY + side * 0.5f;

    for (int row = 0; row < kGrid; ++row) {
        for (int col = 0; col < kGrid; ++col) {
            const std::uint8_t bit = static_cast<std::uint8_t>(1u << (kGrid - col - 1));
            if ((data.rows[static_cast<std::size_t>(row)] & bit) == 0u) {
                continue;
            }
            drawIconCell(
                ctx,
                left + (static_cast<float>(col) + 0.5f) * cell,
                top - (static_cast<float>(row) + 0.5f) * cell,
                cellHalf,
                color,
                alpha);
        }
    }
}

} // namespace uniscope::complexui
