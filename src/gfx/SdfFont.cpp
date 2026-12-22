/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "SdfFont.h"

#include "AndroidAssetReader.h"
#include "FontAssets.h"
#include "PlatformLog.h"

#include "uniscope/d2/AssetPaths.h"
#include "Utf8.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb/stb_truetype.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace uniscope::d2 {

std::vector<uint32_t> collectCodepoints(const std::vector<std::string>& texts) {
    std::vector<uint32_t> codepoints;
    std::unordered_set<uint32_t> seen;
    for (const std::string& text : texts) {
        const char* cursor = text.c_str();
        uint32_t codepoint = 0;
        while (*cursor != '\0') {
            if (!decodeUtf8(cursor, codepoint)) {
                break;
            }
            if (!isInvisibleTextControl(codepoint) && seen.insert(codepoint).second) {
                codepoints.push_back(codepoint);
            }
        }
    }
    std::sort(codepoints.begin(), codepoints.end());
    return codepoints;
}

namespace {

constexpr int kAtlasSize = 2048;
constexpr int kRuntimeAtlasSize = 512;
constexpr int kSdfPadding = 8;
constexpr unsigned char kOnEdgeValue = 180;
constexpr float kPixelDistScale = static_cast<float>(kOnEdgeValue) / static_cast<float>(kSdfPadding);
constexpr int kMaxSourceHanCjkGlyphs = 1200;

const SdfGlyph kEmptyGlyph{};

bool readFileBytes(const std::string& path, std::vector<unsigned char>& bytes) {
    std::ifstream input(std::filesystem::u8path(path), std::ios::binary);
    if (input) {
        input.seekg(0, std::ios::end);
        const std::streamoff size = input.tellg();
        if (size > 0) {
            input.seekg(0, std::ios::beg);
            bytes.resize(static_cast<std::size_t>(size));
            if (input.read(reinterpret_cast<char*>(bytes.data()), size)) {
                return true;
            }
            bytes.clear();
        }
    }

#if defined(__ANDROID__)
    bytes = AndroidAssetReadBytes(path);
    return !bytes.empty();
#else
    return false;
#endif
}

void appendCodepointRange(std::vector<int>& codepoints, int first, int last) {
    for (int codepoint = first; codepoint <= last; ++codepoint) {
        codepoints.push_back(codepoint);
    }
}

void appendIfGlyphExists(stbtt_fontinfo& font, int codepoint, std::vector<int>& codepoints) {
    if (stbtt_FindGlyphIndex(&font, codepoint) != 0) {
        codepoints.push_back(codepoint);
    }
}

bool isEssentialCodepoint(int codepoint) {
    return (codepoint >= 32 && codepoint <= 126)
        || (codepoint >= 160 && codepoint <= 255);
}

void collectAsciiKerning(const stbtt_fontinfo& font, float scale,
    std::unordered_map<uint32_t, float>& pairs) {
    int indices[95];
    for (int i = 0; i < 95; ++i) {
        indices[i] = stbtt_FindGlyphIndex(&font, i + 32);
    }
    for (int left = 0; left < 95; ++left) {
        for (int right = 0; right < 95; ++right) {
            if (indices[left] == 0 || indices[right] == 0) {
                continue;
            }
            const int adjustment = stbtt_GetGlyphKernAdvance(&font, indices[left], indices[right]);
            if (adjustment != 0) {
                const auto key = static_cast<uint32_t>((left + 32) * 128 + right + 32);
                pairs.emplace(key, static_cast<float>(adjustment) * scale);
            }
        }
    }
}

void appendSourceHanCodepoints(stbtt_fontinfo& font, std::vector<int>& codepoints) {
    appendCodepointRange(codepoints, 32, 126);
    appendCodepointRange(codepoints, 160, 255);

    static const int kPunctuationRanges[][2] = {
        {0x3000, 0x303F},
        {0xFF01, 0xFF65},
    };
    for (const auto& range : kPunctuationRanges) {
        for (int codepoint = range[0]; codepoint <= range[1]; ++codepoint) {
            appendIfGlyphExists(font, codepoint, codepoints);
        }
    }

    int cjkAdded = 0;
    for (int codepoint = 0x4E00; codepoint <= 0x9FFF && cjkAdded < kMaxSourceHanCjkGlyphs; ++codepoint) {
        if (stbtt_FindGlyphIndex(&font, codepoint) == 0) {
            continue;
        }
        codepoints.push_back(codepoint);
        ++cjkAdded;
    }
}

// The codepoint set a content asks for: the Latin essentials (the UI needs
// them, they pack cheaply, and a font without them could not draw a single
// label), the CJK punctuation any Chinese text needs to look right, and then
// exactly the characters the content itself uses.
//
// The last group is the whole point: a fixed slice of the CJK block is a
// guess about which characters a game might use, and it slices by codepoint
// rather than by use. Asking the content is both cheaper (a few hundred
// glyphs instead of a thousand) and correct.
void appendContentCodepoints(
    stbtt_fontinfo& font,
    const std::vector<std::string>& texts,
    std::vector<int>& codepoints) {
    appendCodepointRange(codepoints, 32, 126);
    appendCodepointRange(codepoints, 160, 255);

    static const int kPunctuationRanges[][2] = {
        {0x3000, 0x303F},
        {0xFF01, 0xFF65},
    };
    for (const auto& range : kPunctuationRanges) {
        for (int codepoint = range[0]; codepoint <= range[1]; ++codepoint) {
            appendIfGlyphExists(font, codepoint, codepoints);
        }
    }

    for (uint32_t codepoint : collectCodepoints(texts)) {
        if (isEssentialCodepoint(static_cast<int>(codepoint))) {
            continue; // already covered by the Latin essentials
        }
        if (stbtt_FindGlyphIndex(&font, static_cast<int>(codepoint)) == 0) {
            continue; // the font has no such glyph at all
        }
        codepoints.push_back(static_cast<int>(codepoint));
    }
}

void ensureMetricsOnlyGlyph(
    stbtt_fontinfo& font,
    float bakeScale,
    int codepoint,
    std::unordered_map<uint32_t, SdfGlyph>& glyphs) {
    SdfGlyph& stored = glyphs[static_cast<uint32_t>(codepoint)];
    int advance = 0;
    int leftSideBearing = 0;
    stbtt_GetCodepointHMetrics(&font, codepoint, &advance, &leftSideBearing);
    stored.valid = true;
    stored.advance = static_cast<float>(advance) * bakeScale;
}

// The atlas is one channel: a signed distance is a scalar, and the text shader
// reads `.r`. Padding it to RGBA, as it used to be, quadrupled a 2048^2 upload
// (16 MB instead of 4 MB) that is repeated for every content-driven CJK bake.
void writeAtlasPixel(std::vector<unsigned char>& distancePixels, int atlasX, int atlasY, unsigned char value) {
    const int glY = kAtlasSize - 1 - atlasY;
    const std::size_t index = static_cast<std::size_t>(glY) * static_cast<std::size_t>(kAtlasSize)
        + static_cast<std::size_t>(atlasX);
    distancePixels[index] = value;
}

Texture2D uploadRuntimePage(const std::vector<unsigned char>& pixels) {
    Texture2D texture = Texture2D::loadNearestFromPixels(pixels, kRuntimeAtlasSize, kRuntimeAtlasSize, 1);
    texture.applyFilter(TextureQuality::High);
    return texture;
}

} // namespace

float SdfFont::estimatedLineHeight(float scale) {
    return kLegacyLineHeight * scale;
}

float SdfFont::estimatedUiTextWidth(const std::string& text, float uiScale) {
    if (text.empty() || uiScale <= 0.0f) {
        return 0.0f;
    }

    return static_cast<float>(text.size()) * kLegacyGlyphWidth * uiScale * kLetterSpacing;
}

float SdfFont::estimatedUiAscent(float uiScale) {
    return kLegacyLineHeight * uiScale * kLegacyAscentRatio;
}

bool SdfFont::loadFontBytes(
    FontFamily family,
    const std::string& path,
    std::vector<unsigned char>& bytes,
    std::string& loadedPath) const {
    if (!path.empty()) {
        if (readFileBytes(path, bytes)) {
            loadedPath = path;
            return true;
        }
        return false;
    }
    for (const std::string& candidate : FontAssets::candidatePaths(family)) {
        if (readFileBytes(candidate, bytes)) {
            loadedPath = candidate;
            return true;
        }
    }
    return false;
}

bool SdfFont::load(FontFamily family) {
    return replaceFromSource(
        family,
        std::string("family:") + std::to_string(static_cast<int>(family)),
        std::string(),
        nullptr,
        nullptr);
}

bool SdfFont::loadForCodepoints(
    FontFamily family,
    const std::vector<std::string>& codepointTexts,
    SdfFontLoadReport* report) {
    return replaceFromSource(
        family,
        std::string("family:") + std::to_string(static_cast<int>(family)),
        std::string(),
        &codepointTexts,
        report);
}

bool SdfFont::loadFromPath(
    const std::string& id,
    const std::string& path,
    bool cjk,
    const std::vector<std::string>* codepointTexts,
    SdfFontLoadReport* report,
    const BakeCheckpoint& checkpoint) {
    return replaceFromSource(
        cjk ? FontFamily::SourceHanSans : FontFamily::Default,
        id,
        path,
        codepointTexts,
        report,
        checkpoint);
}

bool SdfFont::replaceFromSource(
    FontFamily family, const std::string& id, const std::string& path,
    const std::vector<std::string>* codepointTexts, SdfFontLoadReport* report,
    const BakeCheckpoint& checkpoint) {
    SdfFont replacement;
    if (!replacement.loadInternal(family, id, path, codepointTexts, report, checkpoint)) {
        return false;
    }
    *this = std::move(replacement);
    return true;
}

bool SdfFont::loadInternal(
    FontFamily family,
    const std::string& id,
    const std::string& path,
    const std::vector<std::string>* codepointTexts,
    SdfFontLoadReport* report,
    const BakeCheckpoint& checkpoint) {
    valid_ = false;
    monospace_ = false;
    family_ = family;
    id_ = id;
    atlas_ = Texture2D{};
    atlasPixels_.clear();
    glyphs_.clear();
    runtimePages_.clear();
    setRuntimeSource({}, family == FontFamily::SourceHanSans);
    fallbackGlyph_ = SdfGlyph{};

    std::vector<unsigned char> fontBytes;
    std::string loadedPath;
    if (!loadFontBytes(family, path, fontBytes, loadedPath)) {
        UNISCOPE_D2_LOG_ERROR("SdfFont: font '%s' was not found at '%s'\n", id.c_str(), path.c_str());
        return false;
    }

    setRuntimeSource(loadedPath, family == FontFamily::SourceHanSans);
    std::vector<uint32_t> missing;
    if (!buildAtlas(fontBytes, family, codepointTexts, &missing, checkpoint)) {
        UNISCOPE_D2_LOG_ERROR("SdfFont: failed to build SDF atlas from %s\n", loadedPath.c_str());
        return false;
    }

    valid_ = atlas_.valid();
    if (valid_) {
        UNISCOPE_D2_LOG_INFO(
            "SdfFont: loaded %s face=%s glyphs=%zu (%dx%d atlas)%s\n",
            loadedPath.c_str(),
            id_.c_str(),
            glyphs_.size(),
            atlas_.width(),
            atlas_.height(),
            codepointTexts != nullptr ? " [content-driven]" : "");
        if (report != nullptr) {
            report->missing = missing;
            report->baked = static_cast<int>(glyphs_.size());
            report->requested = report->baked + static_cast<int>(missing.size());
        }
        if (!missing.empty()) {
            std::string line = "SdfFont: " + std::to_string(missing.size())
                + " requested glyph(s) did not fit the " + std::to_string(atlas_.width())
                + "x" + std::to_string(atlas_.height()) + " atlas:";
            char codepoint[16];
            for (std::size_t index = 0; index < missing.size() && index < 32; ++index) {
                std::snprintf(codepoint, sizeof(codepoint), " U+%04X", missing[index]);
                line += codepoint;
            }
            UNISCOPE_D2_LOG_ERROR("%s\n", line.c_str());
        }
    }
    return valid_;
}

bool SdfFont::buildAtlas(
    const std::vector<unsigned char>& fontBytes,
    FontFamily family,
    const std::vector<std::string>* codepointTexts,
    std::vector<uint32_t>* missingCodepoints,
    const BakeCheckpoint& checkpoint) {
    if (missingCodepoints != nullptr) {
        missingCodepoints->clear();
    }
    stbtt_fontinfo font{};
    if (stbtt_InitFont(&font, fontBytes.data(), stbtt_GetFontOffsetForIndex(fontBytes.data(), 0)) == 0) {
        return false;
    }

    const float bakeScale = stbtt_ScaleForPixelHeight(&font, kBakePixelHeight);
    if (family == FontFamily::Default) {
        collectAsciiKerning(font, bakeScale, kerningPairs_);
    }
    int ascent = 0;
    int descent = 0;
    int lineGap = 0;
    stbtt_GetFontVMetrics(&font, &ascent, &descent, &lineGap);
    ascentBake_ = static_cast<float>(ascent) * bakeScale;
    lineHeightBake_ = static_cast<float>(ascent - descent + lineGap) * bakeScale;

    std::vector<int> codepoints;
    if (codepointTexts != nullptr) {
        codepoints.reserve(400);
        appendContentCodepoints(font, *codepointTexts, codepoints);
    }
    else if (family == FontFamily::SourceHanSans) {
        codepoints.reserve(1600);
        appendSourceHanCodepoints(font, codepoints);
    } else {
        codepoints.reserve(224);
        appendCodepointRange(codepoints, 32, 126);
        appendCodepointRange(codepoints, 160, 255);
    }

    appendIfGlyphExists(font, 0xFFFD, codepoints);
    std::sort(codepoints.begin(), codepoints.end());
    codepoints.erase(std::unique(codepoints.begin(), codepoints.end()), codepoints.end());

    struct PendingGlyph {
        int codepoint = 0;
        int width = 0;
        int height = 0;
        int xoff = 0;
        int yoff = 0;
        float advance = 0.0f;
        unsigned char* bitmap = nullptr;
    };

    std::vector<PendingGlyph> pending;
    pending.reserve(codepoints.size());
    for (int codepoint : codepoints) {
        if (checkpoint && !checkpoint()) {
            for (const PendingGlyph& glyph : pending) {
                stbtt_FreeSDF(glyph.bitmap, nullptr);
            }
            return false;
        }
        const int glyphIndex = stbtt_FindGlyphIndex(&font, codepoint);
        if (glyphIndex == 0) {
            continue;
        }
        int width = 0;
        int height = 0;
        int xoff = 0;
        int yoff = 0;
        unsigned char* bitmap = stbtt_GetCodepointSDF(
            &font,
            bakeScale,
            codepoint,
            kSdfPadding,
            kOnEdgeValue,
            kPixelDistScale,
            &width,
            &height,
            &xoff,
            &yoff);
        if (bitmap == nullptr || width <= 0 || height <= 0) {
            stbtt_FreeSDF(bitmap, nullptr);
            if (stbtt_IsGlyphEmpty(&font, glyphIndex)) {
                ensureMetricsOnlyGlyph(font, bakeScale, codepoint, glyphs_);
            }
            continue;
        }

        int advance = 0;
        int leftSideBearing = 0;
        stbtt_GetCodepointHMetrics(&font, codepoint, &advance, &leftSideBearing);

        PendingGlyph glyph;
        glyph.codepoint = codepoint;
        glyph.width = width;
        glyph.height = height;
        glyph.xoff = xoff;
        glyph.yoff = yoff;
        glyph.advance = static_cast<float>(advance) * bakeScale;
        glyph.bitmap = bitmap;
        pending.push_back(glyph);
    }

    if (pending.empty()) {
        return false;
    }

    std::vector<PendingGlyph> essential;
    std::vector<PendingGlyph> extended;
    essential.reserve(pending.size());
    extended.reserve(pending.size());
    for (PendingGlyph& glyph : pending) {
        if (isEssentialCodepoint(glyph.codepoint)) {
            essential.push_back(glyph);
        } else {
            extended.push_back(glyph);
        }
    }

    const auto sortByAreaDescending = [](const PendingGlyph& a, const PendingGlyph& b) {
        const int areaA = a.width * a.height;
        const int areaB = b.width * b.height;
        if (areaA != areaB) {
            return areaA > areaB;
        }
        return a.codepoint < b.codepoint;
    };
    std::sort(essential.begin(), essential.end(), sortByAreaDescending);
    std::sort(extended.begin(), extended.end(), sortByAreaDescending);

    pending.clear();
    pending.insert(pending.end(), essential.begin(), essential.end());
    pending.insert(pending.end(), extended.begin(), extended.end());

    std::vector<stbrp_rect> rects(pending.size());
    for (std::size_t index = 0; index < pending.size(); ++index) {
        rects[index].w = pending[index].width;
        rects[index].h = pending[index].height;
        rects[index].id = static_cast<int>(index);
    }

    stbrp_context packContext{};
    std::vector<stbrp_node> packNodes(kAtlasSize);
    stbrp_init_target(&packContext, kAtlasSize, kAtlasSize, packNodes.data(), static_cast<int>(packNodes.size()));
    const int essentialCount = static_cast<int>(essential.size());
    if (essentialCount > 0) {
        stbrp_pack_rects(&packContext, rects.data(), essentialCount);
    }
    if (!extended.empty()) {
        stbrp_pack_rects(&packContext, rects.data() + essentialCount, static_cast<int>(extended.size()));
    }
    int packedEssential = 0;
    int packedExtended = 0;
    for (std::size_t index = 0; index < rects.size(); ++index) {
        if (rects[index].was_packed == 0) {
            continue;
        }
        if (isEssentialCodepoint(pending[index].codepoint)) {
            ++packedEssential;
        } else {
            ++packedExtended;
        }
    }

    if (packedEssential == 0) {
        for (PendingGlyph& glyph : pending) {
            stbtt_FreeSDF(glyph.bitmap, nullptr);
        }
        return false;
    }

    if (packedEssential < essentialCount) {
        std::fprintf(
            stderr,
            "SdfFont: failed to pack essential glyphs (%d/%d)\n",
            packedEssential,
            essentialCount);
        for (PendingGlyph& glyph : pending) {
            stbtt_FreeSDF(glyph.bitmap, nullptr);
        }
        return false;
    }

    if (packedEssential + packedExtended < static_cast<int>(pending.size())) {
        std::fprintf(
            stderr,
            "SdfFont: packed %d essential + %d extended/%zu glyphs into atlas (increase atlas size or reduce CJK range to fit more)\n",
            packedEssential,
            packedExtended,
            pending.size());
    }

    std::vector<unsigned char> distancePixels(static_cast<std::size_t>(kAtlasSize) * static_cast<std::size_t>(kAtlasSize), 0);
    for (std::size_t index = 0; index < pending.size(); ++index) {
        const stbrp_rect& rect = rects[index];
        PendingGlyph& glyph = pending[index];
        if (rect.was_packed == 0) {
            stbtt_FreeSDF(glyph.bitmap, nullptr);
            glyph.bitmap = nullptr;
            // Extended glyphs that did not fit can fall back or load on demand.
            if (missingCodepoints != nullptr && !isEssentialCodepoint(glyph.codepoint)) {
                missingCodepoints->push_back(static_cast<uint32_t>(glyph.codepoint));
            }
            continue;
        }

        for (int y = 0; y < glyph.height; ++y) {
            for (int x = 0; x < glyph.width; ++x) {
                const std::size_t srcOffset = static_cast<std::size_t>(y) * static_cast<std::size_t>(glyph.width) + static_cast<std::size_t>(x);
                writeAtlasPixel(distancePixels, rect.x + x, rect.y + y, glyph.bitmap[srcOffset]);
            }
        }

        SdfGlyph& stored = glyphs_[static_cast<uint32_t>(glyph.codepoint)];
        stored.valid = true;
        stored.xoff = static_cast<float>(glyph.xoff);
        stored.yoff = static_cast<float>(glyph.yoff);
        stored.width = static_cast<float>(glyph.width);
        stored.height = static_cast<float>(glyph.height);
        stored.advance = glyph.advance;
        stored.uv.u0 = static_cast<float>(rect.x) / static_cast<float>(kAtlasSize);
        stored.uv.u1 = static_cast<float>(rect.x + glyph.width) / static_cast<float>(kAtlasSize);
        stored.uv.v0 = 1.0f - static_cast<float>(rect.y) / static_cast<float>(kAtlasSize);
        stored.uv.v1 = 1.0f - static_cast<float>(rect.y + glyph.height) / static_cast<float>(kAtlasSize);

        stbtt_FreeSDF(glyph.bitmap, nullptr);
        glyph.bitmap = nullptr;
    }

    ensureMetricsOnlyGlyph(font, bakeScale, ' ', glyphs_);
    ensureMetricsOnlyGlyph(font, bakeScale, '\t', glyphs_);

    const auto spaceIt = glyphs_.find(static_cast<uint32_t>(' '));
    const auto anchorIt = glyphs_.find(static_cast<uint32_t>('A'));
    if (spaceIt != glyphs_.end() && anchorIt != glyphs_.end() && spaceIt->second.advance > 0.0f) {
        const float advanceDelta = std::abs(spaceIt->second.advance - anchorIt->second.advance);
        monospace_ = advanceDelta < kBakePixelHeight * 0.05f;
    } else {
        monospace_ = false;
    }

    auto replacement = glyphs_.find(0xFFFD);
    if (replacement == glyphs_.end() || replacement->second.width <= 0.0f) {
        replacement = glyphs_.find('?');
    }
    fallbackGlyph_ = replacement != glyphs_.end() ? replacement->second : SdfGlyph{};

    if (checkpoint && !checkpoint()) {
        return false;
    }
    atlasPixels_ = std::move(distancePixels);
    return restoreTexture();
}

void SdfFont::releaseTexture() {
    atlas_ = Texture2D{};
    for (RuntimePage& page : runtimePages_) {
        page.texture = {};
    }
    valid_ = false;
}

bool SdfFont::restoreTexture() {
    if (!atlas_.valid() && !atlasPixels_.empty()) {
        atlas_ = Texture2D::loadFromPixels(atlasPixels_, kAtlasSize, kAtlasSize, TextureQuality::High, 1);
    }
    bool ready = atlasPixels_.empty() || atlas_.valid();
    for (RuntimePage& page : runtimePages_) {
        if (!page.texture.valid()) {
            page.texture = uploadRuntimePage(page.pixels);
        }
        ready = ready && page.texture.valid();
    }
    valid_ = ready && !glyphs_.empty();
    return valid_;
}

const Texture2D& SdfFont::texture(std::size_t page) const {
    return page == 0 ? atlas_ : runtimePages_[page - 1].texture;
}

void SdfFont::setRuntimeSource(const std::string& path, bool cjk) {
    runtimePath_ = path;
    family_ = cjk ? FontFamily::SourceHanSans : FontFamily::Default;
    runtimeFontBytes_.clear();
    unsupportedGlyphs_.clear();
    kerningPairs_.clear();
}

bool SdfFont::ensureGlyph(uint32_t codepoint) {
    if (!valid_ && hasGlyphs() && !restoreTexture()) {
        return false;
    }
    if (hasGlyph(codepoint)) {
        return true;
    }
    if (runtimePath_.empty() || unsupportedGlyphs_.count(codepoint) != 0) {
        return false;
    }
    const bool firstRuntimeLookup = runtimeFontBytes_.empty();
    if (firstRuntimeLookup && !readFileBytes(runtimePath_, runtimeFontBytes_)) {
        runtimePath_.clear();
        return false;
    }

    stbtt_fontinfo font{};
    if (stbtt_InitFont(&font, runtimeFontBytes_.data(),
            stbtt_GetFontOffsetForIndex(runtimeFontBytes_.data(), 0)) == 0) {
        runtimePath_.clear();
        return false;
    }
    const int glyphIndex = stbtt_FindGlyphIndex(&font, static_cast<int>(codepoint));
    const float scale = stbtt_ScaleForPixelHeight(&font, kBakePixelHeight);
    if (firstRuntimeLookup && !hasGlyphs() && family_ == FontFamily::Default) {
        collectAsciiKerning(font, scale, kerningPairs_);
    }
    if (glyphIndex == 0) {
        unsupportedGlyphs_.insert(codepoint);
        return false;
    }

    if (stbtt_IsGlyphEmpty(&font, glyphIndex)) {
        ensureMetricsOnlyGlyph(font, scale, static_cast<int>(codepoint), glyphs_);
        valid_ = true;
        return true;
    }

    int width = 0;
    int height = 0;
    int xoff = 0;
    int yoff = 0;
    const auto freeSdf = [](unsigned char* pixels) { stbtt_FreeSDF(pixels, nullptr); };
    const std::unique_ptr<unsigned char, decltype(freeSdf)> bitmap(
        stbtt_GetGlyphSDF(&font, scale, glyphIndex, kSdfPadding, kOnEdgeValue,
            kPixelDistScale, &width, &height, &xoff, &yoff),
        freeSdf);
    if (!bitmap || width <= 0 || height <= 0) {
        return false;
    }
    if (width > kRuntimeAtlasSize || height > kRuntimeAtlasSize) {
        unsupportedGlyphs_.insert(codepoint);
        return false;
    }

    // Leave a pixel between cells for bilinear filtering.
    if (!runtimePages_.empty() && runtimePages_.back().x + width > kRuntimeAtlasSize) {
        RuntimePage& page = runtimePages_.back();
        page.x = 0;
        page.y += page.rowHeight + 1;
        page.rowHeight = 0;
    }
    if (runtimePages_.empty() || runtimePages_.back().y + height > kRuntimeAtlasSize) {
        RuntimePage page;
        page.pixels.resize(static_cast<std::size_t>(kRuntimeAtlasSize) * kRuntimeAtlasSize);
        page.texture = uploadRuntimePage(page.pixels);
        if (!page.texture.valid()) {
            return false;
        }
        runtimePages_.push_back(std::move(page));
    }

    RuntimePage& page = runtimePages_.back();
    const int x = page.x;
    const int y = page.y;
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height);
    for (int row = 0; row < height; ++row) {
        const auto* source = bitmap.get() + static_cast<std::size_t>(height - 1 - row) * width;
        std::copy_n(source, width, pixels.data() + static_cast<std::size_t>(row) * width);
        std::copy_n(source, width, page.pixels.data() + static_cast<std::size_t>(y + row) * kRuntimeAtlasSize + x);
    }
    GLint alignment = 0;
    GLint binding = 0;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
    glBindTexture(GL_TEXTURE_2D, page.texture.id());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(binding));

    int advance = 0;
    int leftSideBearing = 0;
    stbtt_GetGlyphHMetrics(&font, glyphIndex, &advance, &leftSideBearing);
    SdfGlyph& glyph = glyphs_[codepoint];
    glyph.valid = true;
    glyph.xoff = static_cast<float>(xoff);
    glyph.yoff = static_cast<float>(yoff);
    glyph.width = static_cast<float>(width);
    glyph.height = static_cast<float>(height);
    glyph.advance = static_cast<float>(advance) * scale;
    glyph.uv.u0 = static_cast<float>(x) / kRuntimeAtlasSize;
    glyph.uv.u1 = static_cast<float>(x + width) / kRuntimeAtlasSize;
    glyph.uv.v0 = static_cast<float>(y + height) / kRuntimeAtlasSize;
    glyph.uv.v1 = static_cast<float>(y) / kRuntimeAtlasSize;
    glyph.page = runtimePages_.size();
    page.x += width + 1;
    page.rowHeight = std::max(page.rowHeight, height);
    valid_ = true;
    return true;
}

const SdfGlyph& SdfFont::glyph(uint32_t codepoint) const {
    const auto found = glyphs_.find(codepoint);
    if (found != glyphs_.end()) {
        return found->second;
    }
    return fallbackGlyph_.valid ? fallbackGlyph_ : kEmptyGlyph;
}

float SdfFont::kerning(uint32_t left, uint32_t right) const {
    if (left >= 128 || right >= 128 || kerningPairs_.empty()) {
        return 0.0f;
    }
    const auto found = kerningPairs_.find(left * 128 + right);
    return found == kerningPairs_.end() ? 0.0f : found->second;
}

bool SdfFont::hasGlyph(uint32_t codepoint) const {
    // The map holds exactly the glyphs that made it into the atlas (plus the
    // metrics-only space), so membership is the answer.
    return glyphs_.find(codepoint) != glyphs_.end();
}

float SdfFont::measureString(const std::string& text, float scale) const {
    if (!valid_ || text.empty()) {
        return 0.0f;
    }

    float width = 0.0f;
    const char* cursor = text.c_str();
    while (*cursor != '\0') {
        uint32_t codepoint = 0;
        if (!decodeUtf8(cursor, codepoint)) {
            break;
        }
        if (isInvisibleTextControl(codepoint)) {
            continue;
        }

        const SdfGlyph& info = glyph(codepoint);
        if (!info.valid) {
            continue;
        }
        width += info.advance * scale * letterSpacing();
    }
    return width;
}

} // namespace uniscope::d2
