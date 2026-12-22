/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_ENGINE_ENGINE_H
#define UNISCOPE_ENGINE_ENGINE_H

// The engine facade.
//
// Uniscope is a set of independent layers - a platform layer (window, clock,
// log, paths), a 2D device (GL surface, renderer, draw context) and the script
// runtimes. This class is the piece that owns them in the right order and
// hands one frame to a host:
//
//     begin the frame -> step the scripts and the UI -> the host draws the
//     world -> draw the UI over it -> present
//
// Two things are deliberately not here, because the layers below already have
// them:
//
//   * Input. `d2::Device` owns a GL surface, not an input queue, and a host
//     that needs touch, IME or gamepads builds its own `pal::IWindow` from
//     `platform()`. The only bit of input the scripts need is the "the player
//     confirmed" edge, and the host supplies it.
//   * Scenes and widgets. The engine drives screens through `UiStack`, and the
//     host decides what a screen is made of.

#include "uniscope/d2/Device.h"
#include "uniscope/d2/DeviceConfig.h"
#include "uniscope/engine/Scripting.h"
#include "uniscope/engine/UiStack.h"
#include "uniscope/pal/Platform.h"

#include <functional>
#include <memory>
#include <string>

namespace uniscope::pal {
class IPlatform;
}

namespace uniscope::d2 {
class Context2D;
class Renderer2D;
}

namespace uniscope::engine {

// How the engine is brought up. The platform half names the application and
// where its data lives; the device half is the window and the GL surface.
struct EngineOptions {
    pal::PlatformInit platform;
    d2::DeviceConfig device;
};

// What a frame knows about itself.
struct FrameInfo {
    // Monotonic, from the platform clock.
    double nowSeconds = 0.0;
    float deltaSeconds = 0.0f;
    float aspect = 1.0f;
    // The framebuffer in pixels - the size a layout that has to know about
    // pixels uses (0 before the engine is initialized).
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    // The "the player confirmed" edge this frame was stepped with.
    bool advance = false;
    // Whether a timeline or a dialogue is running.
    bool scriptsRunning = false;
};

// Polls this frame's "the player confirmed" edge. Called before the frame is
// stepped, so the scripts see the press on the frame it happened.
using ConfirmCallback = std::function<bool()>;

// Draws the world. Called after the scripts and the UI have been stepped and
// before the UI is drawn over the world.
using FrameCallback = std::function<void(const FrameInfo&)>;

class Engine {
public:
    Engine();
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Creates the platform, then the device. On failure `error`, when given,
    // receives the reason, and the engine is left shut down so that a second
    // call may try again.
    bool initialize(const EngineOptions& options, std::string* error = nullptr);
    void shutdown();
    bool running() const;

    // The platform services: clock, log and the path providers. nullptr before
    // initialize().
    pal::IPlatform* platform();
    // The GL surface and the 2D renderer. nullptr before initialize().
    d2::Device* device();
    // Shorthand for device()->context(), the rect-drawing API.
    d2::Context2D* context();

    // The scripts this engine can run, and the run in progress.
    ScriptLibrary& library();
    ScriptRuntime& runtime();

    // The screens the engine drives.
    UiStack& ui();
    // What each screen is told about the frame. step() fills everything but
    // hostInput, which the host may set beforehand and the engine passes
    // through untouched.
    UiFrame& uiFrame() { return uiFrame_; }
    const UiFrame& uiFrame() const { return uiFrame_; }

    // Steps the clock, the scripts and the UI, and returns this frame's timing.
    // `advance` is the edge-triggered "the player confirmed" signal.
    //
    // Call it directly when the host owns its own loop; run() calls it for you.
    FrameInfo step(bool advance);

    // Ends the frame: draws the UI over whatever the host drew, ends the draw
    // context and presents. The counterpart of step() for a host-owned loop.
    void present();

    // The whole loop: polls the confirm, makes the context current, steps, lets
    // the host draw the world, then presents. Returns when the surface asks to
    // close.
    //
    // Without `playerConfirmed` no frame is ever confirmed, which is what a
    // host that drives the runtime itself wants.
    void run(const FrameCallback& drawWorld, const ConfirmCallback& playerConfirmed = {});

private:
    std::unique_ptr<pal::IPlatform> platform_;
    std::unique_ptr<d2::Device> device_;
    ScriptLibrary library_;
    ScriptRuntime runtime_;
    UiStack ui_;
    UiFrame uiFrame_;
    double lastSeconds_ = 0.0;
    bool haveLastSeconds_ = false;
};

} // namespace uniscope::engine

#endif
