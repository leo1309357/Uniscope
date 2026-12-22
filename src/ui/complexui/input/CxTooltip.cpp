/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTooltip.h"

#include "../text/CxRichText.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

// Pointer target: a moment of stillness before the bubble appears, so
// sweeping the cursor across a panel does not strobe it.
constexpr float kHoverDelay = 0.40f;
// Keyboard target: the selection is a deliberate act, so its tip comes up
// sooner - but not instantly, or arrowing through a list would strobe it.
constexpr float kFocusDelay = 0.22f;

// The bubble wraps at a little under half the screen, and shows at most this
// many lines before the text is cut.
constexpr float kTipMaxWidth = 0.42f;
constexpr int kTipMaxLines = 4;

} // namespace

void CxTooltipState::reportTarget(
    Target& target,
    const std::string& text,
    const LayoutRect& anchor) {
    if (text != target.text) {
        target.text = text;
        target.timer = 0.0f;
        target.active = false;
    }
    target.anchor = anchor;
    target.touched = true;
}

void CxTooltipState::setHoverTarget(const std::string& text, const LayoutRect& anchor) {
    reportTarget(hover_, text, anchor);
}

void CxTooltipState::setFocusTarget(const std::string& text, const LayoutRect& anchor) {
    reportTarget(focus_, text, anchor);
}

void CxTooltipState::stepTarget(Target& target, float deltaSeconds, float delay) {
    // A bubble belongs to the frame its target was last reported in. Without
    // this, a bubble shown once stays stuck at a stale anchor forever - there
    // is no other path that clears the text when the pointer moves onto
    // something without a tip.
    if (!target.touched && !target.text.empty()) {
        target.text.clear();
        target.timer = 0.0f;
        target.active = false;
    }
    target.touched = false;

    if (!target.text.empty()) {
        target.timer += deltaSeconds;
        target.active = target.timer >= delay;
    }
    else {
        target.timer = 0.0f;
        target.active = false;
    }
}

void CxTooltipState::update(float deltaSeconds) {
    stepTarget(hover_, deltaSeconds, kHoverDelay);
    stepTarget(focus_, deltaSeconds, kFocusDelay);

    if (toastDuration_ > 0.0f) {
        toastTimer_ += deltaSeconds;
        if (toastTimer_ >= toastDuration_) {
            toastText_.clear();
            toastTimer_ = 0.0f;
            toastDuration_ = 0.0f;
        }
    }
}

std::string CxTooltipState::activeText() const {
    if (hover_.active && !hover_.text.empty()) {
        return hover_.text;
    }
    if (focus_.active && !focus_.text.empty()) {
        return focus_.text;
    }
    return {};
}

void CxTooltipState::showError(const std::string& message, float durationSeconds) {
    toastText_ = message;
    toastTimer_ = 0.0f;
    toastDuration_ = durationSeconds;
}

void CxTooltipState::render(const RenderContext& ctx) const {
    const float scale = cxHintPreferredScale(ctx.layout.metrics());

    // The pointer wins when it has something to say; otherwise the keyboard
    // selection's tip stands. Moving the pointer over a component with no tip
    // of its own must not hide the selection's tip.
    const Target* target = nullptr;
    bool focused = false;
    if (hover_.active && !hover_.text.empty()) {
        target = &hover_;
    }
    else if (focus_.active && !focus_.text.empty()) {
        target = &focus_;
        focused = true;
    }

    if (target != nullptr) {
        const RichTextDocument document =
            RichTextDocument::plain(target->text, ctx.theme.textPrimary);
        const RichTextLayout& layout =
            cachedLayoutRichText(ctx.renderer, document, scale, kTipMaxWidth, kTipMaxLines);

        // Padding and the hairline edge are both scaled off the text, so the
        // bubble keeps its proportions at every resolution.
        const float padX = std::max(0.012f, scale * 1.8f);
        const float padY = std::max(0.008f, scale * 1.1f);
        const float edge = std::max(0.0035f, scale * 0.34f);
        // The text block has to fit inside the bubble exactly: the first line's
        // top sits padY below the bubble's top edge, and the block is
        // layout.height tall.
        const float bubbleHalfWidth = std::max(0.05f, layout.width * 0.5f + padX);
        const float bubbleHalfHeight = std::max(0.022f, (layout.height + 2.0f * padY) * 0.5f);

        // Above the anchor by default; below it when the top of the screen
        // has no room. Either way it stays on the screen.
        const float anchorTop = target->anchor.centerY + target->anchor.halfHeight;
        const float anchorBottom = target->anchor.centerY - target->anchor.halfHeight;
        const float gap = edge * 2.0f;
        const float above = anchorTop + gap + bubbleHalfHeight;
        const float below = anchorBottom - gap - bubbleHalfHeight;
        const bool useAbove = above + bubbleHalfHeight <= 1.0f;
        float bubbleY = useAbove ? above : below;
        bubbleY = std::clamp(bubbleY, -1.0f + bubbleHalfHeight, 1.0f - bubbleHalfHeight);

        // Clamp horizontally too, or a component near the right edge would
        // push its own tip off the screen.
        const float limit = std::max(0.0f, ctx.aspect - bubbleHalfWidth - edge);
        const float bubbleX = std::clamp(target->anchor.centerX, -limit, limit);

        // Edge first, fill on top: the fill is not fully opaque, so the edge
        // reads as a hairline around it. The keyboard tip gets the accent
        // colour, so the player can tell at a glance which of the two they
        // are looking at.
        const Color& edgeColor = focused ? ctx.theme.accent : ctx.theme.panelHighlight;
        ctx.renderer.drawRectAlpha(
            bubbleX,
            bubbleY,
            bubbleHalfWidth + edge,
            bubbleHalfHeight + edge,
            ctx.aspect,
            edgeColor.r,
            edgeColor.g,
            edgeColor.b,
            focused ? 0.96f : 0.78f);
        ctx.renderer.drawRectAlpha(
            bubbleX,
            bubbleY,
            bubbleHalfWidth,
            bubbleHalfHeight,
            ctx.aspect,
            ctx.theme.panelInner.r,
            ctx.theme.panelInner.g,
            ctx.theme.panelInner.b,
            0.96f);

        const float textTop = bubbleY + bubbleHalfHeight - padY;
        drawRichText(ctx.renderer, layout, bubbleX, textTop, ctx.aspect, true);
    }

    if (!toastText_.empty()) {
        const RichTextDocument document =
            RichTextDocument::single(toastText_, ctx.theme.textOnAccent, TextStyle::Bold);
        const float maxWidth = cxCenteredTextMaxWidth(ctx.layout.metrics()) * 0.8f;
        const RichTextLayout& layout = cachedLayoutRichText(ctx.renderer, document, scale * 1.05f, maxWidth, 2);
        const float bubbleHalfWidth = std::max(0.16f, layout.width * 0.5f + 0.03f);
        const float bubbleHalfHeight = std::max(0.035f, layout.height * 0.5f + 0.02f);
        const float alpha = toastDuration_ > 0.0f
            ? std::max(0.0f, 1.0f - (toastTimer_ / toastDuration_))
            : 1.0f;

        ctx.renderer.drawRectAlpha(
            0.0f,
            0.72f,
            bubbleHalfWidth,
            bubbleHalfHeight,
            ctx.aspect,
            ctx.theme.accent.r,
            ctx.theme.accent.g,
            ctx.theme.accent.b,
            0.92f * alpha);
        drawRichText(ctx.renderer, layout, 0.0f, 0.72f + bubbleHalfHeight - scale, ctx.aspect, true);
    }
}

} // namespace uniscope::complexui
