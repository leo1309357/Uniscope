#include "CxPauseMenu.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

namespace {

constexpr float enterDuration = 0.30f;
constexpr float tossDuration = 0.22f;
constexpr float windupDuration = 0.055f;
constexpr float optionsDuration = 0.18f;
constexpr float tearDuration = 0.40f;
constexpr float zoomDuration = 0.32f;
constexpr CxPauseAction actions[]{CxPauseAction::Resume, CxPauseAction::Options, CxPauseAction::MainMenu};

float progress(float elapsed, float duration) {
    return std::clamp(elapsed / duration, 0.0f, 1.0f);
}

float smooth(float t) {
    return t * t * (3.0f - 2.0f * t);
}

LayoutRect boardBounds(float aspect) {
    const float halfWidth = std::min(0.49f, aspect * 0.88f);
    return {0.0f, 0.0f, halfWidth, halfWidth / 0.72f};
}

float boardOffset(float aspect) {
    return 0.64f * std::clamp((aspect - 0.90f) / 0.52f, 0.0f, 1.0f);
}

LayoutRect localRowBounds(LayoutRect board, int row) {
    const float rowY = 0.29f - 0.31f * row - (row == 2 ? 0.10f : 0.0f);
    return {0.0f, board.halfHeight * rowY,
        board.halfWidth * 0.65f, board.halfHeight * 0.125f};
}

int rowAtPointer(float aspect, const PointerInput& pointer, const CxPauseMenu& menu) {
    for (int row = 0; row < 3; ++row) {
        if (pointerOver(menu.rowBounds(aspect, row), pointer)) {
            return row;
        }
    }
    return -1;
}

} // namespace

void CxPauseMenu::open(bool returningFromOptions) {
    *this = {};
    phase_ = returningFromOptions ? Phase::ReturnFromOptions : Phase::Enter;
    selected_ = returningFromOptions ? 1 : 0;
}

LayoutRect CxPauseMenu::rowBounds(float aspect, int row) const {
    LayoutRect bounds = localRowBounds(boardBounds(aspect), row);
    bounds.centerX += boardOffset(aspect);
    return bounds;
}

CxPauseAction CxPauseMenu::update(CxContext& context) {
    elapsed_ += std::max(0.0f, context.deltaSeconds);
    switch (phase_) {
    case Phase::Closed:
        return CxPauseAction::None;
    case Phase::Enter:
    case Phase::ReturnFromOptions:
        if (elapsed_ >= (phase_ == Phase::Enter ? enterDuration : optionsDuration)) {
            if (phase_ == Phase::ReturnFromOptions) {
                hovered_ = rowAtPointer(context.aspect, context.input->pointer, *this);
            }
            phase_ = Phase::Ready;
        }
        return CxPauseAction::None;
    case Phase::Toss:
    case Phase::ToOptions:
        if (elapsed_ >= (phase_ == Phase::Toss ? tossDuration : optionsDuration)) {
            phase_ = Phase::Closed;
            return action_;
        }
        return CxPauseAction::None;
    case Phase::Tear:
        if (elapsed_ >= tearDuration) {
            elapsed_ -= tearDuration;
            phase_ = Phase::Zoom;
        }
        return CxPauseAction::None;
    case Phase::Zoom:
        if (elapsed_ >= zoomDuration) {
            phase_ = Phase::Black;
        }
        return CxPauseAction::None;
    case Phase::Black:
        phase_ = Phase::Closed;
        return action_;
    case Phase::Ready:
        break;
    }

    const auto& input = *context.input;
    const int hit = rowAtPointer(context.aspect, input.pointer, *this);
    if (hit >= 0 && hit != hovered_) {
        selected_ = hit;
        playCxUi(context, CxFeedback::Move);
    }
    hovered_ = hit;
    if (input.selectDown != input.selectUp) {
        selected_ = (selected_ + (input.selectDown ? 1 : 2)) % 3;
        playCxUi(context, CxFeedback::Move);
    }
    if (input.cancel) {
        selected_ = 0;
    } else if (input.pointer.leftPressed && hit >= 0) {
        selected_ = hit;
    } else if (!input.confirm) {
        return CxPauseAction::None;
    }
    action_ = actions[selected_];
    switch (action_) {
    case CxPauseAction::Resume: phase_ = Phase::Toss; break;
    case CxPauseAction::Options: phase_ = Phase::ToOptions; break;
    case CxPauseAction::MainMenu: phase_ = Phase::Tear; break;
    case CxPauseAction::None: break;
    }
    elapsed_ = 0.0f;
    playCxUi(context, input.cancel ? CxFeedback::Back : CxFeedback::Confirm);
    return CxPauseAction::None;
}

CxPauseFrame CxPauseMenu::frame(float aspect) const {
    CxPauseFrame result;
    result.board = boardBounds(aspect);
    const auto [x, y, w, h] = result.board;
    result.sheet = {x, y - h * 0.06f, w * 0.86f, h * 0.80f};
    result.insert = {x, y - h * 0.06f, w * 0.84f, h * 0.78f};
    for (int row = 0; row < static_cast<int>(result.rows.size()); ++row) {
        result.rows[row] = localRowBounds(result.board, row);
    }
    const float restingX = boardOffset(aspect);
    result.boardPose.x = restingX;
    result.dim = backdropOpacity;
    switch (phase_) {
    case Phase::Enter: {
        const float t = progress(elapsed_, enterDuration);
        const float remaining = 1.0f - t;
        result.boardPose.y = (1.1f + h) * remaining * remaining * remaining
            - 0.060f * std::sin(3.14159f * t) * t;
        result.boardPose.angle = -0.17f * remaining * remaining;
        result.dim *= smooth(t);
        break;
    }
    case Phase::Toss: {
        const float lean = smooth(progress(elapsed_, windupDuration));
        const float t = progress(elapsed_ - windupDuration, tossDuration - windupDuration);
        result.boardPose.x += -0.07f * lean + (aspect + w + h + 0.25f) * t * t;
        result.boardPose.y = -0.04f * lean + (1.0f + w + h + 0.25f) * t * t;
        result.boardPose.angle = 0.18f * lean - 1.03f * t;
        result.dim *= 1.0f - smooth(t);
        break;
    }
    case Phase::ToOptions:
    case Phase::ReturnFromOptions: {
        const float t = smooth(progress(elapsed_, optionsDuration));
        const float away = phase_ == Phase::ToOptions ? t : 1.0f - t;
        result.boardPose.x *= 1.0f - away;
        result.boardPose.y = 0.085f * away;
        result.boardOpacity = 1.0f - away;
        break;
    }
    case Phase::Tear: {
        const float t = progress(elapsed_, tearDuration);
        result.tear = t;
        result.sheetPose.x = -(aspect + w + h) * t * t;
        result.sheetPose.y = -0.12f * t + 0.32f * t * t;
        result.sheetPose.angle = 0.43f * t;
        result.boardPose.angle = 0.035f * std::sin(3.14159f * t);
        break;
    }
    case Phase::Zoom:
        result.showSheet = false;
        result.zoom = smooth(progress(elapsed_, zoomDuration));
        break;
    case Phase::Black:
        result.black = true;
        break;
    case Phase::Closed:
        result.showBoard = false;
        result.showSheet = false;
        result.dim = 0.0f;
        break;
    case Phase::Ready:
        break;
    }
    return result;
}

} // namespace uniscope::complexui
