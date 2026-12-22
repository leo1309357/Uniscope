#include "CxScrollingText.h"

#include "CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

namespace {

int normalizedXToPixel(float normX, float aspect, int framebufferWidth) {
    const float t = (normX + aspect) / (2.0f * aspect);
    return static_cast<int>(std::floor(std::clamp(t, 0.0f, 1.0f) * static_cast<float>(framebufferWidth)));
}

int normalizedYToPixel(float normY, int framebufferHeight) {
    const float t = (1.0f - normY) * 0.5f;
    return static_cast<int>(std::floor(std::clamp(t, 0.0f, 1.0f) * static_cast<float>(framebufferHeight)));
}

} // namespace

void CxScrollingTextAnimator::reset() {
    offset = 0.0f;
    holdSeconds = 0.0f;
}

void CxScrollingTextAnimator::advance(float deltaSeconds, float textWidth, float viewportWidth) {
    if (textWidth <= viewportWidth + 0.0001f || deltaSeconds <= 0.0f) {
        offset = 0.0f;
        holdSeconds = 0.0f;
        return;
    }

    constexpr float kHoldAtEnds = 1.35f;
    constexpr float kScrollSpeed = 0.12f;
    const float scrollSpan = textWidth - viewportWidth + 0.04f;

    holdSeconds += deltaSeconds;
    if (holdSeconds < kHoldAtEnds) {
        offset = 0.0f;
        return;
    }

    offset += kScrollSpeed * deltaSeconds;
    if (offset >= scrollSpan + kHoldAtEnds) {
        offset = 0.0f;
        holdSeconds = 0.0f;
    }
}

void drawCxScrollingText(
    const RenderContext& ctx,
    const std::string& text,
    const LayoutRect& viewport,
    float preferredScale,
    const Color& color,
    float scrollOffset,
    int framebufferWidth,
    int framebufferHeight) {
    if (text.empty() || viewport.halfWidth <= 0.0f || viewport.halfHeight <= 0.0f) {
        return;
    }

    const float maxWidth = viewport.halfWidth * 2.0f;
    const float scale = ctx.renderer.fitTextScale(text, preferredScale, maxWidth);
    const d2::TextMetrics metrics = ctx.renderer.measureText(text, scale);
    const float lineTopY = cxCenteredLineTopY(viewport.centerY, metrics.height, scale);
    const float leftX = viewport.centerX - viewport.halfWidth;

    const bool useScissor = framebufferWidth > 0 && framebufferHeight > 0;
    if (useScissor) {
        // Scissor requires all queued rects to be on screen first, hence the
        // flush. But flushRectBatch() deactivates the batch, and drawText()
        // below only resumes it when it was active on entry (it is not, any
        // more). Resume explicitly after clearScissor so later rects in the
        // same frame (BGM status text, tooltip, next panel) stay batched
        // instead of degrading to immediate draws and stuttering under load.
        ctx.renderer.flushRectBatch();
        const int x0 = normalizedXToPixel(leftX, ctx.aspect, framebufferWidth);
        const int x1 = normalizedXToPixel(leftX + maxWidth, ctx.aspect, framebufferWidth);
        const int y0 = normalizedYToPixel(viewport.centerY + viewport.halfHeight, framebufferHeight);
        const int y1 = normalizedYToPixel(viewport.centerY - viewport.halfHeight, framebufferHeight);
        const int width = std::max(1, x1 - x0);
        const int height = std::max(1, y1 - y0);
        ctx.renderer.setScissorRect(x0, y0, width, height);
    }

    if (metrics.width <= maxWidth + 0.0001f) {
        ctx.renderer.drawText(text.c_str(), leftX, lineTopY, scale, ctx.aspect, color.r, color.g, color.b);
    } else {
        ctx.renderer.drawText(
            text.c_str(),
            leftX - scrollOffset,
            lineTopY,
            scale,
            ctx.aspect,
            color.r,
            color.g,
            color.b);
    }

    if (useScissor) {
        ctx.renderer.clearScissor();
        ctx.renderer.beginRectBatch(ctx.aspect);
    }
}

} // namespace uniscope::complexui
