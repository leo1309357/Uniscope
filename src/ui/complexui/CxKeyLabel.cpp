/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxKeyLabel.h"

#include "uniscope/pal/Input.h"

namespace uniscope::complexui {

std::string keyLabel(int key) {
    namespace palkey = uniscope::pal::key;
    if (key >= palkey::A && key <= palkey::A + 25) {
        return std::string(1, static_cast<char>('A' + (key - palkey::A)));
    }
    if (key >= palkey::Num0 && key <= palkey::Num9) {
        return std::string(1, static_cast<char>('0' + (key - palkey::Num0)));
    }
    switch (key) {
    case palkey::Space: return "SPACE";
    case palkey::Enter: return "ENTER";
    case palkey::Escape: return "ESC";
    case palkey::Tab: return "TAB";
    case palkey::Left: return "LEFT";
    case palkey::Right: return "RIGHT";
    case palkey::Up: return "UP";
    case palkey::Down: return "DOWN";
    case palkey::LeftShift: return "LSHIFT";
    case palkey::RightShift: return "RSHIFT";
    case palkey::LeftControl: return "LCTRL";
    case palkey::RightControl: return "RCTRL";
    case palkey::LeftAlt: return "LALT";
    case palkey::RightAlt: return "RALT";
    case palkey::Backspace: return "BKSP";
    case palkey::Comma: return "COMMA";
    case palkey::Period: return "DOT";
    case palkey::Unknown: return "NONE";
    default: break;
    }
    return "KEY";
}

} // namespace uniscope::complexui
