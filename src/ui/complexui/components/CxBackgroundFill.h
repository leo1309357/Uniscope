/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_BACKGROUND_FILL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_BACKGROUND_FILL_H

#include "../CxComponent.h"

namespace uniscope::complexui {

class CxBackgroundFill final : public CxComponent {
public:
    void render(const RenderContext& ctx) const override;
    bool hitTest(d2::Vec2 point) const override;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
