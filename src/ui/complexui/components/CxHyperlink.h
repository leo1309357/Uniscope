/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_HYPERLINK_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_HYPERLINK_H

#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

class CxHyperlink final : public CxComponent {
public:
    CxHyperlink(std::string label, std::string url);

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    std::string label_;
    std::string url_;
    bool hovered_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
