/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxArchivesEditPanel.h"

#include "../CxAction.h"
#include "../CxSound.h"
#include "../containers/CxUi.h"
#include "../layout/CxResponsiveLayout.h"
#include "CxMenuTextRow.h"

#include "../CxLocalization.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <utility>

namespace uniscope::complexui {

namespace {

// Long enough for a name a person would actually type, short enough that the
// row still fits the panel.
constexpr std::size_t kMaxNameBytes = 48;

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    std::size_t end = value.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }
    return value.substr(begin, end - begin);
}

} // namespace

CxArchivesEditPanel::CxArchivesEditPanel()
    : listGroup_(CxMenuListGroup::fromSpec({
          tr("archive.edit.title"),
          "",
          {},
          0,
      })) {
    rebuildRows();
}

void CxArchivesEditPanel::retranslate() {
    listGroup_.setTitle(tr("archive.edit.title"));
    rebuildRows();
}

void CxArchivesEditPanel::setSave(const CxSaveSummary& save) {
    save_ = save;
    renaming_ = false;
    rebuildRows();
}

void CxArchivesEditPanel::reset() {
    save_.reset();
    renaming_ = false;
    listGroup_.reset();
    rebuildRows();
}

void CxArchivesEditPanel::rebuildRows() {
    std::vector<std::unique_ptr<CxComponent>> rows;
    rows.reserve(RowCount);

    // Comment translated to English.
    // Comment translated to English.
    auto nameRow = std::make_unique<CxArchiveNameRow>(
        tr("archive.edit.name"),
        save_.has_value() ? save_->displayName : std::string{});
    nameRow_ = nameRow.get();
    rows.push_back(CxUi::node(std::move(nameRow)).done());

    auto flagRow = std::make_unique<CxArchiveToggleRow>(
        tr("archive.edit.console"),
        save_.has_value() && save_->flagEnabled);
    flagRow_ = flagRow.get();
    flagRow->setOnChange([this](bool enabled) { pendingFlag_ = enabled; });
    rows.push_back(CxUi::node(std::move(flagRow)).done());

    rows.push_back(CxUi::node(std::make_unique<CxMenuTextRow>(tr("archive.edit.duplicate"), CxAction::duplicateSave())).done());
    rows.push_back(CxUi::node(std::make_unique<CxMenuTextRow>(tr("archive.edit.delete"), CxAction::requestDeleteSave(0))).done());
    rows.push_back(CxUi::node(std::make_unique<CxMenuTextRow>(tr("archive.edit.cancel"), CxAction::cancelEditSave())).done());

    listGroup_.replaceRows(std::move(rows));

    if (save_.has_value()) {
        listGroup_.setSubtitle(save_->displayName);
        listGroup_.setDetailLine(save_->detailLine);
        listGroup_.setWarningLine("");
    } else {
        listGroup_.setSubtitle("");
        listGroup_.setDetailLine("");
        listGroup_.setWarningLine("");
    }
}

int CxArchivesEditPanel::indexOfEditedEntry(CxContext& context) const {
    if (!save_.has_value() || context.saveRepository == nullptr) {
        return -1;
    }
    const std::vector<CxSaveSummary> saves = context.saveRepository->listArchives();
    for (std::size_t index = 0; index < saves.size(); ++index) {
        if (saves[index].id == save_->id) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void CxArchivesEditPanel::beginRename() {
    if (!save_.has_value()) {
        return;
    }
    renaming_ = true;
    if (nameRow_ != nullptr) {
        nameRow_->setValue(save_->displayName);
        nameRow_->setEditing(true);
    }
    listGroup_.setWarningLine(tr("archive.edit.hint"));
}

void CxArchivesEditPanel::cancelRename(CxContext& context) {
    renaming_ = false;
    if (nameRow_ != nullptr) {
        nameRow_->setEditing(false);
        nameRow_->setValue(save_.has_value() ? save_->displayName : std::string{});
    }
    listGroup_.setWarningLine("");
    playCxUi(context, CxFeedback::Back);
}

void CxArchivesEditPanel::commitRename(CxContext& context, const std::string& name) {
    const std::string trimmed = trim(name);
    if (trimmed.empty()) {
        // A name of nothing is not a name. The edit stays open so the
        // player can type something.
        renaming_ = true;
        if (nameRow_ != nullptr) {
            nameRow_->setEditing(true);
        }
        return;
    }
    if (save_.has_value() && context.saveRepository != nullptr) {
        if (!context.saveRepository->renameArchive(save_->id, trimmed)) {
            return;
        }
        save_->displayName = trimmed;
    }
    renaming_ = false;
    if (nameRow_ != nullptr) {
        nameRow_->setEditing(false);
        nameRow_->setValue(save_.has_value() ? save_->displayName : trimmed);
    }
    listGroup_.setWarningLine("");
    if (save_.has_value()) {
        listGroup_.setSubtitle(save_->displayName);
    }
    playCxUi(context, CxFeedback::Confirm);
    postAction(CxAction::confirmRenameSave(trimmed));
}

void CxArchivesEditPanel::applyFlag(CxContext& context, bool enabled) {
    if (!save_.has_value() || context.saveRepository == nullptr) {
        return;
    }
    if (!context.saveRepository->setArchiveFlag(save_->id, enabled)) {
        // The write failed, so the box goes back to what the echo actually
        // says. A box that shows a state the echo does not have is worse than
        // no box.
        if (flagRow_ != nullptr) {
            flagRow_->setChecked(save_->flagEnabled);
        }
        return;
    }
    save_->flagEnabled = enabled;
    postAction(CxAction::toggleConsoleSave());
}

void CxArchivesEditPanel::duplicateEntry(CxContext& context) {
    if (!save_.has_value() || context.saveRepository == nullptr) {
        return;
    }
    std::string newId;
    if (!context.saveRepository->duplicateArchive(save_->id, newId)) {
        return;
    }
    postAction(CxAction::duplicateSave());
}

CxUpdateResult CxArchivesEditPanel::update(CxContext& context) {
    listGroup_.layout({context.aspect}, CxResponsiveLayout::fromAspect(context.aspect).menuPanel());

    // While a name is being typed the list is frozen: the selection cannot
    // move, because a list that moved mid-word would take the field with it.
    if (renaming_) {
        if (nameRow_ != nullptr) {
            nameRow_->update(context);
            // The field hands the name over as an action. That is the same
            // channel a button uses, so there is one way in and one way out.
            if (const std::optional<CxAction> action = nameRow_->consumeAction();
                action.has_value()) {
                if (action->kind == CxActionKind::SubmitText) {
                    commitRename(context, action->text);
                } else if (action->kind == CxActionKind::CancelText) {
                    cancelRename(context);
                }
            }
        }
        return CxUpdateResult::Consumed;
    }

    const CxUpdateResult result = listGroup_.update(context);

    // The console row flips itself and reports the state it landed on; the
    // write happens here, where the repository is. It is read after the list
    // has been updated, because that is the update that flipped the box.
    if (pendingFlag_.has_value()) {
        const bool enabled = *pendingFlag_;
        pendingFlag_.reset();
        applyFlag(context, enabled);
    }

    if (const std::optional<CxAction> action = listGroup_.consumeAction(); action.has_value()) {
        switch (action->kind) {
        case CxActionKind::DuplicateSave:
            duplicateEntry(context);
            return CxUpdateResult::Consumed;
        case CxActionKind::RequestDeleteSave: {
            const int index = indexOfEditedEntry(context);
            if (index >= 0) {
                postAction(CxAction::requestDeleteSave(index));
            } else {
                // The echo the menu is editing is not in the archive any more
                // (deleted from another window, or the list moved under the
                // menu). Answering nothing is what makes the DELETE row read
                // as a dead button: the press is spent, no confirmation ever
                // opens, and the menu looks broken. Say what happened instead.
                listGroup_.setWarningLine(tr("archive.edit.gone"));
                playCxUi(context, CxFeedback::Deny);
            }
            return CxUpdateResult::Consumed;
        }
        case CxActionKind::CancelEditSave:
            postAction(CxAction::cancelEditSave());
            return CxUpdateResult::Consumed;
        default:
            break;
        }
    }

    // The name row is a display and does not consume the confirm press, so
    // the panel watches the selection for it.
    if (context.input->confirm && listGroup_.selectedRowIndex() == NameRow) {
        beginRename();
        return CxUpdateResult::Consumed;
    }

    // Escape leaves the edit menu rather than the whole archive screen: the
    // player asked to edit one echo, and backing out of that should put them
    // back where they were.
    if (result == CxUpdateResult::Close) {
        postAction(CxAction::cancelEditSave());
        return CxUpdateResult::Consumed;
    }

    return result;
}

void CxArchivesEditPanel::render(const RenderContext& ctx) const {
    listGroup_.render(ctx);
}

std::optional<CxAction> CxArchivesEditPanel::consumeAction() {
    return CxComponent::consumeAction();
}

} // namespace uniscope::complexui
