/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTextField.h"

#include "../draw/CxSurfaceDraw.h"
#include "../text/CxRichText.h"
#include "../text/CxText.h"
#include "../text/CxTextWrap.h"
#include "../../../gfx/Renderer2D.h"
#include "../../../gfx/Utf8.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

constexpr float kFieldPadX = 0.010f;
constexpr float kFieldPadY = 0.006f;
constexpr float kCaretBlinkPeriod = 0.9f;
constexpr float kCaretWidth = 0.0013f;

// Keep complete text clusters within the storage limit.
std::string clampToBytes(const std::string& value, std::size_t maxBytes) {
    if (value.size() <= maxBytes) {
        return value;
    }
    const char* cursor = value.c_str();
    const char* end = cursor + maxBytes;
    const char* cut = cursor;
    std::uint32_t codepoint = 0;
    while (cursor < end && uniscope::d2::nextTextCluster(cursor, codepoint) && cursor <= end) {
        cut = cursor;
    }
    return value.substr(0, static_cast<std::size_t>(cut - value.c_str()));
}

} // namespace

CxTextField::CxTextField(
    std::string placeholder,
    CxAction submitAction,
    CxAction cancelAction)
    : placeholder_(std::move(placeholder)),
      submitAction_(std::move(submitAction)),
      cancelAction_(std::move(cancelAction)) {
    setTip("TYPE, ENTER TO KEEP");
}

void CxTextField::setValue(std::string value) {
    value_ = clampToBytes(std::move(value), maxBytes_);
    notifyChanged();
}

void CxTextField::setPlaceholder(std::string placeholder) {
    placeholder_ = std::move(placeholder);
}

void CxTextField::setEditing(bool editing) {
    if (editing_ == editing) {
        return;
    }
    editing_ = editing;
    caretTimer_ = 0.0f;
    caretVisible_ = true;
    // Comment translated to English.
    // Comment translated to English.
    replaceOnNextInput_ = editing;
}

void CxTextField::setMaxBytes(std::size_t maxBytes) {
    maxBytes_ = maxBytes > 0 ? maxBytes : 1;
    value_ = clampToBytes(value_, maxBytes_);
}

void CxTextField::setOnChange(std::function<void(const std::string&)> onChange) {
    onChange_ = std::move(onChange);
}

void CxTextField::setShowWell(bool show) {
    showWell_ = show;
}

void CxTextField::advanceCaret(float deltaSeconds) {
    if (!editing_) {
        return;
    }
    caretTimer_ += std::max(0.0f, deltaSeconds);
    if (caretTimer_ >= kCaretBlinkPeriod) {
        caretTimer_ = 0.0f;
        caretVisible_ = !caretVisible_;
    }
}

void CxTextField::notifyChanged() {
    if (onChange_) {
        onChange_(value_);
    }
}

void CxTextField::appendTyped(const std::string& typed) {
    if (typed.empty()) {
        return;
    }
    if (replaceOnNextInput_) {
        value_.clear();
        replaceOnNextInput_ = false;
    }
    value_ += typed;
    value_ = clampToBytes(value_, maxBytes_);
    notifyChanged();
}

void CxTextField::eraseLastTextCluster() {
    if (value_.empty()) {
        return;
    }
    if (replaceOnNextInput_) {
        // Comment translated to English.
        value_.clear();
        replaceOnNextInput_ = false;
        notifyChanged();
        return;
    }
    const char* cursor = value_.c_str();
    const char* last = cursor;
    while (*cursor != '\0') {
        last = cursor;
        std::uint32_t codepoint = 0;
        uniscope::d2::nextTextCluster(cursor, codepoint);
    }
    value_.resize(static_cast<std::size_t>(last - value_.c_str()));
    notifyChanged();
}

CxUpdateResult CxTextField::update(CxContext& ctx) {
    if (!editing_) {
        return CxUpdateResult::None;
    }

    if (!ctx.input->typedText.empty()) {
        appendTyped(ctx.input->typedText);
    }
    if (ctx.input->backspace) {
        eraseLastTextCluster();
    }

    if (ctx.input->submitLine) {
        // Comment translated to English.
        // Comment translated to English.
        //
        // Comment translated to English.
        // Comment translated to English.
        CxAction action = submitAction_;
        if (action.kind == CxActionKind::None) {
            action = CxAction::submitText(value_);
        } else {
            action.text = value_;
        }
        editing_ = false;
        replaceOnNextInput_ = false;
        postAction(std::move(action));
        return CxUpdateResult::Consumed;
    }

    if (ctx.input->cancel) {
        CxAction action = cancelAction_;
        if (action.kind == CxActionKind::None) {
            action = CxAction::cancelText(value_);
        } else {
            action.text = value_;
        }
        editing_ = false;
        replaceOnNextInput_ = false;
        postAction(std::move(action));
        return CxUpdateResult::Consumed;
    }

    // Comment translated to English.
    return CxUpdateResult::Consumed;
}

CxUpdateResult CxTextField::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    (void)bounds;
    // Comment translated to English.
    return CxUpdateResult::None;
}

CxMeasureResult CxTextField::measure(const MeasureContext& ctx) const {
    const CxResponsiveMetrics metrics = CxResponsiveLayout::fromAspect(ctx.aspect).metrics();
    const float scale = cxButtonPreferredScale(metrics);
    // Comment translated to English.
    // Comment translated to English.
    const float width = std::max(
        estimateTextWidth(value_, scale),
        estimateTextWidth(placeholder_, scale));
    const float height = cxLegacyLineHeight(scale) + kFieldPadY * 2.0f;
    return CxMeasureResult{width + kFieldPadX * 2.0f, height};
}

void CxTextField::render(const RenderContext& ctx) const {
    renderIn(ctx, bounds(), nullptr);
}

void CxTextField::renderIn(const RenderContext& ctx, const LayoutRect& box, const Color* color) const {
    if (box.halfWidth <= 0.0f || box.halfHeight <= 0.0f) {
        return;
    }

    const float preferredScale = cxButtonPreferredScale(ctx.layout.metrics());
    const float innerWidth = std::max(0.0f, box.halfWidth * 2.0f - kFieldPadX * 2.0f);
    const float innerHeight = std::max(0.0f, box.halfHeight * 2.0f - kFieldPadY * 2.0f);

    if (showWell_) {
        CxSurfaceStyle style;
        style.emphasis = editing_ ? 0.90f : 0.0f;
        drawCxSurface(ctx.renderer, ctx.aspect, ctx.theme, box, CxSurfaceRole::Inset, style);
    }

    const bool empty = value_.empty();
    const std::string& shown = empty ? placeholder_ : value_;
    Color textColor = hasTextColor_ ? textColor_ : ctx.theme.textPrimary;
    if (empty && !hasTextColor_) {
        textColor = ctx.theme.textDim;
    }
    if (color != nullptr) {
        textColor = *color;
    }

    const float scale = ctx.renderer.fitTextScale(shown, preferredScale, innerWidth);
    const d2::TextMetrics metrics = ctx.renderer.measureText(shown, scale);
    const float lineTopY = cxCenteredLineTopY(box.centerY, metrics.height, scale);

    const float leftX = box.centerX - box.halfWidth + kFieldPadX;
    const float rightX = box.centerX + box.halfWidth - kFieldPadX;
    float textX = leftX;
    if (alignment_ == d2::TextAlign::Center) {
        textX = box.centerX - metrics.width * 0.5f;
    } else if (alignment_ == d2::TextAlign::Right) {
        textX = rightX - metrics.width;
    }

    ctx.renderer.drawText(
        shown.c_str(),
        textX,
        lineTopY,
        scale,
        ctx.aspect,
        textColor.r,
        textColor.g,
        textColor.b);

    if (!editing_ || !caretVisible_) {
        return;
    }

    // Comment translated to English.
    const float caretX = std::min(
        rightX,
        textX + metrics.width + kCaretWidth);
    const float caretHalfHeight = std::max(0.0f, metrics.height * 0.36f);
    ctx.renderer.drawRect(
        caretX,
        box.centerY,
        kCaretWidth,
        caretHalfHeight,
        ctx.aspect,
        ctx.theme.accent.r,
        ctx.theme.accent.g,
        ctx.theme.accent.b);
}

} // namespace uniscope::complexui
