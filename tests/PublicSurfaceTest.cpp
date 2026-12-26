/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

// Public-surface self-check: everything a host includes to drive the renderer
// must live under include/uniscope/gfx (or another public uniscope/ header),
// so a host never has to reach into the engine's src/ tree. The test target is
// linked against uniscope-2d only, which exposes just the public include root.

#include "uniscope/gfx/FontAssets.h"
#include "uniscope/gfx/GpuTimerQuery.h"
#include "uniscope/gfx/Renderer2D.h"
#include "uniscope/gfx/Rig2D.h"
#include "uniscope/gfx/RigAtlas2D.h"
#include "uniscope/gfx/Texture2D.h"
#include "uniscope/gfx/UvRect.h"
#include "uniscope/pal/StdPathProvider.h"

#include <cstdio>

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (!ok) {
            std::fprintf(stderr, "FAIL: %s\n", what);
            ++failures;
        }
    };

    // The timer pool must be safe to create and release with no GL context.
    uniscope::d2::GpuTimerQueryPool timer;
    const auto begin = timer.begin();
    double milliseconds = -1.0;
    check(!timer.pollCompleted(milliseconds), "no completed GPU sample without a context");
    timer.end();
    timer.release();
    (void)begin;

    const auto family = uniscope::d2::FontAssets::primaryUiFamily();
    (void)family;
    const uniscope::d2::UvRect uv{};
    check(uv.u1 == 1.0f && uv.v1 == 1.0f, "public UvRect defaults are usable");

    std::printf("PublicSurface: %s\n", failures == 0 ? "ok" : "failed");
    return failures == 0 ? 0 : 1;
}
