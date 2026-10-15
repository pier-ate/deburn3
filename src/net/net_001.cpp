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

// FUNCTION: 0x000fa5f0 ?DrawFeMeter@@ (NONMATCHING the inner loop as `if (i < count) { origin; do..while }` puts the zero origin stores after the count test as in the game, 44 -> 30; still differs: the game loads pos.x/pos.y into registers, ours folds them as memory operands, so cell width/height sit in XMM2/XMM3 instead of XMM3/XMM4; tried: x/y scalars, `x = pos.x; x += ..`, y before x, named CVec2 tl, `tl = spr->pos` copy (48), pos + CVec2 offset via operator+ (89); suspect: a helper taking pos by reference or the M5 field-load-order quirk; best score 30)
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
                CVec2 tl(spr->pos.x + (float)(cell % 6) * cellW, spr->pos.y + (float)(cell / 6) * cellH);
                corners[0] = tl;
                corners[1] = CVec2(tl.x + cellW, tl.y + cellH);
                Draw2DRects(corners, (const C2DColour *)&spr->colour, &origin, 1, uv);
                cell++;
            } while (++i < c->counts[row]);
        }
    }
}
