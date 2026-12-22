/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_UI_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_UI_H

#include "CxContainer.h"
#include "CxStackContainer.h"

#include "../CxAction.h"
#include "../layout/CxConstraints.h"

#include <memory>
#include <string>
#include <vector>

namespace uniscope::complexui {

// 声明式构建：一棵组件树写成一条链。
//
//   auto row = CxUi::node(std::make_unique<CxButton>("START", CxAction::startGame()))
//                  .size(0.40f, 0.045f)
//                  .anchor(CxAnchorPoint::Center)
//                  .done();
//
// 链上的每一步都改的是这个节点自己的 CxConstraints——也就是 CxUI 布局
// 引擎读的那份声明。父容器拿到节点后，引擎照声明排布：flex 流里的按
// 方向与对齐排，锚定的不进 flex 流、按锚点相对父容器定位。
class CxUi {
public:
    class Node {
    public:
        explicit Node(std::unique_ptr<CxComponent> component)
            : component_(std::move(component)) {}

        // 锚点定位：设置后这个节点不进父容器的 flex 流，而是相对父容器
        // 的内容区按锚点 + 偏移定位。
        Node& anchor(CxAnchorPoint point, float offsetX = 0.0f, float offsetY = 0.0f) {
            CxConstraints c = component_->constraints();
            c.anchor = point;
            c.anchorOffsetX = offsetX;
            c.anchorOffsetY = offsetY;
            component_->setConstraints(c);
            return *this;
        }

        // 尺寸按父容器尺寸的百分比给（0.40 = 四成宽）。
        Node& size(float widthPercent, float heightPercent) {
            CxConstraints c = component_->constraints();
            c.widthPercent = widthPercent;
            c.heightPercent = heightPercent;
            component_->setConstraints(c);
            return *this;
        }

        Node& grow(float grow = 1.0f) {
            CxConstraints c = component_->constraints();
            c.flexGrow = grow;
            component_->setConstraints(c);
            return *this;
        }

        Node& gap(float gap) {
            CxConstraints c = component_->constraints();
            c.gap = gap;
            component_->setConstraints(c);
            return *this;
        }

        Node& padding(float all) {
            CxConstraints c = component_->constraints();
            c.paddingLeft = all;
            c.paddingRight = all;
            c.paddingTop = all;
            c.paddingBottom = all;
            component_->setConstraints(c);
            return *this;
        }

        Node& align(CxAlign main, CxAlign cross = CxAlign::Stretch) {
            CxConstraints c = component_->constraints();
            c.align = main;
            c.crossAlign = cross;
            component_->setConstraints(c);
            return *this;
        }

        Node& wrap(bool wrap = true) {
            CxConstraints c = component_->constraints();
            c.wrap = wrap;
            component_->setConstraints(c);
            return *this;
        }

        // 收尾：把节点交出去。
        std::unique_ptr<CxComponent> done() { return std::move(component_); }

    private:
        std::unique_ptr<CxComponent> component_;
    };

    static Node node(std::unique_ptr<CxComponent> component) {
        return Node(std::move(component));
    }

    // 竖排 / 横排容器。容器自己的方向与间距也是声明的一部分。
    static Node column(std::vector<std::unique_ptr<CxComponent>> children = {}) {
        auto container = std::make_unique<CxStackContainer>();
        for (std::unique_ptr<CxComponent>& child : children) {
            if (child != nullptr) {
                container->addChild(std::move(child));
            }
        }
        return Node(std::move(container));
    }

    static Node row(std::vector<std::unique_ptr<CxComponent>> children = {}) {
        auto container = std::make_unique<CxStackContainer>();
        container->setDirection(CxFlexDirection::Row);
        for (std::unique_ptr<CxComponent>& child : children) {
            if (child != nullptr) {
                container->addChild(std::move(child));
            }
        }
        return Node(std::move(container));
    }
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
