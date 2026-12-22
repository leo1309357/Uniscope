/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_COMPONENT_H
#define UNISCOPE_COMPLEXUI_CX_COMPONENT_H

#include "CxAction.h"
#include "CxContext.h"
#include "CxTypes.h"
#include "effectors/CxEffectorHost.h"
#include "layout/CxConstraints.h"
#include "collision/CxCollisionShape.h"

#include <memory>
#include <optional>
#include <vector>

namespace uniscope::complexui {

class CxComponent {
public:
    // Out of line: the destructor notifies every live CxFocusManager that a
    // component focused on this one must drop it, so no manager is left
    // holding a freed pointer.
    virtual ~CxComponent();

    virtual CxMeasureResult measure(const MeasureContext& ctx) const;
    virtual void layout(const LayoutContext& ctx, const LayoutRect& bounds);
    virtual void render(const RenderContext& ctx) const = 0;
    virtual CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds);
    virtual CxUpdateResult update(CxContext& ctx);
    virtual void reset();
    virtual std::optional<CxAction> consumeAction();
    virtual bool isNavigable() const { return true; }
    virtual int layer() const { return layer_; }
    virtual void setLayer(int layer) { layer_ = layer; }

    virtual void setRowHighlighted(bool highlighted) { (void)highlighted; }
    virtual void collapseRowDropdown() {}
    virtual bool hasExpandedRowDropdown() const { return false; }
    virtual LayoutRect rowDropdownInteractionBounds() const { return {}; }
    virtual void renderRowDropdownOverlay(const RenderContext& ctx) const { (void)ctx; }
    virtual bool interceptRowInput(CxContext& ctx);

    LayoutRect bounds() const { return bounds_; }
    const CxConstraints& constraints() const { return constraints_; }
    void setConstraints(CxConstraints constraints) { constraints_ = constraints; }

    // Tip text: the floating bubble shown when this component is under the
    // pointer or holds the keyboard focus. Empty means the component has no
    // tip. Every component can carry one - the mechanism lives here so a
    // widget does not have to reimplement the plumbing, and the host decides
    // WHICH components report it (hover is a pointer question; focus belongs
    // to whoever owns the selection).
    void setTip(std::string tip) { tip_ = std::move(tip); }
    const std::string& tip() const { return tip_; }

    // Report this component as the tip target for the current frame.
    // `focused` marks it as the keyboard-selected one, so the bubble can
    // follow the selection instead of the pointer. A component with no tip
    // reports nothing and lets the other target stand.
    void reportTip(CxContext& ctx, bool focused) const;

    CxEffectorHost& effectors() { return effectors_; }
    const CxEffectorHost& effectors() const { return effectors_; }

    virtual bool hitTest(d2::Vec2 point) const;
    // Type query for the hit-test walk. A virtual beats dynamic_cast: no RTTI
    // lookup per visited node.
    virtual bool isContainer() const { return false; }
    void setCollisionShape(std::unique_ptr<CxCollisionShape> shape);

protected:
    void postAction(CxAction action);
    void setBounds(const LayoutRect& bounds) { bounds_ = bounds; }
    // Refresh the collision shape for new bounds, reusing the existing AABB
    // in place. Per-frame layout() calls otherwise allocate a shape per
    // component per frame.
    void resetCollisionBounds(const LayoutRect& bounds);
    CxRenderTransform buildRenderTransform(const RenderContext& ctx) const;

    LayoutRect bounds_{};
    CxConstraints constraints_{};
    CxEffectorHost effectors_;
    std::unique_ptr<CxCollisionShape> collisionShape_;
    std::string tip_;
    int layer_ = 0;

private:
    std::optional<CxAction> pendingAction_;
};

class CxCollisionComponent : public CxComponent {
public:
    bool hitTest(d2::Vec2 point) const override;
};

void runCxLayout(CxComponent& root, float aspect, const LayoutRect& rootBounds);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
