#include "CxChangelogPanel.h"
#include "../../../gfx/Renderer2D.h"

#include "../draw/CxPanelDraw.h"
#include "../layout/CxResponsiveLayout.h"
#include "../text/CxRichText.h"
#include "../text/CxText.h"
#include "../text/CxTextWrap.h"

#include <algorithm>

namespace uniscope::complexui {

const char* cxDefaultChangelogHeading() {
    // Static: the spec's heading is a std::string, and a temporary's buffer
    // would be dangling by the time the caller read it.
    static const std::string heading = CxChangelogPanelSpec{}.heading;
    return heading.c_str();
}

namespace {

// Same column as the BGM player: identical width/gap/inset constants so the
// two always line up, panel-anchored like CxBgmPlayerWidget::defaultBounds.
constexpr float kPreferredWidth = 0.205f;
constexpr float kPanelGap = 0.055f;
constexpr float kScreenInset = 0.055f;
// Gap between the player bottom and this panel's top; inner padding; below
// this half-height the panel hides instead of squeezing.
constexpr float kPlayerGap = 0.045f;
constexpr float kPadY = 0.030f;
constexpr float kMinHalfHeight = 0.10f;
constexpr float kVersionScale = 0.014f;
constexpr float kHeadingScale = 0.012f;
constexpr float kLineScale = 0.006f;
constexpr float kVersionGap = 0.020f;
constexpr float kHeadingGap = 0.015f;
constexpr float kLinePitch = 1.4f;

float headerHeight(const CxChangelogPanelSpec& spec, float uiScale) {
    // The version row is optional: a panel without a label does not reserve
    // the space for it.
    float height = 0.0f;
    if (!spec.versionLabel.empty()) {
        height += estimateTextHeight(kVersionScale * uiScale) + kVersionGap;
    }
    height += estimateTextHeight(kHeadingScale * uiScale) + kHeadingGap;
    return height;
}

float contentHeight(const CxChangelogPanelSpec& spec, float uiScale) {
    return headerHeight(spec, uiScale)
        + static_cast<float>(spec.lines.size()) * cxLegacyLineHeight(kLineScale * uiScale) * kLinePitch;
}

} // namespace

CxChangelogPanel::CxChangelogPanel(CxChangelogPanelSpec spec)
    : spec_(std::move(spec)) {}

LayoutRect CxChangelogPanel::defaultBounds(
    const LayoutContext& ctx, const LayoutRect& panel, const LayoutRect& bgmBounds) const {
    const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(ctx.aspect);
    const float density = layout.metrics().elementScale();
    const float halfWidth = kPreferredWidth * density;
    const LayoutRect hidden{0.0f, 0.0f, 0.0f, 0.0f};

    const float panelRight = panel.centerX + panel.halfWidth;
    const float panelBottom = panel.centerY - panel.halfHeight;
    const bool bgmPlaced = bgmBounds.halfWidth > 0.0f && bgmBounds.halfHeight > 0.0f;
    // Narrow screens push the player back inside the main panel; the side
    // column is gone with it, so hide instead of overlapping the plaque.
    if (bgmPlaced && bgmBounds.centerX - bgmBounds.halfWidth < panelRight - 0.001f) {
        return hidden;
    }
    const float centerX = bgmPlaced ? bgmBounds.centerX : panelRight + kPanelGap + halfWidth;
    if (centerX + halfWidth > ctx.aspect - kScreenInset) {
        return hidden;
    }

    const float panelTop = panel.centerY + panel.halfHeight;
    const float top = bgmPlaced
        ? bgmBounds.centerY - bgmBounds.halfHeight - kPlayerGap * density
        : panelTop - 0.028f * density;
    const float availHalf = (top - panelBottom) * 0.5f;
    if (availHalf < kMinHalfHeight) {
        return hidden;
    }
    // Full height: top pinned under the player, bottom flush with the main
    // panel bottom. Short content leaves airy glass below the entries.
    return {centerX, panelBottom + availHalf, halfWidth, availHalf};
}

CxMeasureResult CxChangelogPanel::measure(const MeasureContext& ctx) const {
    // Natural height without wrapping: MeasureContext carries no renderer, so
    // real glyph advances are unavailable here. render() re-wraps the entries
    // against the actual inner width, which only ever adds lines; the panel is
    // anchored through layoutForPanel() and does not rely on this estimate.
    const float density = CxResponsiveLayout::fromAspect(ctx.aspect).metrics().elementScale();
    const float uiScale = CxResponsiveLayout::fromAspect(ctx.aspect).metrics().uiScale;
    return {kPreferredWidth * density * 2.0f, contentHeight(spec_, uiScale)};
}

void CxChangelogPanel::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    setBounds(bounds);
    resetCollisionBounds(bounds);
}

void CxChangelogPanel::layoutForPanel(
    const LayoutContext& ctx, const LayoutRect& panel, const LayoutRect& bgmBounds) {
    layout(ctx, defaultBounds(ctx, panel, bgmBounds));
}

void CxChangelogPanel::render(const RenderContext& ctx) const {
    if (bounds().halfWidth <= 0.0f || bounds().halfHeight <= 0.0f) {
        return;
    }
    drawCxTranslucentPanel(
        ctx.renderer,
        ctx.aspect,
        ctx.theme,
        bounds(),
        0.58f,
        ctx.framebufferWidth,
        ctx.framebufferHeight);

    const float density = ctx.layout.metrics().elementScale();
    const float uiScale = ctx.layout.metrics().uiScale;
    const float maxWidth = std::max(0.01f, bounds().halfWidth * 2.0f - 0.03f * density);
    const float anchorX = bounds().centerX;

    // Body entries wrap to the inner width (CJK-aware, long words hard-split
    // by codepoint) instead of dragging the whole panel's font size down.
    // Wrapping is done once at the preferred scale: a line that fits at that
    // scale also fits after the uniform vertical shrink below, so the wrapped
    // result stays valid at the final drawing size.
    //
    // The wrapped lines are copied out of the wrap cache on purpose: the cache
    // is a small ring, and a two-pass (count, then draw) walk over more entries
    // than the ring holds would evict its own earlier results.
    std::vector<std::string> bodyLines;
    for (const std::string& line : spec_.lines) {
        if (line.empty()) {
            bodyLines.emplace_back();  // blank spacer entry keeps its pitch
            continue;
        }
        const std::vector<std::string>& wrapped =
            cachedWrapTextLines(ctx.renderer, line, kLineScale * uiScale, maxWidth);
        bodyLines.insert(bodyLines.end(), wrapped.begin(), wrapped.end());
    }

    // Unified shrink-to-fit: one scale for every row so nothing is ever cut
    // and rows never disagree in size. Vertical only for the body (it wraps
    // instead of squeezing); the version label and heading are single rows
    // and still shrink horizontally to fit.
    float shrink = 1.0f;
    const float innerH =
        bounds().halfHeight * 2.0f - kPadY * density * 2.0f;
    const float naturalH = headerHeight(spec_, uiScale)
        + static_cast<float>(bodyLines.size()) * cxLegacyLineHeight(kLineScale * uiScale) * kLinePitch;
    if (naturalH > 0.0f && innerH < naturalH) {
        shrink = innerH / naturalH;
    }
    const auto fitRow = [&](const std::string& text, float preferred) {
        if (text.empty() || preferred <= 0.0f) {
            return;
        }
        const CachedFit fit = cachedFitText(ctx.renderer, text, preferred, maxWidth);
        if (fit.scale < preferred && fit.scale > 0.0f) {
            shrink = std::min(shrink, fit.scale / preferred);
        }
    };
    fitRow(spec_.versionLabel, kVersionScale * uiScale);
    fitRow(spec_.heading, kHeadingScale * uiScale);
    shrink = std::clamp(shrink, 0.0f, 1.0f);

    const float versionScale = kVersionScale * uiScale * shrink;
    const float headingScale = kHeadingScale * uiScale * shrink;
    const float lineScale = kLineScale * uiScale * shrink;
    const float versionGap = kVersionGap * shrink;
    const float headingGap = kHeadingGap * shrink;
    const float pitch = cxLegacyLineHeight(lineScale) * kLinePitch;

    float cursorTop = bounds().centerY + bounds().halfHeight - kPadY * density;
    if (!spec_.versionLabel.empty()) {
        const float versionH = estimateTextHeight(versionScale);
        drawCxTextInWidth(
            ctx,
            spec_.versionLabel,
            anchorX,
            cursorTop - versionH * 0.5f,
            versionScale,
            maxWidth,
            d2::TextAlign::Center,
            ctx.theme.accent);
        cursorTop -= versionH + versionGap;
    }

    if (!spec_.heading.empty()) {
        const float headH = estimateTextHeight(headingScale);
        drawCxTextInWidth(
            ctx,
            spec_.heading,
            anchorX,
            cursorTop - headH * 0.5f,
            headingScale,
            maxWidth,
            d2::TextAlign::Center,
            ctx.theme.textPrimary);
        cursorTop -= headH + headingGap;
    }

    const float bottom = bounds().centerY - bounds().halfHeight + kPadY * density;
    // Wrapped body reads as a list, so it is left-aligned on the inner text
    // column; the version label and heading above stay centered.
    const float bodyX = bounds().centerX - maxWidth * 0.5f;
    for (const std::string& line : bodyLines) {
        if (cursorTop - pitch < bottom) {
            break;  // safety net; the unified shrink above should prevent this
        }
        if (!line.empty()) {
            drawCxTextInWidth(
                ctx,
                line,
                bodyX,
                cursorTop - pitch * 0.5f,
                lineScale,
                maxWidth,
                d2::TextAlign::Left,
                ctx.theme.textDim);
        }
        cursorTop -= pitch;
    }
}

bool CxChangelogPanel::hitTest(d2::Vec2 point) const {
    (void)point;
    return false;
}

} // namespace uniscope::complexui
