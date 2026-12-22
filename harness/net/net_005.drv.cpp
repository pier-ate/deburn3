// Harness driver for src/net/net_005.cpp (shaped like render_010's driver).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

CVec4 g_feWhite;
float g_barHeight;
static volatile int g_sink;
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink = (int)spr - (int)ctx; }

// 2D library stand-ins (other TU).
C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
struct CTexture *g_feArrowTexture[32];
float g_feBarUV[12];
static void (*volatile g_clob)();
static volatile int g_poly[6];
void Flush2D() { g_clob(); g_2dBatchCount = 0; }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dTexture
void *volatile g_escBar[] = { g_2dCorners, g_feBarUV, g_feArrowTexture };
// 0x1C7960: pts=EAX, four stack arguments, caller-pop.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs); CONV_STACK(colours);
    ALIGN_NEED();
    g_poly[0] = (int)pts;
    g_clob();
    g_poly[1] = (int)origin;
    g_poly[2] = count;
    g_poly[3] = (int)uvs;
    g_poly[4] = (int)colours;
}
// 0xFB900 DrawFeBar is real source now (p554); its data:
C2DTexture *g_feBarTexture;             // 0x00464654
float g_barTipWidth = 12.5f;            // 0x00409880
float g_feBarUv[11];                    // 0x0057284C
// esc284: g_barTipWidth/g_barHeight are never written or address-taken in the game, but without the escape
// 0xFB810 loses its MATCH (7: the g_barHeight load is scheduled after `mov eax,[ebp+8]`, the game loads it first).
void *volatile g_escBar2[] = { &g_feBarTexture, &g_barTipWidth, g_feBarUv, &g_barHeight };

CFeSpriteSetup g_spr[2];
CVec4 g_colour;
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t)
{
    CVec2 size(x, y), pivot(0.0f, 0.0f), anchor(t, x);
    g_spr[0].SetupBar(&anchor, &pivot, x + 1.0f, t, x - t, &g_colour);
    CVec2 pivot2(0.5f, t), anchor2(x, 0.5f);
    g_spr[1].SetupBar(&anchor2, &pivot2, y * 2.0f, y, t, &g_colour);
}
extern "C" __declspec(dllexport) void HarnessEntry2(void *ctx)
{
    ALIGN_TAKE(g_alignTaken = (void *)&DrawFeBar);
    g_spr[0].draw(&g_spr[0], ctx);
}
