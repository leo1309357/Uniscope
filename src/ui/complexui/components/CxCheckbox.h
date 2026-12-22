/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_CHECKBOX_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_CHECKBOX_H

#include "../CxComponent.h"

#include <functional>
#include <string>

namespace uniscope::complexui {

// Draws the checkbox well: an acrylic panel with a small square sunk into it,
// lit with the theme colour when it is on.
//
// Shared with CxArchiveToggleRow, which draws the same box at the far end of
// a menu row. One drawing function means the box in a row and the box in a
// settings field cannot drift apart visually.
void drawCxCheckboxBox(
    const RenderContext& ctx,
    float centerX,
    float centerY,
    bool checked,
    float boxSize);

class CxCheckbox final : public CxCollisionComponent {
public:
    CxCheckbox(std::string label, bool checked = false);

    void setChecked(bool checked);
    bool checked() const { return checked_; }
    void setOnChange(std::function<void(bool)> onChange);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    std::string label_;
    bool checked_ = false;
    std::function<void(bool)> onChange_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
