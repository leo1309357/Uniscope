/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxArchivesDeletePanel.h"

#include "../CxSound.h"
#include "../CxAction.h"
#include "../layout/CxResponsiveLayout.h"
#include "CxMenuTextRow.h"

#include "../CxLocalization.h"

#include <memory>
#include <system_error>

namespace uniscope::complexui {

namespace {

// The reason line the player reads when the delete did not happen. The generic
// "still in the archive" is only true and only useful when nothing more
// specific is known: an access-denied answer names the actual problem (the
// launch cannot write the save folder at all), and a vanished file names the
// stale-list case.
std::string deleteFailureText(const CxSaveRemoveResult& result) {
    if (result.error == std::make_error_code(std::errc::permission_denied)
        || result.error.value() == 5 /* ERROR_ACCESS_DENIED */) {
        return tr("archive.delete.failed.denied");
    }
    if (result.error == std::make_error_code(std::errc::no_such_file_or_directory)) {
        return tr("archive.delete.failed.gone");
    }
    return tr("archive.delete.failed.still");
}

} // namespace

CxArchivesDeletePanel::CxArchivesDeletePanel()
    : listGroup_(CxMenuListGroup::fromSpec({
          tr("archive.delete.title"),
          "",
          {},
          0,
      })) {
    rebuildRows();
}

void CxArchivesDeletePanel::retranslate() {
    listGroup_.setTitle(tr("archive.delete.title"));
    rebuildRows();
}

void CxArchivesDeletePanel::setSave(const CxSaveSummary& save) {
    save_ = save;
    rebuildRows();
}

void CxArchivesDeletePanel::rebuildRows() {
    if (save_.has_value()) {
        listGroup_.setSubtitle(save_->displayName);
        listGroup_.setDetailLine(save_->detailLine);
        listGroup_.setWarningLine(tr("archive.delete.warning"));
    } else {
        listGroup_.setSubtitle("");
        listGroup_.setDetailLine("");
        listGroup_.setWarningLine("");
    }

    std::vector<std::unique_ptr<CxComponent>> rows;
    rows.reserve(2);
    rows.push_back(std::make_unique<CxMenuTextRow>(tr("archive.delete.confirm"), CxAction::confirmDeleteSave()));
    rows.push_back(std::make_unique<CxMenuTextRow>(tr("archive.delete.cancel"), CxAction::cancelDeleteSave()));
    listGroup_.replaceRows(std::move(rows));
}

void CxArchivesDeletePanel::reset() {
    save_.reset();
    listGroup_.reset();
    rebuildRows();
}

CxUpdateResult CxArchivesDeletePanel::update(CxContext& context) {
    listGroup_.layout({context.aspect}, CxResponsiveLayout::fromAspect(context.aspect).menuPanel());
    const CxUpdateResult result = listGroup_.update(context);

    if (const std::optional<CxAction> action = listGroup_.consumeAction(); action.has_value()) {
        if (action->kind == CxActionKind::ConfirmDeleteSave) {
            // The answer the repository gives is the whole difference between
            // "the echo is gone" and "the echo is still there". Swallowing it
            // made a failed deletion look exactly like a successful one: the
            // menu went back to the list, the list still showed the echo, and
            // nothing told the player why.
            CxSaveRemoveResult result;
            if (save_.has_value() && context.saveRepository != nullptr) {
                result = context.saveRepository->removeArchiveDetailed(save_->id);
            }
            if (!result.removed) {
                // Stay on the confirmation screen and say what happened. The
                // echo is still in the archive, and the player is the one who
                // has to decide what to do about it. The reason is actionable
                // now (O3): "ACCESS DENIED" points at the launch environment,
                // "ALREADY GONE" at a stale list, and the generic wording is
                // kept only when nothing more specific is known.
                listGroup_.setWarningLine(deleteFailureText(result));
                playCxUi(context, CxFeedback::Deny);
                return CxUpdateResult::Consumed;
            }
        }
        postAction(*action);
        return CxUpdateResult::Consumed;
    }

    return result;
}

void CxArchivesDeletePanel::render(const RenderContext& ctx) const {
    listGroup_.render(ctx);
}

std::optional<CxAction> CxArchivesDeletePanel::consumeAction() {
    return CxComponent::consumeAction();
}

} // namespace uniscope::complexui
