// A front-end segmented meter sprite (config/tu_split.csv tu 344, 0xFA4E0-0xFA780). Filed under
// net/ by the split, but it is front-end 2D code (see include/net/fesprites.h). Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "net/fesprites.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order (row 339 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSegmentHeight = 11.0f;
const float krSegmentPitch  = 11.0f;                                    // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants339(float r) { return r * krSegmentPitch; }

// Meter draw callback context (the sprite from +0x20): the inverse size, how many segments each
// of the four rows lights, and the number of rows the sprite is divided into.
struct SFeMeterCtx
{
    CVec2       invSize;        // +0x00 (sprite +0x20)
    signed char counts[4];      // +0x08 (sprite +0x28)
    signed char rows;           // +0x0C (sprite +0x2C)
};

// FUNCTION: 0x000fa4e0 ?SetupMeter@CFeSpriteSetup@@
// esc294: the sprite's tail written through the meter context (invSize, then rows and counts
// a..d) matches; raw byte stores after invSize scheduled the byte loads differently (best 19).
// Sets up a meter sprite 66 wide and 11 high per segment; the segment count is the average of
// the four values (+5) / 6, stored with the four values in the bytes at +0x28..+0x2C.
void CFeSpriteSetup::SetupMeter(const CVec2 *anchor, const CVec2 *pivot, int a, int b, int c, int d)
{
    SFeMeterCtx *ctx = (SFeMeterCtx *)&invSize;
    int n = (a + b + c + d + 5) / 6;
    float h = (float)n * krSegmentHeight;
    CVec2 size(66.0f, h);
    ctx->invSize = CVec2(0.015151516f, 1.0f / h);
    ctx->rows = (signed char)n;
    ctx->counts[3] = (signed char)a;
    ctx->counts[2] = (signed char)b;
    ctx->counts[1] = (signed char)c;
    ctx->counts[0] = (signed char)d;
    pos = *anchor - *pivot * size;
    this->size = size;
    colour = g_feFade.m_white;
    draw = DrawFeMeter;
}

#define g_promptIconTex IN_OBJECT(g_carSlots, 0x5d4, C2DTexture *(*)[])  // 0x004645EC (one texture per row; the meter uses [4])
CVec2 g_meterUV0[4] = { CVec2(0.1875f, 0.734375f), CVec2(0.1875f, 0.5f), CVec2(0.1875f, 0.296875f), CVec2(0.1875f, 0.0625f) };  // 0x00409590 (top-left UV of each row's segment)
CVec2 g_meterUV1[4] = { CVec2(0.8125f, 0.90625f), CVec2(0.8125f, 0.671875f), CVec2(0.8125f, 0.46875f), CVec2(0.8125f, 0.234375f) }; // 0x004095B0 (bottom-right UV)

// FUNCTION: 0x000fa5f0 ?DrawFeMeter@@
// (the inner loop as `if (i < count) { origin; do..while }` puts the zero origin stores after the count test;
// esc245, ddc's form: the cell offset as a CVec2, then x/y scalars pos + offset.)
// Draw callback of the meter sprite: lights counts[row] six-per-line cells, rows 3..0 in turn.
void DrawFeMeter(CFeSpriteDef *spr, void *ctx)
{
    SFeMeterCtx *c = (SFeMeterCtx *)ctx;
    Set2DTexture(g_promptIconTex[4]);
    int rows = c->rows;
    float cellW = spr->size.x * (1.0f / 6.0f);
    float cellH = spr->size.y / (float)rows;
    int cell = 0;
    for (int row = 3; row >= 0; row--) {
        CVec2 uv[2];
        uv[0] = g_meterUV0[row];
        uv[1] = g_meterUV1[row];
        int i = 0;
        if (i < c->counts[row]) {
            CVec2 origin(0.0f, 0.0f);
            do {
                CVec2 corners[2];
                CVec2 offset((float)(cell % 6) * cellW, (float)(cell / 6) * cellH);
                float x = spr->pos.x + offset.x;
                float y = spr->pos.y + offset.y;
                corners[0] = CVec2(x, y);
                corners[1] = CVec2(x + cellW, y + cellH);
                Draw2DRects((const C2DColour *)&spr->colour, &origin, corners, 1, uv);
                cell++;
            } while (++i < c->counts[row]);
        }
    }
}
