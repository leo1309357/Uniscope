/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef PV_PARSER_H
#define PV_PARSER_H

#include "Database.h"
#include "ParseError.h"

#include <string>
#include <vector>

namespace pv {

struct ParseResult {
    Database database;
    std::vector<ParseError> errors;

    bool success() const;
};

ParseResult parseString(const std::string& source, const std::string& sourceName = "<string>");
ParseResult parseFile(const std::string& path);

} // namespace pv

#endif
