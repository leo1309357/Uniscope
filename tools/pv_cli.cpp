/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "pv/pv.h"

#include <cmath>
#include <iostream>

namespace {

void printUsage() {
    std::cout
        << "pv-cli <file.pv> [--dump] [--lint]\n"
        << "  Parse .pv story-animation scripts without linking the game.\n";
}

void dumpScript(const pv::PvScript& script) {
    std::cout << "pv " << script.id << " entry=" << script.entryBeatId << '\n';
    // The triggers: what the world does to start this script.
    for (const pv::PvTrigger& trigger : script.triggers) {
        std::cout << "  trigger "
                  << (trigger.kind == pv::PvTriggerKind::Walk ? "walk " : "interact ")
                  << trigger.sourceId;
        if (trigger.kind == pv::PvTriggerKind::Walk) {
            std::cout << ' ' << trigger.radiusTiles;
        }
        std::cout << '\n';
    }
    for (const pv::PvBeat& beat : script.beats) {
        std::cout << "  beat " << beat.id << " (" << beat.instructions.size() << " instructions)\n";
        for (const pv::PvInstruction& instruction : beat.instructions) {
            switch (instruction.kind) {
            case pv::PvInstructionKind::Shot:
                std::cout << "    shot " << instruction.x << ' ' << instruction.y << ' '
                          << instruction.halfHeight;
                if (instruction.hasDuration) {
                    std::cout << ' ' << instruction.seconds;
                }
                std::cout << '\n';
                break;
            case pv::PvInstructionKind::FollowPlayer:
                std::cout << "    follow_player\n";
                break;
            case pv::PvInstructionKind::Time:
                std::cout << "    time " << instruction.x << '\n';
                break;
            case pv::PvInstructionKind::Weather:
                std::cout << "    weather " << instruction.value << '\n';
                break;
            case pv::PvInstructionKind::Letterbox:
            case pv::PvInstructionKind::Fade:
                std::cout << "    " << (instruction.kind == pv::PvInstructionKind::Letterbox
                                              ? "letterbox "
                                              : "fade ")
                          << (instruction.enabled ? "in" : "out");
                if (instruction.hasDuration) {
                    std::cout << ' ' << instruction.seconds;
                }
                std::cout << '\n';
                break;
            case pv::PvInstructionKind::Narrate:
                std::cout << "    narrate " << instruction.text << '\n';
                break;
            case pv::PvInstructionKind::Caption:
                std::cout << "    caption " << instruction.seconds << ' ' << instruction.text << '\n';
                break;
            case pv::PvInstructionKind::Say:
                std::cout << "    say " << instruction.speaker << ' ' << instruction.text << '\n';
                break;
            case pv::PvInstructionKind::Hold:
                std::cout << "    hold " << instruction.seconds << '\n';
                break;
            case pv::PvInstructionKind::Advance:
                std::cout << "    advance\n";
                break;
            case pv::PvInstructionKind::Goto:
                std::cout << "    goto " << instruction.target << '\n';
                break;
            case pv::PvInstructionKind::If:
                std::cout << "    if " << instruction.id;
                if (instruction.hasValue) {
                    std::cout << " == " << instruction.value;
                }
                std::cout << " -> " << instruction.target << '\n';
                break;
            case pv::PvInstructionKind::Set:
                std::cout << "    set " << instruction.id << ' ' << instruction.value << '\n';
                break;
            case pv::PvInstructionKind::Clear:
                std::cout << "    clear " << instruction.id << '\n';
                break;
            case pv::PvInstructionKind::Dialogue:
                std::cout << "    dialogue " << instruction.id << '\n';
                break;
            case pv::PvInstructionKind::Music:
                std::cout << "    music " << instruction.id << '\n';
                break;
            case pv::PvInstructionKind::Sound:
                std::cout << "    sound " << instruction.id << '\n';
                break;
            case pv::PvInstructionKind::WaitMusic:
                std::cout << "    wait_music\n";
                break;
            case pv::PvInstructionKind::WhiteOut:
                std::cout << "    whiteout " << instruction.seconds << '\n';
                break;
            case pv::PvInstructionKind::End:
                std::cout << "    end\n";
                break;
            default:
                std::cout << "    <unknown " << static_cast<int>(instruction.kind) << ">\n";
                break;
            }
        }
    }
}

// The wall-clock length of the timeline, counting the timed waits. The
// interactive cards are not counted: they wait for the player, and how long a
// player looks at a card is not a property of the script. A CAPTION is
// counted: it is on its own clock.
float timedSeconds(const pv::PvScript& script) {
    float total = 0.0f;
    for (const pv::PvBeat& beat : script.beats) {
        for (const pv::PvInstruction& instruction : beat.instructions) {
            if (instruction.kind == pv::PvInstructionKind::Hold) {
                total += instruction.seconds;
            }
            else if (instruction.kind == pv::PvInstructionKind::Caption) {
                total += instruction.seconds;
            }
            else if (instruction.hasDuration) {
                total += instruction.seconds;
            }
        }
    }
    return total;
}

void lintScript(const pv::PvScript& script) {
    int cards = 0;
    int holds = 0;
    int branches = 0;
    for (const pv::PvBeat& beat : script.beats) {
        for (const pv::PvInstruction& instruction : beat.instructions) {
            switch (instruction.kind) {
            case pv::PvInstructionKind::Narrate:
            case pv::PvInstructionKind::Say:
            case pv::PvInstructionKind::Caption:
                ++cards;
                break;
            case pv::PvInstructionKind::Hold:
                ++holds;
                break;
            case pv::PvInstructionKind::Goto:
            case pv::PvInstructionKind::If:
                ++branches;
                break;
            default:
                break;
            }
        }
    }
    std::cout << "  beats=" << script.beats.size()
              << " cards=" << cards
              << " holds=" << holds
              << " branches=" << branches
              << " triggers=" << script.triggers.size()
              << " timed=" << timedSeconds(script) << "s\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    const std::string path = argv[1];
    bool dump = false;
    bool lint = false;
    for (int i = 2; i < argc; ++i) {
        if (std::string(argv[i]) == "--dump") {
            dump = true;
        }
        else if (std::string(argv[i]) == "--lint") {
            lint = true;
        }
    }

    const pv::ParseResult result = pv::parseFile(path);
    if (!result.success()) {
        for (const pv::ParseError& error : result.errors) {
            std::cerr << error.source << ':' << error.line << ": error: " << error.message << '\n';
        }
        return 2;
    }

    std::cout << "parsed " << result.database.scripts().size() << " pv script(s)\n";
    if (dump) {
        for (const auto& entry : result.database.scripts()) {
            dumpScript(entry.second);
        }
    }
    if (lint) {
        for (const auto& entry : result.database.scripts()) {
            std::cout << entry.first << ":\n";
            lintScript(entry.second);
        }
    }

    return 0;
}
