/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxClockLoadingAnimation.h"

#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"
#include "../../../gfx/Renderer2D.h"
#include "../theme/CxTheme.h"
#include "../CxTypes.h"

#include <cmath>

namespace uniscope::complexui {

namespace {

constexpr float kSecondHandPeriodSeconds = 6.0f;
constexpr float kProgressLerpSpeed = 4.0f;
constexpr int kTickCount = 12;
constexpr int kHandSegmentCount = 8;

void drawHand(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float centerY,
    float angleRadians,
    float length,
    float halfThickness,
    float red,
    float green,
    float blue) {
    const float dx = std::cos(angleRadians);
    const float dy = std::sin(angleRadians);
    const float segmentLength = length / static_cast<float>(kHandSegmentCount);

    for (int segment = 1; segment <= kHandSegmentCount; ++segment) {
        const float t = static_cast<float>(segment) - 0.5f;
        const float px = centerX + dx * segmentLength * t;
        const float py = centerY + dy * segmentLength * t;
        renderer.drawRect(px, py, halfThickness, halfThickness, aspect, red, green, blue);
    }
}

Color lerpColor(const Color& from, const Color& to, float t) {
    const float clamped = d2::clamp01(t);
    return {
        from.r + (to.r - from.r) * clamped,
        from.g + (to.g - from.g) * clamped,
        from.b + (to.b - from.b) * clamped,
    };
}

} // namespace

void CxClockLoadingAnimation::update(float deltaSeconds, float targetProgress) {
    elapsedTime_ += deltaSeconds;
    const float clampedTarget = d2::clamp01(targetProgress);
    const float lerpFactor = 1.0f - std::exp(-kProgressLerpSpeed * deltaSeconds);
    displayProgress_ += (clampedTarget - displayProgress_) * lerpFactor;
}

void CxClockLoadingAnimation::render(const RenderContext& ctx, float centerX, float centerY, float radius) const {
    d2::Renderer2D& renderer = ctx.renderer;
    const float aspect = ctx.aspect;
    const Theme& theme = ctx.theme;

    const float tickInner = radius * 0.82f;
    const float tickOuter = radius * 0.96f;
    const float tickHalfThickness = radius * 0.012f;
    const int litTick = static_cast<int>(displayProgress_ * static_cast<float>(kTickCount)) % kTickCount;
    const float pulse = 0.5f + 0.5f * std::sin(elapsedTime_ * 6.0f);

    for (int tick = 0; tick < kTickCount; ++tick) {
        const float angle = static_cast<float>(tick) / static_cast<float>(kTickCount) * 6.2831853f - 1.5707963f;
        const float cosA = std::cos(angle);
        const float sinA = std::sin(angle);
        const float midRadius = (tickInner + tickOuter) * 0.5f;
        const float tickHalfLength = (tickOuter - tickInner) * 0.5f;
        const float px = centerX + cosA * midRadius;
        const float py = centerY + sinA * midRadius;

        Color color = theme.textDim;
        if (tick == litTick) {
            color = lerpColor(theme.accentDim, theme.accent, pulse);
        } else if (tick < litTick) {
            color = theme.accentDim;
        }

        if (std::abs(cosA) >= std::abs(sinA)) {
            renderer.drawRect(px, py, tickHalfLength, tickHalfThickness, aspect, color.r, color.g, color.b);
        } else {
            renderer.drawRect(px, py, tickHalfThickness, tickHalfLength, aspect, color.r, color.g, color.b);
        }
    }

    const float hourAngle = displayProgress_ * 6.2831853f - 1.5707963f;
    drawHand(
        renderer,
        aspect,
        centerX,
        centerY,
        hourAngle,
        radius * 0.55f,
        radius * 0.018f,
        theme.accent.r,
        theme.accent.g,
        theme.accent.b);

    const float secondAngle =
        std::fmod(elapsedTime_ / kSecondHandPeriodSeconds, 1.0f) * 6.2831853f - 1.5707963f;
    drawHand(
        renderer,
        aspect,
        centerX,
        centerY,
        secondAngle,
        radius * 0.72f,
        radius * 0.008f,
        theme.textPrimary.r * 0.7f,
        theme.textPrimary.g * 0.7f,
        theme.textPrimary.b * 0.7f);

    const float centerHalf = radius * 0.04f;
    renderer.drawRect(centerX, centerY, centerHalf, centerHalf, aspect, theme.accent.r, theme.accent.g, theme.accent.b);
}

} // namespace uniscope::complexui
