/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_HEADING_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_HEADING_H

#include "../CxComponent.h"
#include "../text/CxRichText.h"

#include <string>

namespace uniscope::complexui {

enum class CxHeadingLevel {
    H1,
    H2,
    H3,
    H4,
    H5,
    H6
};

class CxHeading final : public CxComponent {
public:
    CxHeading(CxHeadingLevel level, std::string text, bool useAccent = false);

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;

private:
    CxHeadingLevel level_;
    std::string text_;
    bool useAccent_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
