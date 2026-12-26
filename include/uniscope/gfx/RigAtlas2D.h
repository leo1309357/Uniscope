/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_ANIMATION_RIGATLAS2D_H
#define UNISCOPE_D2_ANIMATION_RIGATLAS2D_H

#include "Texture2D.h"
#include "UvRect.h"

#include <climits>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace uniscope::d2 {

// The grid a slot atlas is cut into. Slots are numbered row-major from the
// bottom-left cell (row 0 is the bottom row), matching the UV convention the
// texture upload and the authored art already use.
struct RigAtlasLayout2D {
    int slotCount = 0;
    int grid = 1;
    int atlasSize = 0;
    int facingCount = 1;
    // When true every (slot, facing) pair owns a cell of its own, laid out in
    // facing bands: linear cell = facing * slotCount + slot. The procedural
    // master is expected to already contain the per-facing procedural pixels
    // in every band (band 0 is the reference band). Switching facing then just
    // selects other frames: the texture already holds every facing, so no
    // upload happens. When false (the default) a slot has one cell and the
    // active facing's variant is composited over it at upload time.
    bool facingCells = false;

    int cellSize() const { return grid > 0 ? atlasSize / grid : 0; }
    int cellCount() const { return slotCount * (facingCells ? facingCount : 1); }
    bool valid() const {
        return slotCount > 0 && grid > 0 && atlasSize > 0 && facingCount > 0
            && slotCount <= (INT_MAX / facingCount)
            && grid * grid >= cellCount();
    }
};

// Opaque texel count in one slot's cell of a full-atlas RGBA buffer.
int rigAtlasOpaqueTexels(
    const std::vector<unsigned char>& pixels,
    const RigAtlasLayout2D& layout,
    int slot);

// Bounding box of a slot's alpha in cell-local texels:
// {minX, minY, maxX, maxY}. A max below min means the slot is empty. Y is
// reported painter-top-down (0 = top of the cell) so callers stay stable
// across the bottom-up storage flip.
void rigAtlasAlphaBounds(
    const std::vector<unsigned char>& pixels,
    const RigAtlasLayout2D& layout,
    int slot,
    int outBounds[4]);

// Composites one decoded image over a slot's cell, clearing the cell first and
// stretching the source across it with nearest-neighbour sampling. Straight
// alpha "source over" with the output alpha composed too. Pure CPU.
void rigAtlasCompositeCell(
    std::vector<unsigned char>& atlasPixels,
    const RigAtlasLayout2D& layout,
    int slot,
    const std::vector<unsigned char>& srcPixels,
    int srcWidth,
    int srcHeight);

// One binding request for a batched bind: either a slot's base image
// (facing < 0) or the directional variant for one facing. Paths are decoded in
// order; requests that cannot be bound are skipped.
struct RigAtlasBinding2D {
    int slot = -1;
    int facing = -1;
    std::string path;
};

// One binding request for already-decoded RGBA8 pixels (row-major, 4 bytes per
// pixel). `facing < 0` binds a slot's base image, otherwise the variant for
// that facing. The atlas copies the pixels; the caller keeps ownership of the
// buffer. Used to assemble an atlas from cached/decoded images without
// decoding the same file again per instance.
struct RigAtlasRawBinding2D {
    int slot = -1;
    int facing = -1;
    int width = 0;
    int height = 0;
    const unsigned char* pixels = nullptr;
    std::size_t bytes = 0;
};

// A slot grid atlas: procedural base, one external override per slot, optional
// per-facing variants composited over the active facing, and the GPU texture
// they are uploaded into.
//
// Everything character-specific is a callback: which pixels are procedural
// (full rebuild and single-cell repaint), which (slot, facing) pairs may carry
// directional art, and whether a GL context exists. The mechanism - cell UVs,
// slot addressing, binding, compositing, rollback, region upload and the
// facing-swap no-op - is owned here.
class RigAtlas2D {
public:
    using FullPainter = std::function<std::vector<unsigned char>()>;
    using CellPainter = std::function<void(std::vector<unsigned char>&, int)>;
    // Per-(slot, facing) procedural cell painter used by repaintSlots when
    // `layout().facingCells` is true: writes that one cell of the procedural
    // master in place. Without it repaintSlots paints band 0 with CellPainter
    // and copies it into the other facing bands.
    using CellFacingPainter = std::function<void(std::vector<unsigned char>&, int, int)>;
    using Gate = std::function<bool()>;

    // `slotCount` cells of `atlasSize` in a `grid` x `grid` layout. Frames are
    // registered immediately, so headless callers can resolve UVs. Returns
    // false for a layout that cannot hold every slot.
    bool configure(const RigAtlasLayout2D& layout);
    const RigAtlasLayout2D& layout() const { return layout_; }

    // Procedural sources: a full-atlas painter (called on buildProcedural) and
    // a single-cell painter (called by repaintSlots). Both must exist before
    // anything is built.
    void setProceduralPainters(FullPainter full, CellPainter cell);
    // Optional per-facing repaint painter for `facingCells` layouts.
    void setCellFacingPainter(CellFacingPainter cell);
    // The GL gate. Without it the atlas still registers frames and records
    // bindings; it just declines to upload. The game passes its context check,
    // because touching a GL entry point with no current context is undefined
    // behaviour.
    void setUploadGate(Gate gate);
    // Which (slot, facing) pairs may carry variants. Default: any in range.
    void setVariantGate(std::function<bool(int, int)> gate);
    // An alternate facing to try once before falling back to the base cell.
    void setVariantFallback(std::function<int(int)> fallback);
    // Leaves a slot's frame unregistered (a slot that has no art cell, such as
    // a separately-drawn shadow) and makes it unbindable.
    void skipFrame(int slot);

    bool valid() const { return texture_.valid(); }
    bool restoreTexture();
    const Texture2D& texture() const { return texture_; }
    const UvRect* frame(int slot) const;
    // Cell of one (slot, facing) pair. Valid for every facing of the layout;
    // in single-cell layouts every facing resolves to the slot's one cell.
    const UvRect* frame(int slot, int facing) const;

    // Resets every binding and rebuilds the procedural base, uploading it when
    // there is a context. The UVs are re-registered either way.
    void buildProcedural();
    // Repaints the procedural base while keeping every bound external slot and
    // variant (used when only the procedural source changed, e.g. eye state).
    void repaintProcedural();
    // Repaints and re-uploads only the procedural cells of `slots`, with their
    // external art and active variant composited over them. The cheap path for
    // a two-cell change.
    void repaintSlots(const int* slots, std::size_t count);

    // Binds one slot with art loaded from disk. Existing UVs are kept, so the
    // skin never needs a re-resolve. Returns false (and changes nothing) when
    // there is no upload path, the slot is unbindable, or the file will not
    // decode.
    bool setSlotImage(int slot, const std::string& path);
    // Binds directional art over a slot's cell for one facing. The active
    // variant is composited on top of the slot's art at upload time; a missing
    // variant falls back to whatever the cell already shows. Both single-slot
    // binders upload only the affected cells once the atlas has reached the GPU
    // (a full rebuild is kept as the fallback), so binding art never replaces
    // the texture object while it is being drawn.
    bool bindSlotVariant(int slot, int facing, const std::string& path);
    // Binds many slot images and variants in one pass. Every decodable request
    // is applied, then each affected slot cell is uploaded exactly once
    // (incremental when the atlas already exists, otherwise one rebuild).
    // Returns the number of bindings that took effect. Without an upload path
    // or a live texture this is a no-op returning 0.
    int bindImages(const std::vector<RigAtlasBinding2D>& requests);
    // Seeds the procedural base from a pre-painted full-atlas RGBA buffer
    // (atlasSize * atlasSize * 4 bytes). Clears existing bindings and the GPU
    // texture, so the next bind/restore uploads base and art in one pass. Used
    // to build a fresh atlas from a shared bundle.
    bool seedProceduralPixels(std::vector<unsigned char> pixels);
    // Binds many already-decoded images in one pass (copies the bytes). Same
    // rules as bindImages - invalid or gated-out requests are skipped - except
    // that no file is decoded and the calls are recorded even when there is no
    // GL context yet (they are uploaded by the next restore/commit). Returns
    // the number of bindings that took effect.
    int bindImageData(const std::vector<RigAtlasRawBinding2D>& requests);
    bool hasVariant(int slot, int facing) const;
    // Switches the visible facing. Never fails: an unbound variant is the
    // fallback chain, not an error. A swap between two variant-less facings is
    // a no-op (the composited pixels would be byte-identical).
    void setActiveFacing(int facing);
    int activeFacing() const { return activeFacing_; }

    // True only after the art actually reached the GPU.
    bool slotIsExternal(int slot) const;
    int externalSlotCount() const;

private:
    bool uploadAllowed() const { return uploadGate_ ? uploadGate_() : true; }
    bool variantAllowed(int slot, int facing) const;
    bool rebuildAndUpload();
    bool uploadSlots(const int* slots, std::size_t count);
    bool uploadLinearCells(const std::vector<int>& linearCells);
    // Re-uploads the cells of `slots` in place when the atlas already exists at
    // the active facing, falling back to one full rebuild otherwise. This is
    // the single commit point every binding path goes through.
    bool commitSlots(std::vector<int> slots);
    void composeSlot(int slot, unsigned char* target, int stride) const;
    // Composes one linear cell (slot + facing in facingCells layouts).
    void composeCell(int linear, unsigned char* target, int stride) const;
    void appendCellsForSlot(int slot, std::vector<int>& out) const;
    int cellLinearIndex(int slot, int facing) const;
    int cellIdFromLinear(int linear) const;
    int linearFromCellId(int cellId) const;
    void copyMasterCell(int dstLinear, int srcLinear);
    void clearBindings();
    int slotOriginX(int slot) const;
    int slotOriginY(int slot) const;
    int variantIndex(int slot, int facing) const;
    int effectiveVariantIndex(int slot, int facing) const;

    RigAtlasLayout2D layout_;
    FullPainter fullPainter_;
    CellPainter cellPainter_;
    CellFacingPainter cellFacingPainter_;
    Gate uploadGate_;
    std::function<bool(int, int)> variantGate_;
    std::function<int(int)> variantFallback_;
    std::vector<char> skipFrame_;
    std::vector<UvRect> frames_;
    Texture2D texture_;
    std::vector<unsigned char> atlasPixels_;
    std::vector<unsigned char> cellMipPixels_;
    std::vector<char> external_;
    std::vector<std::vector<unsigned char>> externalPixels_;
    std::vector<int> externalWidths_;
    std::vector<int> externalHeights_;
    std::vector<std::vector<unsigned char>> variantPixels_;
    std::vector<int> variantWidths_;
    std::vector<int> variantHeights_;
    std::vector<char> hasVariant_;
    int activeFacing_ = 0;
    int uploadedFacing_ = 0;
};

}  // namespace uniscope::d2

#endif  // UNISCOPE_D2_ANIMATION_RIGATLAS2D_H
