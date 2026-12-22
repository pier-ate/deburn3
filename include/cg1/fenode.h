// Front-end 2D library: sprite nodes (config/tu_split.csv, render2d_005, 0x1C0F50-0x1C57C0).
// A node's payload (node+8 in the block, see feheap.h's CFeBlock) is a CGt2dFrame. Names are placeholders.
#ifndef CG1_FENODE_H
#define CG1_FENODE_H

#include <stddef.h>                     // wchar_t (DrawFontString; a typedef in VC7.1, not a keyword)
#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feheap.h"


struct CGt2dFrame
{
    CVec2        pos;                   // +0x00
    CVec2        size;                  // +0x08
    CVec4        colour;                // +0x10
    CVec2        savedPos;              // +0x20
    CVec2        savedSize;             // +0x28
    CVec4        savedColour;           // +0x30
    CFeBlockList kids;                  // +0x40 {pool, first child}
    CGt2dFrame     *parent;                // +0x48

    void FreeChildren();                // 0x001C1740 (this=ECX, recursive)
    void Sync(const CVec2 *clip);  // 0x001C1670 (this=ECX, ret 4)
    // 0x001C1530 (this=EDX): takes a block from the free list as a new child at (0,0), size 1,1, white.
    CGt2dFrame *AddChild();
    // 0x001C15A0 (this=EDX, pos=EDI, size=ESI, colour on the stack, ret 4): the same with values.
    CGt2dFrame *AddChildAt(const CVec2 *pos, const CVec2 *size, const CVec4 *colour);
};

struct CFeSpriteDef;
void FeFreeRootSprite(CFeSpriteDef *node);  // 0x001C1610 (node=EAX)

// The owner of a root node (+0x14): 0x1C17A0 saves the node's rectangle and clips its children.
struct CGt2dScene
{
    char     m_pad00[0x14];
    CGt2dFrame *m_root;                    // +0x14
    void SaveRect();                    // 0x001C17A0 (this=EDI)
};

// Icon draw data of the online cells (0x1C4A00): colour, size, pivot, uvs and texture.
struct CTexture;
struct CFeIconData
{
    CVec4     colour;                   // +0x00
    CVec2     size;                     // +0x10
    CVec2     pivot;                    // +0x18
    CVec2     uv0;                      // +0x20
    CVec2     uv1;                      // +0x28
    CTexture *texture;                  // +0x30
};
// The icon's transform block (the `b` argument of the draw callbacks; only the fields used here).
struct CFeIconXform
{
    char  m_00[0x20];
    CVec2 offset;                       // +0x20
    CVec2 scale;                        // +0x28
    CVec4 tint;                         // +0x30
};

struct SFeIconRect { CVec2 pos; CVec2 size; CVec4 colour; };    // the transformed rectangle handed to the sprite's draw callback

// Image box of the text-or-plain draw (0xCF510 passes its +0x50 view); only the fields used by 0x1C4510.
struct CFeImageBox
{
    CVec4 colour;                       // +0x00
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};
// 0x001C4510 (icon=EAX, xf=ECX, pos and anchor on the stack): see render2d_005.cpp.
// esc661: declared (xf, icon, ..): both game sites load icon (EAX) before xf (ECX) (R9: right to left).
void DrawFeIconAnchored(const CFeIconXform *xf, const CFeImageBox *icon, const CVec2 *pos, const CVec2 *size);
// 0x001C4A00: cell text draw callback; out gets the size the icon sprite ended up with.
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data);

// 0x001C0FE0 (font=EDI, text=EDX, result XMM0): the summed glyph advances of a zero-terminated
// string, scaled by the font's texture size.
struct CFont;
// 0x001C0F50 (font=EDI, text=EDX, result XMM0; p16_fe): the width of a string, scaled by the font.
float HudFontTextWidth(const CFont *font, const unsigned short *text);
float MeasureFontAdvance(const CFont *font, const unsigned short *text);
// 0x001C1250 (render2d_005; cdecl-looking, callee-pop ret 0x18): draws a wide string in a font at
// (x, y) with a glyph size and an RGBA colour. app_002 passes x/y as ints (DrawDebugString).
void __stdcall DrawFontString(CFont *font, const wchar_t *text, float x, float y, float size, const float *colour);

// 0x001C1480 (font=EDI): equalises the advance widths of the digit glyphs.
void FontEqualiseDigits(CFont *font);
// 0x001C4950 (cdecl, called through a pointer): size of a cell's text box.
struct CFeTextCell;
void FeTextCellSize(CVec2 *out, int unused, CFeTextCell *cell);

// The cell draw callbacks of render2d_005.cpp (cdecl; the screens store their addresses in cell
// tables). One name and signature for every user, so the final link resolves them (esc53).
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);      // 0x001C3750
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);      // 0x001C3A80
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell);        // 0x001C3DB0
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);     // 0x001C4030
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);       // 0x001C4750
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x001C4850

// 0x001C75C0 (rects=EAX, colour=ECX, origin and count on the stack): untextured rectangles.
void Draw2DFlatRects(const CVec4 *colour, const CVec2 *origin, const CVec2 *rects, int count);

#endif
