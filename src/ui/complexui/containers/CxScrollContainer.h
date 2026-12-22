/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_SCROLL_CONTAINER_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_SCROLL_CONTAINER_H

#include "CxContainer.h"

namespace uniscope::complexui {

class CxScrollContainer final : public CxContainer {
public:
    void setScrollOffset(float offset) { scrollOffset_ = offset; }
    float scrollOffset() const { return scrollOffset_; }
    void scrollBy(float delta) { scrollOffset_ += delta; }

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;

private:
    float scrollOffset_ = 0.0f;
    float contentHeight_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
