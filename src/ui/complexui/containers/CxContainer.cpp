/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxContainer.h"
#include "../../../gfx/Renderer2D.h"

#include "../CxComponentUtil.h"
#include "../collision/CxClipRegion.h"
#include "../collision/CxHitTestTree.h"
#include "../layout/CxLayoutEngine.h"

#include <algorithm>
#include <limits>

namespace uniscope::complexui {

namespace {

// Fingerprint slot for an empty child position; never a real layer.
constexpr int kNullPaintLayer = std::numeric_limits<int>::min();

} // namespace

void CxContainer::addChild(std::unique_ptr<CxComponent> child) {
    if (child != nullptr) {
        children_.push_back(std::move(child));
        paintOrderDirty_ = true;
    }
}

CxMeasureResult CxContainer::measure(const MeasureContext& ctx) const {
    measureScratch_.clear();
    measureConstraints_.clear();
    measureScratch_.reserve(children_.size());
    measureConstraints_.reserve(children_.size());
    for (const std::unique_ptr<CxComponent>& child : children_) {
        if (child != nullptr) {
            measureScratch_.push_back(child->measure(ctx));
            measureConstraints_.push_back(child->constraints());
        }
    }
    return measureStack(
        constraints(),
        measureScratch_.data(),
        static_cast<int>(measureScratch_.size()),
        measureConstraints_.data());
}

void CxContainer::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);

    measureScratch_.clear();
    measureConstraints_.clear();
    measureScratch_.reserve(children_.size());
    measureConstraints_.reserve(children_.size());
    // Only non-null children are measured, so the layout stack's slots are
    // indexed by position in the compact active list; keep the mapping back to
    // the child index so bounds stay aligned with their child.
    std::vector<std::size_t> activeChildren;
    activeChildren.reserve(children_.size());
    for (std::size_t i = 0; i < children_.size(); ++i) {
        const std::unique_ptr<CxComponent>& child = children_[i];
        if (child != nullptr) {
            MeasureContext childMeasure{ctx.aspect, bounds.halfWidth * 2.0f, bounds.halfHeight * 2.0f, ctx.densityScale};
            measureScratch_.push_back(child->measure(childMeasure));
            measureConstraints_.push_back(child->constraints());
            activeChildren.push_back(i);
        }
    }

    childBounds_.assign(children_.size(), LayoutRect{});
    std::vector<LayoutRect> activeBounds(activeChildren.size());
    layoutStack(
        bounds,
        constraints(),
        measureScratch_.data(),
        activeBounds.data(),
        static_cast<int>(activeBounds.size()),
        measureConstraints_.data());

    for (std::size_t slot = 0; slot < activeChildren.size(); ++slot) {
        const std::size_t index = activeChildren[slot];
        childBounds_[index] = activeBounds[slot];
        children_[index]->layout(ctx, childBounds_[index]);
    }
}

void CxContainer::refreshPaintOrder() const {
    // Fast path: same children in the same slots with the same layers.
    // The per-slot check also catches external setLayer() calls, which have
    // no notification channel into the container.
    if (!paintOrderDirty_ && paintLayers_.size() == children_.size()) {
        bool unchanged = true;
        for (std::size_t index = 0; index < children_.size(); ++index) {
            const std::unique_ptr<CxComponent>& child = children_[index];
            const int layer = child != nullptr ? child->layer() : kNullPaintLayer;
            if (layer != paintLayers_[index]) {
                unchanged = false;
                break;
            }
        }
        if (unchanged) {
            return;
        }
    }
    paintSorted_.clear();
    paintLayers_.clear();
    paintSorted_.reserve(children_.size());
    paintLayers_.reserve(children_.size());
    for (const std::unique_ptr<CxComponent>& child : children_) {
        paintLayers_.push_back(child != nullptr ? child->layer() : kNullPaintLayer);
        if (child != nullptr) {
            paintSorted_.push_back(child.get());
        }
    }
    sortComponentsForPaint(paintSorted_);
    paintOrderDirty_ = false;
}

void CxContainer::render(const RenderContext& ctx) const {
    refreshPaintOrder();
    for (CxComponent* child : paintSorted_) {
        if (child->layer() < 0) {
            continue;
        }
        child->render(ctx);
    }
}

CxUpdateResult CxContainer::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)bounds;
    if (!ctx.input->pointer.valid) {
        return CxUpdateResult::None;
    }

    CxClipRegion clipRegion;
    clipRegion.push(bounds_);
    CxHitTestTree hitTree;
    CxComponent* target = hitTree.findTopmost(
        *this,
        {ctx.input->pointer.x, ctx.input->pointer.y},
        clipRegion);
    if (target == nullptr || target == this) {
        return CxUpdateResult::None;
    }
    return target->updatePointer(ctx, target->bounds());
}

CxUpdateResult CxContainer::update(CxContext& ctx) {
    bool routedPointer = false;
    // One hit-test walk per frame: an ancestor that already routed the pointer
    // sets suppressPointerUpdate, so nested containers must not walk again -
    // re-walking would re-deliver updatePointer to the same target.
    if (ctx.input->pointer.valid && !ctx.suppressPointerUpdate) {
        CxClipRegion clipRegion;
        clipRegion.push(bounds_);
        CxHitTestTree hitTree;
        CxComponent* target = hitTree.findTopmost(
            *this,
            {ctx.input->pointer.x, ctx.input->pointer.y},
            clipRegion);
        if (target != nullptr && target != this) {
            routedPointer = true;
            const CxUpdateResult pointerResult = target->updatePointer(ctx, target->bounds());
            if (pointerResult != CxUpdateResult::None) {
                return pointerResult;
            }
        }
    }

    if (ctx.renderer != nullptr && effectors_.hasActiveEffectors()) {
        RenderContext renderCtx = makeRenderContext(*ctx.renderer, ctx.aspect, ctx.settings);
        CxEffectContext effectCtx{ctx.deltaSeconds, *this, renderCtx};
        effectors_.updateEffectors(effectCtx);
    }

    const bool priorSuppress = ctx.suppressPointerUpdate;
    if (routedPointer) {
        ctx.suppressPointerUpdate = true;
    }

    for (const std::unique_ptr<CxComponent>& child : children_) {
        if (child == nullptr) {
            continue;
        }
        const CxUpdateResult result = child->update(ctx);
        if (result != CxUpdateResult::None) {
            ctx.suppressPointerUpdate = priorSuppress;
            return result;
        }
    }

    ctx.suppressPointerUpdate = priorSuppress;
    return CxUpdateResult::None;
}

void CxContainer::reset() {
    for (const std::unique_ptr<CxComponent>& child : children_) {
        if (child != nullptr) {
            child->reset();
        }
    }
}

std::optional<CxAction> CxContainer::consumeAction() {
    for (const std::unique_ptr<CxComponent>& child : children_) {
        if (child == nullptr) {
            continue;
        }
        if (const std::optional<CxAction> action = child->consumeAction(); action.has_value()) {
            return action;
        }
    }
    return CxComponent::consumeAction();
}

} // namespace uniscope::complexui
