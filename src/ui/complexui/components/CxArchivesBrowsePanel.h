/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_ARCHIVES_BROWSE_PANEL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_ARCHIVES_BROWSE_PANEL_H

#include "../CxComponent.h"
#include "CxMenuListGroup.h"
#include "../CxArchive.h"

#include <vector>

namespace uniscope::complexui {

class CxArchivesBrowsePanel final : public CxComponent {
public:
    CxArchivesBrowsePanel();

    CxUpdateResult update(CxContext& context) override;
    void render(const RenderContext& ctx) const override;
    void reset() override;
    std::optional<CxAction> consumeAction() override;

    // Re-reads the list and puts the selection back on a row that exists.
    // Called after the list changed under the panel - an echo was deleted, or
    // one was copied - because the row the player was on may not be there any
    // more, and a selection pointing past the end of the list is a selection
    // on nothing.
    void refreshAfterListChange(CxContext& context);

    // Re-reads every label from the locale table (the language changed).
    void retranslate();

    // The summaries the shown rows were last built from. Observable for
    // tests: checks need to see what the list is *displaying*, because a
    // repository that answers to a rename is not the same thing as rows that
    // were rebuilt to show it.
    const std::vector<CxSaveSummary>& visibleSaves() const { return saves_; }
    void setPanelStyle(CxPanelStyle style) { listGroup_.setPanelStyle(style); }

private:
    void refresh(CxContext& context);
    void updateSelectionHeader(const CxContext& context);
    static std::string archiveCountText(int count);
    std::vector<std::unique_ptr<CxComponent>> buildRows() const;

    CxMenuListGroup listGroup_;
    std::vector<CxSaveSummary> saves_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
