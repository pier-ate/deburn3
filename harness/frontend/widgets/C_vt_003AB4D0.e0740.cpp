// Stand-ins for 0xE0740 (p444_mix): the track-point table (const data in the game), EventKindText
// (0x1581F0, eax), the text-bank pointer, Draw2DTextB (0x1C51A0, only its address is taken),
// Draw2DSprite and SetImage's real body (fe_setimage.h), the badge texture pointer.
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
CTextBank *g_textBank;
struct CTexture *g_feTexture464514;
void *volatile g_e07Esc[] = { &g_feTexture464514 };   // h1i: inside g_carSlots (+0x4FC), whose address the game takes

// 0x1581F0: the real body (assets_011.cpp), h8w: 0xE0740 27 -> 21.
int EventKindText(int event)
{
    switch (g_eventKinds[event]) {
    case 0:
        return 0xBDA;
    case 1:
        return 0xBDB;
    case 2:
        return 0xBDC;
    case 3:
        return 0xBDD;
    case 4:
        return 0xBDE;
    case 5:
        return 0xC28;
    case 6:
        return 0x9A9;
    case 7:
        return 0xB2E;
    }
    return 0x15E;
}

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
