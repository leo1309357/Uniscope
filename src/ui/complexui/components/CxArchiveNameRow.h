/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_ARCHIVE_NAME_ROW_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_ARCHIVE_NAME_ROW_H

#include "../CxComponent.h"
#include "CxTextField.h"

#include <string>

namespace uniscope::complexui {

// A menu row that shows a name and can be put into edit mode.
//
// The row does not read the keyboard itself: the value is a real text field
// (CxTextField) that the row owns, and the field is what turns keys into
// text. The panel that owns the row still freezes the list while the name is
// being typed - a list that moved its selection mid-word would take the
// field with it - but the typing itself goes through the field's action
// system, so "submit" and "cancel" arrive as actions like every other
// interactive thing in CxUI.
class CxArchiveNameRow final : public CxComponent {
public:
    CxArchiveNameRow(std::string label, std::string value);

    void setValue(std::string value);
    const std::string& value() const { return field_.value(); }

    // Editing mode: the value reads as a field and the caret appears.
    void setEditing(bool editing);
    bool editing() const { return editing_; }

    void setSelected(bool selected);
    bool selected() const { return selected_; }
    void setRowHighlighted(bool highlighted) override { setSelected(highlighted); }
    bool isNavigable() const override { return true; }

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    std::string label_;
    CxTextField field_;
    bool editing_ = false;
    bool selected_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
