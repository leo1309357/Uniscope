/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_INPUT_H
#define UNISCOPE_COMPLEXUI_CX_INPUT_H

// The input vocabulary ComplexUI widgets consume: menu navigation edges,
// text entry and the pointer. A host application normally has a richer input
// frame of its own; it derives from CxInput (or converts into it) and points
// CxContext::input at it, so the widgets read the host's frame directly and
// nothing is copied or sliced per frame.

#include <string>

namespace uniscope::complexui {

struct PointerInput {
    float x = 0.0f;
    float y = 0.0f;
    bool leftDown = false;
    bool leftPressed = false;
    bool leftReleased = false;
    bool rightDown = false;
    bool rightPressed = false;
    float scrollY = 0.0f;
    bool valid = false;
};

struct CxInput {
    bool selectUp = false;
    bool selectDown = false;
    bool adjustLeft = false;  // edge: decrease / previous item
    bool adjustRight = false; // edge: increase / next item
    bool confirm = false;
    bool cancel = false;
    // Edge: the submit key for a line of text (Enter). Separate from confirm
    // because confirm also answers Space, and Space is a character inside a
    // text field, not a submission.
    bool submitLine = false;
    // Characters typed this frame, UTF-8 encoded and concatenated. This is
    // the platform's own text input, not a guess from key codes: it carries
    // whatever the keyboard layout and IME actually produced. Empty when
    // nothing was typed.
    std::string typedText;
    // Edge: backspace was pressed this frame.
    bool backspace = false;
    PointerInput pointer{};
};

} // namespace uniscope::complexui

// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
