/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_INPUT_CX_POINTER_MODAL_H
#define UNISCOPE_COMPLEXUI_INPUT_CX_POINTER_MODAL_H

#include "../CxTypes.h"

#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"

namespace uniscope::complexui {

struct CxPointerModal {
    LayoutRect backdropBounds;
    LayoutRect interactionBounds;
    float dimAlpha = 0.28f;
};

struct RenderContext;

bool cxPointerModalActive(const CxPointerModal* modal);
bool cxPointerModalDismissClick(const CxPointerModal& modal, const PointerInput& pointer);
void renderCxPointerModalBackdrop(const RenderContext& ctx, const CxPointerModal& modal);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
