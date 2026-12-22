/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxFocusManager.h"

#include "../CxComponent.h"

namespace uniscope::complexui {

void CxFocusManager::setFocused(CxComponent* component) {
    focused_ = component;
}

} // namespace uniscope::complexui
