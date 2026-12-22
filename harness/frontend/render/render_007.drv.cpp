#include "common/align.h"
// Harness driver for src/frontend/render/render_007.cpp.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "game/raceobj.h"               // g_race.trackList

C2DTexture *g_feIconTextures[200];
int       g_feIconRemap[64];
CTexDict *g_feTextures;                 // 0x004D41D0
CIdList   g_vehicleList;                // 0x004D2000
CB3Game g_game;

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]

static void (*volatile g_clob)();
static volatile int g_sink2[4];
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: corners=EAX, colour=ECX (both used before the opaque call), three on the stack,
// caller-pop.
#include "core/conv.h"
// esc100: the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
static volatile int g_poly[6];
int g_polyColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).

C2DTexture *volatile g_icon[4];
static volatile int g_sink;
CVec4 g_col;
CFeSpriteDef g_spr[2];
typedef void (*PFN_Draw)(CFeSpriteDef *, void *);
PFN_Draw volatile g_draw = &DrawFeIconSprite;
CVec2 g_iconArgs[3] = { CVec2(1.0f, 2.0f), CVec2(0.0f, 0.0f), CVec2(3.0f, 4.0f) };
extern "C" __declspec(dllexport) void HarnessEntry(int id, int kind, char *p)
{
    // 0xBEA4F: id in ESI, kind from a struct
    g_icon[0] = GetFeIcon(id, *(int *)(p + 0x234));
    g_icon[1] = GetFeIcon(id + 1, 2);
    // esc10: no CVec2 locals here: an aligned HarnessEntry re-homes SetupVehicleIcon's EBX id on the stack (R7d).
    g_spr[0].SetupIcon(&g_iconArgs[2], &g_iconArgs[1], &g_iconArgs[0], id, kind, &g_col, true);
    // 0xBCDC8
    g_spr[1].SetupVehicleIcon(&g_iconArgs[2], &g_iconArgs[1], &g_col, kind, id, &g_iconArgs[0], true);
    ALIGN_TAKE(g_alignTaken = (void *)&DrawFeIconSprite);
    g_draw(&g_spr[0], p);
}
