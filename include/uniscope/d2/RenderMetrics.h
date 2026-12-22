/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_RENDER_METRICS_H
#define UNISCOPE_D2_RENDER_METRICS_H

#include <array>
#include <cstddef>
#include <cstdint>

namespace uniscope::d2 {

enum class RenderWork {
    Sprite, Rect, Text, Immediate, Background, ShadowSilhouette, ShadowPolygon,
    ShadowContact, ShadowBlur, ScenePresent, FrameCapture, Backdrop, Count
};

enum class BatchBreak {
    Explicit, Texture, Capacity, Pipeline, Aspect, Blend, Font, Target, EndFrame, Scissor, Count
};

struct RenderMetrics {
    struct Work {
        std::uint64_t draws = 0;
        std::uint64_t verticesSubmitted = 0;
        std::uint64_t bufferUploadBytes = 0;
        std::uint64_t framebufferBinds = 0;
        std::uint64_t targetCreateAttempts = 0;
        std::uint64_t targetCreates = 0;
        std::uint64_t blits = 0;
        std::uint64_t textureCopies = 0;
        std::uint64_t mipmapBuilds = 0;
    };

    std::array<Work, static_cast<std::size_t>(RenderWork::Count)> work{};
    std::array<std::uint64_t, static_cast<std::size_t>(BatchBreak::Count)> batchBreaks{};
    std::uint64_t drawCalls = 0;
    std::uint64_t shadowSilhouetteVerticesSkipped = 0;
};

} // namespace uniscope::d2

#endif
