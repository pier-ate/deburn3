// Icon-row draw callback (config/tu_split.csv tu 324, 0xED530-0xED674, .CRT$XCU segment 306:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fedraw.h"

// FUNCTION: 0x000ed530  (NONMATCHING esc252 118 -> 4 (ddc's form): an aligned s = scale * size, at = s, t built by hand from at and p, at reused for scale * (18, 12) and t - at; left: s at [esp+0x10] in the game, [esp+0x20] in ours (p/at/t declared first 4, s unaligned 35, the old {size, pos} aligned struct with this body 113); esc318 class: stack-slot packing (game s 0x10, at 0x18, hole 0x20, p 0x28; ours hole 0x10, at 0x18, s 0x20): an extra aligned CVec2 local (dropped, 4 or 13), t aligned (4), aligned {s, at} pair (113), s as a 16-byte aligned struct (13, s stays at 0x20), aligned {pad, p} struct (74), p aligned (33); esc563 all keep s at 0x20: s declared then assigned (13), s from components (26), at aligned instead (21), t aligned too (4), s in an inner block (4), at declared first (4), a named CVec2 k(18, 12) on top (13) / aligned after s (4), t aligned before s (107), t from s (99), an unused aligned s with a reference to the product (13), at(s) (4); 600 s permuter --gen mix 4)
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    __declspec(align(16)) CVec2 s = row->scale * *size;
    CVec2 p = *pos;
    CVec2 at = s;
    CVec2 t(at.x + p.x, p.y + at.y);
    at = row->scale * CVec2(18.0f, 12.0f);
    at = t - at;
    at.x = at.x + 18.0f - 1.0f - row->spacing;
    at.y = at.y + 1.0f;
    for (int i = 0; i < row->count; i++) {
        DrawFeIcon(&at, size, a, b, row);
        at.x = at.x - row->spacing - 2.0f;
    }
}
