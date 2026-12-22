/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_SETTINGS_H
#define UNISCOPE_COMPLEXUI_CX_SETTINGS_H

// The settings contract between ComplexUI and its host.
//
// Widgets need three things from a settings store: the theme to draw with,
// the menu scroll preference, and the ability to edit option fields and key
// bindings. What a "field" or an "action" IS belongs to the host: the widget
// passes the host-defined ids it was constructed with straight back, and the
// host answers with labels, choices and changes. The engine never names a
// game-specific option.

#include <string>
#include <vector>

namespace uniscope::complexui {

// The palette ids the theme table bakes. A host stores one of these (or an
// integer that maps onto it) in its own settings file.
enum class CxThemeId {
    Amber,
    Aqua,
    Crimson,
    Mono,
    Jade,
    Violet,
    Slate,
    Sunset,
    Moss,
    DeepSea,
    Blush,
    Brass,
    Count
};

// What one settings edit did, and what the host should re-apply because of
// it. `changed` is false when the edit was a no-op (a slider already at its
// end, a choice already selected).
struct CxSettingsChange {
    bool changed = false;
    bool applyDisplay = false;
    bool applyAudio = false;
};

class ICxSettings {
public:
    virtual ~ICxSettings() = default;

    virtual CxThemeId theme() const = 0;
    virtual bool invertMenuScroll() const = 0;

    // Option fields. `field` is a host-defined id handed back unchanged.
    virtual bool fieldHasChoices(int field) const = 0;
    virtual std::string fieldLabel(int field) const = 0;
    virtual std::string fieldValueText(int field) const = 0;
    virtual std::vector<std::string> fieldChoiceLabels(int field) const = 0;
    virtual int fieldChoiceIndex(int field) const = 0;
    // 0..1 for a slider field; -1 when the field has no slider.
    virtual float fieldSliderValue(int field) const = 0;
    virtual CxSettingsChange adjustField(int field, int direction) = 0;
    virtual CxSettingsChange setFieldChoice(int field, int index) = 0;
    virtual CxSettingsChange setFieldSlider(int field, float value) = 0;

    // Key bindings. `action` is a host-defined id handed back unchanged;
    // `key` is a stable platform key code (uniscope::pal::key values).
    virtual bool actionRebindable(int action) const = 0;
    virtual std::string actionLabel(int action) const = 0;
    virtual std::string fixedActionBindingLabel(int action) const = 0;
    virtual int boundKey(int action) const = 0;
    virtual void setBoundKey(int action, int key) = 0;
    virtual void resetControls() = 0;
};

} // namespace uniscope::complexui

// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
