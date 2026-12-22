/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxHitTestTree.h"

#include "../containers/CxContainer.h"

#include <algorithm>
#include <vector>

namespace uniscope::complexui {

namespace {

// Front-to-back child order comparator, matching sortComponentsForHitTest
// but usable on a subrange of the shared scratch buffer.
bool hitTestBefore(const CxComponent* a, const CxComponent* b) {
    if (a->layer() != b->layer()) {
        return a->layer() > b->layer();
    }
    return a > b;
}

CxComponent* findInComponent(
    CxComponent& component,
    d2::Vec2 point,
    CxClipRegion& clipRegion,
    std::vector<CxComponent*>& scratch) {
    if (!clipRegion.isVisible(component.bounds()) || !component.hitTest(point)) {
        return nullptr;
    }

    if (component.isContainer()) {
        auto* container = static_cast<CxContainer*>(&component);
        // Collect into our slice of the shared scratch buffer instead of a
        // per-container heap vector; capacity persists across frames.
        const std::size_t base = scratch.size();
        for (const std::unique_ptr<CxComponent>& child : container->children()) {
            if (child != nullptr && child->layer() >= 0) {
                scratch.push_back(child.get());
            }
        }
        std::sort(scratch.begin() + static_cast<std::ptrdiff_t>(base), scratch.end(), hitTestBefore);
        CxComponent* hit = nullptr;
        for (std::size_t index = base; index < scratch.size(); ++index) {
            if (CxComponent* childHit = findInComponent(*scratch[index], point, clipRegion, scratch)) {
                hit = childHit;
                break;
            }
        }
        scratch.resize(base);
        if (hit != nullptr) {
            return hit;
        }
    }
    return &component;
}

} // namespace

CxComponent* CxHitTestTree::findTopmost(CxComponent& root, d2::Vec2 point, CxClipRegion& clipRegion) const {
    if (!clipRegion.containsPoint(point)) {
        return nullptr;
    }
    thread_local std::vector<CxComponent*> scratch;
    scratch.clear();
    return findInComponent(root, point, clipRegion, scratch);
}

} // namespace uniscope::complexui
