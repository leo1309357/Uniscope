#include "CxBgmPlayerWidget.h"
#include "../../../gfx/Renderer2D.h"

#include "../CxSound.h"
#include "../audio/CxMusicPlayer.h"
#include "../input/CxPointer.h"
#include "../layout/CxResponsiveLayout.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

constexpr float kRowHeightFactor = 0.112f;
constexpr float kPreferredWidth = 0.205f;
constexpr float kPanelGap = 0.055f;
constexpr float kScreenInset = 0.055f;

bool pointInRect(d2::Vec2 point, const LayoutRect& rect) {
    return point.x >= rect.centerX - rect.halfWidth
        && point.x <= rect.centerX + rect.halfWidth
        && point.y >= rect.centerY - rect.halfHeight
        && point.y <= rect.centerY + rect.halfHeight;
}

float progressAtPoint(d2::Vec2 point, const LayoutRect& track) {
    if (track.halfWidth <= 0.0f) {
        return 0.0f;
    }
    const float left = track.centerX - track.halfWidth;
    return std::clamp((point.x - left) / (track.halfWidth * 2.0f), 0.0f, 1.0f);
}

} // namespace

LayoutRect CxBgmPlayerWidget::defaultBounds(const LayoutContext& ctx, const LayoutRect& panel) {
    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);
    const float density = layout.metrics().elementScale();
    const float halfWidth = kPreferredWidth * density;
    const float halfHeight = kRowHeightFactor * std::max(density, 0.75f) * 0.5f;
    const float rightLimit = ctx.aspect - kScreenInset - halfWidth;
    const float desiredX = panel.centerX + panel.halfWidth + kPanelGap + halfWidth;
    const float fallbackX = panel.centerX + panel.halfWidth - halfWidth - 0.040f * density;
    const float centerX = desiredX <= rightLimit ? desiredX : std::min(fallbackX, rightLimit);
    const float centerY = panel.centerY + panel.halfHeight - halfHeight - 0.028f * density;
    return {centerX, centerY, halfWidth, halfHeight};
}

CxMeasureResult CxBgmPlayerWidget::measure(const MeasureContext& ctx) const {
    const float density = CxResponsiveLayout::fromAspect(ctx.aspect).metrics().elementScale();
    return {
        kPreferredWidth * density * 2.0f,
        kRowHeightFactor * std::max(density, 0.75f),
    };
}

void CxBgmPlayerWidget::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    playerLayout_ = buildBgmPlayerLayout(bounds, ctx.densityScale, snapshot_.canSkip);
}

void CxBgmPlayerWidget::layoutForPanel(const LayoutContext& ctx, const LayoutRect& panel) {
    layout(ctx, defaultBounds(ctx, panel));
}

CxUpdateResult CxBgmPlayerWidget::update(CxContext& ctx) {
    framebufferWidth_ = ctx.framebufferWidth;
    framebufferHeight_ = ctx.framebufferHeight;
    refreshFromPlayer(ctx);

    const float density = CxResponsiveLayout::fromAspect(ctx.aspect).metrics().elementScale();
    if (bounds().halfWidth > 0.0f) {
        playerLayout_ = buildBgmPlayerLayout(bounds(), density, snapshot_.canSkip);
        const float scale = 0.015f * density;
        const float viewportWidth = playerLayout_.title.halfWidth * 2.0f;
        const std::string titleText = snapshot_.hasTrack && !snapshot_.title.empty() ? snapshot_.title : "NO BGM";
        const float textWidth = ctx.renderer != nullptr
            ? ctx.renderer->measureText(titleText, scale).width
            : viewportWidth;
        titleScroll_.advance(ctx.deltaSeconds, textWidth, viewportWidth);
    }

    if (seekingProgress_) {
        if (!ctx.input->pointer.valid || !ctx.input->pointer.leftDown) {
            seekingProgress_ = false;
        } else if (ctx.musicPlayer != nullptr && snapshot_.hasTrack) {
            ctx.musicPlayer->seekNormalized(progressAtPoint({ctx.input->pointer.x, ctx.input->pointer.y}, playerLayout_.progress));
            hoveredTransport_ = CxBgmPlayerHotspot::Progress;
            return CxUpdateResult::Consumed;
        }
    }

    // Hovering a transport button moves the highlight, so it ticks the
    // selection tone exactly like the menu's keyboard navigation.
    setHoveredTransport(
        ctx,
        ctx.input->pointer.valid
            ? transportHit({ctx.input->pointer.x, ctx.input->pointer.y})
            : CxBgmPlayerHotspot::None);

    return CxUpdateResult::None;
}

void CxBgmPlayerWidget::setHoveredTransport(CxContext& ctx, CxBgmPlayerHotspot hotspot) {
    hoveredTransport_ = hotspot;
    // Only the four transport buttons are selectable targets. Progress (a
    // scrub area) and None (the pointer left the widget) both map to -1, so
    // moving onto either stays silent and still re-arms the edge for the next
    // button - None must not be passed through, because its enum value is 0,
    // which playCxUiHoverTick would treat as a real item and tick on leave.
    const bool selectable = hotspot != CxBgmPlayerHotspot::Progress
        && hotspot != CxBgmPlayerHotspot::None;
    playCxUiHoverTick(ctx, lastHoveredTransport_, selectable ? static_cast<int>(hotspot) : -1);
}

CxUpdateResult CxBgmPlayerWidget::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    refreshFromPlayer(ctx);

    const float density = CxResponsiveLayout::fromAspect(ctx.aspect).metrics().elementScale();
    if (bounds.halfWidth > 0.0f) {
        playerLayout_ = buildBgmPlayerLayout(bounds, density, snapshot_.canSkip);
    }

    if (!ctx.input->pointer.valid || ctx.musicPlayer == nullptr) {
        return CxUpdateResult::None;
    }

    if (ctx.input->pointer.leftReleased) {
        seekingProgress_ = false;
    }

    const d2::Vec2 point{ctx.input->pointer.x, ctx.input->pointer.y};
    const CxBgmPlayerHotspot hit = transportHit(point);
    setHoveredTransport(ctx, hit);
    if (hit == CxBgmPlayerHotspot::Progress && ctx.input->pointer.leftDown) {
        seekingProgress_ = true;
        ctx.musicPlayer->seekNormalized(progressAtPoint(point, playerLayout_.progress));
        return CxUpdateResult::Consumed;
    }
    if (hit == CxBgmPlayerHotspot::None || !pointerClicked(ctx.input->pointer)) {
        return CxUpdateResult::None;
    }

    switch (hit) {
    case CxBgmPlayerHotspot::Previous:
        if (snapshot_.canSkip) {
            ctx.musicPlayer->sendTransport(CxMusicPlayerTransport::Previous);
            playCxUi(ctx, CxFeedback::Move);
        }
        break;
    case CxBgmPlayerHotspot::PlayPause:
        ctx.musicPlayer->sendTransport(CxMusicPlayerTransport::TogglePlayPause);
        playCxUi(ctx, CxFeedback::Toggle);
        break;
    case CxBgmPlayerHotspot::Next:
        if (snapshot_.canSkip) {
            ctx.musicPlayer->sendTransport(CxMusicPlayerTransport::Next);
            playCxUi(ctx, CxFeedback::Move);
        }
        break;
    case CxBgmPlayerHotspot::Loop:
        ctx.musicPlayer->sendTransport(CxMusicPlayerTransport::ToggleLoop);
        playCxUi(ctx, CxFeedback::Toggle);
        break;
    case CxBgmPlayerHotspot::Progress:
        break;
    case CxBgmPlayerHotspot::None:
        break;
    }

    return CxUpdateResult::Consumed;
}

void CxBgmPlayerWidget::refreshFromPlayer(CxContext& ctx) {
    if (ctx.musicPlayer == nullptr) {
        snapshot_ = {};
        return;
    }

    const CxMusicPlayerSnapshot latest = ctx.musicPlayer->snapshot();
    if (latest.title != snapshot_.title || latest.trackIndex != snapshot_.trackIndex) {
        titleScroll_.reset();
    }
    snapshot_ = latest;
}

void CxBgmPlayerWidget::render(const RenderContext& ctx) const {
    if (bounds().halfWidth <= 0.0f || bounds().halfHeight <= 0.0f) {
        return;
    }

    const CxBgmPlayerLayout layout = playerLayout_.row.halfWidth > 0.0f
        ? playerLayout_
        : buildBgmPlayerLayout(bounds(), ctx.layout.metrics().elementScale(), snapshot_.canSkip);

    drawCxBgmPlayer(
        ctx,
        layout,
        snapshot_,
        hoveredTransport_,
        titleScroll_.offset,
        framebufferWidth_,
        framebufferHeight_);
}

CxBgmPlayerHotspot CxBgmPlayerWidget::transportHit(d2::Vec2 point) const {
    if (playerLayout_.transport.halfWidth <= 0.0f) {
        return CxBgmPlayerHotspot::None;
    }

    if (snapshot_.canSkip && pointInRect(point, playerLayout_.previous)) {
        return CxBgmPlayerHotspot::Previous;
    }
    if (snapshot_.hasTrack && pointInRect(point, playerLayout_.transport)) {
        return CxBgmPlayerHotspot::PlayPause;
    }
    if (snapshot_.canSkip && pointInRect(point, playerLayout_.next)) {
        return CxBgmPlayerHotspot::Next;
    }
    if (snapshot_.trackCount > 0 && pointInRect(point, playerLayout_.loop)) {
        return CxBgmPlayerHotspot::Loop;
    }
    if (snapshot_.hasTrack && pointInRect(point, playerLayout_.progressHitArea)) {
        return CxBgmPlayerHotspot::Progress;
    }
    return CxBgmPlayerHotspot::None;
}

bool CxBgmPlayerWidget::hitTest(d2::Vec2 point) const {
    return transportHit(point) != CxBgmPlayerHotspot::None;
}

} // namespace uniscope::complexui
