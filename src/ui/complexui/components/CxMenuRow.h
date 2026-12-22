/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_MENU_ROW_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_MENU_ROW_H

#include "../layout/CxResponsiveLayout.h"
#include "../CxTypes.h"

#include <string>

namespace uniscope::complexui {

void renderCxMenuRowChrome(
    const RenderContext& ctx, const LayoutRect& bounds, bool selected, bool hovered = false);

void renderCxMenuActionRow(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    bool selected,
    const std::string& label,
    const std::string& hintRight = "");

void renderCxMenuDualRow(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    bool selected,
    const std::string& primary,
    const std::string& secondary);

// Centered two-line echo status for menu screen headers (e.g. delete confirm subtitle).
void renderCxMenuScreenEchoStatus(
    const RenderContext& ctx,
    float centerY,
    const std::string& displayName,
    const std::string& detailLine);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
