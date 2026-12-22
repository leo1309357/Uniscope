/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxArchivesBrowsePanel.h"

#include "../CxSound.h"
#include "../CxAction.h"

#include "../CxLocalization.h"

#include "../layout/CxResponsiveLayout.h"
#include "../input/CxPointer.h"
#include "CxMenuDualTextRow.h"
#include "CxMenuTextRow.h"

#include <memory>
#include <string>

namespace uniscope::complexui {

namespace {

constexpr int kMaxVisibleRows = 4;

// What the rows can show. An id-only comparison is not enough: a rename
// leaves every id where it was, so the panel would conclude the list was
// unchanged and keep the old name on screen after the edit menu closed -
// which is exactly the bug this grew from. Same for the flag marker and the
// day stamp: the host formats both into the display lines, so the lines are
// what the comparison reads.
bool sameSaveList(const std::vector<CxSaveSummary>& a, const std::vector<CxSaveSummary>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t index = 0; index < a.size(); ++index) {
        if (a[index].id != b[index].id
            || a[index].displayName != b[index].displayName
            || a[index].flagEnabled != b[index].flagEnabled
            || a[index].secondaryLine != b[index].secondaryLine
            || a[index].detailLine != b[index].detailLine
            || a[index].lastWriteTicks != b[index].lastWriteTicks) {
            return false;
        }
    }
    return true;
}

std::string savePrimaryLabel(const CxSaveSummary& save, std::size_t index, std::size_t saveCount) {
    if (index == 0 && saveCount > 1) {
        return save.displayName + "  ·  " + tr("archive.latest");
    }
    return save.displayName;
}

} // namespace

CxArchivesBrowsePanel::CxArchivesBrowsePanel()
    : listGroup_(CxMenuListGroup::fromSpec({
          tr("archive.title"),
          tr("archive.empty"),
          {},
          kMaxVisibleRows,
      })) {}

std::string CxArchivesBrowsePanel::archiveCountText(int count) {
    if (count == 0) {
        return tr("archive.empty");
    }
    if (count == 1) {
        return tr("archive.count.one");
    }
    std::string text = tr("archive.count.many");
    const std::size_t placeholder = text.find("%d");
    if (placeholder != std::string::npos) {
        text.replace(placeholder, 2, std::to_string(count));
    }
    return text;
}

std::vector<std::unique_ptr<CxComponent>> CxArchivesBrowsePanel::buildRows() const {
    std::vector<std::unique_ptr<CxComponent>> rows;
    rows.reserve(saves_.size() + 1);

    for (std::size_t index = 0; index < saves_.size(); ++index) {
        const CxSaveSummary& save = saves_[index];
        auto row = std::make_unique<CxMenuDualTextRow>(
            savePrimaryLabel(save, index, saves_.size()),
            save.secondaryLine,
            CxAction::loadSave(static_cast<int>(index)),
            tr("archive.row.hint"));
        // The row's right hint says EDIT, so the tip is where the primary
        // action - resuming that expedition - is spelled out.
        row->setTip(tr("archive.row.tip"));
        rows.push_back(std::move(row));
    }

    auto newRow = std::make_unique<CxMenuTextRow>(tr("archive.new.title"), CxAction::createSave(), "+");
    newRow->setTip(tr("archive.new.tip"));
    rows.push_back(std::move(newRow));
    return rows;
}

void CxArchivesBrowsePanel::updateSelectionHeader(const CxContext& context) {
    // A launch that cannot write its save folder says so BEFORE the player
    // picks an echo: saving and deleting are both about to fail, and the
    // archive is where that matters. The per-row detail line keeps its job;
    // the warning line is the launch-level one.
    listGroup_.setWarningLine(
        !context.saveHealth.writable && !context.saveHealth.warning.empty()
            ? context.saveHealth.warning
            : std::string());

    const int selected = listGroup_.selectedRowIndex();
    const int saveCount = static_cast<int>(saves_.size());
    if (selected >= 0 && selected < saveCount) {
        listGroup_.setDetailLine(saves_[static_cast<std::size_t>(selected)].detailLine);
        return;
    }

    if (selected == saveCount && saveCount >= 0) {
        listGroup_.setDetailLine(tr("archive.new.detail"));
        return;
    }

    listGroup_.setDetailLine("");
}

void CxArchivesBrowsePanel::refresh(CxContext& context) {
    const std::vector<CxSaveSummary> latest =
        context.saveRepository != nullptr ? context.saveRepository->listArchives()
                                          : std::vector<CxSaveSummary>{};

    if (!sameSaveList(latest, saves_)) {
        saves_ = latest;
        listGroup_.replaceRows(buildRows());
    }

    listGroup_.setSubtitle(archiveCountText(static_cast<int>(saves_.size())));
    updateSelectionHeader(context);
}

void CxArchivesBrowsePanel::reset() {
    saves_.clear();
    listGroup_.reset();
    listGroup_.setSubtitle(tr("archive.empty"));
    listGroup_.setDetailLine("");
    listGroup_.setWarningLine("");
    listGroup_.replaceRows({});
}

void CxArchivesBrowsePanel::retranslate() {
    // The panel title and every row label are captured when the rows are built.
    // A language switch therefore rebuilds both; refresh() repopulates the real
    // list on the next update because saves_ was cleared.
    listGroup_.setTitle(tr("archive.title"));
    listGroup_.setSubtitle(tr("archive.empty"));
    listGroup_.setDetailLine("");
    listGroup_.setWarningLine("");
    saves_.clear();
    listGroup_.replaceRows(buildRows());
}

void CxArchivesBrowsePanel::refreshAfterListChange(CxContext& context) {
    refresh(context);
    const int saveCount = static_cast<int>(saves_.size());
    if (saveCount <= 0) {
        listGroup_.replaceRows({});
        return;
    }

    int selected = listGroup_.selectedRowIndex();
    if (selected > saveCount) {
        selected = saveCount;
    } else {
        selected = std::min(selected, std::max(0, saveCount - 1));
    }

    listGroup_.replaceRows(buildRows());
    listGroup_.setSelectedRowIndex(selected);
    updateSelectionHeader(context);
}

CxUpdateResult CxArchivesBrowsePanel::update(CxContext& context) {
    refresh(context);

    listGroup_.layout({context.aspect}, CxResponsiveLayout::fromAspect(context.aspect).menuPanel());

    if (context.input->pointer.valid && pointerRightClicked(context.input->pointer)) {
        const CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(context.aspect);
        const int row = listGroup_.rowIndexAtPointer(layout, context.input->pointer);
        if (row >= 0 && row < static_cast<int>(saves_.size())) {
            // Right-click opens the edit menu, which is where renaming,
            // duplicating and the console toggle live. Deleting is one of
            // its rows, behind the same confirmation it always had.
            postAction(CxAction::requestEditSave(row));
            playCxUi(context, CxFeedback::Back);
            return CxUpdateResult::Consumed;
        }
    }

    const CxUpdateResult result = listGroup_.update(context);
    updateSelectionHeader(context);

    const int saveCount = static_cast<int>(saves_.size());
    const int selected = listGroup_.selectedRowIndex();
    if (context.input->adjustLeft && selected >= 0 && selected < saveCount) {
        postAction(CxAction::requestEditSave(selected));
        playCxUi(context, CxFeedback::Back);
        return CxUpdateResult::Consumed;
    }

    if (const std::optional<CxAction> action = listGroup_.consumeAction(); action.has_value()) {
        postAction(*action);
        return CxUpdateResult::Consumed;
    }

    if (result == CxUpdateResult::Close) {
        return CxUpdateResult::Close;
    }

    return result;
}

void CxArchivesBrowsePanel::render(const RenderContext& ctx) const {
    listGroup_.render(ctx);
}

std::optional<CxAction> CxArchivesBrowsePanel::consumeAction() {
    return CxComponent::consumeAction();
}

} // namespace uniscope::complexui
