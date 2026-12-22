/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CONTROL_BINDING_ROW_COMPONENT_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CONTROL_BINDING_ROW_COMPONENT_H

#include "../CxComponent.h"

#include "../CxSettings.h"

namespace uniscope::complexui {

class CxControlBindingRowComponent final : public CxComponent {
public:
    explicit CxControlBindingRowComponent(int action);

    bool interceptInput(CxContext& context);
    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

    void setRowHighlighted(bool highlighted) override { setSelected(highlighted); }
    bool interceptRowInput(CxContext& ctx) override;

    void setSelected(bool selected) { selected_ = selected; }

private:
    int action_;
    bool listening_ = false;
    bool keyOccupied_ = false;
    bool selected_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
