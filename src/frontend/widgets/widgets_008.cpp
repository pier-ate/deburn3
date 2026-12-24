// Icon-row draw callback (config/tu_split.csv tu 324, 0xED530-0xED674, .CRT$XCU segment 306:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fedraw.h"

// FUNCTION: 0x000ed530  (NONMATCHING m9w 4 unchanged, 24 forms. esc252 118 -> 4 (ddc's form): an aligned s = scale * size, at = s, t built by hand from at and p, at reused for scale * (18, 12) and t - at; left: s at [esp+0x10] in the game, [esp+0x20] in ours (p/at/t declared first 4, s unaligned 35, the old {size, pos} aligned struct with this body 113); esc318 class: stack-slot packing (game s 0x10, at 0x18, hole 0x20, p 0x28; ours hole 0x10, at 0x18, s 0x20): an extra aligned CVec2 local (dropped, 4 or 13), t aligned (4), aligned {s, at} pair (113), s as a 16-byte aligned struct (13, s stays at 0x20), aligned {pad, p} struct (74), p aligned (33); esc563 all keep s at 0x20: s declared then assigned (13), s from components (26), at aligned instead (21), t aligned too (4), s in an inner block (4), at declared first (4), a named CVec2 k(18, 12) on top (13) / aligned after s (4), t aligned before s (107), t from s (99), an unused aligned s with a reference to the product (13), at(s) (4); 600 s permuter --gen mix 4)
// f3b (still 4, 24 variants): read with w6a's rule (highest reference count = lowest address) the game's frame is
// s 0x10 > at 0x18 > an unused 8-byte object 0x20 > p 0x28, ours at 0x18 > s 0x20 > p 0x28 with only padding below:
// the game has a FOURTH object (dead in the final code, counted between at and p) and reads s more often than at.
// Tried: t aligned with s plain / t declared first (4 / 13: s stays at 0x20 even unaligned), p aligned (33), an
// aligned k(18, 12) with s plain (4), the product stored into t and t reused (13), p reused for the (18, 12) product
// and the difference (4), t = p + at / at + p / p + s / s + p through operator+ (112-134), += / -= forms (112-130),
// t from s.x / s.y (99), one expression `*pos + s - scale * k` (118-122). CVec2 is align(8): no by-value helpers.
// f38b (still 4, 16 variants, build/agent_f38b/w8gen.py): the order p > product > at (top down) is fixed in ours and
// the alignment only shifts it by 8 (unaligned: p 0x20, product 0x18, at 0x10, `and esp,-8`); the game needs the
// product BELOW at plus an 8-byte object between at and p. Tried: DrawFeIcon's idiom (`CVec2 off; off = scale * size;`
// with the product computed again, off plain / aligned, s kept or not: 4 / 13 / 35, the dead off gets no slot),
// two align(16) {size, pos} structs for product+at and for p (worse, 60+), at and its users in an inner block (4),
// s and p in an inner block (13), a separate k for the intermediate values (13 / 22), a named icon(18, 12) (4), p
// declared first (4). Also ruled out: by-value CVec2 operator parameters (a probe type 8-aligned through a double
// member: 174-185, every operand copied and no aligned frame; through an __m64 member: C2719).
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
