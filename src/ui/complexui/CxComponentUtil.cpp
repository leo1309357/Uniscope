#include "CxComponentUtil.h"

#include <algorithm>
#include <limits>

namespace uniscope::complexui {

void sortComponentsForPaint(std::vector<CxComponent*>& components) {
    std::sort(components.begin(), components.end(), [](const CxComponent* a, const CxComponent* b) {
        return a->layer() < b->layer();
    });
}

void sortComponentsForHitTest(std::vector<CxComponent*>& components) {
    std::sort(components.begin(), components.end(), [](const CxComponent* a, const CxComponent* b) {
        if (a->layer() != b->layer()) {
            return a->layer() > b->layer();
        }
        return a > b;
    });
}

int findTopmostHitIndex(const CxComponent* const* components, int count, d2::Vec2 point) {
    if (components == nullptr || count <= 0) {
        return -1;
    }

    int bestIndex = -1;
    int bestLayer = std::numeric_limits<int>::min();
    for (int index = 0; index < count; ++index) {
        const CxComponent* component = components[index];
        if (component == nullptr || component->layer() < 0 || !component->hitTest(point)) {
            continue;
        }
        if (component->layer() > bestLayer) {
            bestLayer = component->layer();
            bestIndex = index;
        }
    }
    return bestIndex;
}

} // namespace uniscope::complexui
