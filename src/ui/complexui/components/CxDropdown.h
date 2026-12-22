/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_DROPDOWN_H

#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_DROPDOWN_H



#include "../CxComponent.h"



#include <functional>

#include <string>

#include <vector>



namespace uniscope::complexui {



class CxDropdown final : public CxComponent {

public:

    using IndexProvider = std::function<int()>;

    using IndexConsumer = std::function<void(int index)>;



    CxDropdown(std::string label, std::vector<std::string> options, IndexProvider currentIndex = {}, IndexConsumer onSelect = {});



    void setIndexProvider(IndexProvider provider);

    void setOnSelect(IndexConsumer onSelect);

    void setOptions(std::vector<std::string> options);

    void setFocused(bool focused);



    bool expanded() const { return expanded_; }

    void collapse();

    void dismissOverlay(CxContext& ctx);

    bool capturesPointer(const PointerInput& pointer) const;

    LayoutRect interactionBounds() const;



    void render(const RenderContext& ctx) const override;

    void renderOverlay(const RenderContext& ctx) const;

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;

    CxUpdateResult update(CxContext& ctx) override;

    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

    void reset() override;



private:

    CxUpdateResult processInput(CxContext& ctx);

    CxUpdateResult processPointerInput(CxContext& ctx);

    CxUpdateResult processKeyboardInput(CxContext& ctx);



    int currentIndexValue() const;

    int previewIndexValue() const;

    int visibleOptionCount() const;

    void syncScrollOffset();

    LayoutRect popupPanelBounds() const;

    LayoutRect optionSlotBounds(int slot) const;

    LayoutRect overlayBounds() const;

    int optionAtPointer(const PointerInput& pointer) const;

    void applyIndex(int index, CxContext& ctx, bool playSound = true);

    void selectIndexImmediate(int index, CxContext& ctx);

    void advancePreview(CxContext& ctx, int delta, bool syncHoverToPreview);

    void advanceValue(CxContext& ctx, int delta);

    void confirmPreview(CxContext& ctx);

    void armPreviewNavigation(const CxContext& ctx);

    void clearPreviewNavigation();

    bool pointerMovedSincePreviewNav(const PointerInput& pointer) const;

    bool wheelActiveZone(const CxContext& ctx) const;

    bool highlighted() const;

    int optionsSize() const;



    std::string label_;

    std::vector<std::string> options_;

    IndexProvider currentIndex_;

    IndexConsumer onSelect_;

    bool expanded_ = false;

    bool focused_ = false;

    bool hovered_ = false;

    int previewIndex_ = 0;

    int hoverOption_ = -1;
    int scrollOffset_ = 0;
    bool previewNavArmed_ = false;
    float previewNavAnchorX_ = 0.0f;
    float previewNavAnchorY_ = 0.0f;
    float layoutAspect_ = 16.0f / 9.0f;
};



} // namespace uniscope::complexui




// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif

