// Icon-row draw callback (config/tu_split.csv tu 324, 0xED530-0xED674, .CRT$XCU segment 306:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fedraw.h"

// m25w: a 16-aligned size / position pair, as two of them lie in the game's frame.
struct __declspec(align(16)) SFeIconBounds
{
    CVec2 size;
    CVec2 pos;
};

// FUNCTION: 0x000ed530  (m25w MATCH 4 -> 0, plain C++: the frame holds TWO 16-aligned {size, pos} pairs, the first with
// the anchor offset and the draw position, the second with only pos used (the game's 8-byte hole at [esp+0x20]); fields
// written one by one, no reference to `cur.pos`; `* one` keeps the scale the first factor. One pair alone: 21.)
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    SFeIconBounds cur, work;
    work.pos = *pos;
    float one = 1.0f;
    const CVec2 &scale = row->scale;
    cur.size.x = (scale.x * one) * size->x;
    cur.size.y = scale.y * size->y;
    cur.pos = cur.size;
    CVec2 right(cur.pos.x + work.pos.x, work.pos.y + cur.pos.y);
    work.pos.x = row->scale.x * 18.0f;
    work.pos.y = row->scale.y * 12.0f;
    cur.pos = work.pos;
    work.pos.x = right.x - cur.pos.x;
    work.pos.y = right.y - cur.pos.y;
    cur.pos = work.pos;
    cur.pos.x = cur.pos.x + 18.0f - 1.0f - row->spacing;
    cur.pos.y = cur.pos.y + 1.0f;
    for (int i = 0; i < row->count; i++) {
        DrawFeIcon(&cur.pos, size, a, b, row);
        cur.pos.x = cur.pos.x - row->spacing - 2.0f;
    }
}
