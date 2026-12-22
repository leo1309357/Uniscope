/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxFocusManager.h"

#include "../CxComponent.h"

#include <algorithm>
#include <vector>

namespace uniscope::complexui {

namespace {

// Every live manager, so a component's destructor can invalidate the focus it
// still holds. Small (one entry per screen), main-thread only - the same
// constraint the UI itself already has. Deliberately never destroyed: a
// component may be torn down during static destruction, and a function-local
// vector could already be gone by then. Leaking one tiny vector at exit is the
// price of a destructor that is always safe to call.
std::vector<CxFocusManager*>& liveManagers() {
    static std::vector<CxFocusManager*>* managers = new std::vector<CxFocusManager*>();
    return *managers;
}

} // namespace

CxFocusManager::CxFocusManager() {
    liveManagers().push_back(this);
}

CxFocusManager::~CxFocusManager() {
    std::vector<CxFocusManager*>& managers = liveManagers();
    managers.erase(std::remove(managers.begin(), managers.end(), this), managers.end());
}

void CxFocusManager::setFocused(CxComponent* component) {
    focused_ = component;
}

void CxFocusManager::forget(const CxComponent* component) {
    for (CxFocusManager* manager : liveManagers()) {
        if (manager->focused_ == component) {
            manager->focused_ = nullptr;
        }
    }
}

} // namespace uniscope::complexui
