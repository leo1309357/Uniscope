/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef PV_DATABASE_H
#define PV_DATABASE_H

#include "Types.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace pv {

class Database {
public:
    void clear();

    void addScript(PvScript script);

    bool hasScript(const std::string& scriptId) const;
    const PvScript* findScript(const std::string& scriptId) const;

    const std::unordered_map<std::string, PvScript>& scripts() const;

private:
    std::unordered_map<std::string, PvScript> scripts_;
};

} // namespace pv

#endif
