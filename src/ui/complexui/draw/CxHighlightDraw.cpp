#include "CxHighlightDraw.h"

#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

Color lerpColor(Color from, Color to, float t) {
    return {
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    };
}

void drawAlphaBar(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color,
    float alpha) {
    if (alpha <= 0.0f || halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return;
    }
    renderer.drawRectAlpha(
        centerX,
        centerY,
        halfWidth,
        halfHeight,
        aspect,
        color.r,
        color.g,
        color.b,
        alpha);
}

} // namespace

void drawCxHighlightFluorescence(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& coreColor) {
    if (halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return;
    }

    const Color bloom = lerpColor(coreColor, theme.accentDim, 0.30f);
    const Color phosphor = lerpColor(coreColor, theme.textPrimary, 0.18f);
    const Color edgeFalloff = lerpColor(coreColor, theme.background, 0.44f);

    struct BloomLayer {
        float padX;
        float padY;
        float alpha;
    };

    constexpr BloomLayer kBloomLayers[] = {
        {0.012f, 0.008f, 0.036f},
        {0.007f, 0.005f, 0.064f},
        {0.003f, 0.002f, 0.110f},
    };

    for (const BloomLayer& layer : kBloomLayers) {
        drawAlphaBar(
            renderer,
            aspect,
            centerX,
            centerY,
            halfWidth + layer.padX,
            halfHeight + layer.padY,
            bloom,
            layer.alpha);
    }

    drawAlphaBar(
        renderer,
        aspect,
        centerX,
        centerY,
        halfWidth,
        halfHeight,
        coreColor,
        0.88f);

    renderer.drawRect(
        centerX,
        centerY,
        std::max(0.0f, halfWidth - 0.002f),
        std::max(0.0f, halfHeight - 0.002f),
        aspect,
        coreColor.r,
        coreColor.g,
        coreColor.b);

    const float hairline = 0.00085f;
    const float edgeInset = std::min(halfWidth * 0.08f, 0.003f);

    drawAlphaBar(
        renderer,
        aspect,
        centerX,
        centerY + halfHeight - hairline,
        std::max(0.0f, halfWidth - edgeInset),
        hairline,
        phosphor,
        0.42f);
    drawAlphaBar(
        renderer,
        aspect,
        centerX,
        centerY - halfHeight + hairline,
        std::max(0.0f, halfWidth - edgeInset),
        hairline * 0.75f,
        edgeFalloff,
        0.18f);
}

} // namespace uniscope::complexui
