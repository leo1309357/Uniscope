/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_PROGRESS_BAR_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_PROGRESS_BAR_H

#include "../CxComponent.h"

namespace uniscope::complexui {

class CxProgressBar final : public CxComponent {
public:
    void setProgress(float progress);
    float progress() const { return progress_; }

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;

private:
    float progress_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
