/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "pv/Database.h"

#include <utility>

namespace pv {

void Database::clear() {
    scripts_.clear();
}

void Database::addScript(PvScript script) {
    scripts_[script.id] = std::move(script);
}

bool Database::hasScript(const std::string& scriptId) const {
    return scripts_.find(scriptId) != scripts_.end();
}

const PvScript* Database::findScript(const std::string& scriptId) const {
    const auto found = scripts_.find(scriptId);
    if (found == scripts_.end()) {
        return nullptr;
    }
    return &found->second;
}

const std::unordered_map<std::string, PvScript>& Database::scripts() const {
    return scripts_;
}

} // namespace pv
