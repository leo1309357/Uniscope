/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "cdlg/cdlg.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

void printUsage() {
    std::cout
        << "cdlg-cli <file.cdlg> [--dump] [--texts]\n"
        << "  Parse .cdlg dialogue scripts without linking the game.\n"
        << "  --dump   print every instruction, including its '@key'\n"
        << "  --texts  print the table rows the script resolves through, as\n"
        << "           'key\\tauthored' lines ready for locale/strings.tsv\n";
}

void dumpScript(const cdlg::DialogueScript& script) {
    std::cout << "dialogue " << script.id << " entry=" << script.entryNodeId << '\n';
    for (const auto& nodeEntry : script.nodes) {
        const cdlg::DialogueNode& node = nodeEntry.second;
        std::cout << "  node " << node.id << " (" << node.instructions.size() << " instructions)\n";
        for (const cdlg::Instruction& instruction : node.instructions) {
            switch (instruction.kind) {
            case cdlg::InstructionKind::Speaker:
                std::cout << "    speaker ";
                if (!instruction.speakerKey.empty()) {
                    std::cout << '@' << instruction.speakerKey << ' ';
                }
                std::cout << instruction.speaker << '\n';
                break;
            case cdlg::InstructionKind::Line:
                std::cout << "    line ";
                if (!instruction.textKey.empty()) {
                    std::cout << '@' << instruction.textKey << ' ';
                }
                std::cout << instruction.text << '\n';
                break;
            case cdlg::InstructionKind::Choice:
                std::cout << "    choice ";
                if (!instruction.textKey.empty()) {
                    std::cout << '@' << instruction.textKey << ' ';
                }
                std::cout << instruction.text << " -> " << instruction.targetNode << '\n';
                break;
            case cdlg::InstructionKind::Goto:
                std::cout << "    goto " << instruction.targetNode << '\n';
                break;
            case cdlg::InstructionKind::SetFlag:
                std::cout << "    set " << instruction.flagKey << ' ' << instruction.flagValue << '\n';
                break;
            case cdlg::InstructionKind::ClearFlag:
                std::cout << "    clear " << instruction.flagKey << '\n';
                break;
            case cdlg::InstructionKind::EmitSignal:
                std::cout << "    emit " << instruction.signalId;
                if (!instruction.signalPayload.empty()) {
                    std::cout << ' ' << instruction.signalPayload;
                }
                std::cout << '\n';
                break;
            case cdlg::InstructionKind::Expression:
                std::cout << "    expr " << instruction.expression << '\n';
                break;
            case cdlg::InstructionKind::End:
                std::cout << "    end\n";
                break;
            default:
                std::cout << "    <unknown " << static_cast<int>(instruction.kind) << ">\n";
                break;
            }
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::string> files;
    bool dump = false;
    bool texts = false;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--dump") {
            dump = true;
        } else if (argument == "--texts") {
            texts = true;
        } else {
            files.push_back(argument);
        }
    }
    if (files.empty()) {
        printUsage();
        return 1;
    }

    // The rows are collected across every file so one pass over a dialogue
    // directory produces the whole list, in a fixed order.
    cdlg::Database merged;
    int failures = 0;
    for (const std::string& path : files) {
        const cdlg::ParseResult result = cdlg::parseFile(path);
        if (!result.success()) {
            for (const cdlg::ParseError& error : result.errors) {
                std::cerr << error.source << ':' << error.line << ": error: " << error.message << '\n';
            }
            ++failures;
            continue;
        }

        std::cout << "parsed " << result.database.scripts().size() << " dialogue(s)\n";
        if (dump) {
            for (const auto& entry : result.database.scripts()) {
                dumpScript(entry.second);
            }
        }
        cdlg::Database copy = result.database;
        merged.merge(std::move(copy));
    }

    if (texts) {
        for (const cdlg::TextEntry& entry : cdlg::collectTextEntries(merged)) {
            std::cout << entry.key << '\t' << entry.authored << '\n';
        }
    }

    return failures == 0 ? 0 : 2;
}
