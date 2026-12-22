/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_KEY_LABEL_H
#define UNISCOPE_COMPLEXUI_CX_KEY_LABEL_H

// Short labels for the stable platform key codes (uniscope::pal::key), e.g.
// "A", "SPACE", "ESC". Keys without a dedicated label read "KEY"; the
// unknown code reads "NONE". Binding rows and HUD key hints share this one
// spelling, so the key drawn on a control and the key that drives it can
// never disagree.

#include <string>

namespace uniscope::complexui {

std::string keyLabel(int key);

} // namespace uniscope::complexui

// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
