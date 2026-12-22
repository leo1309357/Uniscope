/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_TAB_GROUP_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_TAB_GROUP_H

#include "../CxComponent.h"
#include "../containers/CxStackContainer.h"
#include "../input/CxPointerModal.h"
#include "CxBgmPlayerWidget.h"
#include "CxPanel.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace uniscope::complexui {

struct CxTabGroupPage {
    std::string title;
    std::vector<std::unique_ptr<CxComponent>> rows;
};

struct CxTabGroupSpec {
    std::string title;
    std::vector<CxTabGroupPage> pages;
};

class CxTabGroup final : public CxComponent {
public:
    static CxTabGroup fromSpec(CxTabGroupSpec spec);

    // Replaces title and pages in place. Used when the UI language changes: the
    // screen has to re-read its copy, and the alternate (copy/move) is not
    // available because rows are unique_ptr. Keeps the BGM player instance so a
    // rebuild never restarts the track.
    void rebuild(CxTabGroupSpec spec);

    void setPanelStyle(CxPanelStyle style) { panelStyle_ = style; }

    CxUpdateResult update(CxContext& context) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void reset() override;
    std::optional<CxAction> consumeAction() override;

private:
    explicit CxTabGroup(CxTabGroupSpec spec);

    void moveSelection(CxContext& context, int direction);
    void changePage(CxContext& context, int direction);
    void updateBgmPlayer(CxContext& context);
    int firstSelectableInPage() const;
    int nextSelectable(int from, int direction) const;
    CxComponent* selectedComponent();
    const CxComponent* selectedComponent() const;
    void layoutRows(const LayoutContext& ctx);
    void syncRowSelection();
    void syncScrollToSelection();
    void collapseAllDropdowns();
    CxComponent* expandedDropdownRow(int* rowIndex = nullptr);
    const CxComponent* expandedDropdownRow(int* rowIndex = nullptr) const;
    CxComponent* overlayOwner(int* rowIndex = nullptr);
    const CxComponent* overlayOwner(int* rowIndex = nullptr) const;
    void syncPointerModal(CxContext& ctx);
    void clearPointerModal(CxContext& ctx);
    std::optional<CxAction> consumeRowActions();
    int tabIndexAtPointer(const CxResponsiveLayout& layout, const PointerInput& pointer) const;
    int rowIndexAtPointer(const CxResponsiveLayout& layout, const PointerInput& pointer) const;
    LayoutRect contentBounds(const CxResponsiveLayout& layout) const;

    std::string title_;
    std::vector<CxTabGroupPage> pages_;
    std::vector<LayoutRect> rowBounds_;
    int activePage_ = 0;
    int selectedRow_ = -1;
    int hoverTab_ = -1;
    int hoverRow_ = -1;
    // Tab/row hovered last frame, for the edge-triggered hover selection tick.
    // Tracked separately because the two index spaces are unrelated.
    int lastHoverTab_ = -1;
    int lastHoverRow_ = -1;
    int scrollOffset_ = 0;
    int maxVisibleRows_ = 0;
    CxPointerModal pointerModal_{};
    bool pointerModalActive_ = false;
    std::unique_ptr<CxBgmPlayerWidget> bgmPlayer_;
    CxPanelStyle panelStyle_ = CxPanelStyle::Standard;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
