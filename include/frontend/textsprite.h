// Front-end text-sprite helpers (src/frontend/render/render_005.cpp, 0xF8480-0xF8696). Names are placeholders.
#ifndef FRONTEND_TEXTSPRITE_H
#define FRONTEND_TEXTSPRITE_H

#include <stddef.h>
#include "core/vec2.h"
#include "core/vec4.h"
#include "render/eatrax.h"

struct CTextSprite;
typedef void (*TextSpriteDrawFn)(CTextSprite *spr, void *ctx);

// A pool sprite (CHudSprite layout) that carries a string for its draw callback.
struct CTextSprite
{
    CVec2            pos;               // 0x00
    CVec2            size;              // 0x08
    CVec4            colour;            // 0x10
    const wchar_t   *text;              // 0x20
    float            uScale;            // 0x24 1 / width of the string in the font (0 if empty)
    float            shrink;            // 0x28 max width / width when the text was squeezed, else 1
    char             pad2C[0x3C - 0x2C];
    TextSpriteDrawFn draw;              // 0x3C
};

extern CFont *g_font;                   // 0x004D6180 (also declared in frontend/feicons.h)

// 0xF8480: the width of a string in g_font, in texture-size units (string=EAX; 0 when nothing shows).
float MeasureFontText(const wchar_t *text);

// 0xF8590: fill sprite `spr` (ESI) with `text` at height h, anchored at `pos` (EBX) with `pivot` (EDI);
// text wider than maxWidth is squeezed. Callee-pop (ret 0xC).
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *text, float maxWidth);

#endif
