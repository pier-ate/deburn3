// Stand-ins for 0xE0740 (p444_mix): the track-point table (const data in the game), EventKindText
// (0x1581F0, eax), the text-bank pointer, Draw2DTextB (0x1C51A0, only its address is taken),
// Draw2DSprite and SetImage's real body (fe_setimage.h), the badge texture pointer.
#include "core/inobject.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fesprite.h"
#include "camera/tracktables.h"
#include "assets/events.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_e07Clob)();
static volatile int g_e07Sink[4];

const CVec2 g_trackPoints[NUM_TRACKS] = { CVec2(1.0f, 2.0f) };
struct CTexture;
#define g_feTexture464514 IN_OBJECT(g_carSlots, 0x4fc, struct CTexture **)  // 0x00464514
void *volatile g_e07Esc[] = { &g_feTexture464514 };   // h1i: inside g_carSlots (+0x4FC), whose address the game takes

// 0x1581F0 EventKindText: the real body, from assets_011.cpp (.d80e0.cpp, c1x; h8w: 0xE0740 27 -> 21).

// 0x1C51A0: a text sprite draw callback (only its address is stored).
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    g_e07Sink[2] = (int)spr;
    g_e07Sink[3] = (int)ctx;
}

// 0x1C1930
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_e07Sink[2] = (int)spr + (int)ctx; }

#define FE_SETIMAGE_UV0_FREE        // h3s: 0xDE220's UV locals do not escape into SetImage
#include "fe_setimage.h"
