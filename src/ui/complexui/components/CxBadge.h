/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_BADGE_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_BADGE_H

#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

class CxBadge final : public CxComponent {
public:
    explicit CxBadge(std::string text);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;

private:
    std::string text_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
