/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LOADING_CLOCK_LOADING_ANIMATION_H
#define UNISCOPE_COMPLEXUI_LOADING_CLOCK_LOADING_ANIMATION_H

namespace uniscope::complexui {

struct RenderContext;

class CxClockLoadingAnimation {
public:
    void update(float deltaSeconds, float targetProgress);
    void render(const RenderContext& ctx, float centerX, float centerY, float radius) const;

    float displayProgress() const { return displayProgress_; }

private:
    float elapsedTime_ = 0.0f;
    float displayProgress_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
