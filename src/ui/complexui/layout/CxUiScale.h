/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_UI_SCALE_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_UI_SCALE_H

namespace uniscope::complexui {

// UI 缩放档位（配合锚点系统一起决定面板 / HUD / 组件元素的视觉大小）。
//
// 档位的底层整数就是要写进设置文件的值：0 = 自动，1/2/3 = 元素放大倍数，
// 4 = 最大。倍数以"当前外观"为基准：1 就是 1080p 上的既有版面，2/3/4 把
// 文字、行距、槽位、HUD 边条一起放大同样的倍数。放大的部分被屏幕边界和
// 安全区夹住，所以面板不会跑出屏幕，内容改成滚动。
enum class CxUiScaleMode : int {
    Auto = 0,
    Scale1 = 1,
    Scale2 = 2,
    Scale3 = 3,
    Maximum = 4,
    Count = 5,
};

// 一帧的视口读数。"自动"档只看这两个量：像素分辨率与物理像素密度。
// displayDpi <= 0 表示平台没有给出密度（桌面窗口通常如此），此时按参考
// 密度处理，档位就只由分辨率决定。
struct CxUiViewport {
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    float displayDpi = 0.0f;
};

// 档位 ⇄ 乘数，以及"当前帧乘数"的唯一来源。
//
// 每帧由宿主（游戏主循环）调用一次 beginFrame()：此后同一帧里所有
// 布局与文字读数都经 CxResponsiveLayout::fromAspect() / factor() 取到同一个
// 乘数。没有调用过 beginFrame() 的场合（自检、工具、离线渲染）乘数是 1，
// 也就是既有外观不变。
class CxUiScale {
public:
    // 支持的乘数范围。Maximum 档就是 kMaxFactor。
    static constexpr float kMinFactor = 1.0f;
    static constexpr float kMaxFactor = 4.0f;

    // 自动档的参考量：短边 1080 像素、密度 96 dpi 时乘数为 1（1080p 桌面
    // 就是既有外观）。分辨率越高、屏幕密度越高（同样分辨率的屏幕越小），
    // 乘数越大——高分辨率小屏幕正是需要更大 UI 的场合。
    static constexpr float kReferenceShortSide = 1080.0f;
    static constexpr float kReferenceDpi = 96.0f;

    // "最大"档的下限：UI 的虚拟短边（= 视口短边 ÷ 乘数）不得低于这个
    // 像素数。比这更粗的 UI 一屏放不下几个元素，再大就不是"合适"了。
    static constexpr float kMinVirtualShortSide = 360.0f;

    // 视口读数的短边像素数（横屏取高、竖屏取宽）；两轴都未知时返回 0。
    static float shortSide(const CxUiViewport& viewport);

    // 设置文件里的整数 → 档位。未知值一律按自动档处理。
    static CxUiScaleMode modeFromSetting(int value);

    // 档位 → 乘数。Scale1/2/3 是明确的整数倍率，但同样被这块屏幕放得下的
    // 上限（maxFactor）夹住：选 3 而屏幕只放得下 2 时，UI 停在 2，而不是让
    // 标题和按钮跑出屏幕。Maximum 就是那个上限本身。
    static float resolve(CxUiScaleMode mode, const CxUiViewport& viewport);
    static float resolveForSetting(int value, const CxUiViewport& viewport);

    // 自动档的乘数：短边 / 参考短边 × 密度 / 参考密度，向下取整，再夹进
    // [1, maxFactor()]。视口未知时返回 1（既有外观）。
    static float autoFactor(const CxUiViewport& viewport);

    // "最大"档的乘数：视口短边除以 kMinVirtualShortSide，向下取整并夹进
    // [1, kMaxFactor]。它同时是所有档位的上限：UI 的虚拟短边低于这个下限时，
    // 一屏放不下几个元素（菜单的标题、副标题、按钮栈会跑出屏幕），所以更
    // 大的档位在这块屏幕上没有意义，一律收到这里。视口未知时不缩水。
    static float maxFactor(const CxUiViewport& viewport);

    // 每帧一次：把档位和视口换算成乘数存起来，供整个 UI 层读取。
    static void beginFrame(CxUiScaleMode mode, const CxUiViewport& viewport);
    static void beginFrameForSetting(int value, const CxUiViewport& viewport);

    // 当前帧的乘数（从未 beginFrame 过时为 1）。
    static float factor();
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
