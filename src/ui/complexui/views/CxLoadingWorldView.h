/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_VIEWS_CX_LOADING_WORLD_VIEW_H
#define UNISCOPE_COMPLEXUI_VIEWS_CX_LOADING_WORLD_VIEW_H

#include "../containers/CxSlotContainer.h"
#include "../components/CxBackgroundFill.h"
#include "../components/CxProgressBar.h"
#include "../components/CxShortText.h"
#include "../loading/CxClockLoadingAnimation.h"

#include <string>

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

class CxLoadingWorldView final : public CxSlotContainer {
public:
    CxLoadingWorldView();

    void update(float deltaSeconds, float targetProgress);
    void render(d2::Renderer2D& renderer, float aspect, float progress, const std::string& stageLabel, const ICxSettings* settings) const;

private:
    CxBackgroundFill* background_ = nullptr;
    CxProgressBar* progressBar_ = nullptr;
    CxShortText* stageText_ = nullptr;
    CxClockLoadingAnimation clockAnimation_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
