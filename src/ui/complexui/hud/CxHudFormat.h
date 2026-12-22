/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_HUD_CX_HUD_FORMAT_H
#define UNISCOPE_COMPLEXUI_HUD_CX_HUD_FORMAT_H

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace uniscope::complexui {

// Preformatted "0%".."100%": the HUD formats several percentages per frame,
// and a table lookup beats an ostringstream (with its locale + allocation)
// every time. Out-of-range input falls back to a plain snprintf so behavior
// never depends on the caller clamping first.
inline const std::string& hudCompactPercent(float fraction) {
    static const std::array<std::string, 101> table = [] {
        std::array<std::string, 101> built{};
        for (int percent = 0; percent <= 100; ++percent) {
            built[static_cast<std::size_t>(percent)] = std::to_string(percent) + "%";
        }
        return built;
    }();
    // NaN used to flow into the cast (undefined); pin it to 0% instead.
    const float clamped = std::isnan(fraction) ? 0.0f : std::clamp(fraction, 0.0f, 1.0f);
    const int percent = std::max(0, std::min(100, static_cast<int>(std::round(clamped * 100.0f))));
    return table[static_cast<std::size_t>(percent)];
}

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
