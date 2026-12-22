/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_CONTAINER_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_CONTAINER_H

#include "../CxComponent.h"

#include <vector>

namespace uniscope::complexui {

class CxContainer : public CxComponent {
public:
    void addChild(std::unique_ptr<CxComponent> child);
    const std::vector<std::unique_ptr<CxComponent>>& children() const { return children_; }
    bool isContainer() const override { return true; }

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;
    CxUpdateResult update(CxContext& ctx) override;
    void reset() override;
    std::optional<CxAction> consumeAction() override;

protected:
    std::vector<std::unique_ptr<CxComponent>> children_;
    std::vector<LayoutRect> childBounds_;

    // Paint-order cache: layers only change on show/hide transitions, so
    // re-sorting every render is pure overhead. The fingerprint (insertion
    // order + per-slot layer) is rechecked per render, which also catches
    // external setLayer() calls no notification could observe.
    mutable std::vector<CxComponent*> paintSorted_;
    mutable std::vector<int> paintLayers_;
    mutable bool paintOrderDirty_ = true;
    void refreshPaintOrder() const;

    // Steady-state scratch: measure()/layout() run per frame in menus, and
    // clear() keeps capacity, so these allocate at most on growth.
    mutable std::vector<CxMeasureResult> measureScratch_;
    mutable std::vector<CxConstraints> measureConstraints_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
