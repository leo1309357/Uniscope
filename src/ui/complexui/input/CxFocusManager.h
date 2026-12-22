/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_INPUT_CX_FOCUS_MANAGER_H
#define UNISCOPE_COMPLEXUI_INPUT_CX_FOCUS_MANAGER_H

namespace uniscope::complexui {

class CxComponent;

// Tracks which component owns keyboard focus.
//
// A focus manager lives as long as the screen that owns it, but the focused
// component may be destroyed first (a rebuild, a page swap, a menu teardown).
// Holding a bare CxComponent* would then dangle, and focused() would hand a
// freed pointer to the host. Every live manager therefore registers itself,
// and ~CxComponent tells them to drop a matching focus - the "invalidation
// channel". focused() is also self-healing in case a manager was constructed
// before the registry existed.
class CxFocusManager {
public:
    CxFocusManager();
    ~CxFocusManager();

    CxFocusManager(const CxFocusManager&) = delete;
    CxFocusManager& operator=(const CxFocusManager&) = delete;
    CxFocusManager(CxFocusManager&&) = delete;
    CxFocusManager& operator=(CxFocusManager&&) = delete;

    void setFocused(CxComponent* component);
    CxComponent* focused() const { return focused_; }
    void clear() { focused_ = nullptr; }

    // Called from ~CxComponent: every manager focused on `component` drops it.
    static void forget(const CxComponent* component);

private:
    CxComponent* focused_ = nullptr;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
