/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxImage.h"

#include "../../../gfx/Renderer2D.h"
#include "../../../gfx/Texture2D.h"

#include <utility>

namespace uniscope::complexui {

CxImage::CxImage(std::shared_ptr<const d2::Texture2D> texture, float halfHeight)
    : texture_(std::move(texture)),
      halfHeight_(halfHeight) {}

CxMeasureResult CxImage::measure(const MeasureContext& ctx) const {
    (void)ctx;
    const float halfWidth = texture_ && texture_->valid() ? halfHeight_ * texture_->aspect() : halfHeight_;
    return {halfWidth * 2.0f, halfHeight_ * 2.0f};
}

void CxImage::render(const RenderContext& ctx) const {
    if (!texture_ || !texture_->valid()) {
        return;
    }
    const float halfWidth = bounds().halfWidth > 0.0f ? bounds().halfWidth : halfHeight_ * texture_->aspect();
    const float halfHeight = bounds().halfHeight > 0.0f ? bounds().halfHeight : halfHeight_;
    ctx.renderer.drawTexturedRect(
        bounds().centerX,
        bounds().centerY,
        halfWidth,
        halfHeight,
        ctx.aspect,
        *texture_);
}

} // namespace uniscope::complexui
