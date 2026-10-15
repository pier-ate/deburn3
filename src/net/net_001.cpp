// A front-end segmented meter sprite (config/tu_split.csv tu 344, 0xFA4E0-0xFA780). Filed under
// net/ by the split, but it is front-end 2D code (see include/net/fesprites.h). Placeholder names.
#include "net/fesprites.h"

// FUNCTION: 0x000fa4e0 ?SetupMeter@CFeSpriteSetup@@ (NONMATCHING convention now right (d=EBX direct, ret 0xC: esc10 R7d, unaligned caller in the driver); remaining: schedule of the c/d/b byte stores against the invSize temp copy (game: c byte load before invSize.x copy, b loaded into DL after invSize.y) and EDX/EAX swap for the invSize.x copy; tried: split invSize.x/.y stores (34), c/d before invSize (best 19), pointer temp for b (20), d first, unsigned char d, int d last, size declared first, size.x/size.y reciprocal, w local; suspect: byte stores are fields of a meter-ctx view struct - counts[4] = d,c,b,a + rows at +0x28 - not raw bytes; best score 19)
// Sets up a meter sprite 66 wide and 11 high per segment; the segment count is the average of
// the four values (+5) / 6, stored with the four values in the bytes at +0x28..+0x2C.
void CFeSpriteSetup::SetupMeter(const CVec2 *anchor, const CVec2 *pivot, int a, int b, int c, int d)
{
    unsigned char *bytes = (unsigned char *)this;
    int n = (a + b + c + d + 5) / 6;
    bytes[0x2c] = (unsigned char)n;
    float h = (float)n * 11.0f;
    CVec2 size(66.0f, h);
    bytes[0x2b] = (unsigned char)a;
    bytes[0x29] = (unsigned char)c;
    bytes[0x28] = (unsigned char)d;
    invSize = CVec2(0.015151516f, 1.0f / h);
    bytes[0x2a] = (unsigned char)b;
    pos = *anchor - *pivot * size;
    this->size = size;
    colour = g_feWhite;
    draw = DrawFeMeter;
}

// Meter draw callback context: how many segments each of the four rows lights, and the number of
// rows the sprite is divided into.
struct SFeMeterCtx
{
    char        pad[8];
    signed char counts[4];      // +0x08
    signed char rows;           // +0x0C
};

extern C2DTexture *g_promptIconTex[];   // 0x004645EC (one texture per row; the meter uses [4])
extern CVec2 g_meterUV0[4];             // 0x00409590 (top-left UV of each row's segment)
extern CVec2 g_meterUV1[4];             // 0x004095B0 (bottom-right UV)

// FUNCTION: 0x000fa5f0 ?DrawFeMeter@@ (NONMATCHING with the real d3d8ltcg linked (SetPalette call matches): structure, texture bind, Draw2DRects call set-up and loop shape agree; XMM numbering differs (original keeps cell width/height in XMM3/XMM4, mine XMM2/XMM3) and the x/y maths schedule differently (original loads pos.x/pos.y into registers instead of folding memory operands; zero origin stores come after the count test); tried: scalar vs CVec2 maths (CVec2 gets the pos loads right but the temp/slot layout worse), origin scope (inside the inner loop does not hoist before the test), rows local, size copy)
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
        CVec2 origin(0.0f, 0.0f);
        for (int i = 0; i < c->counts[row]; i++) {
            CVec2 corners[2];
            float col = (float)(cell % 6) * cellW;
            float x = spr->pos.x + col;
            float line = (float)(cell / 6) * cellH;
            float y = spr->pos.y + line;
            corners[0] = CVec2(x, y);
            corners[1] = CVec2(x + cellW, y + cellH);
            Draw2DRects(corners, (const C2DColour *)&spr->colour, &origin, 1, uv);
            cell++;
        }
    }
}
