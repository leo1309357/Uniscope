/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COLLISION_CX_COLLISION_SHAPE_H
#define UNISCOPE_COMPLEXUI_COLLISION_CX_COLLISION_SHAPE_H

#include "../CxTypes.h"
#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"

#include <memory>

namespace uniscope::complexui {

class CxCollisionShape {
public:
    virtual ~CxCollisionShape() = default;
    virtual bool contains(d2::Vec2 point) const = 0;
    virtual LayoutRect bounds() const = 0;
    // In-place bounds update for layout refreshes. Returns false when the
    // shape cannot represent the rect, in which case the caller replaces it.
    // Lets per-frame layout() calls reuse the shape instead of allocating.
    virtual bool tryResetBounds(const LayoutRect& rect) {
        (void)rect;
        return false;
    }
};

class CxAabbShape final : public CxCollisionShape {
public:
    explicit CxAabbShape(LayoutRect rect);

    bool contains(d2::Vec2 point) const override;
    LayoutRect bounds() const override;
    bool tryResetBounds(const LayoutRect& rect) override;

private:
    LayoutRect rect_;
};

class CxCircleShape final : public CxCollisionShape {
public:
    CxCircleShape(float centerX, float centerY, float radius);

    bool contains(d2::Vec2 point) const override;
    LayoutRect bounds() const override;

private:
    float centerX_;
    float centerY_;
    float radius_;
};

class CxRoundedRectShape final : public CxCollisionShape {
public:
    CxRoundedRectShape(LayoutRect rect, float cornerRadius);

    bool contains(d2::Vec2 point) const override;
    LayoutRect bounds() const override;

private:
    LayoutRect rect_;
    float cornerRadius_;
};

bool layoutRectContains(const LayoutRect& rect, d2::Vec2 point);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
