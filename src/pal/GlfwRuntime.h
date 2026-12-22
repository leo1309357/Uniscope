/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_PAL_GLFW_RUNTIME_H
#define UNISCOPE_PAL_GLFW_RUNTIME_H

// One GLFW lifetime for the whole process, shared by every owner.
//
// GLFW is a process-wide singleton (glfwInit/glfwTerminate), but it used to
// have three independent managers: the engine's GlSurface, the PAL window
// backend and the PAL platform - each with its own idea of when the library
// was up and when it could come down. The consequences were a platform
// destructor that could terminate GLFW under a still-live window (the classic
// intermittent crash on exit), a second platform tearing down the first one's
// GLFW, and an error callback that was only installed on one of the init
// paths. This refcount is the single owner instead: acquire() brings GLFW up
// on first use - installing the error callback exactly once - and release()
// terminates it only when the last owner is gone, so destruction order
// between platforms, windows and devices no longer matters.
//
// Like GLFW itself, this is main-thread-only.
//
// Desktop only; the Android backend has no GLFW.

#if !defined(__ANDROID__)

#include <GLFW/glfw3.h>

#include <cstdio>

namespace uniscope::pal {
namespace detail {

inline int& glfwRefCount() {
    static int count = 0;
    return count;
}

// Brings GLFW up if this is the first owner and takes one reference. False
// when initialization failed, in which case no reference was taken and the
// caller must not call release().
inline bool glfwAcquire() {
    int& count = glfwRefCount();
    if (count == 0) {
        glfwSetErrorCallback([](int code, const char* description) {
            std::fprintf(
                stderr,
                "pal/glfw: error %d: %s\n",
                code,
                description != nullptr ? description : "");
        });
        if (!glfwInit()) {
            glfwSetErrorCallback(nullptr);
            return false;
        }
    }
    ++count;
    return true;
}

// Drops one owner's reference; the last one terminates GLFW. Safe to call
// with a zero count (a failed acquire), which does nothing.
inline void glfwRelease() {
    int& count = glfwRefCount();
    if (count == 0) {
        return;
    }
    if (--count == 0) {
        glfwTerminate();
    }
}

// Whether GLFW is currently up. Replaces the old gGlfwInitialized flag for
// callers that only need to know, not to own.
inline bool glfwIsUp() {
    return glfwRefCount() > 0;
}

} // namespace detail
} // namespace uniscope::pal

#endif // !__ANDROID__

#endif
