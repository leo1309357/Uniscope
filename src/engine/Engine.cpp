/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "uniscope/engine/Engine.h"

#include "uniscope/pal/Clock.h"

#include <algorithm>
#include <memory>
#include <utility>

namespace uniscope::engine {

Engine::Engine() {
    // The runtime borrows the library, so the binding is set up once and never
    // has to be remembered by the host.
    runtime_.setLibrary(&library_);
}

Engine::~Engine() {
    shutdown();
}

bool Engine::initialize(const EngineOptions& options, std::string* error) {
    const auto fail = [error](const std::string& message) {
        if (error != nullptr) {
            *error = message;
        }
        return false;
    };

    if (device_ != nullptr) {
        return fail("the engine is already initialized");
    }

    // The platform first: it owns the clock and the log the rest reports
    // through, and createPlatform registers it process-wide.
    std::string platformError;
    platform_ = pal::createPlatform(options.platform, &platformError);
    if (platform_ == nullptr) {
        return fail(platformError.empty() ? std::string("could not create the platform")
                                          : platformError);
    }

    device_ = std::make_unique<d2::Device>(options.device);
    if (!device_->valid()) {
        device_.reset();
        // A failed start must not leave a dead platform registered for every
        // other library that asks for the current one.
        if (pal::currentPlatform() == platform_.get()) {
            pal::setCurrentPlatform(nullptr);
        }
        platform_.reset();
        return fail("could not create the GL device");
    }

    haveLastSeconds_ = false;
    return true;
}

void Engine::shutdown() {
    if (device_ == nullptr && platform_ == nullptr) {
        return;
    }

    // The device's GL objects go before the platform that opened its window.
    device_.reset();
    if (pal::currentPlatform() == platform_.get()) {
        pal::setCurrentPlatform(nullptr);
    }
    platform_.reset();

    // The screens hold pointers that the host owns; dropping the stack is what
    // keeps a shutdown from looking like a live frame.
    ui_.clear();
    runtime_.stopTimeline();
    haveLastSeconds_ = false;
}

bool Engine::running() const {
    return device_ != nullptr && !device_->shouldClose();
}

pal::IPlatform* Engine::platform() {
    return platform_.get();
}

d2::Device* Engine::device() {
    return device_.get();
}

d2::Context2D* Engine::context() {
    return device_ != nullptr ? &device_->context() : nullptr;
}

ScriptLibrary& Engine::library() {
    return library_;
}

ScriptRuntime& Engine::runtime() {
    return runtime_;
}

UiStack& Engine::ui() {
    return ui_;
}

FrameInfo Engine::step(bool advance) {
    FrameInfo info;
    info.advance = advance;

    if (platform_ != nullptr) {
        info.nowSeconds = platform_->clock().nowSeconds();
    }
    // The first frame has no previous timestamp, so it reports a zero delta
    // rather than the whole time since the process started. The delta is
    // clamped like the renderer's frame-time EMA (0.25s): a window drag, a
    // breakpoint or an alt-tab would otherwise hand the scripts and the UI one
    // enormous step - a pv hold decrements in a single jump and animation
    // blends complete instantly. Physics keeps its own FixedClock budget.
    if (haveLastSeconds_ && info.nowSeconds > lastSeconds_) {
        info.deltaSeconds =
            std::min(static_cast<float>(info.nowSeconds - lastSeconds_), 0.25f);
    }
    lastSeconds_ = info.nowSeconds;
    haveLastSeconds_ = true;

    if (device_ != nullptr) {
        info.aspect = device_->framebufferAspect();
        info.framebufferWidth = device_->framebufferWidth();
        info.framebufferHeight = device_->framebufferHeight();
    }

    const bool wasRunning = runtime_.timelineActive() || runtime_.dialogueActive();
    runtime_.update(info.deltaSeconds, advance);
    info.scriptsRunning = wasRunning || runtime_.timelineActive() || runtime_.dialogueActive();

    // One frame description for every screen, so a screen never has to ask the
    // engine for the time twice. hostInput is the host's and is left alone.
    uiFrame_.nowSeconds = info.nowSeconds;
    uiFrame_.deltaSeconds = info.deltaSeconds;
    uiFrame_.aspect = info.aspect;
    uiFrame_.framebufferWidth = info.framebufferWidth;
    uiFrame_.framebufferHeight = info.framebufferHeight;

    ui_.layoutAll(uiFrame_);
    ui_.updateAll(uiFrame_);
    return info;
}

void Engine::present() {
    if (device_ == nullptr) {
        return;
    }
    ui_.drawAll(uiFrame_);
    device_->endFrame();
    device_->present();
}

void Engine::run(const FrameCallback& drawWorld, const ConfirmCallback& playerConfirmed) {
    while (running()) {
        // The confirm is polled first so that a press is seen by the scripts on
        // the frame it happened.
        const bool advance = playerConfirmed ? playerConfirmed() : false;

        device_->beginFrame();
        const FrameInfo info = step(advance);
        if (drawWorld) {
            drawWorld(info);
        }
        present();
    }
}

} // namespace uniscope::engine
