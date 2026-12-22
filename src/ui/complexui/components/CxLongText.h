/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_LONG_TEXT_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_LONG_TEXT_H

#include "../CxComponent.h"
#include "../text/CxRichText.h"

namespace uniscope::complexui {

class CxLongText final : public CxComponent {
public:
    CxLongText(RichTextDocument document, float preferredScale = 0.0f, int maxLines = 0);

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;

private:
    RichTextDocument document_;
    float preferredScale_ = 0.0f;
    int maxLines_ = 0;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
