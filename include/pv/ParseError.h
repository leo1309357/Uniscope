/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef PV_PARSE_ERROR_H
#define PV_PARSE_ERROR_H

#include <string>

namespace pv {

struct ParseError {
    int line = 0;
    int column = 0;
    std::string source;
    std::string message;
};

} // namespace pv

#endif
