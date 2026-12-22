/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_SPACER_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_SPACER_H

#include "../CxComponent.h"

namespace uniscope::complexui {

class CxSpacer final : public CxComponent {
public:
    explicit CxSpacer(float height = 0.02f, float width = 0.0f);

    CxMeasureResult measure(const MeasureContext& ctx) const override;

private:
    float height_;
    float width_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
