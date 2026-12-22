/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_WINDOW_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_WINDOW_H

#include "CxSlotContainer.h"

#include <string>

namespace uniscope::complexui {

class CxWindow final : public CxSlotContainer {
public:
    explicit CxWindow(std::string title);

    void setTitle(std::string title);
    const std::string& title() const { return title_; }

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;

private:
    std::string title_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
