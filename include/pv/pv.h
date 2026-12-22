/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef PV_PV_H
#define PV_PV_H

// PV story-animation library
// Standalone parser and runtime for .pv story-animation scripts.
//
// Format overview (.pv):
//   pv <id>
//     beat <beat_id>
//       shot <x> <y> <half_height> [seconds]
//       follow_player
//       time <hour>
//       weather <kind>
//       letterbox <in|out> [seconds]
//       fade <out|in> [seconds]
//       narrate <text>
//       say <speaker> <text>
//       hold <seconds>
//       advance
//       goto <beat_id>
//       if <flag> [== <value>] -> <beat_id>
//       set <flag> <value>
//       clear <flag>
//       dialogue <cdlg_id>
//       music <id>
//       sound <id>
//       end
//   end
//
// A PV is a timeline: the instructions of a beat run in order and only the
// branch instructions leave the straight path. The library emits abstract
// events and knows nothing about cameras, lights or renderers, so the host
// decides what each event means.

#include "Database.h"
#include "ParseError.h"
#include "Parser.h"
#include "Session.h"
#include "Types.h"

#endif
