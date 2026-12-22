/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_TEXT_CX_TEXT_WRAP_H
#define UNISCOPE_COMPLEXUI_TEXT_CX_TEXT_WRAP_H

#include <cstdint>
#include <string>
#include <vector>

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

// 一个排版单元（chunk）：断行只发生在单元之间。
//
//  - 空格单独成块（换行时可以被丢掉）
//  - CJK 字符（汉字 / 假名 / 韩文 / 全角标点）单独成块，
//    所以中文句子不需要空格也能断行
//  - 其余字符按词成块
struct CxTextChunk {
    std::string text;
    bool space = false;
    bool cjk = false;
};

// 把一段文本切成排版单元。
std::vector<CxTextChunk> splitTextChunks(const std::string& text);

// 按宽度断行。
//
//  - '\n' 是硬换行，段内再按宽度断
//  - 行首空格丢弃，行尾空格丢弃
//  - 超宽的单个单元（长词、长 URL）按码点硬切，不会溢出面板
//  - maxLines <= 0 表示不限行数
//
// 这份实现认得 CJK：游戏的对话是中文，只按空格断行的旧写法会把整段话
// 挤成一行、冲出面板边界。
std::vector<std::string> wrapTextLines(
    const d2::Renderer2D& renderer,
    const std::string& text,
    float scale,
    float maxWidth,
    int maxLines = 0);

// 带缓存的版本：HUD 每帧都在问同样的问题（同样的文本、字号、宽度），
// 第二次问直接命中。缓存键含字体世代号，字体懒加载不会留下旧条目。
const std::vector<std::string>& cachedWrapTextLines(
    const d2::Renderer2D& renderer,
    const std::string& text,
    float scale,
    float maxWidth,
    int maxLines = 0);

// UTF-8 按码点切分（不是按字节：汉字是三个字节，按字节切会切出半个字）。
std::vector<std::string> splitUtf8TextClusters(const std::string& text);

// 一个码点是不是 CJK 字符（可以逐字断行）。
bool isCjkCodepoint(std::uint32_t codepoint);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
