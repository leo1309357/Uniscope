/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef CDLG_H
#define CDLG_H

// CDLG dialogue library
// Standalone parser and runtime for .cdlg dialogue scripts.
//
// Format overview (.cdlg):
//   dialogue <id>
//     entry <node_id>
//     node <node_id>
//       speaker [@key] <name>
//       expr <expression>        (portrait expression, until changed)
//       line [@key] <text>
//       choice [@key] <label> -> <node_id>
//       goto <node_id>
//       set <flag> <value>
//       clear <flag>
//       emit <signal_id> [payload]
//       end
//   end
//
//   portrait <id>
//     speaker <name>             (the speaker this portrait belongs to)
//     dir <folder>
//     sheet <width> <height>     (pixels; required)
//     crop <left> <top> <right> <bottom>   (pixels; default: whole sheet)
//     scale <factor>
//     side left|right
//     default <expression>
//     expression <name> <file>
//   end
//
// The three text-typed values - a speaker's display name, a line and a choice
// label - take an optional '@key': the row of the host's localization table the
// translation is read from. With no '@key' the row is derived from where the
// value was written, and with no table row at all the authored text is what
// draws. See cdlg/Localization.h.

#include "Database.h"
#include "Localization.h"
#include "ParseError.h"
#include "Parser.h"
#include "Session.h"
#include "Types.h"

#endif
