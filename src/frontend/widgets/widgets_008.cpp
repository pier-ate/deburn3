// Icon-row draw callback (config/tu_split.csv tu 324, 0xED530-0xED674, .CRT$XCU segment 306:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fedraw.h"

// FUNCTION: 0x000ed530  (NONMATCHING: the game builds the temporaries in a 16-aligned 0x24 frame with a different copy order; ~80 lines differ)
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    struct __declspec(align(16)) { CVec2 size; CVec2 pos; } r;
    CVec2 p = *pos;
    r.size = row->scale * *size;
    r.pos = p + r.size - row->scale * CVec2(18.0f, 12.0f);
    r.pos.x = r.pos.x + 18.0f - 1.0f - row->spacing;
    r.pos.y = r.pos.y + 1.0f;
    for (int i = 0; i < row->count; i++) {
        DrawFeIcon(&r.pos, size, a, b, row);
        r.pos.x = r.pos.x - row->spacing - 2.0f;
    }
}
