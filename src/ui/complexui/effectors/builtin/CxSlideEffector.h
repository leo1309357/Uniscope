/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_EFFECTORS_BUILTIN_CX_SLIDE_EFFECTOR_H
#define UNISCOPE_COMPLEXUI_EFFECTORS_BUILTIN_CX_SLIDE_EFFECTOR_H

#include "../CxEffector.h"

namespace uniscope::complexui {

class CxSlideEffector final : public CxEffector {
public:
    CxSlideEffector(float duration, float fromX, float fromY, float toX = 0.0f, float toY = 0.0f);

    void update(CxEffectContext& ctx) override;
    void applyRender(const CxEffectContext& ctx, CxRenderTransform& transform) const override;
    bool isComplete() const override { return elapsed_ >= duration_; }

private:
    float duration_;
    float fromX_;
    float fromY_;
    float toX_;
    float toY_;
    float elapsed_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
