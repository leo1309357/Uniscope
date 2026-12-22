/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPLEXUI_H
#define UNISCOPE_COMPLEXUI_COMPLEXUI_H

// ComplexUI module entry point.
//
// Architecture:
//   CxContext           - per-frame bridge to Application
//   CxTypes               - RenderContext, CxUpdateResult, LayoutRect
//   CxComponent           - declarative component tree
//   CxContainer           - composite nodes with children
//   layout/               - responsive layout, flex engine, viewport
//   collision/            - collision shapes, hit test tree, clip regions
//   containers/           - stack, grid, scroll, overlay, slot, window
//   effectors/            - visual effector interface and builtins
//   input/                - pointer, focus manager, modal capture
//   components/           - 30+ reusable widgets

#include "CxAction.h"
#include "CxComponent.h"
#include "CxComponentUtil.h"
#include "CxContext.h"
#include "CxTypes.h"
#include "CxUiLayer.h"
#include "collision/CxClipRegion.h"
#include "collision/CxCollisionShape.h"
#include "collision/CxHitTestTree.h"
#include "draw/CxBackgroundLayerDraw.h"
#include "draw/CxPanelDraw.h"
#include "draw/CxMusicPlayerDraw.h"
#include "containers/CxContainer.h"
#include "containers/CxGridContainer.h"
#include "containers/CxOverlayContainer.h"
#include "containers/CxScrollContainer.h"
#include "containers/CxSlotContainer.h"
#include "containers/CxStackContainer.h"
#include "containers/CxUi.h"
#include "containers/CxWindow.h"
#include "effectors/CxEffector.h"
#include "effectors/CxEffectorHost.h"
#include "effectors/builtin/CxFadeEffector.h"
#include "effectors/builtin/CxPulseEffector.h"
#include "effectors/builtin/CxSlideEffector.h"
#include "input/CxFocusManager.h"
#include "input/CxPointer.h"
#include "input/CxPointerModal.h"
#include "layout/CxAnchorLayout.h"
#include "layout/CxConstraints.h"
#include "layout/CxLayoutEngine.h"
#include "layout/CxResponsiveLayout.h"
#include "layout/CxViewport.h"
#include "theme/CxTheme.h"
#include "draw/CxSurfaceDraw.h"
#include "hud/CxHudDraw.h"
#include "hud/CxHudFormat.h"
#include "hud/CxHudLayout.h"
#include "hud/CxHudStyle.h"
#include "hud/CxHudVerticalStack.h"

#include "components/CxBackgroundFill.h"
#include "components/CxBadge.h"
#include "components/CxButton.h"
#include "components/CxButtonGroup.h"
#include "components/CxCheckbox.h"
#include "components/CxHeading.h"
#include "components/CxLongText.h"
#include "components/CxPanel.h"
#include "components/CxProgressBar.h"
#include "components/CxSeparator.h"
#include "components/CxShortText.h"
#include "components/CxSlider.h"
#include "components/CxArchivesBrowsePanel.h"
#include "components/CxArchivesDeletePanel.h"
#include "components/CxArchivesEditPanel.h"
#include "components/CxArchiveNameRow.h"
#include "components/CxArchiveToggleRow.h"
#include "components/CxDropdown.h"
#include "components/CxHyperlink.h"
#include "components/CxImage.h"
#include "components/CxMainMenuSubtitle.h"
#include "components/CxMainMenuTitle.h"
#include "components/CxMenuDualTextRow.h"
#include "components/CxMenuListGroup.h"
#include "components/CxMenuRow.h"
#include "draw/CxBgmPlayerDraw.h"
#include "components/CxBgmPlayerWidget.h"
#include "audio/CxMusicPlayer.h"
#include "text/CxScrollingText.h"
#include "text/CxTextWrap.h"
#include "components/CxMenuTextRow.h"
#include "components/CxControlBindingRowComponent.h"
#include "components/CxResetControlsRowComponent.h"
#include "components/CxTextLabel.h"
#include "components/CxTextField.h"
#include "components/CxRadioButton.h"
#include "components/CxSettingsFieldRow.h"
#include "components/CxTabGroup.h"
#include "loading/CxClockLoadingAnimation.h"
#include "loading/CxLoadingScreenLayout.h"
#include "views/CxLoadingWorldView.h"

#endif
