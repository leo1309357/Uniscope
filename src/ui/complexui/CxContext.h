/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_CONTEXT_H
#define UNISCOPE_COMPLEXUI_CX_CONTEXT_H

#include "CxArchive.h"
#include "CxInput.h"
#include "CxSettings.h"
#include "input/CxPointerModal.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace uniscope::d2 {
class Renderer2D;
}

namespace uniscope::complexui {

class ICxMusicPlayer;

enum class CxFeedback {
    Move,
    Confirm,
    Back,
    Toggle,
    Adjust,
    Deny,
};

struct CxTooltipState;

// Per-frame bridge between ComplexUI screens and the owning application.
//
// Everything the host owns arrives as a pointer or an interface: the input
// frame, the settings store, the archive repository, the renderer. The
// engine never names a host type. `input` points at `inputStorage` by
// default; a host with a richer input frame (derived from CxInput) points it
// at that frame instead, so widgets read the host's input directly - one
// object, no per-frame copy, no slicing.
struct CxContext {
    CxInput inputStorage{};
    CxInput* input = &inputStorage;
    float aspect = 1.0f;
    float deltaSeconds = 0.0f;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    ICxSettings* settings = nullptr;
    std::function<void(CxFeedback)> playFeedback;
    uniscope::d2::Renderer2D* renderer = nullptr;
    ICxSaveRepository* saveRepository = nullptr;
    // Can this launch write its own save folder? Probed once at startup and
    // refreshed while the menus are up (O0). Screens say so up front rather
    // than letting the player discover it after a session that could not save.
    CxSaveHealth saveHealth{};
    int capturedKey = -1;
    CxTooltipState* tooltip = nullptr;
    // Active pointer modal for the current update pass, or nullptr. The
    // storage lives here (not inside the widget that owns the dropdown) so a
    // screen that is destroyed while the context is reused can never leave
    // `pointerModal` pointing at freed memory; the setter rebinds the pointer
    // to `&pointerModalStorage`.
    const CxPointerModal* pointerModal = nullptr;
    CxPointerModal pointerModalStorage{};
    std::optional<std::string> requestOpenUrl;
    ICxMusicPlayer* musicPlayer = nullptr;

    bool requestKeyCapture = false;
    // Set by CxContainer after routing pointer to a child; suppresses duplicate updatePointer calls.
    bool suppressPointerUpdate = false;
    bool requestApplyDisplay = false;
    bool requestApplyAudio = false;
    bool requestResetInput = false;
    bool requestPreloadCjkFont = false;
    // Set while a menu transition owns the screen. Widgets are still laid out
    // and drawn under it, but no UI feedback may fire: a tone triggered by a
    // stale frame would land on top of the transition's own sound.
    bool suppressAudioFeedback = false;
    // The save the player asked to load, as the host's opaque payload. The
    // host casts it back to its own type when it consumes the request.
    std::unique_ptr<CxSavePayload> requestedSaveLoad;

    CxContext() = default;
    CxContext(const CxContext&) = delete;
    CxContext& operator=(const CxContext&) = delete;

    // A moved-from context leaves its input pointer behind: rebind it when
    // it pointed at the source's own storage. A host that binds `input` to
    // its own member rebinds again in its own move operations.
    CxContext(CxContext&& other) noexcept
        : inputStorage(std::move(other.inputStorage)),
          input(other.input == &other.inputStorage ? &inputStorage : other.input),
          aspect(other.aspect),
          deltaSeconds(other.deltaSeconds),
          framebufferWidth(other.framebufferWidth),
          framebufferHeight(other.framebufferHeight),
          settings(other.settings),
          playFeedback(std::move(other.playFeedback)),
          renderer(other.renderer),
          saveRepository(other.saveRepository),
          saveHealth(std::move(other.saveHealth)),
          capturedKey(other.capturedKey),
          tooltip(other.tooltip),
          pointerModal(other.pointerModal == &other.pointerModalStorage
                  ? &pointerModalStorage
                  : other.pointerModal),
          pointerModalStorage(other.pointerModalStorage),
          requestOpenUrl(std::move(other.requestOpenUrl)),
          musicPlayer(other.musicPlayer),
          requestKeyCapture(other.requestKeyCapture),
          suppressPointerUpdate(other.suppressPointerUpdate),
          requestApplyDisplay(other.requestApplyDisplay),
          requestApplyAudio(other.requestApplyAudio),
          requestResetInput(other.requestResetInput),
          requestPreloadCjkFont(other.requestPreloadCjkFont),
          suppressAudioFeedback(other.suppressAudioFeedback),
          requestedSaveLoad(std::move(other.requestedSaveLoad)) {}

    CxContext& operator=(CxContext&& other) noexcept {
        if (this != &other) {
            inputStorage = std::move(other.inputStorage);
            input = other.input == &other.inputStorage ? &inputStorage : other.input;
            aspect = other.aspect;
            deltaSeconds = other.deltaSeconds;
            framebufferWidth = other.framebufferWidth;
            framebufferHeight = other.framebufferHeight;
            settings = other.settings;
            playFeedback = std::move(other.playFeedback);
            renderer = other.renderer;
            saveRepository = other.saveRepository;
            saveHealth = std::move(other.saveHealth);
            capturedKey = other.capturedKey;
            tooltip = other.tooltip;
            pointerModalStorage = other.pointerModalStorage;
            pointerModal = other.pointerModal == &other.pointerModalStorage
                ? &pointerModalStorage
                : other.pointerModal;
            requestOpenUrl = std::move(other.requestOpenUrl);
            musicPlayer = other.musicPlayer;
            requestKeyCapture = other.requestKeyCapture;
            suppressPointerUpdate = other.suppressPointerUpdate;
            requestApplyDisplay = other.requestApplyDisplay;
            requestApplyAudio = other.requestApplyAudio;
            requestResetInput = other.requestResetInput;
            requestPreloadCjkFont = other.requestPreloadCjkFont;
            suppressAudioFeedback = other.suppressAudioFeedback;
            requestedSaveLoad = std::move(other.requestedSaveLoad);
        }
        return *this;
    }
};

} // namespace uniscope::complexui

// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
