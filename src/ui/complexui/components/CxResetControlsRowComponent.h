/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_RESET_CONTROLS_ROW_COMPONENT_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_RESET_CONTROLS_ROW_COMPONENT_H

#include "../CxComponent.h"

namespace uniscope::complexui {

class CxResetControlsRowComponent final : public CxComponent {
public:
    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

    void setRowHighlighted(bool highlighted) override { selected_ = highlighted; }

    void setSelected(bool selected) { selected_ = selected; }

private:
    bool selected_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
