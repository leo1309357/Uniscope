#pragma once

#include "../CxLayoutRect.h"

#include <array>

namespace uniscope::complexui {

struct CxContext;

enum class CxPauseAction { None, Resume, Options, MainMenu };

struct CxPausePose {
    float x = 0.0f;
    float y = 0.0f;
    float angle = 0.0f;
};

struct CxPauseFrame {
    LayoutRect board;
    LayoutRect sheet;
    LayoutRect insert;
    std::array<LayoutRect, 3> rows;
    CxPausePose boardPose;
    CxPausePose sheetPose;
    float dim = 0.0f;
    float boardOpacity = 1.0f;
    float tear = 0.0f;
    float zoom = 0.0f;
    bool showBoard = true;
    bool showSheet = true;
    bool black = false;
};

// A modal surface whose actions are delivered only after their visual exit.
// Hosts supply the artwork, labels and destinations.
class CxPauseMenu {
public:
    static constexpr float backdropOpacity = 0.54f;

    void open(bool returningFromOptions = false);
    bool active() const { return phase_ != Phase::Closed; }
    CxPauseAction update(CxContext& context);
    CxPauseFrame frame(float aspect) const;
    LayoutRect rowBounds(float aspect, int row) const;
    int selectedRow() const { return selected_; }

private:
    enum class Phase { Closed, Enter, ReturnFromOptions, Ready, Toss, ToOptions, Tear, Zoom, Black };
    Phase phase_ = Phase::Closed;
    CxPauseAction action_ = CxPauseAction::None;
    float elapsed_ = 0.0f;
    int selected_ = 0;
    int hovered_ = -1;
};

} // namespace uniscope::complexui
// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }


