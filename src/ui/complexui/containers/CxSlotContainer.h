/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_SLOT_CONTAINER_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_SLOT_CONTAINER_H

#include "CxContainer.h"

#include <string>
#include <unordered_map>

namespace uniscope::complexui {

class CxSlotContainer : public CxContainer {
public:
    enum class Slot {
        Header,
        Content,
        Footer,
        Custom
    };

    void assignSlot(std::size_t childIndex, Slot slot);
    void assignSlot(std::size_t childIndex, const std::string& name);
    void setSlotWeight(Slot slot, float weight);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;

private:
    struct SlotInfo {
        Slot slot = Slot::Content;
        std::string name;
        float weight = 1.0f;
    };

    std::vector<SlotInfo> slotInfo_;
    std::unordered_map<Slot, float> slotWeights_{
        {Slot::Header, 0.15f},
        {Slot::Content, 0.70f},
        {Slot::Footer, 0.15f},
    };
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
