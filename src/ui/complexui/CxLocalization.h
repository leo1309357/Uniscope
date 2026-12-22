/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_LOCALIZATION_H
#define UNISCOPE_COMPLEXUI_CX_LOCALIZATION_H

// Widget string lookup.
//
// The table itself is the engine's (uniscope::engine::Localization): the host
// owns the instance, loads its own strings and registers it here once. Every
// widget label goes through tr(), so a host that never registers a table
// still runs - a missing lookup draws the key itself, which is visible on
// screen instead of an empty panel.
//
// The keys widgets ask for ("archive.title", "settings.value.on", ...) are
// the contract between the widget library and the host's string table; a
// host shipping ComplexUI screens provides rows for them.

#include "uniscope/engine/Localization.h"

#include <string>
#include <string_view>

namespace uniscope::complexui {

// Registers the table tr() reads. nullptr restores the key-echo fallback.
// The host keeps ownership; the table must outlive every widget lookup.
void setLocalization(const uniscope::engine::Localization* table);

// The string for a key in the table's current language. Without a table (or
// without the key) the key itself comes back, matching the engine table's
// own missing-key behavior.
const std::string& tr(std::string_view key);

} // namespace uniscope::complexui

// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
