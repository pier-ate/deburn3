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
CRaceObj g_race;

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
CVec2        g_2dCorners[508];
CVec2        g_2dUVs[508];

static void (*volatile g_clob)();
static volatile int g_sink2[4];
void Flush2D() { g_clob(); g_2dBatchCount = 0; }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: corners=EAX, colour=ECX (both used before the opaque call), three on the stack,
// caller-pop.
#include "core/conv.h"
// esc100: the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
static volatile int g_poly[6];
int g_polyColourShift;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    g_poly[0] = (int)corners;
    g_polyColourShift <<= (int)colour;
    g_clob();
    g_poly[2] = (int)origin;
    g_poly[3] = count;
    g_poly[4] = (int)uvs;
}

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
