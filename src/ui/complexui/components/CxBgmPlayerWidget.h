#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_BGM_PLAYER_WIDGET_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_BGM_PLAYER_WIDGET_H

#include "../draw/CxBgmPlayerDraw.h"
#include "../layout/CxResponsiveLayout.h"
#include "../text/CxScrollingText.h"
#include "../CxComponent.h"

namespace uniscope::complexui {

class CxBgmPlayerWidget final : public CxComponent {
public:
    static LayoutRect defaultBounds(const LayoutContext& ctx, const LayoutRect& panel);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void layoutForPanel(const LayoutContext& ctx, const LayoutRect& panel);
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;
    bool isNavigable() const override { return false; }
    bool hitTest(d2::Vec2 point) const override;


private:
    void refreshFromPlayer(CxContext& ctx);

    CxBgmPlayerHotspot transportHit(d2::Vec2 point) const;

    // Owns the hover tick bookkeeping: only the transport buttons are selectable
    // targets, so the progress scrub area stays silent while still resetting the
    // edge so the next button tick fires.
    void setHoveredTransport(CxContext& ctx, CxBgmPlayerHotspot hotspot);

    CxMusicPlayerSnapshot snapshot_{};
    CxBgmPlayerLayout playerLayout_{};
    CxScrollingTextAnimator titleScroll_{};
    CxBgmPlayerHotspot hoveredTransport_ = CxBgmPlayerHotspot::None;
    bool seekingProgress_ = false;
    int framebufferWidth_ = 0;
    int framebufferHeight_ = 0;
    // Transport hotspot hovered last frame, for the edge-triggered hover tick.
    int lastHoveredTransport_ = -1;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
