/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_TEXT_FIELD_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_TEXT_FIELD_H

#include "../CxAction.h"
#include "../CxComponent.h"

#include <functional>
#include <string>

namespace uniscope::complexui {

// 文本输入框。
//
// 它是声明式容器树里的一个普通节点：父容器照常排布它，它照常参加命中
// 测试。它和按钮一样把结果交给 Action 系统——输入框自己不决定"提交了
// 之后要干什么"，那是宿主的活。
//
// 编辑状态由宿主掌控：宿主调 setEditing(true) 让它开始接收按键，调
// setEditing(false) 收工。输入框自己只负责把按键变成字符、删除、提交
// 与取消这四件事。
class CxTextField final : public CxComponent {
public:
    explicit CxTextField(
        std::string placeholder = std::string(),
        CxAction submitAction = CxAction::none(),
        CxAction cancelAction = CxAction::none());

    void setValue(std::string value);
    const std::string& value() const { return value_; }
    void setPlaceholder(std::string placeholder);
    const std::string& placeholder() const { return placeholder_; }

    void setEditing(bool editing);
    bool editing() const { return editing_; }

    // 上限按字节算，但截断永远落在码点边界上（汉字不会被切掉半个）。
    void setMaxBytes(std::size_t maxBytes);
    std::size_t maxBytes() const { return maxBytes_; }

    // 每敲一个键就报一次当前内容。
    void setOnChange(std::function<void(const std::string&)> onChange);

    // 是否画输入框自己的底板（凹槽）。嵌在菜单行里时关掉：那一行已经
    // 有自己的底板，再嵌一个井会变成两层框。
    void setShowWell(bool show);
    bool showWell() const { return showWell_; }

    // 文字对齐与颜色覆盖（不设就用主题默认）。
    void setAlignment(d2::TextAlign align) { alignment_ = align; }
    d2::TextAlign alignment() const { return alignment_; }
    void setTextColor(const Color& color) { textColor_ = color; hasTextColor_ = true; }
    void clearTextColor() { hasTextColor_ = false; }

    // 在指定矩形里画这个输入框。嵌进别人的行里时用它——组件自己的
    // bounds 是空的。
    // `color` 非空时覆盖文字颜色（嵌在菜单行里时，行要按自己的状态
    // 决定这个值是"当前项"还是"普通项"）。
    void renderIn(const RenderContext& ctx, const LayoutRect& bounds, const Color* color = nullptr) const;

    // 光标闪烁。宿主每帧推进它，或者让它自己跟着 deltaSeconds 走。
    void advanceCaret(float deltaSeconds);
    void setCaretVisible(bool visible) { caretVisible_ = visible; }

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

private:
    void appendTyped(const std::string& typed);
    void eraseLastTextCluster();
    void notifyChanged();

    std::string value_;
    std::string placeholder_;
    CxAction submitAction_;
    CxAction cancelAction_;
    std::function<void(const std::string&)> onChange_;
    std::size_t maxBytes_ = 48;
    bool editing_ = false;
    bool replaceOnNextInput_ = false;
    bool showWell_ = true;
    bool hasTextColor_ = false;
    Color textColor_{};
    d2::TextAlign alignment_ = d2::TextAlign::Left;
    float caretTimer_ = 0.0f;
    bool caretVisible_ = true;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
