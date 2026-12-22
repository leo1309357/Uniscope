/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_SETTINGS_FIELD_ROW_H

#define UNISCOPE_COMPLEXUI_COMPONENTS_SETTINGS_FIELD_ROW_H



#include "../CxComponent.h"

#include "CxDropdown.h"



#include "../CxSettings.h"



#include <memory>



namespace uniscope::complexui {



class CxSettingsFieldRow final : public CxComponent {

public:

    explicit CxSettingsFieldRow(int field);



    bool selectable() const { return true; }

    void render(const RenderContext& ctx) const override;

    CxMeasureResult measure(const MeasureContext& ctx) const override;

    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;

    CxUpdateResult update(CxContext& ctx) override;

    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;
    bool interceptRowInput(CxContext& ctx) override;



    void setSelected(bool selected);

    bool selected() const { return selected_; }

    void setRowHighlighted(bool highlighted) override { setSelected(highlighted); }
    void collapseRowDropdown() override { collapseDropdown(); }
    bool hasExpandedRowDropdown() const override { return hasExpandedDropdown(); }
    LayoutRect rowDropdownInteractionBounds() const override { return dropdownInteractionBounds(); }
    void renderRowDropdownOverlay(const RenderContext& ctx) const override { renderDropdownOverlay(ctx); }



    bool hasExpandedDropdown() const;

    LayoutRect dropdownInteractionBounds() const;

    void collapseDropdown();

    void dismissDropdown(CxContext& ctx);

    void renderDropdownOverlay(const RenderContext& ctx) const;



private:

    bool usesDropdown(const ICxSettings* settings) const;

    void ensureDropdown(CxContext& ctx);

    bool shouldProcessDropdownInput(const CxContext& ctx) const;

    void renderSliderRow(const RenderContext& ctx) const;

    void apply(CxContext& context, int direction);
    bool hasSlider(const CxContext& ctx) const;
    LayoutRect sliderInteractionBounds() const;
    float sliderValueAtPointer(float pointerX) const;
    CxUpdateResult applySliderValue(CxContext& context, float value, bool playSound);
    CxUpdateResult updateSliderPointer(CxContext& ctx, bool allowStart);



    int field_;

    std::unique_ptr<CxDropdown> dropdown_;

    bool selected_ = false;
    bool sliderDragActive_ = false;

};



} // namespace uniscope::complexui




// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif

