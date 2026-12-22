/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/d2/Timeline.h"

namespace uniscope::d2 {

void Timeline2D::addEvent(TimelineEvent2D event) {
    events_.push_back(std::move(event));
}

void Timeline2D::clear() {
    events_.clear();
}

void Timeline2D::update(float previousTime, float currentTime) {
    updateWrapped(previousTime, currentTime, 0.0f, false);
}

void Timeline2D::updateWrapped(float previousTime, float currentTime,
                               float duration, bool looping) {
    visitWrapped(previousTime, currentTime, duration, looping, [](const TimelineEvent2D& event) {
        if (event.action) {
            event.action();
        }
    });
}

void Timeline2D::visitWrapped(float previousTime, float currentTime, float duration, bool looping,
                              const std::function<void(const TimelineEvent2D&)>& visit) const {
    const auto range = [&](float from, float to) {
        for (const TimelineEvent2D& event : events_) {
            if (event.time > from && event.time <= to) {
                visit(event);
            }
        }
    };
    if (looping && duration > 0.0f && currentTime < previousTime) {
        range(previousTime, duration);
        range(0.0f, currentTime);
    } else {
        range(previousTime, currentTime);
    }
}

} // namespace uniscope::d2
