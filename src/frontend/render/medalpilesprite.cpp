// A sprite of the front end: the pile of a region's medals on the map (CB3MedalProgress), six per line: gold, silver,
// bronze and then the missing ones.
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
#include "core/inobject.h"
#include "frontend/barsprites.h"
#include "game/savegame.h"              // PROFILEMEDAL_
#include "frontend/fefade.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krMedalHeight = 11.0f;
const float krSegmentPitch  = 11.0f;                                    // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants339(float r) { return r * krSegmentPitch; }

// What the draw callback reads (the sprite from +0x20): the inverse size, how many medals there are of each of the four
// kinds (PROFILEMEDAL_; NONE = missing), and the number of lines.
struct SFeMedalPileCtx
{
    CVec2       invSize;        // +0x00 (sprite +0x20)
    signed char counts[4];      // +0x08 (sprite +0x28)
    signed char rows;           // +0x0C (sprite +0x2C)
};

// FUNCTION: 0x000fa4e0 ?SetupMedalPile@CFeSpriteSetup@@
// Sets up a pile of medals, 66 wide, 11 high per line, six medals per line (the last line may be shorter). The four
// numbers and the number of lines go to the bytes at +0x28..+0x2C. They must be written through the sprite's own structure.
void CFeSpriteSetup::SetupMedalPile(const CVec2 *anchor, const CVec2 *pivot, int gold, int silver, int bronze, int missing)
{
    SFeMedalPileCtx *ctx = (SFeMedalPileCtx *)&invSize;
    int rows = (gold + silver + bronze + missing + 5) / 6;
    float height = (float)rows * krMedalHeight;
    CVec2 size(66.0f, height);
    ctx->invSize = CVec2(0.015151516f, 1.0f / height);
    ctx->rows = (signed char)rows;
    ctx->counts[PROFILEMEDAL_GOLD] = (signed char)gold;
    ctx->counts[PROFILEMEDAL_SILVER] = (signed char)silver;
    ctx->counts[PROFILEMEDAL_BRONZE] = (signed char)bronze;
    ctx->counts[PROFILEMEDAL_NONE] = (signed char)missing;
    pos = *anchor - *pivot * size;
    this->size = size;
    colour = g_frontEndShared.m_white;
    draw = DrawFeMedalPile;
}

#define g_promptIconTex IN_OBJECT(g_carSlots, 0x5d4, C2DTexture *(*)[])  // 0x004645EC ([4] = the medals, four pictures below each other)
CVec2 g_medalUV0[4] = { CVec2(0.1875f, 0.734375f), CVec2(0.1875f, 0.5f), CVec2(0.1875f, 0.296875f), CVec2(0.1875f, 0.0625f) };  // 0x00409590 (top-left UV of each kind's picture)
CVec2 g_medalUV1[4] = { CVec2(0.8125f, 0.90625f), CVec2(0.8125f, 0.671875f), CVec2(0.8125f, 0.46875f), CVec2(0.8125f, 0.234375f) }; // 0x004095B0 (bottom-right UV)

// FUNCTION: 0x000fa5f0 ?DrawFeMedalPile@@
// Draw callback of the medal pile: draws the medals of each kind (3 down to 0), one after another, six per line.
// The inner loop must stay an `if` with a do..while.
void DrawFeMedalPile(CFeSpriteDef *spr, void *ctx)
{
    SFeMedalPileCtx *c = (SFeMedalPileCtx *)ctx;
    Set2DTexture(g_promptIconTex[4]);
    int rows = c->rows;
    float cellW = spr->size.x * (1.0f / 6.0f);
    float cellH = spr->size.y / (float)rows;
    int cell = 0;
    for (int kind = PROFILEMEDAL_GOLD; kind >= PROFILEMEDAL_NONE; kind--) {
        CVec2 uv[2];
        uv[0] = g_medalUV0[kind];
        uv[1] = g_medalUV1[kind];
        int i = 0;
        if (i < c->counts[kind]) {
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
            } while (++i < c->counts[kind]);
        }
    }
}
