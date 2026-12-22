/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_MENU_LIST_GROUP_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_MENU_LIST_GROUP_H

#include "../CxComponent.h"
#include "CxBgmPlayerWidget.h"
#include "CxPanel.h"

#include <memory>
#include <string>
#include <vector>

namespace uniscope::complexui {

struct CxMenuListGroupSpec {
    std::string title;
    std::string subtitle;
    std::vector<std::unique_ptr<CxComponent>> rows;
    int maxVisibleRows = 0;
};

class CxMenuListGroup final : public CxComponent {
public:
    static CxMenuListGroup fromSpec(CxMenuListGroupSpec spec);

    // Replaces title, subtitle and rows in place (see CxTabGroup::rebuild).
    void rebuild(CxMenuListGroupSpec spec);

    void setTitle(std::string title);
    void setSubtitle(std::string subtitle);
    void setDetailLine(std::string detailLine);
    void setWarningLine(std::string warningLine);
    // What the warning line says right now. Observable so a check can pin
    // what the player is told, not only that something happened.
    const std::string& warningLine() const { return warningLine_; }
    void replaceRows(std::vector<std::unique_ptr<CxComponent>> rows);
    void setPanelStyle(CxPanelStyle style) { panelStyle_ = style; }

    CxUpdateResult update(CxContext& context) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void reset() override;
    std::optional<CxAction> consumeAction() override;

    int selectedRowIndex() const { return selectedRow_; }
    void setSelectedRowIndex(int index);
    int rowIndexAtPointer(const CxResponsiveLayout& layout, const PointerInput& pointer) const;
    CxUpdateResult activateRowPointer(CxContext& ctx, int rowIndex);

private:
    explicit CxMenuListGroup(CxMenuListGroupSpec spec);

    void moveSelection(CxContext& context, int direction);
    int nextSelectable(int from, int direction) const;
    void layoutRows(const LayoutContext& ctx);
    void syncRowSelection();
    void syncScrollToSelection();
    void armPointerSelection(const CxContext& context);
    void clearPointerSelectionArm();
    bool pointerMovedSinceSelectionArm(const PointerInput& pointer) const;
    CxComponent* selectedComponent();
    const CxComponent* selectedComponent() const;
    LayoutRect contentBounds(const CxResponsiveLayout& layout) const;
    // 这一档 UI 缩放下一屏真正放得下的行数：规格里的 maxVisibleRows 是设计
    // 上限，放大档位会把实际窗口收得更小，多出来的行走滚动。
    int visibleRowCapacity(const CxResponsiveLayout& layout) const;
    int effectiveVisibleRows(const CxResponsiveLayout& layout) const;
    CxUpdateResult updatePointerInternal(CxContext& ctx);
    void updateBgmPlayer(CxContext& context);
    std::optional<CxAction> consumeRowActions();
    // Owns the hover tick bookkeeping so it stays in sync across every path
    // that clears hover (pointer lost, suppressed update, after key navigation).
    void setHoverRow(CxContext& ctx, int row);

    std::string title_;
    std::string subtitle_;
    std::string detailLine_;
    std::string warningLine_;
    std::vector<std::unique_ptr<CxComponent>> rows_;
    int maxVisibleRows_ = 0;
    std::vector<LayoutRect> rowBounds_;
    int selectedRow_ = 0;
    int hoverRow_ = -1;
    // Row hovered last frame, for the edge-triggered hover selection tick.
    int lastHoverRow_ = -1;
    int scrollOffset_ = 0;
    // 布局时记下的行窗口容量（0 = 还没排过版，按规格上限走）。sync 系列函数
    // 手上只有行数，拿不到布局；一帧里 layout() 先于 update()，所以这里记下的
    // 就是这个帧生效的容量。
    int visibleRowCapacity_ = 0;
    bool pointerSelectionArmed_ = false;
    // True once the selection has been moved with the keyboard. The tip bubble
    // follows the selection only after that: a list that opens with the
    // selection already on the first row would otherwise greet the player
    // with a tip nobody asked for.
    bool selectionMoved_ = false;
    float pointerSelectionAnchorX_ = 0.0f;
    float pointerSelectionAnchorY_ = 0.0f;
    std::unique_ptr<CxBgmPlayerWidget> bgmPlayer_;
    CxPanelStyle panelStyle_ = CxPanelStyle::Standard;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
