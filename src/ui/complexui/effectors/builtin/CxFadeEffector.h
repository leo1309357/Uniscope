/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_EFFECTORS_BUILTIN_CX_FADE_EFFECTOR_H
#define UNISCOPE_COMPLEXUI_EFFECTORS_BUILTIN_CX_FADE_EFFECTOR_H

#include "../CxEffector.h"

namespace uniscope::complexui {

class CxFadeEffector final : public CxEffector {
public:
    explicit CxFadeEffector(float duration, float fromAlpha = 0.0f, float toAlpha = 1.0f);

    void update(CxEffectContext& ctx) override;
    void applyRender(const CxEffectContext& ctx, CxRenderTransform& transform) const override;
    bool isComplete() const override { return elapsed_ >= duration_; }

private:
    float duration_;
    float fromAlpha_;
    float toAlpha_;
    float elapsed_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
