/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_SEPARATOR_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_SEPARATOR_H

#include "../CxComponent.h"

namespace uniscope::complexui {

class CxSeparator final : public CxComponent {
public:
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
