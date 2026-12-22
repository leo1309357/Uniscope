/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_IMAGE_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_IMAGE_H

#include "../CxComponent.h"

#include <memory>

namespace uniscope::d2 {
class Texture2D;
}

namespace uniscope::complexui {

class CxImage final : public CxComponent {
public:
    explicit CxImage(std::shared_ptr<const d2::Texture2D> texture, float halfHeight = 0.08f);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;

private:
    std::shared_ptr<const d2::Texture2D> texture_;
    float halfHeight_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
