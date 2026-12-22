/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_TEXT_TYPES_H
#define UNISCOPE_D2_TEXT_TYPES_H

// Text layout vocabulary shared by the renderer and the UI framework. Kept
// in a public header so UI headers can speak about alignment without pulling
// in the whole renderer.

namespace uniscope::d2 {

enum class TextAlign {
    Left,
    Center,
    Right
};

struct TextMetrics {
    float width = 0.0f;
    float height = 0.0f;
};

} // namespace uniscope::d2

#endif
