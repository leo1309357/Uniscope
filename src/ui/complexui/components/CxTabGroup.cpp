/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTabGroup.h"

#include "../CxComponentUtil.h"
#include "../CxUiLayer.h"
#include "../CxSound.h"
#include "../components/CxBgmPlayerWidget.h"
#include "../layout/CxMenuScreenLayout.h"
#include "../layout/CxResponsiveLayout.h"
#include "../draw/CxHighlightDraw.h"
#include "../draw/CxPanelDraw.h"
#include "../input/CxPointerModal.h"
#include "../text/CxText.h"
#include "CxMenuRow.h"
#include "../../../gfx/Renderer2D.h"
#include "../input/CxPointer.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

// The pointer modal is a single-update-pass concept: a dropdown reads it while
// it is being updated, and nothing outside that pass should see it. Clearing it
// on every exit path (including the many early returns below) keeps a stale
// modal from leaking into the next frame or the next screen, which is what the
// old per-widget pointer did. The storage itself lives in CxContext, so the
// pointer stays valid even if this tab group is destroyed.
struct ScopedPointerModalClear {
    CxContext& ctx;
    ~ScopedPointerModalClear() {
        if (ctx.pointerModal == &ctx.pointerModalStorage) {
            ctx.pointerModal = nullptr;
        }
    }
};

} // namespace

CxTabGroup::CxTabGroup(CxTabGroupSpec spec)
    : title_(std::move(spec.title)),
      pages_(std::move(spec.pages)) {
    bgmPlayer_ = std::make_unique<CxBgmPlayerWidget>();
}

CxTabGroup CxTabGroup::fromSpec(CxTabGroupSpec spec) {
    return CxTabGroup(std::move(spec));
}

void CxTabGroup::rebuild(CxTabGroupSpec spec) {
    // The player is looking at this screen when the language changes: keep the
    // tab they picked. The row selection is dropped instead - rows may have
    // moved, and a stale index would point at the wrong control.
    const int page = activePage_;
    title_ = std::move(spec.title);
    pages_ = std::move(spec.pages);
    reset();
    if (page >= 0 && page < static_cast<int>(pages_.size())) {
        activePage_ = page;
    }
}

void CxTabGroup::reset() {
    activePage_ = 0;
    selectedRow_ = -1;
    hoverTab_ = -1;
    hoverRow_ = -1;
    lastHoverTab_ = -1;
    lastHoverRow_ = -1;
    scrollOffset_ = 0;
    collapseAllDropdowns();
}

// Leaves off a page are only drained for the active page by consumeRowActions;
// discard the old page's pending actions when switching away so they cannot be
// delivered later to the wrong screen.
void CxTabGroup::discardPageActions() {
    if (pages_.empty()) {
        return;
    }
    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    for (const std::unique_ptr<CxComponent>& row : page.rows) {
        if (row != nullptr) {
            row->consumeAction();
        }
    }
}

std::optional<CxAction> CxTabGroup::consumeRowActions() {
    if (pages_.empty()) {
        return CxComponent::consumeAction();
    }

    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    for (const std::unique_ptr<CxComponent>& row : page.rows) {
        if (row == nullptr) {
            continue;
        }
        if (const std::optional<CxAction> action = row->consumeAction(); action.has_value()) {
            return action;
        }
    }
    return CxComponent::consumeAction();
}

std::optional<CxAction> CxTabGroup::consumeAction() {
    return consumeRowActions();
}

int CxTabGroup::firstSelectableInPage() const {
    if (pages_.empty()) {
        return -1;
    }
    const CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    return page.rows.empty() ? -1 : 0;
}

int CxTabGroup::nextSelectable(int from, int direction) const {
    if (pages_.empty()) {
        return -1;
    }
    const CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    const int count = static_cast<int>(page.rows.size());
    if (count <= 0) {
        return -1;
    }
    return (from + direction + count) % count;
}

void CxTabGroup::moveSelection(CxContext& context, int direction) {
    if (pages_.empty()) {
        return;
    }

    if (overlayOwner() != nullptr) {
        return;
    }

    if (selectedRow_ == -1) {
        selectedRow_ = direction > 0 ? firstSelectableInPage() : nextSelectable(0, -1);
    } else if (direction < 0 && selectedRow_ == firstSelectableInPage()) {
        selectedRow_ = -1;
    } else {
        collapseAllDropdowns();
        selectedRow_ = nextSelectable(selectedRow_, direction);
    }

    syncScrollToSelection();
    playCxUi(context, CxFeedback::Move);
}

void CxTabGroup::changePage(CxContext& context, int direction) {
    if (pages_.empty()) {
        return;
    }

    collapseAllDropdowns();
    discardPageActions();
    activePage_ = (activePage_ + direction + static_cast<int>(pages_.size())) % static_cast<int>(pages_.size());
    selectedRow_ = -1;
    scrollOffset_ = 0;
    layoutRows({context.aspect});
    playCxUi(context, CxFeedback::Toggle);
}

CxComponent* CxTabGroup::selectedComponent() {
    if (pages_.empty() || selectedRow_ < 0) {
        return nullptr;
    }
    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    if (selectedRow_ >= static_cast<int>(page.rows.size())) {
        return nullptr;
    }
    return page.rows[static_cast<std::size_t>(selectedRow_)].get();
}

const CxComponent* CxTabGroup::selectedComponent() const {
    return const_cast<CxTabGroup*>(this)->selectedComponent();
}

CxMeasureResult CxTabGroup::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.4f, 1.6f};
}

void CxTabGroup::syncScrollToSelection() {
    if (maxVisibleRows_ <= 0 || pages_.empty()) {
        scrollOffset_ = 0;
        return;
    }

    const CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    const int rowCount = static_cast<int>(page.rows.size());
    if (rowCount <= maxVisibleRows_) {
        scrollOffset_ = 0;
        return;
    }

    if (selectedRow_ < 0) {
        return;
    }

    if (selectedRow_ < scrollOffset_) {
        scrollOffset_ = selectedRow_;
    }
    if (selectedRow_ >= scrollOffset_ + maxVisibleRows_) {
        scrollOffset_ = selectedRow_ - maxVisibleRows_ + 1;
    }

    scrollOffset_ = std::clamp(scrollOffset_, 0, std::max(0, rowCount - maxVisibleRows_));
}

void CxTabGroup::layoutRows(const LayoutContext& ctx) {
    if (pages_.empty()) {
        return;
    }

    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);
    const CxMenuContentBand contentBand = layout.menuContentBand();
    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    const int rowCount = static_cast<int>(page.rows.size());
    maxVisibleRows_ = std::min(rowCount, layout.menuVisibleRowCapacity());
    if (maxVisibleRows_ <= 0) {
        maxVisibleRows_ = rowCount;
    }
    syncScrollToSelection();

    const int visibleCount = maxVisibleRows_ > 0 ? std::min(rowCount, maxVisibleRows_) : rowCount;
    rowBounds_.assign(static_cast<std::size_t>(visibleCount), LayoutRect{});

    for (int slot = 0; slot < visibleCount; ++slot) {
        const int rowIndex = scrollOffset_ + slot;
        rowBounds_[static_cast<std::size_t>(slot)] =
            layout.menuRow(slot, visibleCount, contentBand.top, contentBand.bottom);
        if (rowIndex >= 0 && rowIndex < rowCount && page.rows[static_cast<std::size_t>(rowIndex)] != nullptr) {
            page.rows[static_cast<std::size_t>(rowIndex)]->setLayer(CxUiLayer::Interactive + slot);
            page.rows[static_cast<std::size_t>(rowIndex)]->layout(ctx, rowBounds_[static_cast<std::size_t>(slot)]);
        }
    }
}

void CxTabGroup::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);
    layoutRows(ctx);
}

void CxTabGroup::syncRowSelection() {
    if (pages_.empty()) {
        return;
    }

    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    for (std::size_t i = 0; i < page.rows.size(); ++i) {
        if (page.rows[i] != nullptr) {
            page.rows[i]->setRowHighlighted(static_cast<int>(i) == selectedRow_);
        }
    }
}

void CxTabGroup::collapseAllDropdowns() {
    if (pages_.empty()) {
        return;
    }

    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    for (const std::unique_ptr<CxComponent>& row : page.rows) {
        if (row != nullptr) {
            row->collapseRowDropdown();
        }
    }
}

CxComponent* CxTabGroup::expandedDropdownRow(int* rowIndex) {
    return const_cast<CxComponent*>(const_cast<const CxTabGroup*>(this)->expandedDropdownRow(rowIndex));
}

const CxComponent* CxTabGroup::expandedDropdownRow(int* rowIndex) const {
    if (pages_.empty()) {
        return nullptr;
    }

    const CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    for (std::size_t i = 0; i < page.rows.size(); ++i) {
        const CxComponent* row = page.rows[i].get();
        if (row != nullptr && row->hasExpandedRowDropdown()) {
            if (rowIndex != nullptr) {
                *rowIndex = static_cast<int>(i);
            }
            return row;
        }
    }
    return nullptr;
}

CxComponent* CxTabGroup::overlayOwner(int* rowIndex) {
    return expandedDropdownRow(rowIndex);
}

const CxComponent* CxTabGroup::overlayOwner(int* rowIndex) const {
    return const_cast<CxTabGroup*>(this)->overlayOwner(rowIndex);
}

void CxTabGroup::syncPointerModal(CxContext& ctx) {
    int expandedIndex = -1;
    CxComponent* expanded = expandedDropdownRow(&expandedIndex);
    if (expanded == nullptr) {
        pointerModalActive_ = false;
        ctx.pointerModal = nullptr;
        return;
    }

    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);
    ctx.pointerModalStorage.backdropBounds = contentBounds(layout);
    ctx.pointerModalStorage.interactionBounds = expanded->rowDropdownInteractionBounds();
    pointerModalActive_ = true;
    ctx.pointerModal = &ctx.pointerModalStorage;
    hoverRow_ = expandedIndex;
}

void CxTabGroup::clearPointerModal(CxContext& ctx) {
    pointerModalActive_ = false;
    ctx.pointerModal = nullptr;
}

LayoutRect CxTabGroup::contentBounds(const CxResponsiveLayout& layout) const {
    const CxMenuContentBand band = layout.menuContentBand();
    return {
        0.0f,
        (band.top + band.bottom) * 0.5f,
        layout.menuPanel().halfWidth * 0.95f,
        (band.top - band.bottom) * 0.5f
    };
}

int CxTabGroup::tabIndexAtPointer(const CxResponsiveLayout& layout, const PointerInput& pointer) const {
    if (!pointer.valid) {
        return -1;
    }
    for (int index = 0; index < static_cast<int>(pages_.size()); ++index) {
        if (pointerOver(layout.menuTab(index, static_cast<int>(pages_.size())), pointer)) {
            return index;
        }
    }
    return -1;
}

int CxTabGroup::rowIndexAtPointer(const CxResponsiveLayout& layout, const PointerInput& pointer) const {
    (void)layout;
    if (!pointer.valid || pages_.empty()) {
        return -1;
    }

    const CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    const int rowCount = static_cast<int>(page.rows.size());
    const int visibleCount = maxVisibleRows_ > 0 ? std::min(rowCount, maxVisibleRows_) : rowCount;
    if (visibleCount <= 0) {
        return -1;
    }

    std::vector<const CxComponent*> visibleRows(static_cast<std::size_t>(visibleCount), nullptr);
    for (int slot = 0; slot < visibleCount; ++slot) {
        const int rowIndex = scrollOffset_ + slot;
        if (rowIndex >= 0 && rowIndex < rowCount) {
            visibleRows[static_cast<std::size_t>(slot)] = page.rows[static_cast<std::size_t>(rowIndex)].get();
        }
    }

    const int slot = findTopmostHitIndex(visibleRows.data(), visibleCount, {pointer.x, pointer.y});
    if (slot < 0) {
        return -1;
    }
    return scrollOffset_ + slot;
}

CxUpdateResult CxTabGroup::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    ScopedPointerModalClear modalClear{ctx};
    (void)bounds;
    if (!ctx.input->pointer.valid || pages_.empty()) {
        hoverTab_ = -1;
        hoverRow_ = -1;
        lastHoverTab_ = -1;
        lastHoverRow_ = -1;
        clearPointerModal(ctx);
        syncRowSelection();
        return CxUpdateResult::None;
    }

    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);
    syncPointerModal(ctx);

    if (overlayOwner() != nullptr) {
        return CxUpdateResult::None;
    }

    clearPointerModal(ctx);
    hoverTab_ = tabIndexAtPointer(layout, ctx.input->pointer);
    if (hoverTab_ >= 0) {
        hoverRow_ = -1;
    } else {
        hoverRow_ = rowIndexAtPointer(layout, ctx.input->pointer);
    }
    syncRowSelection();

    // The cursor-driven highlight is a selection change exactly like the key
    // navigation handled by moveSelection(), so it ticks the selection tone
    // too - once per tab/row the cursor lands on, not once per frame.
    //
    // A scroll this frame also moves the highlight and plays its own tone
    // (moveSelection), so the hover edge is consumed silently in that case;
    // otherwise the same frame would double-tick the same UiMove.
    const bool scrollHandled =
        hoverRow_ >= 0
        && pointerOver(contentBounds(layout), ctx.input->pointer)
        && ctx.input->pointer.scrollY != 0.0f
        && menuScrollDirection(ctx) != 0;
    if (scrollHandled) {
        lastHoverTab_ = hoverTab_;
        lastHoverRow_ = hoverRow_;
    } else {
        playCxUiHoverTick(ctx, lastHoverTab_, hoverTab_);
        playCxUiHoverTick(ctx, lastHoverRow_, hoverRow_);
    }

    if (hoverTab_ >= 0 && pointerClicked(ctx.input->pointer)) {
        if (hoverTab_ != activePage_) {
            collapseAllDropdowns();
            discardPageActions();
            activePage_ = hoverTab_;
            selectedRow_ = -1;
            scrollOffset_ = 0;
            layoutRows({ctx.aspect});
            playCxUi(ctx, CxFeedback::Toggle);
        } else if (selectedRow_ == -1) {
            selectedRow_ = firstSelectableInPage();
            playCxUi(ctx, CxFeedback::Confirm);
        }
        return CxUpdateResult::Consumed;
    }

    if (hoverRow_ >= 0) {
        if (pointerClicked(ctx.input->pointer)) {
            if (selectedRow_ != hoverRow_) {
                collapseAllDropdowns();
            }
            selectedRow_ = hoverRow_;
            syncScrollToSelection();
            layoutRows({ctx.aspect});
            syncRowSelection();
            // syncSelection() may have scrolled the list; resolve the clicked
            // row's slot against the bounds layoutRows() just produced.
            const int clickSlot = hoverRow_ - scrollOffset_;
            if (clickSlot >= 0 && clickSlot < static_cast<int>(rowBounds_.size())) {
                if (CxComponent* row = selectedComponent(); row != nullptr) {
                    const CxUpdateResult rowResult = row->updatePointer(ctx, rowBounds_[static_cast<std::size_t>(clickSlot)]);
                    if (rowResult != CxUpdateResult::None) {
                        if (expandedDropdownRow() != nullptr) {
                            syncPointerModal(ctx);
                        }
                        return rowResult;
                    }
                }
            }
            playCxUi(ctx, CxFeedback::Confirm);
            return CxUpdateResult::Consumed;
        }

        const int hoverSlot = hoverRow_ - scrollOffset_;
        if (pointerOver(contentBounds(layout), ctx.input->pointer) && ctx.input->pointer.scrollY != 0.0f) {
            CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
            if (hoverRow_ >= 0 && hoverRow_ < static_cast<int>(page.rows.size())
                && hoverSlot >= 0 && hoverSlot < static_cast<int>(rowBounds_.size())) {
                CxComponent* row = page.rows[static_cast<std::size_t>(hoverRow_)].get();
                if (row != nullptr) {
                    row->layout({ctx.aspect}, rowBounds_[static_cast<std::size_t>(hoverSlot)]);
                    const CxUpdateResult rowResult = row->update(ctx);
                    if (rowResult != CxUpdateResult::None) {
                        return CxUpdateResult::Consumed;
                    }
                }
            }
            if (selectedRow_ >= 0 || hoverRow_ >= 0) {
                const int scrollDirection = menuScrollDirection(ctx);
                if (scrollDirection != 0) {
                    moveSelection(ctx, scrollDirection);
                    layoutRows({ctx.aspect});
                }
                return CxUpdateResult::Consumed;
            }
        }
    }

    return CxUpdateResult::None;
}

void CxTabGroup::updateBgmPlayer(CxContext& context) {
    if (bgmPlayer_ == nullptr) {
        return;
    }

    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(context.aspect);
    const LayoutRect panel = layout.menuPanel();
    const LayoutContext layoutCtx{context.aspect};
    bgmPlayer_->layoutForPanel(layoutCtx, panel);
    bgmPlayer_->update(context);
}

CxUpdateResult CxTabGroup::update(CxContext& context) {
    ScopedPointerModalClear modalClear{context};
    updateBgmPlayer(context);
    if (bgmPlayer_ != nullptr && context.input->pointer.valid) {
        const CxUpdateResult bgmPointer = bgmPlayer_->updatePointer(context, bgmPlayer_->bounds());
        if (bgmPointer != CxUpdateResult::None) {
            return bgmPointer;
        }
    }

    if (pages_.empty()) {
        clearPointerModal(context);
        return CxUpdateResult::None;
    }

    syncPointerModal(context);

    if (CxComponent* owner = overlayOwner()) {
        syncRowSelection();
        const CxUpdateResult result = owner->update(context);
        syncPointerModal(context);
        return result != CxUpdateResult::None ? result : CxUpdateResult::Consumed;
    }

    if (context.input->pointer.valid && !context.suppressPointerUpdate) {
        const CxUpdateResult pointerResult = updatePointer(context, bounds_);
        if (pointerResult != CxUpdateResult::None) {
            clearPointerModal(context);
            return pointerResult;
        }
    } else {
        // Pointer gone or owned by another widget: drop the highlight and
        // re-arm the hover tick so a later re-entry onto the same tab/row ticks
        // again. Mirrors CxMenuListGroup's cleared-hover bookkeeping.
        hoverTab_ = -1;
        hoverRow_ = -1;
        lastHoverTab_ = -1;
        lastHoverRow_ = -1;
        syncRowSelection();
    }

    CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    for (const std::unique_ptr<CxComponent>& row : page.rows) {
        if (row != nullptr && row->interceptRowInput(context)) {
            return CxUpdateResult::Consumed;
        }
    }

    const CxInput& input = *context.input;
    if (input.cancel) {
        playCxUi(context, CxFeedback::Back);
        return CxUpdateResult::Close;
    }

    if (input.selectUp) {
        moveSelection(context, -1);
    }
    if (input.selectDown) {
        moveSelection(context, 1);
    }

    syncRowSelection();

    if (selectedRow_ == -1) {
        if (input.adjustLeft) {
            changePage(context, -1);
        }
        if (input.adjustRight || input.confirm) {
            changePage(context, 1);
        }
        return CxUpdateResult::None;
    }

    if (CxComponent* selected = selectedComponent(); selected != nullptr) {
        const CxUpdateResult result = selected->update(context);
        if (result != CxUpdateResult::None) {
            if (expandedDropdownRow() != nullptr) {
                syncPointerModal(context);
            } else {
                clearPointerModal(context);
            }
            return result;
        }
    }

    if (!pointerModalActive_) {
        clearPointerModal(context);
    }
    return CxUpdateResult::None;
}

void CxTabGroup::render(const RenderContext& ctx) const {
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

    if (pages_.empty()) {
        return;
    }

    for (int index = 0; index < static_cast<int>(pages_.size()); ++index) {
        const LayoutRect tab = ctx.layout.menuTab(index, static_cast<int>(pages_.size()));
        const bool active = index == activePage_;
        const bool tabHovered = index == hoverTab_;

        if (active) {
            drawCxButtonPlate(
                ctx.renderer,
                ctx.aspect,
                ctx.theme,
                tab,
                CxButtonState::Hover,
                0.0f,
                true,
                1.0f);
        } else if (tabHovered) {
            drawCxButtonPlate(
                ctx.renderer,
                ctx.aspect,
                ctx.theme,
                tab,
                CxButtonState::Hover,
                0.0f,
                false,
                0.45f);
        }

        const Color& label = active
            ? ctx.theme.textPrimary
            : (tabHovered ? ctx.theme.textPrimary : ctx.theme.textInactive);
        drawCxTextInWidth(
            ctx,
            pages_[static_cast<std::size_t>(index)].title,
            tab.centerX,
            tab.centerY,
            cxHintPreferredScale(ctx.layout.metrics()) * 0.95f,
            tab.halfWidth * 1.65f,
            d2::TextAlign::Center,
            label);
    }

    const CxTabGroupPage& page = pages_[static_cast<std::size_t>(activePage_)];
    const int rowCount = static_cast<int>(page.rows.size());
    const int visibleCount = maxVisibleRows_ > 0 ? std::min(rowCount, maxVisibleRows_) : rowCount;
    const CxComponent* expandedDropdown = expandedDropdownRow();

    if (rowCount > maxVisibleRows_ && maxVisibleRows_ > 0) {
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
                content.centerY + content.halfHeight + 0.018f,
                cxHintPreferredScale(ctx.layout.metrics()),
                ctx.theme.textDim);
        }
    }

    if (expandedDropdown == nullptr
        && hoverRow_ >= 0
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
        if (page.rows[static_cast<std::size_t>(rowIndex)] != nullptr) {
            page.rows[static_cast<std::size_t>(rowIndex)]->render(ctx);
        }
    }

    if (expandedDropdown != nullptr) {
        CxPointerModal modal;
        modal.backdropBounds = contentBounds(ctx.layout);
        modal.interactionBounds = expandedDropdown->rowDropdownInteractionBounds();
        modal.dimAlpha = 0.28f;
        renderCxPointerModalBackdrop(ctx, modal);
        expandedDropdown->render(ctx);
        expandedDropdown->renderRowDropdownOverlay(ctx);
    }
}

} // namespace uniscope::complexui
