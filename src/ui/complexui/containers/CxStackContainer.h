/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_STACK_CONTAINER_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_STACK_CONTAINER_H

#include "CxContainer.h"

namespace uniscope::complexui {

class CxStackContainer final : public CxContainer {
public:
    CxStackContainer() {
        CxConstraints c;
        c.direction = CxFlexDirection::Column;
        setConstraints(c);
    }

    void setDirection(CxFlexDirection direction) {
        CxConstraints c = constraints();
        c.direction = direction;
        setConstraints(c);
    }

    void setGap(float gap) {
        CxConstraints c = constraints();
        c.gap = gap;
        setConstraints(c);
    }

    void setAlign(CxAlign align) {
        CxConstraints c = constraints();
        c.align = align;
        setConstraints(c);
    }

    void setCrossAlign(CxAlign crossAlign) {
        CxConstraints c = constraints();
        c.crossAlign = crossAlign;
        setConstraints(c);
    }

    void setWrap(bool wrap) {
        CxConstraints c = constraints();
        c.wrap = wrap;
        setConstraints(c);
    }
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
