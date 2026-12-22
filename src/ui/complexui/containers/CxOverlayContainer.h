/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_OVERLAY_CONTAINER_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_OVERLAY_CONTAINER_H

#include "CxContainer.h"
#include "../layout/CxAnchorLayout.h"

namespace uniscope::complexui {

class CxOverlayContainer final : public CxContainer {
public:
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;

    void setChildAnchor(std::size_t index, CxAnchorPoint anchor, float offsetX = 0.0f, float offsetY = 0.0f);

private:
    struct ChildPlacement {
        CxAnchorPoint anchor = CxAnchorPoint::Center;
        float offsetX = 0.0f;
        float offsetY = 0.0f;
    };

    std::vector<ChildPlacement> placements_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
