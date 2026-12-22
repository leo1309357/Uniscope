/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_ACTION_H
#define UNISCOPE_COMPLEXUI_CX_ACTION_H

#include <string>
#include <utility>

namespace uniscope::complexui {

enum class CxActionKind {
    None,
    Close,
    Quit,
    StartGame,
    ContinueGame,
    OpenArchives,
    OpenOptions,
    OpenKeyboardBindings,
    LoadSave,
    CreateSave,
    RequestDeleteSave,
    ConfirmDeleteSave,
    CancelDeleteSave,
    // The echo's edit menu: opened from the archive list by right-click.
    RequestEditSave,
    // The edit menu's own rows.
    RequestRenameSave,
    ConfirmRenameSave,
    CancelRenameSave,
    ToggleConsoleSave,
    DuplicateSave,
    CancelEditSave,
    // 文本输入框提交 / 取消。text 携带输入框交出的内容——
    // 打字的是输入框，应用的却是别处（存档仓库），所以内容必须跟着
    // 动作一起走。
    SubmitText,
    CancelText,
    // 会话级导航：重新开始这一局 / 退回主菜单。
    RestartGame,
    ReturnToMainMenu,
};

struct CxAction {
    CxActionKind kind = CxActionKind::None;
    int saveIndex = -1;
    // Free text carried with the action. A rename carries the new name here:
    // the name is what the field produced, and it has to survive the trip
    // through the action because the field that produced it is not the one
    // that applies it.
    std::string text;

    static CxAction none() { return {}; }
    static CxAction close() { return {CxActionKind::Close}; }
    static CxAction quit() { return {CxActionKind::Quit}; }
    static CxAction startGame() { return {CxActionKind::StartGame}; }
    static CxAction continueGame() { return {CxActionKind::ContinueGame}; }
    static CxAction openArchives() { return {CxActionKind::OpenArchives}; }
    static CxAction openOptions() { return {CxActionKind::OpenOptions}; }
    static CxAction openKeyboardBindings() { return {CxActionKind::OpenKeyboardBindings}; }
    static CxAction loadSave(int index) { return {CxActionKind::LoadSave, index}; }
    static CxAction createSave() { return {CxActionKind::CreateSave}; }
    static CxAction requestDeleteSave(int index) { return {CxActionKind::RequestDeleteSave, index}; }
    static CxAction confirmDeleteSave() { return {CxActionKind::ConfirmDeleteSave}; }
    static CxAction cancelDeleteSave() { return {CxActionKind::CancelDeleteSave}; }
    static CxAction requestEditSave(int index) { return {CxActionKind::RequestEditSave, index}; }
    static CxAction requestRenameSave() { return {CxActionKind::RequestRenameSave}; }
    static CxAction confirmRenameSave(std::string name) {
        CxAction action;
        action.kind = CxActionKind::ConfirmRenameSave;
        action.text = std::move(name);
        return action;
    }
    static CxAction cancelRenameSave() { return {CxActionKind::CancelRenameSave}; }
    static CxAction toggleConsoleSave() { return {CxActionKind::ToggleConsoleSave}; }
    static CxAction duplicateSave() { return {CxActionKind::DuplicateSave}; }
    static CxAction cancelEditSave() { return {CxActionKind::CancelEditSave}; }
    static CxAction submitText(std::string text) {
        CxAction action;
        action.kind = CxActionKind::SubmitText;
        action.text = std::move(text);
        return action;
    }
    static CxAction cancelText(std::string text) {
        CxAction action;
        action.kind = CxActionKind::CancelText;
        action.text = std::move(text);
        return action;
    }
    static CxAction restartGame() { return {CxActionKind::RestartGame}; }
    static CxAction returnToMainMenu() { return {CxActionKind::ReturnToMainMenu}; }
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
