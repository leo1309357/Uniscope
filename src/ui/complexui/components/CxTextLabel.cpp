/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTextLabel.h"

#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

CxTextLabel::CxTextLabel(TextLabelProps props)
    : props_(std::move(props)) {}

TextLabelProps CxTextLabel::titleProps(const std::string& text, float centerY, float scale) {
    return TextLabelProps{text, 0.0f, centerY, scale, true, false};
}

TextLabelProps CxTextLabel::subtitleProps(const std::string& text, float centerY) {
    return TextLabelProps{text, 0.0f, centerY, 0.0f, 0.0f, false, true};
}

TextLabelProps CxTextLabel::hintProps(const std::string& text, float centerY) {
    return TextLabelProps{text, 0.0f, centerY, 0.0f, 0.0f, false, true};
}

void CxTextLabel::render(const RenderContext& ctx) const {
    const Color& color = props_.useAccent ? ctx.theme.accent : (props_.useDim ? ctx.theme.textDim : ctx.theme.textPrimary);
    const CxResponsiveMetrics& metrics = ctx.layout.metrics();
    const float preferredScale = props_.scale > 0.0f ? props_.scale : cxHintPreferredScale(metrics);
    const float maxWidth = props_.maxWidth > 0.0f
        ? props_.maxWidth
        : cxCenteredTextMaxWidth(ctx.layout.metrics());
    drawCxTextInWidth(
        ctx,
        props_.text,
        props_.centerX,
        props_.centerY,
        preferredScale,
        maxWidth,
        d2::TextAlign::Center,
        color);
}

} // namespace uniscope::complexui
