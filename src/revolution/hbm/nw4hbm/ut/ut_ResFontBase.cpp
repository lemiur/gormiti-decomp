// Reference: SHSM src/revolution/hbm/nw4hbm/ut/ut_ResFontBase.cpp
// Reference: ThePlayerRolo/sdk_2009-12-11 source/homebuttonLib/nw4hbm/ut/ut_ResFontBase.cpp
// Reference: xbret/xenoblade libs/RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_ResFontBase.cpp
#include "nw4hbm/ut/ResFontBase.h"

/*
 * CMapScanEntry
 *
 * One (code, glyph index) pair of a FONT_MAPMETHOD_SCAN code map.
 */
struct CMapScanEntry {
    u16 ccode;                                         // 0x00
    nw4hbm::ut::detail::ResFontBase::GlyphIndex index; // 0x02
}; // size 0x04

/*
 * CMapInfoScan
 *
 * The mapInfo of a FONT_MAPMETHOD_SCAN code map: a count, then the pairs
 * sorted by code.
 */
struct CMapInfoScan {
    u16 num;                 // 0x00
    CMapScanEntry entries[]; // 0x02
}; // size 0x02

namespace nw4hbm {
namespace ut {
namespace detail {

/*
 * ResFontBase::ResFontBase
 *
 * Starts with no resource attached.
 */
// 0x8036AE70
ResFontBase::ResFontBase() : mResource(NULL), mFontInfo(NULL) {
}

/*
 * ResFontBase::~ResFontBase
 */
// 0x8036AEC0
ResFontBase::~ResFontBase() {
}

/*
 * ResFontBase::SetResourceBuffer
 *
 * Attaches the resource `pUserBuffer` with its FINF block `pFontInfo`.
 */
// 0x8036AF00
void ResFontBase::SetResourceBuffer(void* pUserBuffer, FontInformation* pFontInfo) {
    mResource = pUserBuffer;
    mFontInfo = pFontInfo;
}

/*
 * ResFontBase::GetWidth
 */
// 0x8036AF10
int ResFontBase::GetWidth() const {
    return mFontInfo->width;
}

/*
 * ResFontBase::GetHeight
 */
// 0x8036AF20
int ResFontBase::GetHeight() const {
    return mFontInfo->height;
}

/*
 * ResFontBase::GetAscent
 */
// 0x8036AF30
int ResFontBase::GetAscent() const {
    return mFontInfo->ascent;
}

/*
 * ResFontBase::GetDescent
 */
// 0x8036AF40
int ResFontBase::GetDescent() const {
    return mFontInfo->height - mFontInfo->ascent;
}

/*
 * ResFontBase::GetBaselinePos
 */
// 0x8036AF60
int ResFontBase::GetBaselinePos() const {
    return mFontInfo->pGlyph->baselinePos;
}

/*
 * ResFontBase::GetCellHeight
 */
// 0x8036AF80
int ResFontBase::GetCellHeight() const {
    return mFontInfo->pGlyph->cellHeight;
}

/*
 * ResFontBase::GetCellWidth
 */
// 0x8036AF90
int ResFontBase::GetCellWidth() const {
    return mFontInfo->pGlyph->cellWidth;
}

/*
 * ResFontBase::GetMaxCharWidth
 */
// 0x8036AFA0
int ResFontBase::GetMaxCharWidth() const {
    return mFontInfo->pGlyph->maxCharWidth;
}

/*
 * ResFontBase::GetType
 */
// 0x8036AFB0
Font::Type ResFontBase::GetType() const {
    return TYPE_RESOURCE;
}

/*
 * ResFontBase::GetTextureFormat
 */
// 0x8036AFC0
GXTexFmt ResFontBase::GetTextureFormat() const {
    return static_cast<GXTexFmt>(mFontInfo->pGlyph->sheetFormat);
}

/*
 * ResFontBase::GetLineFeed
 */
// 0x8036AFD0
int ResFontBase::GetLineFeed() const {
    return mFontInfo->linefeed;
}

/*
 * ResFontBase::GetDefaultCharWidths
 */
// 0x8036AFE0
CharWidths ResFontBase::GetDefaultCharWidths() const {
    return mFontInfo->defaultWidth;
}

/*
 * ResFontBase::SetDefaultCharWidths
 */
// 0x8036B000
void ResFontBase::SetDefaultCharWidths(const CharWidths& widths) {
    mFontInfo->defaultWidth = widths;
}

/*
 * ResFontBase::SetAlternateChar
 *
 * Draws codes the font lacks with the glyph of `c`; fails, keeping the old
 * alternate, when the font lacks `c` too.
 */
// 0x8036B020
bool ResFontBase::SetAlternateChar(u16 c) {
    GlyphIndex index = FindGlyphIndex(c);

    if (index != GLYPH_INDEX_NOT_FOUND) {
        mFontInfo->alterCharIndex = index;
        return true;
    } else {
        return false;
    }
}

/*
 * ResFontBase::SetLineFeed
 */
// 0x8036B0C0
void ResFontBase::SetLineFeed(int linefeed) {
    mFontInfo->linefeed = linefeed;
}

/*
 * ResFontBase::GetCharWidth
 */
// 0x8036B0D0
int ResFontBase::GetCharWidth(u16 c) const {
    return GetCharWidths(c).charWidth;
}

/*
 * ResFontBase::GetCharWidths
 */
// 0x8036B120
CharWidths ResFontBase::GetCharWidths(u16 c) const {
    GlyphIndex index = GetGlyphIndex(c);

    return GetCharWidthsFromIndex(index);
}

/*
 * ResFontBase::GetGlyph
 */
// 0x8036B220
void ResFontBase::GetGlyph(Glyph* glyph, u16 c) const {
    GlyphIndex index = GetGlyphIndex(c);

    GetGlyphFromIndex(glyph, index);
}

/*
 * ResFontBase::GetEncoding
 */
// 0x8036B2D0
FontEncoding ResFontBase::GetEncoding() const {
    return static_cast<FontEncoding>(mFontInfo->encoding);
}

/*
 * ResFontBase::GetGlyphIndex
 *
 * The glyph of `c`, or the alternate glyph when the font lacks `c`.
 */
ResFontBase::GlyphIndex ResFontBase::GetGlyphIndex(u16 c) const {
    GlyphIndex index = FindGlyphIndex(c);

    return index != GLYPH_INDEX_NOT_FOUND ? index : mFontInfo->alterCharIndex;
} // no copy in retail (inlined)

/*
 * ResFontBase::FindGlyphIndex
 *
 * Looks `c` up in the code map that covers it.
 */
ResFontBase::GlyphIndex ResFontBase::FindGlyphIndex(u16 c) const {
    FontCodeMap* pMap;

    for (pMap = mFontInfo->pMap; pMap; pMap = pMap->pNext) {
        if (pMap->ccodeBegin <= c && c <= pMap->ccodeEnd) {
            return FindGlyphIndex(pMap, c);
        }
    }

    return GLYPH_INDEX_NOT_FOUND;
} // no copy in retail (inlined)

/*
 * ResFontBase::FindGlyphIndex
 *
 * Looks `c` up in the code map `pMap`, which covers it.
 */
// 0x8036B2E0
ResFontBase::GlyphIndex ResFontBase::FindGlyphIndex(const FontCodeMap* pMap, u16 c) const {
    GlyphIndex index = GLYPH_INDEX_NOT_FOUND;

    switch (pMap->mappingMethod) {
    case FONT_MAPMETHOD_DIRECT: {
        u16 offset = pMap->mapInfo[0];
        index = c - pMap->ccodeBegin + offset;
    } break;

    case FONT_MAPMETHOD_TABLE: {
        int table_index = c - pMap->ccodeBegin;
        index = pMap->mapInfo[table_index];
    } break;

    case FONT_MAPMETHOD_SCAN: {
        const CMapInfoScan* scanInfo = reinterpret_cast<const CMapInfoScan*>(pMap->mapInfo);
        const CMapScanEntry* first = scanInfo->entries;
        const CMapScanEntry* last = scanInfo->entries + (scanInfo->num - 1);

        while (first <= last) {
            const CMapScanEntry* mid = first + (last - first) / 2;

            if (mid->ccode < c) {
                first = mid + 1;
            } else if (c < mid->ccode) {
                last = mid - 1;
            } else {
                index = mid->index;
                break;
            }
        }
    } break;

    default:
        break;
    }

    return index;
}

/*
 * ResFontBase::GetCharWidthsFromIndex
 *
 * The widths of glyph `index` from the width block that covers it, or the
 * default widths.
 */
const CharWidths& ResFontBase::GetCharWidthsFromIndex(GlyphIndex index) const {
    const FontWidth* pWidth;

    for (pWidth = mFontInfo->pWidth; pWidth; pWidth = pWidth->pNext) {
        if (pWidth->indexBegin <= index && index <= pWidth->indexEnd) {
            return GetCharWidthsFromIndex(pWidth, index);
        }
    }

    return mFontInfo->defaultWidth;
} // no copy in retail (inlined)

/*
 * ResFontBase::GetCharWidthsFromIndex
 *
 * The widths of glyph `index` from the width block `pWidth`, which covers it.
 */
const CharWidths& ResFontBase::GetCharWidthsFromIndex(const FontWidth* pWidth, GlyphIndex index) const {
    return pWidth->widthTable[index - pWidth->indexBegin];
} // no copy in retail (inlined)

/*
 * ResFontBase::GetGlyphFromIndex
 *
 * Fills `glyph` with the sheet and cell of glyph `index`. Cells are laid out
 * row by row with a one-pixel border, sheetRow cells across and sheetLine
 * down, sheet after sheet.
 */
// 0x8036B3B0
void ResFontBase::GetGlyphFromIndex(Glyph* glyph, GlyphIndex index) const {
    const FontTextureGlyph& tg = *mFontInfo->pGlyph;

    u32 cellsInASheet = tg.sheetRow * tg.sheetLine;
    u32 sheetNo = index / cellsInASheet;
    u32 cellNo = index % cellsInASheet;
    u32 cellUnitX = cellNo % tg.sheetRow;
    u32 cellUnitY = cellNo / tg.sheetRow;
    u32 cellPixelX = cellUnitX * (tg.cellWidth + 1);
    u32 cellPixelY = cellUnitY * (tg.cellHeight + 1);
    u32 offsetBytes = sheetNo * tg.sheetSize;
    void* pSheet = tg.sheetImage + offsetBytes;

    glyph->pTexture = pSheet;
    glyph->widths = GetCharWidthsFromIndex(index);
    glyph->height = tg.cellHeight;
    glyph->texFormat = static_cast<GXTexFmt>(tg.sheetFormat);
    glyph->texWidth = tg.sheetWidth;
    glyph->texHeight = tg.sheetHeight;
    glyph->cellX = cellPixelX + 1;
    glyph->cellY = cellPixelY + 1;
}

} // namespace detail
} // namespace ut
} // namespace nw4hbm
