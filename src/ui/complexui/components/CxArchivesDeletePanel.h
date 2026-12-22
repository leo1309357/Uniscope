/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_ARCHIVES_DELETE_PANEL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_ARCHIVES_DELETE_PANEL_H

#include "../CxComponent.h"
#include "CxMenuListGroup.h"
#include "../CxArchive.h"

#include <optional>

namespace uniscope::complexui {

class CxArchivesDeletePanel final : public CxComponent {
public:
    CxArchivesDeletePanel();

    void setSave(const CxSaveSummary& save);

    // Re-reads every label from the locale table (the language changed).
    void retranslate();
    void setPanelStyle(CxPanelStyle style) { listGroup_.setPanelStyle(style); }

    CxUpdateResult update(CxContext& context) override;
    void render(const RenderContext& ctx) const override;
    void reset() override;
    std::optional<CxAction> consumeAction() override;

    // What the confirmation is telling the player right now. A deletion that
    // could not take effect says so here instead of quietly going away.
    const std::string& warning() const { return listGroup_.warningLine(); }

private:
    void rebuildRows();

    CxMenuListGroup listGroup_;
    std::optional<CxSaveSummary> save_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
