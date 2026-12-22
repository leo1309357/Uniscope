/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxEffectorHost.h"

#include <algorithm>

namespace uniscope::complexui {

void CxEffectorHost::addEffector(std::unique_ptr<CxEffector> effector) {
    if (effector != nullptr) {
        effectors_.push_back(std::move(effector));
    }
}

void CxEffectorHost::updateEffectors(CxEffectContext& ctx) {
    for (const std::unique_ptr<CxEffector>& effector : effectors_) {
        if (effector != nullptr) {
            effector->update(ctx);
        }
    }
    clearCompletedEffectors();
}

void CxEffectorHost::applyEffectors(const CxEffectContext& ctx, CxRenderTransform& transform) const {
    for (const std::unique_ptr<CxEffector>& effector : effectors_) {
        if (effector != nullptr) {
            effector->applyRender(ctx, transform);
        }
    }
}

void CxEffectorHost::clearCompletedEffectors() {
    effectors_.erase(
        std::remove_if(
            effectors_.begin(),
            effectors_.end(),
            [](const std::unique_ptr<CxEffector>& effector) {
                return effector == nullptr || effector->isComplete();
            }),
        effectors_.end());
}

} // namespace uniscope::complexui
