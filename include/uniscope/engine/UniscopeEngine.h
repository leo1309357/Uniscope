/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_ENGINE_UNISCOPE_ENGINE_H
#define UNISCOPE_ENGINE_UNISCOPE_ENGINE_H

// Uniscope's engine layer: the facade that owns the platform, the device and
// the scripts, plus the script-driving and UI-mounting APIs a host uses to
// extend it.
//
//   #include "uniscope/engine/UniscopeEngine.h"
//
// The layers below are still directly usable and are what a host reaches
// through this one:
//
//   uniscope/pal/Platform.h   window, clock, log, paths
//   uniscope/d2/Device.h      GL surface, renderer, draw context
//   cdlg/cdlg.h               .cdlg dialogues
//   pv/pv.h                   .pv timelines

#include "uniscope/engine/Engine.h"
#include "uniscope/engine/Scripting.h"
#include "uniscope/engine/UiStack.h"

#endif
