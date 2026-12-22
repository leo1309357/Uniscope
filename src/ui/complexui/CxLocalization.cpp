/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxLocalization.h"

#include <unordered_map>

namespace uniscope::complexui {

namespace {

const uniscope::engine::Localization* gLocalization = nullptr;

// Keeps the fallback echoes alive: tr() hands back a reference, so a key
// echo needs storage that outlives the call. One entry per distinct missing
// key, mirroring the engine table's own memoisation; bounded by the fixed
// set of keys the widgets ask for.
const std::string& keyEcho(std::string_view key) {
    static std::unordered_map<std::string, std::string> echoes;
    auto it = echoes.find(std::string(key));
    if (it == echoes.end()) {
        it = echoes.emplace(std::string(key), std::string(key)).first;
    }
    return it->second;
}

} // namespace

void setLocalization(const uniscope::engine::Localization* table) {
    gLocalization = table;
}

const std::string& tr(std::string_view key) {
    if (gLocalization != nullptr) {
        return gLocalization->text(key);
    }
    return keyEcho(key);
}

} // namespace uniscope::complexui
