#include "CxBgmPlayerDraw.h"

#include "../draw/CxMusicPlayerDraw.h"
#include "../text/CxScrollingText.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

float rowScale(float densityScale) {
    return 0.015f * densityScale;
}

float statusScale(float densityScale) {
    return 0.0105f * densityScale;
}

Color lerpColor(Color from, Color to, float t) {
    return {
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    };
}

enum class BgmTransportIcon {
    Previous,
    Play,
    Pause,
    Next,
    Loop
};

void drawAlphaBar(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha) {
    if (bounds.halfWidth <= 0.0f || bounds.halfHeight <= 0.0f || alpha <= 0.0f) {
        return;
    }
    renderer.drawRectAlpha(
        bounds.centerX,
        bounds.centerY,
        bounds.halfWidth,
        bounds.halfHeight,
        aspect,
        color.r,
        color.g,
        color.b,
        alpha);
}

void drawIconBar(
    const RenderContext& ctx,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color,
    float alpha = 1.0f) {
    drawAlphaBar(
        ctx.renderer,
        ctx.aspect,
        {centerX, centerY, halfWidth, halfHeight},
        color,
        alpha);
}

void drawPlayIcon(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    const Color& color,
    bool mirrored) {
    const float iconHalfWidth = bounds.halfWidth * 0.44f;
    const float iconHalfHeight = bounds.halfHeight * 0.58f;
    const float rowHalfHeight = iconHalfHeight / 7.0f;
    const float left = bounds.centerX - iconHalfWidth * 0.48f;
    constexpr float kRows[] = {0.28f, 0.48f, 0.68f, 0.88f, 0.68f, 0.48f, 0.28f};

    for (int row = 0; row < 7; ++row) {
        const float width = iconHalfWidth * kRows[row];
        const float y = bounds.centerY + iconHalfHeight
            - (static_cast<float>(row) + 0.5f) * rowHalfHeight * 2.0f;
        const float x = mirrored
            ? bounds.centerX + iconHalfWidth * 0.48f - width * 0.5f
            : left + width * 0.5f;
        drawIconBar(ctx, x, y, width * 0.5f, rowHalfHeight * 0.76f, color);
    }
}

void drawPauseIcon(const RenderContext& ctx, const LayoutRect& bounds, const Color& color) {
    const float barHalfWidth = bounds.halfWidth * 0.105f;
    const float barHalfHeight = bounds.halfHeight * 0.54f;
    const float gap = bounds.halfWidth * 0.16f;
    drawIconBar(ctx, bounds.centerX - gap, bounds.centerY, barHalfWidth, barHalfHeight, color);
    drawIconBar(ctx, bounds.centerX + gap, bounds.centerY, barHalfWidth, barHalfHeight, color);
}

void drawSkipIcon(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    const Color& color,
    bool previous) {
    LayoutRect arrow = bounds;
    arrow.halfWidth *= 0.78f;
    arrow.centerX += previous ? bounds.halfWidth * 0.08f : -bounds.halfWidth * 0.08f;
    drawPlayIcon(ctx, arrow, color, previous);

    const float stopHalfWidth = bounds.halfWidth * 0.070f;
    const float stopHalfHeight = bounds.halfHeight * 0.56f;
    const float stopX = bounds.centerX + (previous ? -bounds.halfWidth * 0.42f : bounds.halfWidth * 0.42f);
    drawIconBar(ctx, stopX, bounds.centerY, stopHalfWidth, stopHalfHeight, color);
}

void drawLoopIcon(const RenderContext& ctx, const LayoutRect& bounds, const Color& color) {
    const float lineHalf = std::max(bounds.halfHeight * 0.055f, 0.00055f);
    const float left = bounds.centerX - bounds.halfWidth * 0.46f;
    const float right = bounds.centerX + bounds.halfWidth * 0.46f;
    const float top = bounds.centerY + bounds.halfHeight * 0.28f;
    const float bottom = bounds.centerY - bounds.halfHeight * 0.28f;
    const float midX = bounds.centerX;

    drawIconBar(ctx, midX, top, bounds.halfWidth * 0.32f, lineHalf, color);
    drawIconBar(ctx, right, bounds.centerY + bounds.halfHeight * 0.04f, lineHalf, bounds.halfHeight * 0.24f, color);
    drawIconBar(ctx, midX, bottom, bounds.halfWidth * 0.32f, lineHalf, color);
    drawIconBar(ctx, left, bounds.centerY - bounds.halfHeight * 0.04f, lineHalf, bounds.halfHeight * 0.24f, color);

    drawIconBar(ctx, right - bounds.halfWidth * 0.12f, top + bounds.halfHeight * 0.12f, bounds.halfWidth * 0.14f, lineHalf, color);
    drawIconBar(ctx, right - bounds.halfWidth * 0.02f, top + bounds.halfHeight * 0.03f, lineHalf, bounds.halfHeight * 0.13f, color);
    drawIconBar(ctx, left + bounds.halfWidth * 0.12f, bottom - bounds.halfHeight * 0.12f, bounds.halfWidth * 0.14f, lineHalf, color);
    drawIconBar(ctx, left + bounds.halfWidth * 0.02f, bottom - bounds.halfHeight * 0.03f, lineHalf, bounds.halfHeight * 0.13f, color);
}

void drawTransportIcon(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    BgmTransportIcon icon,
    const Color& color) {
    switch (icon) {
    case BgmTransportIcon::Previous:
        drawSkipIcon(ctx, bounds, color, true);
        break;
    case BgmTransportIcon::Play:
        drawPlayIcon(ctx, bounds, color, false);
        break;
    case BgmTransportIcon::Pause:
        drawPauseIcon(ctx, bounds, color);
        break;
    case BgmTransportIcon::Next:
        drawSkipIcon(ctx, bounds, color, false);
        break;
    case BgmTransportIcon::Loop:
        drawLoopIcon(ctx, bounds, color);
        break;
    }
}

void drawRailButton(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    BgmTransportIcon icon,
    bool enabled,
    bool hovered,
    bool active) {
    const Color bed = active
        ? lerpColor(ctx.theme.accentDim, ctx.theme.panelOuter, 0.34f)
        : ctx.theme.sliderTrack;
    const Color& text = enabled
        ? (active ? ctx.theme.textOnAccent : ctx.theme.textDim)
        : ctx.theme.textInactive;
    const float bedAlpha = enabled ? (hovered ? 0.72f : 0.42f) : 0.20f;
    drawAlphaBar(ctx.renderer, ctx.aspect, bounds, bed, bedAlpha);
    drawTransportIcon(ctx, bounds, icon, text);
}

std::string statusText(const CxMusicPlayerSnapshot& snapshot) {
    if (!snapshot.hasTrack) {
        return "NO TRACK";
    }
    if (snapshot.muted) {
        return snapshot.userPaused ? "PAUSED" : "MUTED";
    }
    return snapshot.playing ? "PLAYING" : "READY";
}

} // namespace

CxBgmPlayerLayout buildBgmPlayerLayout(
    const LayoutRect& widgetBounds,
    float densityScale,
    bool canSkip) {
    const float density = std::max(densityScale, 0.75f);
    const float rowHeight = 0.112f * density;
    const float insetX = 0.012f * density;
    const float insetY = 0.009f * density;
    const float controlHalf = 0.0145f * density;
    const float loopHalf = 0.022f * density;
    const float controlGap = 0.008f * density;
    const float progressHeight = 0.006f * density;
    const float titleHalfHeight = 0.017f * density;
    const float statusHalfHeight = 0.010f * density;

    CxBgmPlayerLayout layout{};
    layout.row = widgetBounds;

    const float left = widgetBounds.centerX - widgetBounds.halfWidth + insetX;
    const float right = widgetBounds.centerX + widgetBounds.halfWidth - insetX;
    const float top = widgetBounds.centerY + widgetBounds.halfHeight - insetY;
    const float bottom = widgetBounds.centerY - widgetBounds.halfHeight + insetY;
    const float contentHalfWidth = std::max(0.0f, (right - left) * 0.5f);
    const float contentCenterX = left + contentHalfWidth;

    const float titleCenterY = top - titleHalfHeight;
    const float progressCenterY = titleCenterY - titleHalfHeight - 0.016f * density;
    const float controlsCenterY = bottom + controlHalf;
    const float controlHalfHeight = controlHalf * 0.88f;
    const int controlCount = canSkip ? 4 : 2;
    const float totalControlWidth =
        static_cast<float>(controlCount - 1) * controlHalf * 2.0f
        + loopHalf * 2.0f
        + static_cast<float>(std::max(0, controlCount - 1)) * controlGap;
    float cursorX = contentCenterX - totalControlWidth * 0.5f;
    if (canSkip) {
        cursorX += controlHalf;
        layout.previous = {
            cursorX,
            controlsCenterY,
            controlHalf,
            controlHalfHeight,
        };
        cursorX += controlHalf + controlGap;
    }

    layout.transport = {
        cursorX + controlHalf,
        controlsCenterY,
        controlHalf,
        controlHalfHeight,
    };
    cursorX += controlHalf * 2.0f + controlGap;

    if (canSkip) {
        layout.next = {
            cursorX + controlHalf,
            controlsCenterY,
            controlHalf,
            controlHalfHeight,
        };
        cursorX += controlHalf * 2.0f + controlGap;
    }

    layout.loop = {
        cursorX + loopHalf,
        controlsCenterY,
        loopHalf,
        controlHalfHeight,
    };

    layout.progress = {
        contentCenterX,
        progressCenterY,
        contentHalfWidth,
        progressHeight * 0.5f,
    };
    layout.progressHitArea = {
        layout.progress.centerX,
        layout.progress.centerY,
        layout.progress.halfWidth,
        std::max(layout.progress.halfHeight, 0.009f * density),
    };

    const float statusHalfWidth = std::min(contentHalfWidth * 0.42f, 0.078f * density);
    layout.status = {
        right - statusHalfWidth,
        titleCenterY,
        statusHalfWidth,
        statusHalfHeight,
    };

    const float titleRight = layout.status.centerX - layout.status.halfWidth - 0.008f * density;
    const float titleHalfWidth = std::max(0.0f, (titleRight - left) * 0.5f);
    layout.title = {left + titleHalfWidth, titleCenterY, titleHalfWidth, titleHalfHeight};

    (void)rowHeight;
    return layout;
}

void drawCxBgmPlayer(
    const RenderContext& ctx,
    const CxBgmPlayerLayout& layout,
    const CxMusicPlayerSnapshot& snapshot,
    CxBgmPlayerHotspot hovered,
    float titleScrollOffset,
    int framebufferWidth,
    int framebufferHeight) {
    const float density = ctx.layout.metrics().elementScale();
    const bool showPause = snapshot.hasTrack && snapshot.playing;
    const Color shell = lerpColor(ctx.theme.panelOuter, ctx.theme.panelInner, 0.18f);
    const Color topLine = lerpColor(ctx.theme.panelHighlight, ctx.theme.textPrimary, 0.10f);
    const Color bottomLine = lerpColor(ctx.theme.panelOuter, ctx.theme.background, 0.50f);
    const Color sideLine = lerpColor(ctx.theme.accentDim, ctx.theme.panelOuter, 0.28f);
    const float hairline = 0.0008f;

    drawAlphaBar(ctx.renderer, ctx.aspect, layout.row, shell, 0.86f);
    drawAlphaBar(
        ctx.renderer,
        ctx.aspect,
        {layout.row.centerX, layout.row.centerY + layout.row.halfHeight - hairline, layout.row.halfWidth * 0.92f, hairline},
        topLine,
        0.18f);
    drawAlphaBar(
        ctx.renderer,
        ctx.aspect,
        {layout.row.centerX, layout.row.centerY - layout.row.halfHeight + hairline, layout.row.halfWidth * 0.92f, hairline},
        bottomLine,
        0.36f);
    drawAlphaBar(
        ctx.renderer,
        ctx.aspect,
        {layout.row.centerX - layout.row.halfWidth + hairline, layout.row.centerY, hairline, layout.row.halfHeight * 0.86f},
        topLine,
        0.20f);
    drawAlphaBar(
        ctx.renderer,
        ctx.aspect,
        {layout.row.centerX + layout.row.halfWidth - hairline, layout.row.centerY, hairline, layout.row.halfHeight * 0.86f},
        sideLine,
        0.22f);

    if (snapshot.hasTrack) {
        drawCxMusicPlayerProgressBar(
            ctx,
            layout.progress,
            snapshot.progress,
            hovered == CxBgmPlayerHotspot::Progress);
    } else {
        drawAlphaBar(ctx.renderer, ctx.aspect, layout.progress, ctx.theme.sliderTrack, 0.34f);
    }

    if (snapshot.canSkip && layout.previous.halfWidth > 0.0f) {
        drawRailButton(
            ctx,
            layout.previous,
            BgmTransportIcon::Previous,
            snapshot.hasTrack,
            hovered == CxBgmPlayerHotspot::Previous,
            false);
        drawRailButton(
            ctx,
            layout.next,
            BgmTransportIcon::Next,
            snapshot.hasTrack,
            hovered == CxBgmPlayerHotspot::Next,
            false);
    }
    drawRailButton(
        ctx,
        layout.transport,
        showPause ? BgmTransportIcon::Pause : BgmTransportIcon::Play,
        snapshot.hasTrack,
        hovered == CxBgmPlayerHotspot::PlayPause,
        showPause);
    drawRailButton(
        ctx,
        layout.loop,
        BgmTransportIcon::Loop,
        snapshot.trackCount > 0,
        hovered == CxBgmPlayerHotspot::Loop,
        snapshot.loopCurrent || snapshot.trackCount == 1);

    const std::string titleText = snapshot.hasTrack && !snapshot.title.empty() ? snapshot.title : "NO BGM";
    const Color& titleColor = snapshot.hasTrack && !snapshot.muted
        ? ctx.theme.textPrimary
        : ctx.theme.textInactive;
    drawCxScrollingText(
        ctx,
        titleText,
        layout.title,
        rowScale(density),
        titleColor,
        titleScrollOffset,
        framebufferWidth,
        framebufferHeight);

    drawCxTextInWidth(
        ctx,
        statusText(snapshot),
        layout.status.centerX + layout.status.halfWidth,
        layout.status.centerY,
        statusScale(density),
        layout.status.halfWidth * 2.0f,
        d2::TextAlign::Right,
        snapshot.hasTrack ? ctx.theme.accentDim : ctx.theme.textInactive);
}

} // namespace uniscope::complexui
