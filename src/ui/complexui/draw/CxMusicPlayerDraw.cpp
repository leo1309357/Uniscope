#include "CxMusicPlayerDraw.h"

#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace uniscope::complexui {

namespace {

float headerScale(float densityScale) {
    return 0.014f * densityScale;
}

float titleScale(float densityScale) {
    return 0.018f * densityScale;
}

float artistScale(float densityScale) {
    return 0.015f * densityScale;
}

} // namespace

std::string formatMusicPlayerTime(float seconds) {
    if (!std::isfinite(seconds) || seconds < 0.0f) {
        return "0:00";
    }

    const int total = static_cast<int>(std::floor(seconds + 0.5f));
    const int minutes = total / 60;
    const int secs = total % 60;

    std::ostringstream out;
    out << minutes << ':' << std::setw(2) << std::setfill('0') << secs;
    return out.str();
}

CxMusicPlayerLayout buildMusicPlayerLayout(const LayoutRect& widgetBounds, float densityScale) {
    const float density = std::max(densityScale, 0.75f);
    const float centerX = widgetBounds.centerX;
    const float contentHalfWidth = widgetBounds.halfWidth;

    const float headerLine = 0.028f * density;
    const float titleLine = 0.034f * density;
    const float artistLine = 0.028f * density;
    const float progressLine = 0.018f * density;
    const float transportLine = 0.040f * density;

    const float gapTight = 0.012f * density;
    const float gapSection = 0.020f * density;

    float cursorY = widgetBounds.centerY + widgetBounds.halfHeight;

    CxMusicPlayerLayout layout{};
    cursorY -= headerLine * 0.5f;
    layout.header = {centerX, cursorY, contentHalfWidth, headerLine * 0.5f};
    cursorY -= headerLine * 0.5f + gapSection;

    cursorY -= titleLine * 0.5f;
    layout.title = {centerX, cursorY, contentHalfWidth, titleLine * 0.5f};
    cursorY -= titleLine * 0.5f + gapTight;

    cursorY -= artistLine * 0.5f;
    layout.artist = {centerX, cursorY, contentHalfWidth, artistLine * 0.5f};
    cursorY -= artistLine * 0.5f + gapSection;

    cursorY -= progressLine * 0.5f;
    layout.progress = {centerX, cursorY, contentHalfWidth, progressLine * 0.5f};
    cursorY -= progressLine * 0.5f + gapTight;

    cursorY -= transportLine * 0.5f;
    layout.transport = {centerX, cursorY, contentHalfWidth, transportLine * 0.5f};

    return layout;
}

LayoutRect musicPlayerProgressFillBounds(const LayoutRect& track, float progress) {
    const float clamped = std::clamp(progress, 0.0f, 1.0f);
    const float fillHalf = track.halfWidth * clamped;
    return {
        track.centerX - track.halfWidth + fillHalf,
        track.centerY,
        fillHalf,
        track.halfHeight,
    };
}

LayoutRect musicPlayerProgressThumbBounds(const LayoutRect& track, float progress, float densityScale) {
    const float clamped = std::clamp(progress, 0.0f, 1.0f);
    const float density = std::max(densityScale, 0.75f);
    const float x = track.centerX - track.halfWidth + track.halfWidth * 2.0f * clamped;
    return {
        x,
        track.centerY,
        std::max(track.halfHeight * 1.75f, 0.0024f * density),
        std::max(track.halfHeight * 1.75f, 0.0024f * density),
    };
}

void drawCxMusicPlayerProgressBar(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    float progress,
    bool hovered) {
    const float clamped = std::clamp(progress, 0.0f, 1.0f);
    const float trackLift = hovered ? 1.18f : 1.0f;
    ctx.renderer.drawRect(
        bounds.centerX,
        bounds.centerY,
        bounds.halfWidth,
        bounds.halfHeight * trackLift,
        ctx.aspect,
        ctx.theme.sliderTrack.r,
        ctx.theme.sliderTrack.g,
        ctx.theme.sliderTrack.b);

    if (clamped <= 0.0f) {
        return;
    }

    const LayoutRect fill = musicPlayerProgressFillBounds(bounds, clamped);
    ctx.renderer.drawRect(
        fill.centerX,
        fill.centerY,
        fill.halfWidth,
        fill.halfHeight * trackLift,
        ctx.aspect,
        ctx.theme.sliderFill.r,
        ctx.theme.sliderFill.g,
        ctx.theme.sliderFill.b);

    if (hovered) {
        const LayoutRect thumb = musicPlayerProgressThumbBounds(bounds, clamped, ctx.layout.metrics().elementScale());
        ctx.renderer.drawRect(
            thumb.centerX,
            thumb.centerY,
            thumb.halfWidth,
            thumb.halfHeight,
            ctx.aspect,
            ctx.theme.accent.r,
            ctx.theme.accent.g,
            ctx.theme.accent.b);
    }
}

void drawCxMusicPlayerTransportGlyph(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    bool playing) {
    const float scale = std::min(bounds.halfHeight * 1.6f, 0.022f * ctx.layout.metrics().elementScale());
    const Color& color = playing ? ctx.theme.accent : ctx.theme.textInactive;
    const std::string glyph = playing ? "||" : ">";
    drawCxTextInWidth(
        ctx,
        glyph,
        bounds.centerX,
        bounds.centerY,
        scale,
        bounds.halfWidth * 2.0f,
        d2::TextAlign::Center,
        color);
}

void drawCxMusicPlayer(
    const RenderContext& ctx,
    const CxMusicPlayerLayout& layout,
    const CxMusicPlayerSnapshot& snapshot,
    const std::string& headerLabel,
    bool showProgressBar,
    bool showTransportControls) {
    const float density = ctx.layout.metrics().elementScale();
    const std::string titleText = snapshot.hasTrack && !snapshot.title.empty() ? snapshot.title : "NO TRACK";
    const std::string artistText = snapshot.hasTrack && !snapshot.artist.empty() ? snapshot.artist : "-";

    drawCxTextInWidth(
        ctx,
        headerLabel,
        layout.header.centerX - layout.header.halfWidth,
        layout.header.centerY,
        headerScale(density),
        layout.header.halfWidth * 2.0f,
        d2::TextAlign::Left,
        ctx.theme.accentDim);

    drawCxTextInWidth(
        ctx,
        titleText,
        layout.title.centerX - layout.title.halfWidth,
        layout.title.centerY,
        titleScale(density),
        layout.title.halfWidth * 2.0f,
        d2::TextAlign::Left,
        snapshot.hasTrack ? ctx.theme.textPrimary : ctx.theme.textInactive);

    drawCxTextInWidth(
        ctx,
        artistText,
        layout.artist.centerX - layout.artist.halfWidth,
        layout.artist.centerY,
        artistScale(density),
        layout.artist.halfWidth * 2.0f,
        d2::TextAlign::Left,
        ctx.theme.textDim);

    if (showProgressBar) {
        drawCxMusicPlayerProgressBar(ctx, layout.progress, snapshot.progress);

        const std::string elapsed = formatMusicPlayerTime(snapshot.elapsedSeconds);
        const std::string duration = formatMusicPlayerTime(snapshot.durationSeconds);
        const std::string clockLine = elapsed + " / " + duration;
        drawCxTextInWidth(
            ctx,
            clockLine,
            layout.progress.centerX + layout.progress.halfWidth,
            layout.progress.centerY - layout.progress.halfHeight - 0.010f * density,
            artistScale(density) * 0.92f,
            layout.progress.halfWidth * 2.0f,
            d2::TextAlign::Right,
            ctx.theme.textDim);
    }

    if (showTransportControls) {
        const bool showPause = snapshot.hasTrack && snapshot.playing;
        drawCxMusicPlayerTransportGlyph(ctx, layout.transport, showPause);
    }
}

} // namespace uniscope::complexui
