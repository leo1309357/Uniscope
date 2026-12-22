/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxLoadingWorldView.h"

#include "../CxTypes.h"
#include "../draw/CxPanelDraw.h"
#include "../layout/CxResponsiveLayout.h"
#include "../text/CxRichText.h"
#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

CxLoadingWorldView::CxLoadingWorldView() {
    auto background = std::make_unique<CxBackgroundFill>();
    background_ = background.get();
    addChild(std::move(background));

    auto progress = std::make_unique<CxProgressBar>();
    progressBar_ = progress.get();
    addChild(std::move(progress));

    auto stage = std::make_unique<CxShortText>(RichTextDocument::plain("", {}));
    stageText_ = stage.get();
    addChild(std::move(stage));

    assignSlot(0, CxSlotContainer::Slot::Header);
    assignSlot(1, CxSlotContainer::Slot::Content);
    assignSlot(2, CxSlotContainer::Slot::Footer);
}

void CxLoadingWorldView::update(float deltaSeconds, float targetProgress) {
    clockAnimation_.update(deltaSeconds, targetProgress);
    if (progressBar_ != nullptr) {
        progressBar_->setProgress(clockAnimation_.displayProgress());
    }
}

void CxLoadingWorldView::render(
    d2::Renderer2D& renderer,
    float aspect,
    float progress,
    const std::string& stageLabel,
    const ICxSettings* settings) const {
    (void)progress;
    const RenderContext ctx = makeRenderContext(renderer, aspect, settings);
    const LayoutRect panel = CxResponsiveLayout::fromAspect(aspect).menuPanel();
    // 载入界面的元素刻度 = 面板刻度 × 用户档位：面板本身已经被夹在屏幕里，
    // 里面的表盘/进度条/文字按档位一起放大。
    const float s = ctx.layout.metrics().uiScale;

    if (background_ != nullptr) {
        background_->render(ctx);
    }
    // drawCxBackgroundLayer() flushes (deactivates) the rect batch; restart it
    // so the panel below stays batched. See MainMenu::render for the same
    // load-dependent jank when this is missing.
    renderer.beginRectBatch(aspect);

    drawCxPanel(renderer, aspect, ctx.theme, panel);
    clockAnimation_.render(ctx, panel.centerX, panel.centerY + 0.08f * s, 0.12f * s);

    if (progressBar_ != nullptr) {
        LayoutRect barBounds{panel.centerX, panel.centerY - 0.12f * s, panel.halfWidth * 0.5f, 0.015f * s};
        const_cast<CxProgressBar*>(progressBar_)->layout({}, barBounds);
        progressBar_->render(ctx);
    }

    if (stageText_ != nullptr && !stageLabel.empty()) {
        const_cast<CxShortText*>(stageText_)->setDocument(
            RichTextDocument::plain(stageLabel, ctx.theme.textDim));
        LayoutRect textBounds{panel.centerX, panel.centerY - 0.22f * s, panel.halfWidth * 0.7f, 0.03f * s};
        const_cast<CxShortText*>(stageText_)->layout({}, textBounds);
        stageText_->render(ctx);
    }
}

} // namespace uniscope::complexui
