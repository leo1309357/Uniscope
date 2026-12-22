/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_TEXT_LABEL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_TEXT_LABEL_H

#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

struct TextLabelProps {
    std::string text;
    float centerX = 0.0f;
    float centerY = 0.0f;
    float scale = 0.012f;
    float maxWidth = 0.0f;
    bool useAccent = false;
    bool useDim = true;
};

// Legacy static text label. Prefer CxShortText or CxHeading for new screens.
class CxTextLabel final : public CxComponent {
public:
    explicit CxTextLabel(TextLabelProps props);

    static TextLabelProps titleProps(const std::string& text, float centerY, float scale = 0.024f);
    static TextLabelProps subtitleProps(const std::string& text, float centerY);
    static TextLabelProps hintProps(const std::string& text, float centerY);

    void render(const RenderContext& ctx) const override;

private:
    TextLabelProps props_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
