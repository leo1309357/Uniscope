/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_ARCHIVE_TOGGLE_ROW_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_ARCHIVE_TOGGLE_ROW_H

#include "../CxComponent.h"

#include <functional>
#include <string>

namespace uniscope::complexui {

// A menu row whose right-hand end is a checkbox.
//
// The standalone CxCheckbox draws its own box on the left of its own bounds,
// which is the shape a settings field wants. A row inside a menu list wants
// the opposite: the label where every other row's label is, and the box at the
// far end where the row's state reads at a glance. This is that.
//
// The state lives in the row, and the owner hears about a change through the
// callback - the same contract CxCheckbox uses. The row does not decide what
// the state means; it only knows whether it is on.
class CxArchiveToggleRow final : public CxComponent {
public:
    CxArchiveToggleRow(std::string label, bool checked);

    void setChecked(bool checked);
    bool checked() const { return checked_; }
    // Called with the new state whenever the player flips the box.
    void setOnChange(std::function<void(bool)> onChange);

    void setSelected(bool selected);
    bool selected() const { return selected_; }
    void setRowHighlighted(bool highlighted) override { setSelected(highlighted); }
    bool isNavigable() const override { return true; }

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    void flip(CxContext& ctx);

    std::string label_;
    bool checked_ = false;
    bool selected_ = false;
    std::function<void(bool)> onChange_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
