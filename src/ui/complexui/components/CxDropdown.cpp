/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxDropdown.h"

#include "../CxSound.h"
#include "../draw/CxPanelDraw.h"
#include "../layout/CxResponsiveLayout.h"
#include "../input/CxPointer.h"
#include "../input/CxPointerModal.h"
#include "../text/CxText.h"
#include "CxMenuRow.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

namespace {

constexpr float kOverlayPad = 0.010f;
constexpr float kMaxPopupHeight = 0.36f;
constexpr int kMaxVisibleOptions = 7;
constexpr int kMaxWheelStepsPerFrame = 10;

CxMenuContentBand contentBandForAspect(float aspect) {
    return CxResponsiveLayout::fromAspect(aspect).menuContentBand();
}

int wheelDeltaFromScroll(float scrollY) {
    if (scrollY == 0.0f) {
        return 0;
    }
    int delta = -static_cast<int>(std::round(scrollY));
    if (delta == 0) {
        delta = scrollY > 0.0f ? -1 : 1;
    }
    return std::clamp(delta, -kMaxWheelStepsPerFrame, kMaxWheelStepsPerFrame);
}

struct PopupLayout {
    bool opensUpward = true;
    LayoutRect panel{};
    float optionStep = 0.046f;
    int visibleCount = 0;
};

LayoutRect mergeBounds(const LayoutRect& a, const LayoutRect& b) {
    const float left = std::min(a.centerX - a.halfWidth, b.centerX - b.halfWidth);
    const float right = std::max(a.centerX + a.halfWidth, b.centerX + b.halfWidth);
    const float bottom = std::min(a.centerY - a.halfHeight, b.centerY - b.halfHeight);
    const float top = std::max(a.centerY + a.halfHeight, b.centerY + b.halfHeight);
    return {
        (left + right) * 0.5f,
        (bottom + top) * 0.5f,
        (right - left) * 0.5f,
        (top - bottom) * 0.5f
    };
}

LayoutRect valueColumnBounds(const LayoutRect& rowBounds) {
    return {
        rowBounds.centerX + rowBounds.halfWidth * 0.28f,
        rowBounds.centerY,
        rowBounds.halfWidth * 0.44f,
        rowBounds.halfHeight * 0.92f
    };
}

int fitOptionsInSpace(float space, float optionStep) {
    const float height = std::min(kMaxPopupHeight, space);
    int fit = static_cast<int>((height - kOverlayPad * 2.0f) / optionStep);
    return std::clamp(fit, 1, kMaxVisibleOptions);
}

PopupLayout buildPopupLayout(const LayoutRect& rowBounds, float aspect, int optionCount, int visibleCount) {
    PopupLayout layout;
    layout.visibleCount = visibleCount;
    layout.optionStep = std::max(0.042f, rowBounds.halfHeight * 2.05f);

    const LayoutRect valueColumn = valueColumnBounds(rowBounds);
    const CxMenuContentBand band = contentBandForAspect(aspect);
    const float rowTop = rowBounds.centerY + rowBounds.halfHeight;
    const float rowBottom = rowBounds.centerY - rowBounds.halfHeight;
    const float spaceAbove = std::max(0.0f, rowBottom - band.bottom - 0.03f);
    const float spaceBelow = std::max(0.0f, band.top - rowTop - 0.03f);

    const int fitAbove = fitOptionsInSpace(spaceAbove, layout.optionStep);
    const int fitBelow = fitOptionsInSpace(spaceBelow, layout.optionStep);
    const float probeHeight = kOverlayPad * 2.0f + layout.optionStep * static_cast<float>(std::max(fitAbove, fitBelow));
    layout.opensUpward = spaceAbove >= probeHeight || spaceAbove >= spaceBelow;

    const float panelHeight = kOverlayPad * 2.0f + layout.optionStep * static_cast<float>(visibleCount);
    const float halfHeight = panelHeight * 0.5f;

    if (layout.opensUpward) {
        const float attachY = rowBottom - 0.003f;
        layout.panel = {
            valueColumn.centerX,
            attachY - halfHeight,
            valueColumn.halfWidth,
            halfHeight
        };
    } else {
        const float attachY = rowTop + 0.003f;
        layout.panel = {
            valueColumn.centerX,
            attachY + halfHeight,
            valueColumn.halfWidth,
            halfHeight
        };
    }
    return layout;
}

LayoutRect optionSlotBoundsForLayout(const PopupLayout& layout, int slot) {
    const float innerBottom = layout.panel.centerY - layout.panel.halfHeight + kOverlayPad;
    const float innerTop = layout.panel.centerY + layout.panel.halfHeight - kOverlayPad;
    const float innerHeight = std::max(innerTop - innerBottom, layout.optionStep * 0.5f);
    const float step = innerHeight / static_cast<float>(std::max(1, layout.visibleCount));
    const float slotHalfHeight = step * 0.45f;
    float centerY = innerBottom + (static_cast<float>(slot) + 0.5f) * step;
    if (layout.opensUpward) {
        centerY = innerTop - (static_cast<float>(slot) + 0.5f) * step;
    }
    return {
        layout.panel.centerX,
        centerY,
        layout.panel.halfWidth - 0.010f,
        slotHalfHeight
    };
}

LayoutRect optionListBoundsForLayout(const PopupLayout& layout) {
    if (layout.visibleCount <= 0) {
        return layout.panel;
    }
    LayoutRect bounds = optionSlotBoundsForLayout(layout, 0);
    for (int slot = 1; slot < layout.visibleCount; ++slot) {
        bounds = mergeBounds(bounds, optionSlotBoundsForLayout(layout, slot));
    }
    return mergeBounds(bounds, layout.panel);
}

} // namespace

CxDropdown::CxDropdown(
    std::string label,
    std::vector<std::string> options,
    IndexProvider currentIndex,
    IndexConsumer onSelect)
    : label_(std::move(label)),
      options_(std::move(options)),
      currentIndex_(std::move(currentIndex)),
      onSelect_(std::move(onSelect)) {}

void CxDropdown::setIndexProvider(IndexProvider provider) {
    currentIndex_ = std::move(provider);
}

void CxDropdown::setOnSelect(IndexConsumer onSelect) {
    onSelect_ = std::move(onSelect);
}

void CxDropdown::setOptions(std::vector<std::string> options) {
    options_ = std::move(options);
    previewIndex_ = std::clamp(previewIndex_, 0, std::max(0, static_cast<int>(options_.size()) - 1));
    if (hoverOption_ >= static_cast<int>(options_.size())) {
        hoverOption_ = -1;
    }
    syncScrollOffset();
}

void CxDropdown::setFocused(bool focused) {
    focused_ = focused;
}

int CxDropdown::optionsSize() const {
    return static_cast<int>(options_.size());
}

int CxDropdown::currentIndexValue() const {
    if (!currentIndex_ || options_.empty()) {
        return 0;
    }
    return std::clamp(currentIndex_(), 0, static_cast<int>(options_.size()) - 1);
}

int CxDropdown::previewIndexValue() const {
    if (options_.empty()) {
        return 0;
    }
    return std::clamp(previewIndex_, 0, static_cast<int>(options_.size()) - 1);
}

int CxDropdown::visibleOptionCount() const {
    if (options_.empty()) {
        return 0;
    }

    const float optionStep = std::max(0.042f, bounds_.halfHeight * 2.05f);
    const CxMenuContentBand band = contentBandForAspect(layoutAspect_);
    const float rowBottom = bounds_.centerY - bounds_.halfHeight;
    const float spaceAbove = std::max(0.0f, rowBottom - band.bottom - 0.03f);
    const float rowTop = bounds_.centerY + bounds_.halfHeight;
    const float spaceBelow = std::max(0.0f, band.top - rowTop - 0.03f);

    const int fitAbove = fitOptionsInSpace(spaceAbove, optionStep);
    const int fitBelow = fitOptionsInSpace(spaceBelow, optionStep);
    const float probeHeight = kOverlayPad * 2.0f + optionStep * static_cast<float>(std::max(fitAbove, fitBelow));
    const bool opensUpward = spaceAbove >= probeHeight || spaceAbove >= spaceBelow;
    const int fit = opensUpward ? fitAbove : fitBelow;
    return std::min(fit, static_cast<int>(options_.size()));
}

void CxDropdown::syncScrollOffset() {
    const int total = static_cast<int>(options_.size());
    const int visible = visibleOptionCount();
    if (total <= visible) {
        scrollOffset_ = 0;
        return;
    }

    const int preview = previewIndexValue();
    scrollOffset_ = std::clamp(scrollOffset_, 0, total - visible);
    if (preview < scrollOffset_) {
        scrollOffset_ = preview;
    } else if (preview >= scrollOffset_ + visible) {
        scrollOffset_ = preview - visible + 1;
    }
}

void CxDropdown::collapse() {
    expanded_ = false;
    hoverOption_ = -1;
    hovered_ = false;
    scrollOffset_ = 0;
    previewIndex_ = currentIndexValue();
    clearPreviewNavigation();
}

void CxDropdown::dismissOverlay(CxContext& ctx) {
    if (!expanded_) {
        return;
    }
    previewIndex_ = currentIndexValue();
    collapse();
    playCxUi(ctx, CxFeedback::Back);
}

void CxDropdown::armPreviewNavigation(const CxContext& ctx) {
    previewNavArmed_ = true;
    if (ctx.input->pointer.valid) {
        previewNavAnchorX_ = ctx.input->pointer.x;
        previewNavAnchorY_ = ctx.input->pointer.y;
    }
}

void CxDropdown::clearPreviewNavigation() {
    previewNavArmed_ = false;
}

bool CxDropdown::pointerMovedSincePreviewNav(const PointerInput& pointer) const {
    if (!previewNavArmed_ || !pointer.valid) {
        return false;
    }
    constexpr float kMoveThreshold = 0.002f;
    return std::abs(pointer.x - previewNavAnchorX_) > kMoveThreshold
        || std::abs(pointer.y - previewNavAnchorY_) > kMoveThreshold;
}

void CxDropdown::advancePreview(CxContext& ctx, int delta, bool syncHoverToPreview) {
    if (!expanded_ || options_.empty() || delta == 0) {
        return;
    }
    const int count = static_cast<int>(options_.size());
    previewIndex_ = ((previewIndexValue() + delta) % count + count) % count;
    if (syncHoverToPreview) {
        hoverOption_ = previewIndex_;
        clearPreviewNavigation();
    } else {
        armPreviewNavigation(ctx);
        hoverOption_ = -1;
    }
    syncScrollOffset();
    playCxUi(ctx, CxFeedback::Move);
}

void CxDropdown::advanceValue(CxContext& ctx, int delta) {
    if (options_.empty() || delta == 0) {
        return;
    }
    const int count = static_cast<int>(options_.size());
    const int index = ((currentIndexValue() + delta) % count + count) % count;
    applyIndex(index, ctx);
}

void CxDropdown::confirmPreview(CxContext& ctx) {
    if (!expanded_ || options_.empty()) {
        return;
    }
    applyIndex(hoverOption_ >= 0 ? hoverOption_ : previewIndexValue(), ctx, false);
    collapse();
    playCxUi(ctx, CxFeedback::Confirm);
}

bool CxDropdown::highlighted() const {
    return focused_ || hovered_ || expanded_;
}

LayoutRect CxDropdown::popupPanelBounds() const {
    return buildPopupLayout(bounds_, layoutAspect_, static_cast<int>(options_.size()), visibleOptionCount()).panel;
}

LayoutRect CxDropdown::optionSlotBounds(int slot) const {
    const PopupLayout layout = buildPopupLayout(bounds_, layoutAspect_, static_cast<int>(options_.size()), visibleOptionCount());
    return optionSlotBoundsForLayout(layout, slot);
}

LayoutRect CxDropdown::overlayBounds() const {
    return popupPanelBounds();
}

LayoutRect CxDropdown::interactionBounds() const {
    if (!expanded_) {
        return bounds_;
    }
    const PopupLayout layout = buildPopupLayout(bounds_, layoutAspect_, static_cast<int>(options_.size()), visibleOptionCount());
    return mergeBounds(bounds_, optionListBoundsForLayout(layout));
}

bool CxDropdown::wheelActiveZone(const CxContext& ctx) const {
    if (ctx.input->pointer.scrollY == 0.0f) {
        return false;
    }
    if (!expanded_) {
        return ctx.input->pointer.valid && pointerOver(bounds_, ctx.input->pointer);
    }
    if (focused_) {
        return true;
    }
    if (!ctx.input->pointer.valid) {
        return false;
    }
    if (pointerOver(bounds_, ctx.input->pointer)) {
        return true;
    }
    if (pointerOver(interactionBounds(), ctx.input->pointer)) {
        return true;
    }
    if (ctx.pointerModal != nullptr && pointerOver(ctx.pointerModal->interactionBounds, ctx.input->pointer)) {
        return true;
    }
    return optionAtPointer(ctx.input->pointer) >= 0;
}

int CxDropdown::optionAtPointer(const PointerInput& pointer) const {
    if (!expanded_ || !pointer.valid) {
        return -1;
    }

    const int visible = visibleOptionCount();
    for (int slot = visible - 1; slot >= 0; --slot) {
        if (pointerOver(optionSlotBounds(slot), pointer)) {
            return scrollOffset_ + slot;
        }
    }
    return -1;
}

bool CxDropdown::capturesPointer(const PointerInput& pointer) const {
    return expanded_ && pointer.valid && pointerOver(interactionBounds(), pointer);
}

void CxDropdown::applyIndex(int index, CxContext& ctx, bool playSound) {
    if (index < 0 || index >= static_cast<int>(options_.size())) {
        return;
    }
    if (onSelect_) {
        onSelect_(index);
    }
    previewIndex_ = index;
    if (playSound) {
        playCxUi(ctx, CxFeedback::Toggle);
    }
}

void CxDropdown::selectIndexImmediate(int index, CxContext& ctx) {
    applyIndex(index, ctx);
}

CxMeasureResult CxDropdown::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.72f, 0.055f};
}

void CxDropdown::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    layoutAspect_ = ctx.aspect;
    setBounds(bounds);
    // The visible option count depends on the bounds and the aspect. A resize
    // while expanded can leave scrollOffset_ pointing past the last option,
    // which the overlay's render loop would then read out of bounds.
    syncScrollOffset();
}

void CxDropdown::render(const RenderContext& ctx) const {
    const int shown = expanded_ ? previewIndexValue() : currentIndexValue();
    const std::string value = options_.empty() ? "" : options_[static_cast<std::size_t>(shown)];
    renderCxMenuActionRow(ctx, bounds_, highlighted(), label_, value + (expanded_ ? "  ^" : "  v"));
}

void CxDropdown::renderOverlay(const RenderContext& ctx) const {
    if (!expanded_ || options_.empty()) {
        return;
    }

    const int current = currentIndexValue();
    const int preview = previewIndexValue();
    const int visible = visibleOptionCount();
    const PopupLayout layout = buildPopupLayout(bounds_, layoutAspect_, static_cast<int>(options_.size()), visible);
    const LayoutRect& panel = layout.panel;

    drawCxPanel(ctx.renderer, ctx.aspect, ctx.theme, panel);

    const LayoutRect valueColumn = valueColumnBounds(bounds_);
    const float connectorY = layout.opensUpward
        ? bounds_.centerY - bounds_.halfHeight - 0.003f
        : bounds_.centerY + bounds_.halfHeight + 0.003f;
    ctx.renderer.drawRect(
        valueColumn.centerX,
        connectorY,
        valueColumn.halfWidth * 0.94f,
        0.0015f,
        ctx.aspect,
        ctx.theme.accent.r,
        ctx.theme.accent.g,
        ctx.theme.accent.b);

    for (int slot = 0; slot < visible; ++slot) {
        const int optionIndex = scrollOffset_ + slot;
        const LayoutRect row = optionSlotBounds(slot);
        const bool isHover = optionIndex == hoverOption_;
        const bool isPreview = optionIndex == preview;
        const bool isCurrent = optionIndex == current;
        const bool active = isPreview || (isHover && !previewNavArmed_);

        renderCxMenuActionRow(
            ctx,
            row,
            active,
            "",
            options_[static_cast<std::size_t>(optionIndex)]);

        if (isCurrent && !active) {
            ctx.renderer.drawRect(
                row.centerX + row.halfWidth - 0.018f,
                row.centerY,
                0.003f,
                row.halfHeight * 0.65f,
                ctx.aspect,
                ctx.theme.accent.r,
                ctx.theme.accent.g,
                ctx.theme.accent.b);
        }
    }
}

CxUpdateResult CxDropdown::processPointerInput(CxContext& ctx) {
    if (!ctx.input->pointer.valid) {
        if (!expanded_) {
            hovered_ = false;
        }
        return CxUpdateResult::None;
    }

    if (!expanded_) {
        hovered_ = pointerOver(bounds_, ctx.input->pointer);
        if (hovered_ && pointerClicked(ctx.input->pointer)) {
            expanded_ = true;
            previewIndex_ = currentIndexValue();
            hoverOption_ = previewIndex_;
            clearPreviewNavigation();
            syncScrollOffset();
            playCxUi(ctx, CxFeedback::Confirm);
            return CxUpdateResult::Consumed;
        }
        return CxUpdateResult::None;
    }

    if (previewNavArmed_ && pointerMovedSincePreviewNav(ctx.input->pointer)) {
        clearPreviewNavigation();
    }

    const int optionIndex = optionAtPointer(ctx.input->pointer);
    if (optionIndex >= 0) {
        hoverOption_ = optionIndex;
        if (!previewNavArmed_) {
            previewIndex_ = optionIndex;
        }
    } else if (!pointerOver(interactionBounds(), ctx.input->pointer)) {
        hoverOption_ = -1;
    }

    if (optionIndex >= 0 && pointerClicked(ctx.input->pointer)) {
        clearPreviewNavigation();
        confirmPreview(ctx);
        return CxUpdateResult::Consumed;
    }

    if (pointerClicked(ctx.input->pointer)) {
        const bool shouldDismiss = ctx.pointerModal != nullptr
            ? cxPointerModalDismissClick(*ctx.pointerModal, ctx.input->pointer)
            : !capturesPointer(ctx.input->pointer);
        if (shouldDismiss) {
            dismissOverlay(ctx);
            return CxUpdateResult::Consumed;
        }
    }

    return CxUpdateResult::None;
}

CxUpdateResult CxDropdown::processKeyboardInput(CxContext& ctx) {
    if (expanded_) {
        if (ctx.input->cancel) {
            dismissOverlay(ctx);
            return CxUpdateResult::Consumed;
        }
        if (ctx.input->selectUp) {
            advancePreview(ctx, -1, false);
            return CxUpdateResult::Consumed;
        }
        if (ctx.input->selectDown) {
            advancePreview(ctx, 1, false);
            return CxUpdateResult::Consumed;
        }
        if (ctx.input->adjustLeft) {
            advancePreview(ctx, -1, false);
            return CxUpdateResult::Consumed;
        }
        if (ctx.input->adjustRight) {
            advancePreview(ctx, 1, false);
            return CxUpdateResult::Consumed;
        }
        if (ctx.input->confirm) {
            clearPreviewNavigation();
            confirmPreview(ctx);
            return CxUpdateResult::Consumed;
        }
        return CxUpdateResult::None;
    }

    if (!focused_) {
        return CxUpdateResult::None;
    }

    if (ctx.input->confirm) {
        expanded_ = true;
        previewIndex_ = currentIndexValue();
        hoverOption_ = previewIndex_;
        clearPreviewNavigation();
        syncScrollOffset();
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }
    // An empty option list has nothing to cycle through, and the modulo below
    // would divide by zero. advancePreview/advanceValue already carry this
    // guard; the collapsed keyboard path must not be the one that crashes.
    if (options_.empty()) {
        return CxUpdateResult::None;
    }
    if (ctx.input->adjustLeft) {
        const int count = static_cast<int>(options_.size());
        selectIndexImmediate((currentIndexValue() + count - 1) % count, ctx);
        return CxUpdateResult::Consumed;
    }
    if (ctx.input->adjustRight) {
        const int count = static_cast<int>(options_.size());
        selectIndexImmediate((currentIndexValue() + 1) % count, ctx);
        return CxUpdateResult::Consumed;
    }

    return CxUpdateResult::None;
}

CxUpdateResult CxDropdown::processInput(CxContext& ctx) {
    if (wheelActiveZone(ctx)) {
        const int delta = wheelDeltaFromScroll(ctx.input->pointer.scrollY);
        if (delta != 0) {
            if (expanded_) {
                advancePreview(ctx, delta, false);
            } else {
                advanceValue(ctx, delta);
            }
            return CxUpdateResult::Consumed;
        }
    }

    if (!ctx.suppressPointerUpdate) {
        const CxUpdateResult pointerResult = processPointerInput(ctx);
        if (pointerResult != CxUpdateResult::None) {
            return pointerResult;
        }
    }

    const CxUpdateResult keyboardResult = processKeyboardInput(ctx);
    if (keyboardResult != CxUpdateResult::None) {
        return keyboardResult;
    }

    if (expanded_) {
        return CxUpdateResult::Consumed;
    }

    return CxUpdateResult::None;
}

CxUpdateResult CxDropdown::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)bounds;
    if (wheelActiveZone(ctx)) {
        const int delta = wheelDeltaFromScroll(ctx.input->pointer.scrollY);
        if (delta != 0) {
            if (expanded_) {
                advancePreview(ctx, delta, false);
            } else {
                advanceValue(ctx, delta);
            }
            return CxUpdateResult::Consumed;
        }
    }
    return processPointerInput(ctx);
}

CxUpdateResult CxDropdown::update(CxContext& ctx) {
    return processInput(ctx);
}

void CxDropdown::reset() {
    collapse();
    focused_ = false;
}

} // namespace uniscope::complexui
