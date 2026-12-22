/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "RigAtlas2D.h"

#include <algorithm>

namespace uniscope::d2 {

namespace {

bool validSlot(const RigAtlasLayout2D& layout, int slot) {
    return slot >= 0 && slot < layout.slotCount && layout.cellSize() > 0;
}

// Nearest resampling onto a transparent cell. Straight-alpha source-over
// preserves the source bytes, with RGB zeroed when alpha is zero.
void writeScaledCell(unsigned char* target, int stride, int cell,
    const std::vector<unsigned char>& source, int width, int height) {
    for (int y = 0; y < cell; ++y) {
        const std::size_t row = static_cast<std::size_t>(y * height / cell) * width;
        auto* targetRow = target + static_cast<std::size_t>(y) * stride * 4;
        for (int x = 0; x < cell; ++x) {
            const unsigned char* texel = source.data() + (row + x * width / cell) * 4;
            if (texel[3] != 0) {
                std::copy_n(texel, 4, targetRow + x * 4);
            } else {
                std::fill_n(targetRow + x * 4, 4, 0);
            }
        }
    }
}

}  // namespace

int rigAtlasOpaqueTexels(
    const std::vector<unsigned char>& pixels,
    const RigAtlasLayout2D& layout,
    int slot) {
    const int cell = layout.cellSize();
    if (!validSlot(layout, slot) || cell <= 0) {
        return 0;
    }
    const int originX = (slot % layout.grid) * cell;
    const int originY = (layout.grid - 1 - slot / layout.grid) * cell;
    int opaque = 0;
    for (int y = 0; y < cell; ++y) {
        for (int x = 0; x < cell; ++x) {
            const std::size_t index = static_cast<std::size_t>(
                ((originY + y) * layout.atlasSize + (originX + x)) * 4);
            if (index + 3 < pixels.size() && pixels[index + 3] > 128) {
                ++opaque;
            }
        }
    }
    return opaque;
}

void rigAtlasAlphaBounds(
    const std::vector<unsigned char>& pixels,
    const RigAtlasLayout2D& layout,
    int slot,
    int outBounds[4]) {
    if (outBounds == nullptr) {
        return;
    }
    const int cell = layout.cellSize();
    outBounds[0] = cell;
    outBounds[1] = cell;
    outBounds[2] = -1;
    outBounds[3] = -1;
    if (!validSlot(layout, slot) || cell <= 0) {
        return;
    }
    const int originX = (slot % layout.grid) * cell;
    const int originY = (layout.grid - 1 - slot / layout.grid) * cell;
    for (int y = 0; y < cell; ++y) {
        for (int x = 0; x < cell; ++x) {
            const std::size_t index = static_cast<std::size_t>(
                ((originY + y) * layout.atlasSize + (originX + x)) * 4);
            if (index + 3 < pixels.size() && pixels[index + 3] > 24) {
                outBounds[0] = std::min(outBounds[0], x);
                // Painter-top-down Y, so callers stay stable across the
                // bottom-up storage flip.
                const int painterY = cell - 1 - y;
                outBounds[1] = std::min(outBounds[1], painterY);
                outBounds[2] = std::max(outBounds[2], x);
                outBounds[3] = std::max(outBounds[3], painterY);
            }
        }
    }
}

void rigAtlasCompositeCell(
    std::vector<unsigned char>& atlasPixels,
    const RigAtlasLayout2D& layout,
    int slot,
    const std::vector<unsigned char>& srcPixels,
    int srcWidth,
    int srcHeight) {
    const int cell = layout.cellSize();
    if (!validSlot(layout, slot) || cell <= 0 || srcWidth <= 0 || srcHeight <= 0
        || srcPixels.size()
            < static_cast<std::size_t>(srcWidth) * static_cast<std::size_t>(srcHeight) * 4) {
        return;
    }
    const std::size_t atlasSize =
        static_cast<std::size_t>(layout.atlasSize) * static_cast<std::size_t>(layout.atlasSize) * 4;
    if (atlasPixels.size() < atlasSize) {
        return;
    }
    const int originX = (slot % layout.grid) * cell;
    const int originY = (layout.grid - 1 - slot / layout.grid) * cell;
    auto* target = atlasPixels.data() + (static_cast<std::size_t>(originY) * layout.atlasSize + originX) * 4;
    writeScaledCell(target, layout.atlasSize, cell, srcPixels, srcWidth, srcHeight);
}

bool RigAtlas2D::configure(const RigAtlasLayout2D& layout) {
    layout_ = layout;
    if (!layout_.valid()) {
        layout_ = RigAtlasLayout2D{};
        return false;
    }
    const std::size_t slots = static_cast<std::size_t>(layout_.slotCount);
    const std::size_t variants = slots * static_cast<std::size_t>(layout_.facingCount);
    skipFrame_.assign(slots, 0);
    external_.assign(slots, 0);
    externalPixels_.assign(slots, {});
    externalWidths_.assign(slots, 0);
    externalHeights_.assign(slots, 0);
    variantPixels_.assign(variants, {});
    variantWidths_.assign(variants, 0);
    variantHeights_.assign(variants, 0);
    hasVariant_.assign(variants, 0);
    activeFacing_ = 0;
    uploadedFacing_ = 0;
    cellMipPixels_.clear();
    texture_ = Texture2D{};
    atlasPixels_.clear();
    // UVs are arithmetic over the grid and need no GL, so they are registered
    // before any context check: a headless caller must still resolve its skin.
    frames_.assign(slots, UvRect{});
    // A half-texel inset protects level zero. Reserve room for the filter
    // footprint at lower mip levels, where a neighbouring sprite can bleed
    // into a transparent edge of a narrow, distant limb.
    const float inset = std::clamp(static_cast<float>(layout_.cellSize()) * 0.125f, 0.5f, 4.0f);
    for (int index = 0; index < layout_.slotCount; ++index) {
        frames_[static_cast<std::size_t>(index)] = cellUvInset(
            index % layout_.grid,
            index / layout_.grid,
            layout_.grid,
            layout_.grid,
            layout_.atlasSize,
            inset);
    }
    return true;
}

void RigAtlas2D::setProceduralPainters(FullPainter full, CellPainter cell) {
    fullPainter_ = std::move(full);
    cellPainter_ = std::move(cell);
}

void RigAtlas2D::setUploadGate(Gate gate) {
    uploadGate_ = std::move(gate);
}

void RigAtlas2D::setVariantGate(std::function<bool(int, int)> gate) {
    variantGate_ = std::move(gate);
}

void RigAtlas2D::setVariantFallback(std::function<int(int)> fallback) {
    variantFallback_ = std::move(fallback);
}

void RigAtlas2D::skipFrame(int slot) {
    if (slot < 0 || slot >= layout_.slotCount) {
        return;
    }
    skipFrame_[static_cast<std::size_t>(slot)] = 1;
    frames_[static_cast<std::size_t>(slot)] = UvRect{};
}

const UvRect* RigAtlas2D::frame(int slot) const {
    if (!validSlot(layout_, slot)) {
        return nullptr;
    }
    return &frames_[static_cast<std::size_t>(slot)];
}

int RigAtlas2D::slotOriginX(int slot) const {
    return (slot % layout_.grid) * layout_.cellSize();
}

int RigAtlas2D::slotOriginY(int slot) const {
    return (layout_.grid - 1 - slot / layout_.grid) * layout_.cellSize();
}

int RigAtlas2D::variantIndex(int slot, int facing) const {
    return slot * layout_.facingCount + facing;
}

int RigAtlas2D::effectiveVariantIndex(int slot, int facing) const {
    if (hasVariant(slot, facing)) {
        return variantIndex(slot, facing);
    }
    const int fallback = variantFallback_ ? variantFallback_(facing) : -1;
    return hasVariant(slot, fallback) ? variantIndex(slot, fallback) : -1;
}

bool RigAtlas2D::variantAllowed(int slot, int facing) const {
    if (!validSlot(layout_, slot)
        || facing < 0 || facing >= layout_.facingCount
        || skipFrame_[static_cast<std::size_t>(slot)] != 0) {
        return false;
    }
    return variantGate_ ? variantGate_(slot, facing) : true;
}

void RigAtlas2D::clearBindings() {
    std::fill(external_.begin(), external_.end(), 0);
    for (std::vector<unsigned char>& stored : externalPixels_) {
        stored.clear();
    }
    std::fill(externalWidths_.begin(), externalWidths_.end(), 0);
    std::fill(externalHeights_.begin(), externalHeights_.end(), 0);
    for (std::size_t index = 0; index < variantPixels_.size(); ++index) {
        hasVariant_[index] = 0;
        variantPixels_[index].clear();
        variantWidths_[index] = 0;
        variantHeights_[index] = 0;
    }
    atlasPixels_.clear();
}

void RigAtlas2D::buildProcedural() {
    clearBindings();
    cellMipPixels_.clear();
    texture_ = {};
    rebuildAndUpload();
}

void RigAtlas2D::repaintProcedural() {
    if (!uploadAllowed()) {
        // The master is regenerated from its painter when GL returns. The
        // decoded external and directional art remains available.
        atlasPixels_.clear();
        cellMipPixels_.clear();
        texture_ = {};
        return;
    }
    if (fullPainter_) {
        atlasPixels_ = fullPainter_();
        rebuildAndUpload();
    }
}

void RigAtlas2D::repaintSlots(const int* slots, std::size_t count) {
    if (slots == nullptr || count == 0 || !uploadAllowed() || atlasPixels_.empty()) {
        return;
    }
    if (cellPainter_) {
        for (std::size_t i = 0; i < count; ++i) {
            if (validSlot(layout_, slots[i])) {
                cellPainter_(atlasPixels_, slots[i]);
            }
        }
    }
    if (!texture_.valid() || !uploadSlots(slots, count)) {
        rebuildAndUpload();
    }
}

void RigAtlas2D::composeSlot(int slot, unsigned char* target, int stride) const {
    const auto index = static_cast<std::size_t>(slot);
    const int variant = effectiveVariantIndex(slot, activeFacing_);
    const int cell = layout_.cellSize();
    if (variant >= 0) {
        writeScaledCell(target, stride, cell, variantPixels_[variant], variantWidths_[variant], variantHeights_[variant]);
    } else if (external_[index]) {
        writeScaledCell(target, stride, cell, externalPixels_[index], externalWidths_[index], externalHeights_[index]);
    } else {
        const auto* source = atlasPixels_.data()
            + (static_cast<std::size_t>(slotOriginY(slot)) * layout_.atlasSize + slotOriginX(slot)) * 4;
        for (int row = 0; row < cell; ++row) {
            std::copy_n(source + static_cast<std::size_t>(row) * layout_.atlasSize * 4,
                static_cast<std::size_t>(cell) * 4, target + static_cast<std::size_t>(row) * stride * 4);
        }
    }
}

bool RigAtlas2D::uploadSlots(const int* slots, std::size_t count) {
    if (count == 0) {
        return true;
    }
    const int cellSize = layout_.cellSize();
    const int grid = layout_.grid;
    std::vector<int> cells;
    cells.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (validSlot(layout_, slots[i])) {
            cells.push_back(slotOriginY(slots[i]) / cellSize * grid + slots[i] % grid);
        }
    }
    return texture_.updateAtlasCells(grid, cells, cellMipPixels_, [this, grid, cellSize](int cell, unsigned char* target) {
        const int slot = (grid - 1 - cell / grid) * grid + cell % grid;
        composeSlot(slot, target, cellSize);
    });
}

bool RigAtlas2D::setSlotImage(int slot, const std::string& path) {
    if (!texture_.valid() || !uploadAllowed() || !validSlot(layout_, slot)
        || skipFrame_[static_cast<std::size_t>(slot)] != 0) {
        return false;
    }
    // The decoded size travels with the pixels: deriving the width from the
    // byte count yields the total texel count, not a row length.
    Texture2D::RawRgbaImage replacement = Texture2D::loadRawRgbaWithSize(path);
    if (replacement.pixels.empty() || replacement.width <= 0 || replacement.height <= 0) {
        return false;
    }

    const std::size_t index = static_cast<std::size_t>(slot);
    std::vector<unsigned char> previousPixels = std::move(externalPixels_[index]);
    const int previousWidth = externalWidths_[index];
    const int previousHeight = externalHeights_[index];
    const char previousFlag = external_[index];
    external_[index] = 1;
    externalPixels_[index] = std::move(replacement.pixels);
    externalWidths_[index] = replacement.width;
    externalHeights_[index] = replacement.height;
    if (!rebuildAndUpload()) {
        external_[index] = previousFlag;
        externalPixels_[index] = std::move(previousPixels);
        externalWidths_[index] = previousWidth;
        externalHeights_[index] = previousHeight;
        return false;
    }
    return true;
}

bool RigAtlas2D::bindSlotVariant(int slot, int facing, const std::string& path) {
    if (!texture_.valid() || !uploadAllowed() || !variantAllowed(slot, facing)) {
        return false;
    }
    Texture2D::RawRgbaImage replacement = Texture2D::loadRawRgbaWithSize(path);
    if (replacement.pixels.empty() || replacement.width <= 0 || replacement.height <= 0) {
        return false;
    }
    const std::size_t index = static_cast<std::size_t>(variantIndex(slot, facing));
    std::vector<unsigned char> previousPixels = std::move(variantPixels_[index]);
    const int previousWidth = variantWidths_[index];
    const int previousHeight = variantHeights_[index];
    const char previousFlag = hasVariant_[index];
    hasVariant_[index] = 1;
    variantPixels_[index] = std::move(replacement.pixels);
    variantWidths_[index] = replacement.width;
    variantHeights_[index] = replacement.height;
    if (!rebuildAndUpload()) {
        hasVariant_[index] = previousFlag;
        variantPixels_[index] = std::move(previousPixels);
        variantWidths_[index] = previousWidth;
        variantHeights_[index] = previousHeight;
        return false;
    }
    return true;
}

bool RigAtlas2D::hasVariant(int slot, int facing) const {
    if (!validSlot(layout_, slot)
        || facing < 0 || facing >= layout_.facingCount) {
        return false;
    }
    return hasVariant_[static_cast<std::size_t>(variantIndex(slot, facing))] != 0;
}

void RigAtlas2D::setActiveFacing(int facing) {
    if (facing < 0 || facing >= layout_.facingCount) {
        return;
    }
    activeFacing_ = facing;
    if (texture_.valid()) {
        restoreTexture();
    }
}

bool RigAtlas2D::restoreTexture() {
    if (!uploadAllowed()) {
        return false;
    }
    if (!texture_.valid()) {
        return rebuildAndUpload();
    }
    if (activeFacing_ == uploadedFacing_) {
        return true;
    }
    std::vector<int> changed;
    for (int slot = 0; slot < layout_.slotCount; ++slot) {
        if (effectiveVariantIndex(slot, uploadedFacing_) != effectiveVariantIndex(slot, activeFacing_)) {
            changed.push_back(slot);
        }
    }
    if (!uploadSlots(changed.data(), changed.size())) {
        return rebuildAndUpload();
    }
    uploadedFacing_ = activeFacing_;
    return true;
}

bool RigAtlas2D::slotIsExternal(int slot) const {
    if (!validSlot(layout_, slot)) {
        return false;
    }
    return external_[static_cast<std::size_t>(slot)] != 0;
}

int RigAtlas2D::externalSlotCount() const {
    int count = 0;
    for (const char isExternal : external_) {
        if (isExternal) {
            ++count;
        }
    }
    return count;
}

bool RigAtlas2D::rebuildAndUpload() {
    if (!uploadAllowed() || !layout_.valid()) {
        return false;
    }
    if (atlasPixels_.empty() && fullPainter_) {
        atlasPixels_ = fullPainter_();
    }
    const auto expectedBytes = static_cast<std::size_t>(layout_.atlasSize) * layout_.atlasSize * 4;
    if (atlasPixels_.size() < expectedBytes) {
        return false;
    }

    std::vector<unsigned char> composited = atlasPixels_;
    for (int slot = 0; slot < layout_.slotCount; ++slot) {
        if (external_[static_cast<std::size_t>(slot)] || effectiveVariantIndex(slot, activeFacing_) >= 0) {
            auto* target = composited.data()
                + (static_cast<std::size_t>(slotOriginY(slot)) * layout_.atlasSize + slotOriginX(slot)) * 4;
            composeSlot(slot, target, layout_.atlasSize);
        }
    }
    std::vector<unsigned char> cellMipPixels;
    Texture2D next = Texture2D::loadCellPreservingFromPixels(composited, layout_.atlasSize,
        layout_.atlasSize, layout_.grid, TextureQuality::High, -1, 4, &cellMipPixels);
    if (!next.valid()) {
        return false;
    }
    texture_ = std::move(next);
    cellMipPixels_ = std::move(cellMipPixels);
    uploadedFacing_ = activeFacing_;
    return true;
}

}  // namespace uniscope::d2
