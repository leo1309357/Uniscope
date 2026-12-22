/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxMenuListGroup.h"

#include "../CxComponentUtil.h"
#include "../CxUiLayer.h"
#include "../layout/CxMenuScreenLayout.h"
#include "../CxSound.h"
#include "../draw/CxPanelDraw.h"
#include "../components/CxBgmPlayerWidget.h"
#include "../layout/CxResponsiveLayout.h"
#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "CxMenuRow.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace uniscope::complexui {

namespace {

constexpr float kContentTop = CxMenuScreenLayout::kContentTop;
constexpr float kContentBottom = CxMenuScreenLayout::kContentBottom;
constexpr float kHeaderLineGap = 0.055f;

float headerLineY(int lineIndex) {
    return CxMenuScreenLayout::kSubtitleY - static_cast<float>(lineIndex) * kHeaderLineGap;
}

void renderScrollBar(
    const RenderContext& ctx,
    const LayoutRect& content,
    int rowCount,
    int visibleCount,
    int scrollOffset) {
    if (rowCount <= visibleCount || visibleCount <= 0) {
        return;
    }

    const float trackHeight = content.halfHeight * 1.82f;
    const float trackHalfHeight = trackHeight * 0.5f;
    const float trackX = content.centerX + content.halfWidth - 0.018f;
    const float trackY = content.centerY;
    const float trackHalfWidth = 0.0045f;
    ctx.renderer.drawRectAlpha(
        trackX,
        trackY,
        trackHalfWidth,
        trackHalfHeight,
        ctx.aspect,
        ctx.theme.textDim.r,
        ctx.theme.textDim.g,
        ctx.theme.textDim.b,
        0.18f);

    const float handleHeight = std::max(0.055f, trackHeight * (static_cast<float>(visibleCount) / static_cast<float>(rowCount)));
    const float handleHalfHeight = handleHeight * 0.5f;
    const float maxOffset = static_cast<float>(std::max(1, rowCount - visibleCount));
    const float scrollT = static_cast<float>(std::clamp(scrollOffset, 0, rowCount - visibleCount)) / maxOffset;
    const float handleTravel = std::max(0.0f, trackHeight - handleHeight);
    const float handleY = trackY + trackHalfHeight - handleHalfHeight - scrollT * handleTravel;
    ctx.renderer.drawRectAlpha(
        trackX,
        handleY,
        trackHalfWidth * 1.65f,
        handleHalfHeight,
        ctx.aspect,
        ctx.theme.accent.r,
        ctx.theme.accent.g,
        ctx.theme.accent.b,
        0.62f);
}

} // namespace

CxMenuListGroup::CxMenuListGroup(CxMenuListGroupSpec spec)
    : title_(std::move(spec.title)),
      subtitle_(std::move(spec.subtitle)),
      rows_(std::move(spec.rows)),
      maxVisibleRows_(spec.maxVisibleRows) {
    bgmPlayer_ = std::make_unique<CxBgmPlayerWidget>();
}

CxMenuListGroup CxMenuListGroup::fromSpec(CxMenuListGroupSpec spec) {
    return CxMenuListGroup(std::move(spec));
}
void CxMenuListGroup::rebuild(CxMenuListGroupSpec spec) {
    title_ = std::move(spec.title);
    subtitle_ = std::move(spec.subtitle);
    maxVisibleRows_ = spec.maxVisibleRows;
    replaceRows(std::move(spec.rows));
    reset();
}

void CxMenuListGroup::setTitle(std::string title) {
    title_ = std::move(title);
}

void CxMenuListGroup::setSubtitle(std::string subtitle) {
    subtitle_ = std::move(subtitle);
}

void CxMenuListGroup::setDetailLine(std::string detailLine) {
    detailLine_ = std::move(detailLine);
}

void CxMenuListGroup::setWarningLine(std::string warningLine) {
    warningLine_ = std::move(warningLine);
}

void CxMenuListGroup::replaceRows(std::vector<std::unique_ptr<CxComponent>> rows) {
    rows_ = std::move(rows);
    if (rows_.empty()) {
        selectedRow_ = -1;
    } else {
        if (selectedRow_ < 0 || selectedRow_ >= static_cast<int>(rows_.size())
            || (rows_[static_cast<std::size_t>(selectedRow_)] != nullptr
                && !rows_[static_cast<std::size_t>(selectedRow_)]->isNavigable())) {
            selectedRow_ = 0;
            for (std::size_t index = 0; index < rows_.size(); ++index) {
                if (rows_[index] != nullptr && rows_[index]->isNavigable()) {
                    selectedRow_ = static_cast<int>(index);
                    break;
                }
            }
        }
        selectedRow_ = std::clamp(selectedRow_, 0, static_cast<int>(rows_.size()) - 1);
    }
    hoverRow_ = -1;
    lastHoverRow_ = -1;
    syncScrollToSelection();
}

void CxMenuListGroup::setSelectedRowIndex(int index) {
    if (rows_.empty()) {
        selectedRow_ = -1;
        return;
    }

    selectedRow_ = std::clamp(index, 0, static_cast<int>(rows_.size()) - 1);
    // rows_ may hold null slots everywhere else in this file; this path must
    // not be the one that dereferences one. nextSelectable skips nulls.
    const auto& selected = rows_[static_cast<std::size_t>(selectedRow_)];
    if (selected == nullptr || !selected->isNavigable()) {
        selectedRow_ = nextSelectable(selectedRow_, 1);
    }
    syncScrollToSelection();
}

void CxMenuListGroup::reset() {
    selectedRow_ = -1;
    if (!rows_.empty()) {
        for (std::size_t index = 0; index < rows_.size(); ++index) {
            if (rows_[index] != nullptr && rows_[index]->isNavigable()) {
                selectedRow_ = static_cast<int>(index);
                break;
            }
        }
        if (selectedRow_ < 0) {
            selectedRow_ = 0;
        }
    }
    hoverRow_ = -1;
    lastHoverRow_ = -1;
    scrollOffset_ = 0;
    selectionMoved_ = false;
    clearPointerSelectionArm();
    for (const std::unique_ptr<CxComponent>& row : rows_) {
        if (row != nullptr) {
            row->reset();
        }
    }
}

CxMeasureResult CxMenuListGroup::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.4f, 1.6f};
}

int CxMenuListGroup::nextSelectable(int from, int direction) const {
    const int count = static_cast<int>(rows_.size());
    if (count <= 0) {
        return -1;
    }

    int current = from;
    for (int tries = 0; tries < count; ++tries) {
        current = (current + direction + count) % count;
        const CxComponent* row = rows_[static_cast<std::size_t>(current)].get();
        if (row != nullptr && row->isNavigable()) {
            return current;
        }
    }
    return from;
}

void CxMenuListGroup::moveSelection(CxContext& context, int direction) {
    if (rows_.empty()) {
        return;
    }

    selectedRow_ = nextSelectable(selectedRow_ < 0 ? 0 : selectedRow_, direction);
    selectionMoved_ = true;
    syncScrollToSelection();
    armPointerSelection(context);
    playCxUi(context, CxFeedback::Move);
}

void CxMenuListGroup::armPointerSelection(const CxContext& context) {
    pointerSelectionArmed_ = true;
    hoverRow_ = -1;
    // Re-arm the tick bookkeeping as well: after key navigation the cursor may
    // still sit on the row it was over before, and moving it must tick again.
    lastHoverRow_ = -1;
    if (context.input->pointer.valid) {
        pointerSelectionAnchorX_ = context.input->pointer.x;
        pointerSelectionAnchorY_ = context.input->pointer.y;
    }
}

void CxMenuListGroup::setHoverRow(CxContext& ctx, int row) {
    hoverRow_ = row;
    // The cursor-driven highlight is a selection change exactly like the key
    // navigation handled by moveSelection(), so it ticks the selection tone
    // too - once per row the cursor lands on, never once per frame.
    playCxUiHoverTick(ctx, lastHoverRow_, hoverRow_);
}

void CxMenuListGroup::clearPointerSelectionArm() {
    pointerSelectionArmed_ = false;
}

bool CxMenuListGroup::pointerMovedSinceSelectionArm(const PointerInput& pointer) const {
    if (!pointerSelectionArmed_ || !pointer.valid) {
        return false;
    }
    constexpr float kMoveThreshold = 0.002f;
    return std::abs(pointer.x - pointerSelectionAnchorX_) > kMoveThreshold
        || std::abs(pointer.y - pointerSelectionAnchorY_) > kMoveThreshold;
}

void CxMenuListGroup::syncScrollToSelection() {
    // 可见行数取"规格上限"与"这一档缩放真正放得下的行数"的较小者：放大档位
    // 下窗口会收窄，滚动窗口必须跟着收，否则选中的行会被挤出可视区。
    const int visibleRows = visibleRowCapacity_ > 0
        ? (maxVisibleRows_ > 0 ? std::min(maxVisibleRows_, visibleRowCapacity_) : visibleRowCapacity_)
        : maxVisibleRows_;
    if (visibleRows <= 0) {
        scrollOffset_ = 0;
        return;
    }

    const int rowCount = static_cast<int>(rows_.size());
    if (rowCount <= visibleRows) {
        scrollOffset_ = 0;
        return;
    }

    if (selectedRow_ < scrollOffset_) {
        scrollOffset_ = selectedRow_;
    }
    if (selectedRow_ >= scrollOffset_ + visibleRows) {
        scrollOffset_ = selectedRow_ - visibleRows + 1;
    }

    scrollOffset_ = std::clamp(scrollOffset_, 0, std::max(0, rowCount - visibleRows));
}

LayoutRect CxMenuListGroup::contentBounds(const CxResponsiveLayout& layout) const {
    const CxMenuContentBand band = layout.scaledMenuBand(kContentTop, kContentBottom);
    return {
        0.0f,
        (band.top + band.bottom) * 0.5f,
        layout.menuPanel().halfWidth * 0.95f,
        (band.top - band.bottom) * 0.5f
    };
}

int CxMenuListGroup::visibleRowCapacity(const CxResponsiveLayout& layout) const {
    const CxMenuContentBand band = layout.scaledMenuBand(kContentTop, kContentBottom);
    return layout.menuVisibleRowCapacity(band.top, band.bottom);
}

int CxMenuListGroup::effectiveVisibleRows(const CxResponsiveLayout& layout) const {
    const int rowCount = static_cast<int>(rows_.size());
    if (rowCount <= 0) {
        return 0;
    }
    const int requested = maxVisibleRows_ > 0 ? std::min(rowCount, maxVisibleRows_) : rowCount;
    return std::max(1, std::min(requested, visibleRowCapacity(layout)));
}

void CxMenuListGroup::layoutRows(const LayoutContext& ctx) {
    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);
    const CxMenuContentBand band = layout.scaledMenuBand(kContentTop, kContentBottom);
    const int rowCount = static_cast<int>(rows_.size());
    const int visibleCount = effectiveVisibleRows(layout);
    visibleRowCapacity_ = visibleRowCapacity(layout);
    rowBounds_.assign(static_cast<std::size_t>(visibleCount), LayoutRect{});

    for (int slot = 0; slot < visibleCount; ++slot) {
        const int rowIndex = scrollOffset_ + slot;
        rowBounds_[static_cast<std::size_t>(slot)] =
            layout.menuRow(slot, visibleCount, band.top, band.bottom);
        if (rowIndex >= 0 && rowIndex < rowCount && rows_[static_cast<std::size_t>(rowIndex)] != nullptr) {
            rows_[static_cast<std::size_t>(rowIndex)]->setLayer(CxUiLayer::Interactive + slot);
            rows_[static_cast<std::size_t>(rowIndex)]->layout(ctx, rowBounds_[static_cast<std::size_t>(slot)]);
        }
    }
}

void CxMenuListGroup::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);
    layoutRows(ctx);
}

void CxMenuListGroup::syncRowSelection() {
    for (std::size_t index = 0; index < rows_.size(); ++index) {
        if (rows_[index] != nullptr) {
            rows_[index]->setRowHighlighted(static_cast<int>(index) == selectedRow_);
        }
    }
}

CxComponent* CxMenuListGroup::selectedComponent() {
    if (selectedRow_ < 0 || selectedRow_ >= static_cast<int>(rows_.size())) {
        return nullptr;
    }
    return rows_[static_cast<std::size_t>(selectedRow_)].get();
}

const CxComponent* CxMenuListGroup::selectedComponent() const {
    return const_cast<CxMenuListGroup*>(this)->selectedComponent();
}

int CxMenuListGroup::rowIndexAtPointer(const CxResponsiveLayout& layout, const PointerInput& pointer) const {
    if (!pointer.valid || rows_.empty()) {
        return -1;
    }

    const int visibleCount = effectiveVisibleRows(layout);
    if (visibleCount <= 0) {
        return -1;
    }

    std::vector<const CxComponent*> visibleRows(static_cast<std::size_t>(visibleCount), nullptr);
    for (int slot = 0; slot < visibleCount; ++slot) {
        const int rowIndex = scrollOffset_ + slot;
        if (rowIndex >= 0 && rowIndex < static_cast<int>(rows_.size())) {
            visibleRows[static_cast<std::size_t>(slot)] = rows_[static_cast<std::size_t>(rowIndex)].get();
        }
    }

    const int slot = findTopmostHitIndex(visibleRows.data(), visibleCount, {pointer.x, pointer.y});
    if (slot < 0) {
        return -1;
    }
    return scrollOffset_ + slot;
}

CxUpdateResult CxMenuListGroup::activateRowPointer(CxContext& ctx, int rowIndex) {
    if (rowIndex < 0 || rowIndex >= static_cast<int>(rows_.size())) {
        return CxUpdateResult::None;
    }

    CxComponent* row = rows_[static_cast<std::size_t>(rowIndex)].get();
    if (row == nullptr) {
        return CxUpdateResult::None;
    }

    const int slot = rowIndex - scrollOffset_;
    if (slot < 0 || slot >= static_cast<int>(rowBounds_.size())) {
        return CxUpdateResult::None;
    }

    return row->updatePointer(ctx, rowBounds_[static_cast<std::size_t>(slot)]);
}

CxUpdateResult CxMenuListGroup::updatePointerInternal(CxContext& ctx) {
    if (!ctx.input->pointer.valid || rows_.empty()) {
        setHoverRow(ctx, -1);
        clearPointerSelectionArm();
        syncRowSelection();
        return CxUpdateResult::None;
    }

    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);

    if (CxComponent* selected = selectedComponent(); selected != nullptr && selected->interceptRowInput(ctx)) {
        return CxUpdateResult::Consumed;
    }

    if (pointerOver(contentBounds(layout), ctx.input->pointer) && ctx.input->pointer.scrollY != 0.0f) {
        const int scrollDirection = menuScrollDirection(ctx);
        if (scrollDirection != 0) {
            moveSelection(ctx, scrollDirection);
            layoutRows({ctx.aspect});
            syncRowSelection();
        }
        return CxUpdateResult::Consumed;
    }

    if (pointerMovedSinceSelectionArm(ctx.input->pointer)
        || pointerClicked(ctx.input->pointer)
        || pointerRightClicked(ctx.input->pointer)) {
        clearPointerSelectionArm();
    }

    setHoverRow(ctx, pointerSelectionArmed_ ? -1 : rowIndexAtPointer(layout, ctx.input->pointer));

    if (hoverRow_ >= 0 && pointerRightClicked(ctx.input->pointer)) {
        clearPointerSelectionArm();
        selectedRow_ = hoverRow_;
        syncScrollToSelection();
        layoutRows({ctx.aspect});
        syncRowSelection();
        return activateRowPointer(ctx, hoverRow_);
    }

    if (hoverRow_ >= 0 && pointerClicked(ctx.input->pointer)) {
        clearPointerSelectionArm();
        selectedRow_ = hoverRow_;
        syncScrollToSelection();
        layoutRows({ctx.aspect});
        syncRowSelection();
        const CxUpdateResult rowResult = activateRowPointer(ctx, hoverRow_);
        if (rowResult != CxUpdateResult::None) {
            return rowResult;
        }
        return CxUpdateResult::Consumed;
    }

    syncRowSelection();
    return CxUpdateResult::None;
}

std::optional<CxAction> CxMenuListGroup::consumeRowActions() {
    for (const std::unique_ptr<CxComponent>& row : rows_) {
        if (row == nullptr) {
            continue;
        }
        if (const std::optional<CxAction> action = row->consumeAction(); action.has_value()) {
            return action;
        }
    }
    return CxComponent::consumeAction();
}

std::optional<CxAction> CxMenuListGroup::consumeAction() {
    return consumeRowActions();
}

CxUpdateResult CxMenuListGroup::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)bounds;
    return updatePointerInternal(ctx);
}

CxUpdateResult CxMenuListGroup::update(CxContext& context) {
    updateBgmPlayer(context);
    if (bgmPlayer_ != nullptr && context.input->pointer.valid) {
        const CxUpdateResult bgmPointer = bgmPlayer_->updatePointer(context, bgmPlayer_->bounds());
        if (bgmPointer != CxUpdateResult::None) {
            return bgmPointer;
        }
    }

    if (rows_.empty()) {
        if (context.input->cancel) {
            playCxUi(context, CxFeedback::Back);
            return CxUpdateResult::Close;
        }
        return CxUpdateResult::None;
    }

    selectedRow_ = std::clamp(selectedRow_, 0, static_cast<int>(rows_.size()) - 1);
    syncScrollToSelection();
    layoutRows({context.aspect});

    if (context.input->pointer.valid && !context.suppressPointerUpdate) {
        const CxUpdateResult pointerResult = updatePointerInternal(context);
        if (pointerResult != CxUpdateResult::None) {
            return pointerResult;
        }
    } else {
        // Keep the tick bookkeeping in step with the cleared highlight, so the
        // cursor re-entering the same row still ticks.
        setHoverRow(context, -1);
    }

    for (const std::unique_ptr<CxComponent>& row : rows_) {
        if (row != nullptr && row->interceptRowInput(context)) {
            return CxUpdateResult::Consumed;
        }
    }

    if (context.input->cancel) {
        playCxUi(context, CxFeedback::Back);
        return CxUpdateResult::Close;
    }

    if (context.input->selectUp) {
        moveSelection(context, -1);
    }
    if (context.input->selectDown) {
        moveSelection(context, 1);
    }

    syncRowSelection();

    // The keyboard selection carries its own tip: the bubble follows the
    // selection whenever the pointer has nothing of its own to report. It
    // only starts following once the selection has actually been moved.
    if (selectionMoved_ && context.tooltip != nullptr) {
        if (const CxComponent* selected = selectedComponent(); selected != nullptr) {
            selected->reportTip(context, true);
        }
    }

    if (CxComponent* selected = selectedComponent(); selected != nullptr) {
        const CxUpdateResult result = selected->update(context);
        if (result != CxUpdateResult::None) {
            return result;
        }
    }

    return CxUpdateResult::None;
}

void CxMenuListGroup::updateBgmPlayer(CxContext& context) {
    if (bgmPlayer_ == nullptr) {
        return;
    }

    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(context.aspect);
    const LayoutRect panel = layout.menuPanel();
    const LayoutContext layoutCtx{context.aspect};
    bgmPlayer_->layoutForPanel(layoutCtx, panel);
    bgmPlayer_->update(context);
}

void CxMenuListGroup::render(const RenderContext& ctx) const {
    const LayoutRect panel = ctx.layout.menuPanel();

    if (bgmPlayer_ != nullptr) {
        bgmPlayer_->render(ctx);
    }
    if (panelStyle_ == CxPanelStyle::Hero) {
        drawCxHeroPanel(
            ctx.renderer, ctx.aspect, ctx.theme, panel, ctx.framebufferWidth, ctx.framebufferHeight);
    } else {
        drawCxPanel(ctx.renderer, ctx.aspect, ctx.theme, panel);
    }
    drawCxCenteredText(
        ctx,
        title_,
        ctx.layout.menuScreenY(CxMenuScreenLayout::kTitleY),
        0.020f * ctx.layout.metrics().uiScale,
        ctx.theme.accent);

    int headerLine = 0;
    if (!subtitle_.empty()) {
        drawCxCenteredText(
            ctx,
            subtitle_,
            ctx.layout.menuScreenY(headerLineY(headerLine)),
            cxSubtitlePreferredScale(ctx.layout.metrics()),
            ctx.theme.textDim);
        ++headerLine;
    }

    if (!detailLine_.empty()) {
        drawCxCenteredText(
            ctx,
            detailLine_,
            ctx.layout.menuScreenY(headerLineY(headerLine)),
            cxSubtitlePreferredScale(ctx.layout.metrics()) * 0.92f,
            ctx.theme.textDim);
        ++headerLine;
    }

    if (!warningLine_.empty()) {
        drawCxCenteredText(
            ctx,
            warningLine_,
            ctx.layout.menuScreenY(headerLineY(headerLine)),
            cxSubtitlePreferredScale(ctx.layout.metrics()) * 0.92f,
            ctx.theme.accentDim);
    }

    const int rowCount = static_cast<int>(rows_.size());
    const int visibleCount = effectiveVisibleRows(ctx.layout);

    if (rowCount > visibleCount && visibleCount > 0) {
        const int hiddenAbove = scrollOffset_;
        const int hiddenBelow = rowCount - (scrollOffset_ + visibleCount);
        if (hiddenAbove > 0 || hiddenBelow > 0) {
            std::string scrollHint;
            if (hiddenAbove > 0 && hiddenBelow > 0) {
                scrollHint = "...";
            } else if (hiddenAbove > 0) {
                scrollHint = "^";
            } else {
                scrollHint = "v";
            }
            const LayoutRect content = contentBounds(ctx.layout);
            drawCxCenteredText(
                ctx,
                scrollHint,
                content.centerY + content.halfHeight + 0.018f * ctx.layout.metrics().uiScale,
                cxHintPreferredScale(ctx.layout.metrics()),
                ctx.theme.textDim);
        }
    }
    renderScrollBar(ctx, contentBounds(ctx.layout), rowCount, visibleCount, scrollOffset_);

    if (hoverRow_ >= 0
        && hoverRow_ != selectedRow_
        && hoverRow_ >= scrollOffset_
        && hoverRow_ < scrollOffset_ + visibleCount) {
        const int slot = hoverRow_ - scrollOffset_;
        if (slot >= 0 && slot < static_cast<int>(rowBounds_.size())) {
            renderCxMenuRowChrome(ctx, rowBounds_[static_cast<std::size_t>(slot)], false, true);
        }
    }

    for (int slot = 0; slot < visibleCount; ++slot) {
        const int rowIndex = scrollOffset_ + slot;
        if (rowIndex < 0 || rowIndex >= rowCount) {
            continue;
        }
        if (rows_[static_cast<std::size_t>(rowIndex)] != nullptr) {
            rows_[static_cast<std::size_t>(rowIndex)]->render(ctx);
        }
    }
}

} // namespace uniscope::complexui
