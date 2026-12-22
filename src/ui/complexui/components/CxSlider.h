/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_SLIDER_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_SLIDER_H

#include "../CxComponent.h"

#include <functional>
#include <string>

namespace uniscope::complexui {

class CxSlider final : public CxCollisionComponent {
public:
    CxSlider(std::string label, float minValue, float maxValue, float value);

    void setValue(float value);
    float value() const { return value_; }
    void setOnChange(std::function<void(float)> onChange);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    std::string label_;
    float minValue_;
    float maxValue_;
    float value_;
    std::function<void(float)> onChange_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
