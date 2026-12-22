/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/engine/UiStack.h"

#include <algorithm>

namespace uniscope::engine {

void UiStack::push(UiScreen* screen) {
    if (screen == nullptr) {
        return;
    }
    screens_.push_back(screen);
    // Kept sorted rather than sorted on demand: pushing is rare and drawing is
    // not, and a stable sort is what gives same-layer screens their mount
    // order back.
    std::stable_sort(
        screens_.begin(),
        screens_.end(),
        [](const UiScreen* left, const UiScreen* right) {
            return left->layer() < right->layer();
        });
}

bool UiStack::remove(UiScreen* screen) {
    const auto it = std::find(screens_.begin(), screens_.end(), screen);
    if (it == screens_.end()) {
        return false;
    }
    screens_.erase(it);
    return true;
}

void UiStack::clear() {
    screens_.clear();
}

UiScreen* UiStack::top() const {
    for (auto it = screens_.rbegin(); it != screens_.rend(); ++it) {
        if ((*it)->visible()) {
            return *it;
        }
    }
    return nullptr;
}

void UiStack::layoutAll(const UiFrame& frame) {
    for (UiScreen* screen : screens_) {
        if (screen->visible()) {
            screen->layout(frame);
        }
    }
}

void UiStack::updateAll(const UiFrame& frame) {
    for (UiScreen* screen : screens_) {
        if (screen->visible()) {
            screen->update(frame);
        }
    }
}

void UiStack::drawAll(const UiFrame& frame) {
    for (UiScreen* screen : screens_) {
        if (screen->visible()) {
            screen->draw(frame);
        }
    }
}

} // namespace uniscope::engine
