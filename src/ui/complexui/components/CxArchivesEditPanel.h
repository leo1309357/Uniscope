/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_ARCHIVES_EDIT_PANEL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_ARCHIVES_EDIT_PANEL_H

#include "../CxComponent.h"
#include "CxArchiveNameRow.h"
#include "CxArchiveToggleRow.h"
#include "CxMenuListGroup.h"

#include <optional>
#include <string>

namespace uniscope::complexui {

// The edit menu for one echo.
//
// Opened by right-clicking an echo in the archive list. It is the place where
// an echo is renamed, where the developer console is switched on for it, and
// where it is copied or deleted.
//
// The rename happens inside the panel rather than in a second dialog: the
// name row turns into a field, the list freezes while the name is typed, and
// Enter puts the name down. A second screen for one word would be a screen
// too many.
//
// The typing is done by the row's text field, and the field hands the name
// over as an action (SubmitText / CancelText) - the same channel every other
// interactive thing in CxUI uses.
class CxArchivesEditPanel final : public CxComponent {
public:
    CxArchivesEditPanel();

    // The echo being edited. The panel keeps its own copy so it can show the
    // name as it is edited and reflect a toggle that was applied.
    void setSave(const CxSaveSummary& save);
    void reset();

    // The plaque the panel is drawn on. Forwarded to the list inside it, so
    // the edit menu looks like the screen it sits on.
    void setPanelStyle(CxPanelStyle style) { listGroup_.setPanelStyle(style); }

    // Re-reads every label from the locale table (the language changed).
    void retranslate();

    CxUpdateResult update(CxContext& context) override;
    void render(const RenderContext& ctx) const override;
    std::optional<CxAction> consumeAction() override;

private:
    // The rows, in the order they are shown.
    enum Row {
        NameRow = 0,
        ConsoleRow,
        DuplicateRow,
        DeleteRow,
        CancelRow,
        RowCount,
    };

    void rebuildRows();
    void beginRename();
    void commitRename(CxContext& context, const std::string& name);
    void cancelRename(CxContext& context);
    void applyFlag(CxContext& context, bool enabled);
    void duplicateEntry(CxContext& context);
    // The echo's index in the repository's list, resolved now rather than
    // remembered: a copy adds an echo to the list and shifts the others.
    int indexOfEditedEntry(CxContext& context) const;

    CxMenuListGroup listGroup_;
    CxArchiveNameRow* nameRow_ = nullptr;
    CxArchiveToggleRow* flagRow_ = nullptr;
    std::optional<CxSaveSummary> save_;
    bool renaming_ = false;
    // The console row flips itself and reports the state it landed on; the
    // write happens on the next line, where the repository is.
    std::optional<bool> pendingFlag_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
