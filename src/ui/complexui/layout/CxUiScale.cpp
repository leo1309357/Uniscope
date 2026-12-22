/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxUiScale.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

namespace {

// 当前帧的乘数。和 CxResponsiveLayout 的布局缓存一样是线程局部的：宿主在
// 主线程设置一次，同一帧里所有读数都能拿到，且离线工具不受影响。
thread_local float gFrameFactor = CxUiScale::kMinFactor;

} // namespace

float CxUiScale::shortSide(const CxUiViewport& viewport) {
    if (viewport.framebufferWidth <= 0 || viewport.framebufferHeight <= 0) {
        return 0.0f;
    }
    return static_cast<float>(std::min(viewport.framebufferWidth, viewport.framebufferHeight));
}

CxUiScaleMode CxUiScale::modeFromSetting(int value) {
    if (value < 0 || value >= static_cast<int>(CxUiScaleMode::Count)) {
        return CxUiScaleMode::Auto;
    }
    return static_cast<CxUiScaleMode>(value);
}

float CxUiScale::autoFactor(const CxUiViewport& viewport) {
    const float side = shortSide(viewport);
    if (side <= 0.0f) {
        return kMinFactor;
    }
    const float dpi = viewport.displayDpi > 0.0f ? viewport.displayDpi : kReferenceDpi;
    // 分辨率与密度各贡献一个比值：1080p@96dpi = 1（既有外观），4K 桌面与
    // 高密度小屏各自往上走一档以上。向下取整保住"SDF 文字不糊"的整数倍率。
    const float raw = (side / kReferenceShortSide) * (dpi / kReferenceDpi);
    return std::clamp(std::floor(raw), kMinFactor, maxFactor(viewport));
}

float CxUiScale::maxFactor(const CxUiViewport& viewport) {
    const float side = shortSide(viewport);
    if (side <= 0.0f) {
        return kMaxFactor;
    }
    return std::clamp(std::floor(side / kMinVirtualShortSide), kMinFactor, kMaxFactor);
}

float CxUiScale::resolve(CxUiScaleMode mode, const CxUiViewport& viewport) {
    const float ceiling = maxFactor(viewport);
    switch (mode) {
    case CxUiScaleMode::Auto:
        return autoFactor(viewport);
    case CxUiScaleMode::Scale1:
        return kMinFactor;
    case CxUiScaleMode::Scale2:
        return std::min(std::clamp(2.0f, kMinFactor, kMaxFactor), ceiling);
    case CxUiScaleMode::Scale3:
        return std::min(std::clamp(3.0f, kMinFactor, kMaxFactor), ceiling);
    case CxUiScaleMode::Maximum:
        return ceiling;
    case CxUiScaleMode::Count:
        break;
    }
    return kMinFactor;
}

float CxUiScale::resolveForSetting(int value, const CxUiViewport& viewport) {
    return resolve(modeFromSetting(value), viewport);
}

void CxUiScale::beginFrame(CxUiScaleMode mode, const CxUiViewport& viewport) {
    gFrameFactor = resolve(mode, viewport);
}

void CxUiScale::beginFrameForSetting(int value, const CxUiViewport& viewport) {
    beginFrame(modeFromSetting(value), viewport);
}

float CxUiScale::factor() {
    return gFrameFactor;
}

} // namespace uniscope::complexui
