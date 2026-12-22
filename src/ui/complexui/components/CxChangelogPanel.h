#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_CHANGELOG_PANEL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_CHANGELOG_PANEL_H

#include "../CxComponent.h"

#include <string>
#include <vector>

namespace uniscope::complexui {

struct CxChangelogPanelSpec {
    // The version label the panel prints above the entries. Empty by default:
    // the library does not know the game's version, and a hard-coded copy here
    // is a number that goes stale the moment the game is bumped. The owner
    // passes it in (the game reads it from its version control class).
    std::string versionLabel;
    std::string heading = "更新日志";
    std::vector<std::string> lines;
};

// The panel's default heading.
//
// It is Chinese, so the font atlas has to cover it: a panel used without a
// spec draws this. The font is baked for the characters the content uses, so
// a built-in string has to be handed to that bake - see the game's
// collectBuiltInTexts().
const char* cxDefaultChangelogHeading();

// Vertical side panel for the main menu: version label plus changelog lines
// on a glass backing. Self-contained (draws its own background, theme colors
// resolved at render), non-interactive chrome.
//
// Anchoring (see defaultBounds): same column as the BGM player, top edge
// below the player with a gap, bottom edge flush with the main panel bottom.
// Collapses to zero bounds when the column does not fit outside the panel
// (narrow screens where the player itself falls back inside).
class CxChangelogPanel final : public CxComponent {
public:
    explicit CxChangelogPanel(CxChangelogPanelSpec spec);

    LayoutRect defaultBounds(
        const LayoutContext& ctx,
        const LayoutRect& panel,
        const LayoutRect& bgmBounds) const;

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void layoutForPanel(
        const LayoutContext& ctx,
        const LayoutRect& panel,
        const LayoutRect& bgmBounds);
    void render(const RenderContext& ctx) const override;
    bool isNavigable() const override { return false; }
    bool hitTest(d2::Vec2 point) const override;

private:
    CxChangelogPanelSpec spec_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
