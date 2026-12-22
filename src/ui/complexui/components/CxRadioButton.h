/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_RADIO_BUTTON_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_RADIO_BUTTON_H

#include "CxCheckbox.h"

namespace uniscope::complexui {

class CxRadioButton final : public CxCheckbox {
public:
    using CxCheckbox::CxCheckbox;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
