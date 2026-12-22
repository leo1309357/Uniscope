/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_EFFECTORS_CX_EFFECTOR_HOST_H
#define UNISCOPE_COMPLEXUI_EFFECTORS_CX_EFFECTOR_HOST_H

#include "CxEffector.h"

#include <memory>
#include <vector>

namespace uniscope::complexui {

class CxEffectorHost {
public:
    void addEffector(std::unique_ptr<CxEffector> effector);
    void updateEffectors(CxEffectContext& ctx);
    void applyEffectors(const CxEffectContext& ctx, CxRenderTransform& transform) const;
    void clearCompletedEffectors();
    bool hasActiveEffectors() const { return !effectors_.empty(); }

private:
    std::vector<std::unique_ptr<CxEffector>> effectors_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
