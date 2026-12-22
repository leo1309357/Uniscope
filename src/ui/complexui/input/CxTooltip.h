/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_INPUT_CX_TOOLTIP_H
#define UNISCOPE_COMPLEXUI_INPUT_CX_TOOLTIP_H

#include "../CxLayoutRect.h"
#include "../CxTypes.h"

#include <string>

namespace uniscope::complexui {

// The floating tip: a bubble that follows the component the pointer is over,
// or the one the keyboard has selected.
//
// Two targets, because the two triggers answer different questions:
//   hover - the pointer is on the component right now. The most specific
//           intent, so it wins whenever it has something to say.
//   focus - the keyboard selection is on the component. It is the only one of
//           the two that works without a mouse, so it stands whenever the
//           pointer has nothing of its own to report.
//
// A target belongs to the frame it was last reported in: a component that
// stops reporting (the pointer moved off it, the screen changed under it)
// takes its tip down with it, so a bubble can never be left pointing at
// nothing.
class CxTooltipState {
public:
    void update(float deltaSeconds);

    // Pointer target: the component under the cursor.
    void setHoverTarget(const std::string& text, const LayoutRect& anchor);
    // Keyboard target: the component holding the keyboard focus.
    void setFocusTarget(const std::string& text, const LayoutRect& anchor);

    void showError(const std::string& message, float durationSeconds = 3.0f);
    void render(const RenderContext& ctx) const;

    // Whether a tip is currently up, and which target it belongs to. The
    // pointer wins whenever it has something to say.
    bool hoverActive() const { return hover_.active && !hover_.text.empty(); }
    bool focusActive() const { return focus_.active && !focus_.text.empty(); }
    // The text the bubble would show right now (empty when none would).
    std::string activeText() const;

private:
    struct Target {
        std::string text;
        LayoutRect anchor{};
        float timer = 0.0f;
        bool active = false;
        // Set when the target is reported, consumed by update(). A target not
        // re-reported for a full frame is gone.
        bool touched = false;
    };

    static void stepTarget(Target& target, float deltaSeconds, float delay);
    static void reportTarget(Target& target, const std::string& text, const LayoutRect& anchor);

    Target hover_{};
    Target focus_{};

    std::string toastText_;
    float toastTimer_ = 0.0f;
    float toastDuration_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
