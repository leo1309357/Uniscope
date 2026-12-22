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

class CxFocusManager {
public:
    void setFocused(CxComponent* component);
    CxComponent* focused() const { return focused_; }
    void clear() { focused_ = nullptr; }

private:
    CxComponent* focused_ = nullptr;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
