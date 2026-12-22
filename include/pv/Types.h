/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef PV_TYPES_H
#define PV_TYPES_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace pv {

// One instruction of a beat.
//
// A PV is a TIMELINE, not a conversation graph: the instructions of a beat run
// in order, and only the branch instructions (goto, if) leave the straight
// path. That is the whole difference from a .cdlg dialogue, and it is why
// this is a separate format: a dialogue is a graph of choices, a PV is a
// sequence of shots.
enum class PvInstructionKind {
    Shot,         // shot <x> <y> <halfHeight> [seconds]
    FollowPlayer, // follow_player
    Time,         // time <hour>
    Weather,      // weather <kind>
    Letterbox,    // letterbox <in|out> [seconds]
    Fade,         // fade <out|in> [seconds]
    Narrate,      // narrate <text>
    Say,          // say <speaker> <text>
    Caption,      // caption <seconds> <text>
    Hold,         // hold <seconds>
    Advance,      // advance
    Goto,         // goto <beat>
    If,           // if <flag> [== <value>] -> <beat>
    Set,          // set <flag> <value>
    Clear,        // clear <flag>
    Dialogue,     // dialogue <id>
    Music,        // music <id> [loop]
    Sound,        // sound <id>
    WaitMusic,    // wait_music
    WhiteOut,     // whiteout <seconds>
    End,          // end
};

struct PvInstruction {
    PvInstructionKind kind = PvInstructionKind::End;
    // The card's text and speaker. A card with no text is the bare "advance"
    // prompt: the host may show a "press to continue" hint for it, or nothing.
    std::string text;
    std::string speaker;
    // The beat a branch instruction jumps to.
    std::string target;
    // The beat to jump to, the flag key, the dialogue id, or the cue id.
    std::string id;
    // The flag's value, or the weather kind.
    std::string value;
    // The shot's world position and zoom, the hour, the seconds.
    float x = 0.0f;
    float y = 0.0f;
    float halfHeight = 0.0f;
    float seconds = 0.0f;
    // Whether a duration was written at all. A shot with no duration is a cut,
    // not a move.
    bool hasDuration = false;
    // Whether the condition names a value to compare against. The `if` uses it;
    // nothing else reads it.
    bool hasValue = false;
    // The letterbox/fade direction.
    bool enabled = false;
    // Whether a music cue loops.
    bool loops = false;
};

struct PvBeat {
    std::string id;
    std::vector<PvInstruction> instructions;
};

// What starts a script.
//
// A trigger is about a THING in the world, not about a place in a coordinate
// system: the world is generated, so "the shrine" is a thing that can be
// found and "12.5, 8.0" is a place that cannot.
enum class PvTriggerKind {
    // The player comes near the thing.
    Walk,
    // The player presses the key on the thing.
    Interact,
};

struct PvTrigger {
    PvTriggerKind kind = PvTriggerKind::Walk;
    // The thing, by its id ("shrine_center").
    std::string sourceId;
    // How near, in tiles. A walk trigger needs one; an interact trigger does
    // not - the press is on the thing itself.
    float radiusTiles = 0.0f;
};

struct PvScript {
    std::string id;
    std::string entryBeatId;
    // What starts this script. A script with no trigger is started by the
    // host (the opening animation, a cutscene the game triggers itself).
    std::vector<PvTrigger> triggers;
    // The beats in source order: a PV falls through from one beat to the next,
    // so the order is part of the script, not an implementation detail.
    std::vector<PvBeat> beats;
    // Beat id -> index into beats, for the branch instructions.
    std::unordered_map<std::string, std::size_t> beatIndexById;
};

} // namespace pv

#endif
