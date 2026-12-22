/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_SHORT_TEXT_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_SHORT_TEXT_H

#include "../CxComponent.h"
#include "../text/CxRichText.h"

#include <string>

namespace uniscope::complexui {

class CxShortText final : public CxComponent {
public:
    CxShortText(RichTextDocument document, float preferredScale = 0.0f);
    explicit CxShortText(std::string text, const Color& color, float preferredScale = 0.0f);

    void setDocument(RichTextDocument document);
    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    RichTextDocument document_;
    float preferredScale_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
