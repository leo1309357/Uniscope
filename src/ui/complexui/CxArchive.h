/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_ARCHIVE_H
#define UNISCOPE_COMPLEXUI_CX_ARCHIVE_H

// The archive contract between ComplexUI and its host.
//
// The archive panels (browse / edit / delete) show a list of saved sessions
// and operate on it: rename, flip a per-save flag, duplicate, delete, load.
// What a save CONTAINS is entirely the host's business - the engine only
// sees display-ready summaries and an opaque payload it hands back when the
// player asks to load. The host formats the secondary and detail lines
// itself, so game-specific stamps (days, seasons, vitality...) never reach
// the engine.

#include <cstdint>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace uniscope::complexui {

struct CxSaveSummary {
    std::string id;
    std::string displayName;
    // Host-formatted lines. The panels draw them verbatim and compare them
    // to notice the list changed under them (a rename, a flag flip, a new
    // day stamp).
    std::string secondaryLine;
    std::string detailLine;
    // A per-save boolean flag the edit menu exposes as a toggle row. What it
    // means is the host's choice (Eraphanis: the per-echo developer console).
    bool flagEnabled = false;
    // The save file's last-write stamp, in the host clock's ticks. Only
    // compared for change detection; never displayed or interpreted.
    std::int64_t lastWriteTicks = 0;
};

// Can this launch write its save folder? Probed by the host; the browse
// panel shows the warning up front rather than letting the player discover
// it after a session that could not save.
struct CxSaveHealth {
    bool writable = true;
    std::string warning;
};

// Why a delete did or did not happen. Only `removed` and `error` are the
// engine's business; the host may keep richer detail for its own logs.
struct CxSaveRemoveResult {
    bool removed = false;
    std::error_code error;
};

// Opaque loaded-save payload. The host derives from this to carry its own
// save data through CxContext::requestedSaveLoad and casts it back when it
// consumes the request.
struct CxSavePayload {
    virtual ~CxSavePayload() = default;
};

class ICxSaveRepository {
public:
    virtual ~ICxSaveRepository() = default;

    // Newest first, as the host orders them.
    virtual std::vector<CxSaveSummary> listArchives() const = 0;
    virtual bool renameArchive(const std::string& id, const std::string& displayName) = 0;
    virtual bool setArchiveFlag(const std::string& id, bool enabled) = 0;
    virtual bool duplicateArchive(const std::string& id, std::string& newIdOut) = 0;
    virtual CxSaveRemoveResult removeArchiveDetailed(const std::string& id) = 0;
    // Loads one save as an opaque payload; nullptr when the load failed.
    virtual std::unique_ptr<CxSavePayload> loadArchivePayload(const std::string& id) const = 0;
    // Creates a fresh save payload (the host's "new game" entry point).
    virtual std::unique_ptr<CxSavePayload> createArchivePayload() = 0;
};

} // namespace uniscope::complexui

// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
