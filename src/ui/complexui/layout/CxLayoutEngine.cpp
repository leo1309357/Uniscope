/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxLayoutEngine.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace uniscope::complexui {

namespace {

float resolveChildWidth(const CxMeasureResult& measure, const CxConstraints& child, float parentWidth) {
    if (child.widthPercent > 0.0f && parentWidth > 0.0f) {
        return parentWidth * child.widthPercent;
    }
    if (child.flexBasis > 0.0f) {
        return child.flexBasis;
    }
    return measure.width;
}

float resolveChildHeight(const CxMeasureResult& measure, const CxConstraints& child, float parentHeight) {
    if (child.heightPercent > 0.0f && parentHeight > 0.0f) {
        return parentHeight * child.heightPercent;
    }
    if (child.flexBasis > 0.0f) {
        return child.flexBasis;
    }
    return measure.height;
}

} // namespace

LayoutRect insetRect(const LayoutRect& bounds, const CxConstraints& constraints) {
    return {
        bounds.centerX,
        bounds.centerY,
        std::max(0.0f, bounds.halfWidth - constraints.paddingLeft - constraints.paddingRight),
        std::max(0.0f, bounds.halfHeight - constraints.paddingTop - constraints.paddingBottom)
    };
}

LayoutRect layoutSlot(
    const LayoutRect& contentBounds,
    CxFlexDirection direction,
    int index,
    int count,
    float childWidth,
    float childHeight,
    float gap) {
    if (count <= 0) {
        return contentBounds;
    }

    const float totalGap = gap * static_cast<float>(std::max(0, count - 1));
    if (direction == CxFlexDirection::Column) {
        const float slotTop = contentBounds.centerY + contentBounds.halfHeight
            - static_cast<float>(index) * (childHeight + gap);
        const float centerY = slotTop - childHeight * 0.5f;
        return {contentBounds.centerX, centerY, contentBounds.halfWidth, childHeight * 0.5f};
    }

    const float slotLeft = contentBounds.centerX - contentBounds.halfWidth
        + static_cast<float>(index) * (childWidth + gap);
    const float centerX = slotLeft + childWidth * 0.5f;
    (void)totalGap;
    return {centerX, contentBounds.centerY, childWidth * 0.5f, contentBounds.halfHeight};
}

CxMeasureResult measureStack(
    const CxConstraints& constraints,
    const CxMeasureResult* children,
    int childCount,
    const CxConstraints* childConstraints) {
    CxMeasureResult result{};
    if (childCount <= 0) {
        return result;
    }

    const float parentContentWidth = constraints.maxWidth > 0.0f ? constraints.maxWidth : 0.0f;
    const float parentContentHeight = constraints.maxHeight > 0.0f ? constraints.maxHeight : 0.0f;

    // Comment translated to English.
    // Comment translated to English.
    int flowCount = 0;
    for (int i = 0; i < childCount; ++i) {
        const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[i] : CxConstraints{};
        if (childConstraint.anchor == CxAnchorPoint::None) {
            ++flowCount;
        }
    }
    if (flowCount <= 0) {
        return result;
    }

    const float gap = constraints.gap * static_cast<float>(std::max(0, flowCount - 1));

    if (constraints.direction == CxFlexDirection::Column) {
        float maxWidth = 0.0f;
        float totalHeight = gap;
        float totalFlexGrow = 0.0f;
        for (int i = 0; i < childCount; ++i) {
            const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[i] : CxConstraints{};
            if (childConstraint.anchor != CxAnchorPoint::None) {
                continue;
            }
            const float width = resolveChildWidth(children[i], childConstraint, parentContentWidth);
            const float height = resolveChildHeight(children[i], childConstraint, parentContentHeight);
            maxWidth = std::max(maxWidth, width);
            totalHeight += height;
            totalFlexGrow += childConstraint.flexGrow;
        }
        if (totalFlexGrow > 0.0f && parentContentHeight > totalHeight) {
            totalHeight = parentContentHeight;
        }
        result.width = maxWidth + constraints.paddingLeft + constraints.paddingRight;
        result.height = totalHeight + constraints.paddingTop + constraints.paddingBottom;
    } else {
        float maxHeight = 0.0f;
        float totalWidth = gap;
        float totalFlexGrow = 0.0f;
        for (int i = 0; i < childCount; ++i) {
            const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[i] : CxConstraints{};
            if (childConstraint.anchor != CxAnchorPoint::None) {
                continue;
            }
            const float width = resolveChildWidth(children[i], childConstraint, parentContentWidth);
            const float height = resolveChildHeight(children[i], childConstraint, parentContentHeight);
            maxHeight = std::max(maxHeight, height);
            totalWidth += width;
            totalFlexGrow += childConstraint.flexGrow;
        }
        if (totalFlexGrow > 0.0f && parentContentWidth > totalWidth) {
            totalWidth = parentContentWidth;
        }
        result.width = totalWidth + constraints.paddingLeft + constraints.paddingRight;
        result.height = maxHeight + constraints.paddingTop + constraints.paddingBottom;
    }

    if (constraints.maxWidth > 0.0f) {
        result.width = std::min(result.width, constraints.maxWidth);
    }
    if (constraints.maxHeight > 0.0f) {
        result.height = std::min(result.height, constraints.maxHeight);
    }
    result.width = std::max(result.width, constraints.minWidth);
    result.height = std::max(result.height, constraints.minHeight);
    return result;
}

void layoutStack(
    const LayoutRect& bounds,
    const CxConstraints& constraints,
    const CxMeasureResult* childMeasures,
    LayoutRect* outSlots,
    int childCount,
    const CxConstraints* childConstraints) {
    if (childCount <= 0 || outSlots == nullptr || childMeasures == nullptr) {
        return;
    }

    LayoutRect content = insetRect(bounds, constraints);
    const float contentWidth = content.halfWidth * 2.0f;
    const float contentHeight = content.halfHeight * 2.0f;

    // Comment translated to English.
    // Comment translated to English.
    std::vector<int> flow;
    flow.reserve(static_cast<std::size_t>(childCount));
    for (int i = 0; i < childCount; ++i) {
        const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[i] : CxConstraints{};
        if (childConstraint.anchor != CxAnchorPoint::None) {
            const float width = resolveChildWidth(childMeasures[i], childConstraint, contentWidth);
            const float height = resolveChildHeight(childMeasures[i], childConstraint, contentHeight);
            const LayoutRect measureRect{0.0f, 0.0f, width * 0.5f, height * 0.5f};
            outSlots[i] = anchorChild(
                content,
                measureRect,
                childConstraint.anchor,
                childConstraint.anchorOffsetX,
                childConstraint.anchorOffsetY);
            continue;
        }
        flow.push_back(i);
    }

    const int flowCount = static_cast<int>(flow.size());
    if (flowCount <= 0) {
        return;
    }

    std::vector<float> resolvedWidths(static_cast<std::size_t>(flowCount));
    std::vector<float> resolvedHeights(static_cast<std::size_t>(flowCount));
    float totalFlexGrow = 0.0f;
    float fixedMainSize = constraints.gap * static_cast<float>(std::max(0, flowCount - 1));

    for (int j = 0; j < flowCount; ++j) {
        const int index = flow[static_cast<std::size_t>(j)];
        const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[index] : CxConstraints{};
        resolvedWidths[static_cast<std::size_t>(j)] =
            resolveChildWidth(childMeasures[index], childConstraint, contentWidth);
        resolvedHeights[static_cast<std::size_t>(j)] =
            resolveChildHeight(childMeasures[index], childConstraint, contentHeight);
        if (constraints.direction == CxFlexDirection::Column) {
            fixedMainSize += resolvedHeights[static_cast<std::size_t>(j)];
            totalFlexGrow += childConstraint.flexGrow;
        } else {
            fixedMainSize += resolvedWidths[static_cast<std::size_t>(j)];
            totalFlexGrow += childConstraint.flexGrow;
        }
    }

    const float mainAxisAvailable = constraints.direction == CxFlexDirection::Column ? contentHeight : contentWidth;
    const float extraSpace = std::max(0.0f, mainAxisAvailable - fixedMainSize);

    if (constraints.direction == CxFlexDirection::Column) {
        for (int j = 0; j < flowCount; ++j) {
            const int index = flow[static_cast<std::size_t>(j)];
            const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[index] : CxConstraints{};
            if (childConstraint.flexGrow > 0.0f && totalFlexGrow > 0.0f) {
                resolvedHeights[static_cast<std::size_t>(j)] +=
                    extraSpace * (childConstraint.flexGrow / totalFlexGrow);
            }
        }

        float totalChildHeight = constraints.gap * static_cast<float>(std::max(0, flowCount - 1));
        for (int j = 0; j < flowCount; ++j) {
            totalChildHeight += resolvedHeights[static_cast<std::size_t>(j)];
        }

        float cursorY = content.centerY + content.halfHeight;
        if (constraints.align == CxAlign::Center) {
            cursorY -= (contentHeight - totalChildHeight) * 0.5f;
        } else if (constraints.align == CxAlign::End) {
            cursorY -= contentHeight - totalChildHeight;
        }

        for (int j = 0; j < flowCount; ++j) {
            const int index = flow[static_cast<std::size_t>(j)];
            const float childHeight = resolvedHeights[static_cast<std::size_t>(j)];
            const float centerY = cursorY - childHeight * 0.5f;
            float halfWidth = content.halfWidth;
            float centerX = content.centerX;
            const float childWidth = resolvedWidths[static_cast<std::size_t>(j)];
            if (constraints.crossAlign == CxAlign::Center) {
                halfWidth = childWidth * 0.5f;
            } else if (constraints.crossAlign == CxAlign::End) {
                centerX = content.centerX + content.halfWidth - childWidth * 0.5f;
                halfWidth = childWidth * 0.5f;
            } else if (constraints.crossAlign == CxAlign::Start) {
                centerX = content.centerX - content.halfWidth + childWidth * 0.5f;
                halfWidth = childWidth * 0.5f;
            }
            outSlots[index] = {centerX, centerY, halfWidth, childHeight * 0.5f};
            cursorY -= childHeight + constraints.gap;
        }
        return;
    }

    for (int j = 0; j < flowCount; ++j) {
        const int index = flow[static_cast<std::size_t>(j)];
        const CxConstraints childConstraint = childConstraints != nullptr ? childConstraints[index] : CxConstraints{};
        if (childConstraint.flexGrow > 0.0f && totalFlexGrow > 0.0f) {
            resolvedWidths[static_cast<std::size_t>(j)] +=
                extraSpace * (childConstraint.flexGrow / totalFlexGrow);
        }
    }

    float totalChildWidth = constraints.gap * static_cast<float>(std::max(0, flowCount - 1));
    for (int j = 0; j < flowCount; ++j) {
        totalChildWidth += resolvedWidths[static_cast<std::size_t>(j)];
    }

    float cursorX = content.centerX - content.halfWidth;
    if (constraints.align == CxAlign::Center) {
        cursorX += (contentWidth - totalChildWidth) * 0.5f;
    } else if (constraints.align == CxAlign::End) {
        cursorX += contentWidth - totalChildWidth;
    }

    for (int j = 0; j < flowCount; ++j) {
        const int index = flow[static_cast<std::size_t>(j)];
        const float childWidth = resolvedWidths[static_cast<std::size_t>(j)];
        const float centerX = cursorX + childWidth * 0.5f;
        float halfHeight = content.halfHeight;
        float centerY = content.centerY;
        const float childHeight = resolvedHeights[static_cast<std::size_t>(j)];
        if (constraints.crossAlign == CxAlign::Center) {
            halfHeight = childHeight * 0.5f;
        } else if (constraints.crossAlign == CxAlign::End) {
            centerY = content.centerY - content.halfHeight + childHeight * 0.5f;
            halfHeight = childHeight * 0.5f;
        } else if (constraints.crossAlign == CxAlign::Start) {
            centerY = content.centerY + content.halfHeight - childHeight * 0.5f;
            halfHeight = childHeight * 0.5f;
        }
        outSlots[index] = {centerX, centerY, childWidth * 0.5f, halfHeight};
        cursorX += childWidth + constraints.gap;
    }
}

} // namespace uniscope::complexui
