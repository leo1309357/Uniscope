/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxComponent.h"
#include "../../gfx/Renderer2D.h"

#include "input/CxFocusManager.h"
#include "input/CxPointer.h"
#include "input/CxTooltip.h"

namespace uniscope::complexui {

CxComponent::~CxComponent() {
    // A focused component can be destroyed before the manager that tracks it;
    // let every live manager forget the pointer instead of handing it back.
    CxFocusManager::forget(this);
}

CxMeasureResult CxComponent::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {};
}

void CxComponent::resetCollisionBounds(const LayoutRect& bounds) {
    if (collisionShape_ != nullptr && collisionShape_->tryResetBounds(bounds)) {
        return;
    }
    collisionShape_ = std::make_unique<CxAabbShape>(bounds);
}

void CxComponent::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    setBounds(bounds);
    resetCollisionBounds(bounds);
}

CxUpdateResult CxComponent::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    (void)bounds;
    return CxUpdateResult::None;
}

CxUpdateResult CxComponent::update(CxContext& ctx) {
    // The RenderContext exists only to feed effectors; idle components skip
    // the theme bake + responsive-layout recompute entirely.
    if (ctx.renderer != nullptr && effectors_.hasActiveEffectors()) {
        RenderContext renderCtx = makeRenderContext(*ctx.renderer, ctx.aspect, ctx.settings);
        CxEffectContext effectCtx{ctx.deltaSeconds, *this, renderCtx};
        effectors_.updateEffectors(effectCtx);
    }

    if (ctx.input->pointer.valid && !ctx.suppressPointerUpdate) {
        return updatePointer(ctx, bounds_);
    }
    return CxUpdateResult::None;
}

void CxComponent::reset() {}

std::optional<CxAction> CxComponent::consumeAction() {
    std::optional<CxAction> action = pendingAction_;
    pendingAction_.reset();
    return action;
}

bool CxComponent::interceptRowInput(CxContext& ctx) {
    (void)ctx;
    return false;
}

void CxComponent::postAction(CxAction action) {
    pendingAction_ = action;
}

bool CxComponent::hitTest(d2::Vec2 point) const {
    if (collisionShape_ != nullptr) {
        return collisionShape_->contains(point);
    }
    return layoutRectContains(bounds_, point);
}

void CxComponent::setCollisionShape(std::unique_ptr<CxCollisionShape> shape) {
    collisionShape_ = std::move(shape);
}

CxRenderTransform CxComponent::buildRenderTransform(const RenderContext& ctx) const {
    CxRenderTransform transform;
    // Idle components have no effectors to apply: return the identity
    // transform without touching the effector chain at all.
    if (!effectors_.hasActiveEffectors()) {
        return transform;
    }
    const CxEffectContext effectCtx{0.0f, *this, ctx};
    effectors_.applyEffectors(effectCtx, transform);
    return transform;
}

void CxComponent::reportTip(CxContext& ctx, bool focused) const {
    if (tip_.empty() || ctx.tooltip == nullptr) {
        return;
    }
    if (focused) {
        ctx.tooltip->setFocusTarget(tip_, bounds_);
    }
    else {
        ctx.tooltip->setHoverTarget(tip_, bounds_);
    }
}

bool CxCollisionComponent::hitTest(d2::Vec2 point) const {
    return CxComponent::hitTest(point);
}

void runCxLayout(CxComponent& root, float aspect, const LayoutRect& rootBounds) {
    MeasureContext measureCtx{aspect, rootBounds.halfWidth * 2.0f, rootBounds.halfHeight * 2.0f};
    (void)root.measure(measureCtx);
    LayoutContext layoutCtx{aspect};
    root.layout(layoutCtx, rootBounds);
}

} // namespace uniscope::complexui
