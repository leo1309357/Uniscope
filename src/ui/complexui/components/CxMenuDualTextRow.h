/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_MENU_DUAL_TEXT_ROW_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_MENU_DUAL_TEXT_ROW_H

#include "../CxAction.h"
#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

class CxMenuDualTextRow final : public CxComponent {
public:
    CxMenuDualTextRow(
        std::string primary,
        std::string secondary,
        CxAction action = CxAction::none(),
        std::string hintRight = {});

    void setSelected(bool selected);
    void setRowHighlighted(bool highlighted) override { setSelected(highlighted); }
    bool selected() const { return selected_; }

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    std::string primary_;
    std::string secondary_;
    std::string hintRight_;
    CxAction action_;
    bool selected_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
