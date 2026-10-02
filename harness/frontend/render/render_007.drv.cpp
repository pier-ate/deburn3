// Harness driver for src/frontend/render/render_007.cpp.
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"

C2DTexture *g_feIconTextures[200];
int       g_feIconRemap[64];
CTexDict *g_feTextures;                 // 0x004D41D0
CIdList   g_vehicleList;                // 0x004D2000
CIdList   g_trackList;                  // 0x004D3000

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
CVec2        g_2dCorners[508];
CVec2        g_2dUVs[508];

static void (*volatile g_clob)();
static volatile int g_sink2[4];
void Flush2D() { g_clob(); g_2dBatchCount = 0; }
extern "C" long __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink2[0] = (int)palette + stage;
    g_clob();
    return 0;
}
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7710: corners=EAX, colour=ECX (both used before the opaque call), three on the stack,
// caller-pop.
#include "core/conv.h"
static volatile int g_poly[6];
void Draw2DPoly(const CVec2 *corners, const CVec4 *colour, const CVec2 *origin, int count,
                const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    g_poly[0] = (int)corners;
    g_poly[1] = (int)colour;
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
extern "C" __declspec(dllexport) void HarnessEntry(int id, int kind, char *p)
{
    // 0xBEA4F: id in ESI, kind from a struct
    g_icon[0] = GetFeIcon(id, *(int *)(p + 0x234));
    g_icon[1] = GetFeIcon(id + 1, 2);
    CVec2 size(1.0f, 2.0f), pivot(0.0f, 0.0f), anchor(3.0f, 4.0f);
    g_spr[0].SetupIcon(&anchor, &pivot, &size, id, kind, &g_col, true);
    // 0xBCDC8
    g_spr[1].SetupVehicleIcon(&anchor, &pivot, &g_col, kind, id, &size, true);
    g_draw(&g_spr[0], p);
}
