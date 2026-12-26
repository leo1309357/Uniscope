/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/gfx/GpuTimerQuery.h"

#if !defined(__ANDROID__)
#include "GlCompat.h"
#endif

namespace uniscope::d2 {

GpuTimerQueryPool::~GpuTimerQueryPool() {
    release();
}

GpuTimerQueryPool::BeginResult GpuTimerQueryPool::begin() {
#if defined(__ANDROID__)
    return BeginResult::Unsupported;
#else
    if (!checked_) {
        checked_ = true;
        GLint bits = 0;
        if (GLAD_GL_VERSION_3_3 && glGetQueryObjectui64v != nullptr) {
            glGetQueryiv(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &bits);
        }
        if (bits > 0) {
            glGenQueries(static_cast<GLsizei>(kCapacity), queries_);
        }
    }
    if (queries_[0] == 0) {
        return BeginResult::Unsupported;
    }
    if (pending_ == kCapacity) {
        return BeginResult::QueueFull;
    }
    const std::size_t write = (read_ + pending_) % kCapacity;
    glBeginQuery(GL_TIME_ELAPSED, queries_[write]);
    active_ = true;
    return BeginResult::Started;
#endif
}

void GpuTimerQueryPool::end() {
#if !defined(__ANDROID__)
    if (active_) {
        glEndQuery(GL_TIME_ELAPSED);
        active_ = false;
        ++pending_;
    }
#endif
}

bool GpuTimerQueryPool::pollCompleted(double& milliseconds) {
#if defined(__ANDROID__)
    (void)milliseconds;
    return false;
#else
    if (pending_ == 0) {
        return false;
    }
    const GLuint query = queries_[read_];
    GLuint available = GL_FALSE;
    glGetQueryObjectuiv(query, GL_QUERY_RESULT_AVAILABLE, &available);
    if (available == GL_FALSE) {
        return false;
    }
    GLuint64 nanoseconds = 0;
    glGetQueryObjectui64v(query, GL_QUERY_RESULT, &nanoseconds);
    milliseconds = static_cast<double>(nanoseconds) / 1000000.0;
    read_ = (read_ + 1) % kCapacity;
    --pending_;
    return true;
#endif
}

void GpuTimerQueryPool::release() {
#if !defined(__ANDROID__)
    end();
    if (queries_[0] != 0) {
        glDeleteQueries(static_cast<GLsizei>(kCapacity), queries_);
        for (auto& id : queries_) {
            id = 0;
        }
    }
    checked_ = false;
    read_ = 0;
    pending_ = 0;
#endif
}

} // namespace uniscope::d2
