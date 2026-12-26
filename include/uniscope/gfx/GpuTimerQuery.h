/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_GFX_GPU_TIMER_QUERY_H
#define UNISCOPE_D2_GFX_GPU_TIMER_QUERY_H

#include <cstddef>
#include <cstdint>

namespace uniscope::d2 {

// Ring of GL_TIME_ELAPSED query objects for host-side frame profiling. It
// keeps GL types and calls inside the engine so gameplay code never includes
// a GL header just to measure GPU time.
class GpuTimerQueryPool {
public:
    static constexpr std::size_t kCapacity = 16;

    enum class BeginResult {
        Started,
        Unsupported,
        QueueFull,
    };

    GpuTimerQueryPool() = default;
    ~GpuTimerQueryPool();

    GpuTimerQueryPool(const GpuTimerQueryPool&) = delete;
    GpuTimerQueryPool& operator=(const GpuTimerQueryPool&) = delete;

    BeginResult begin();
    void end();
    // Returns true and writes milliseconds when a completed sample was popped.
    bool pollCompleted(double& milliseconds);
    void release();

private:
    std::uint32_t queries_[kCapacity]{};
    std::size_t read_ = 0;
    std::size_t pending_ = 0;
    bool active_ = false;
    bool checked_ = false;
};

} // namespace uniscope::d2

#endif
