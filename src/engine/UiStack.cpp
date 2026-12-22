/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/engine/UiStack.h"

#include <algorithm>

namespace uniscope::engine {

namespace {

// Screens may unmount themselves - or mount new ones - from inside these
// virtual callbacks; closing a menu is one update() away. So every pass
// walks a snapshot and re-checks membership before each call: push/erase can
// no longer invalidate the iteration itself, and a screen unmounted by an
// earlier callback is not stepped again. A screen mounted mid-pass first
// runs on the next frame. The host contract is unchanged: a screen must be
// unmounted before it is DESTROYED - a delete without remove() during a pass
// is still unreachable state.
bool stillMounted(const std::vector<UiScreen*>& screens, UiScreen* screen) {
    return std::find(screens.begin(), screens.end(), screen) != screens.end();
}

} // namespace

void UiStack::push(UiScreen* screen) {
    if (screen == nullptr) {
        return;
    }
    // Mounting the same screen twice would step and draw it twice a frame
    // (double-consumed input, double-speed animation), and one remove() would
    // leave the second copy mounted - a silent violation of the "remove
    // before destroy" contract the host cannot see.
    if (stillMounted(screens_, screen)) {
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
    const std::vector<UiScreen*> snapshot = screens_;
    for (UiScreen* screen : snapshot) {
        if (stillMounted(screens_, screen) && screen->visible()) {
            screen->layout(frame);
        }
    }
}

void UiStack::updateAll(const UiFrame& frame) {
    const std::vector<UiScreen*> snapshot = screens_;
    for (UiScreen* screen : snapshot) {
        if (stillMounted(screens_, screen) && screen->visible()) {
            screen->update(frame);
        }
    }
}

void UiStack::drawAll(const UiFrame& frame) {
    const std::vector<UiScreen*> snapshot = screens_;
    for (UiScreen* screen : snapshot) {
        if (stillMounted(screens_, screen) && screen->visible()) {
            screen->draw(frame);
        }
    }
}

} // namespace uniscope::engine
