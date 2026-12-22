/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_EFFECTORS_CX_EFFECTOR_H
#define UNISCOPE_COMPLEXUI_EFFECTORS_CX_EFFECTOR_H

namespace uniscope::complexui {

class CxComponent;
struct RenderContext;

struct CxEffectContext {
    float deltaSeconds = 0.0f;
    // Read-only views: effectors only read timing (and the render side never
    // mutates through here), so const refs keep const render paths
    // (notably buildRenderTransform) free of const_cast.
    const CxComponent& target;
    const RenderContext& render;
};

struct CxRenderTransform {
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float alpha = 1.0f;
};

class CxEffector {
public:
    virtual ~CxEffector() = default;
    virtual void onAttach(CxComponent& target) { (void)target; }
    virtual void update(CxEffectContext& ctx) = 0;
    // Render application never mutates the context - it only reads timing and
    // writes the transform - so this takes it const. Keeps const render paths
    // (notably buildRenderTransform) free of const_cast.
    virtual void applyRender(const CxEffectContext& ctx, CxRenderTransform& transform) const {
        (void)ctx;
        (void)transform;
    }
    virtual bool isComplete() const = 0;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
