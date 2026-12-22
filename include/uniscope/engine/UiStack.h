/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_ENGINE_UI_STACK_H
#define UNISCOPE_ENGINE_UI_STACK_H

// The engine's UI slot.
//
// The engine owns the frame - the order, the layering and the timing - and a
// screen owns its own widget tree and what its widgets mean. That split is
// what lets a screen built on any widget framework be driven by the engine
// without the engine depending on that framework, which is the same reason
// the renderer takes rectangles rather than scenes.

#include <cstddef>
#include <vector>

namespace uniscope::engine {

// Everything a screen is told about the frame it is being drawn in.
struct UiFrame {
    double nowSeconds = 0.0;
    float deltaSeconds = 0.0f;
    float aspect = 1.0f;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    // The host's own per-frame input, handed through untouched: the engine has
    // no opinion about what a screen's input looks like.
    void* hostInput = nullptr;
};

// The engine's draw order, matching the layers the UI framework paints with.
enum class UiLayer {
    Background = 0,
    Chrome = 5,
    Content = 10,
    Interactive = 20,
    Overlay = 40,
    Modal = 50,
    Tooltip = 60,
};

// One screen the engine drives.
class UiScreen {
public:
    virtual ~UiScreen() = default;

    // Stable and host-facing: used in diagnostics and by the stack's lookups.
    virtual const char* name() const = 0;

    // Where the screen sits in the draw order. Defaults to UiLayer::Content.
    virtual int layer() const { return static_cast<int>(UiLayer::Content); }

    // Whether the screen wants the frame at all. An invisible screen is neither
    // laid out, updated, nor drawn.
    virtual bool visible() const { return true; }

    // Lay the screen out for this frame's size.
    virtual void layout(const UiFrame& frame) = 0;
    // Take this frame's input.
    virtual void update(const UiFrame& frame) = 0;
    // Draw. Called in layer order, after the host has drawn the world.
    virtual void draw(const UiFrame& frame) = 0;
};

// The screens the engine drives, ordered by layer and, within a layer, by the
// order they were mounted.
class UiStack {
public:
    // Mounts a screen. The stack keeps the pointer; the caller owns the screen
    // and must remove it before destroying it.
    void push(UiScreen* screen);
    // Unmounts the first entry that is this screen. False when it was not on
    // the stack.
    bool remove(UiScreen* screen);
    void clear();

    bool empty() const { return screens_.empty(); }
    std::size_t size() const { return screens_.size(); }

    // The screen drawn last among the visible ones - the one a click reaches
    // first. nullptr when nothing is visible.
    UiScreen* top() const;

    // The screens, in draw order.
    const std::vector<UiScreen*>& screens() const { return screens_; }

    void layoutAll(const UiFrame& frame);
    void updateAll(const UiFrame& frame);
    void drawAll(const UiFrame& frame);

private:
    // Kept in draw order, so the three passes and screens() agree.
    std::vector<UiScreen*> screens_;
};

} // namespace uniscope::engine

#endif
