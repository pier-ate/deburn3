// Harness driver for src/net/net_001.cpp (shaped like net_004's driver).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

CVec4 g_feWhite;
static volatile int g_sink;
static void (*volatile g_clob)();
static volatile int g_poly[6];
CFeSpriteSetup g_spr[2];

// 2D library stand-ins (other TU).
C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
C2DTexture  *g_promptIconTex[8];
CVec2 g_meterUV0[4] = { CVec2(0.1875f, 0.734375f), CVec2(0.1875f, 0.5f), CVec2(0.1875f, 0.296875f), CVec2(0.1875f, 0.0625f) };
CVec2 g_meterUV1[4] = { CVec2(0.8125f, 0.90625f), CVec2(0.8125f, 0.671875f), CVec2(0.8125f, 0.46875f), CVec2(0.8125f, 0.234375f) };
void Flush2D() { g_clob(); g_2dBatchCount = 0; }
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;   // address taken: __stdcall
// 0x1C7430: corners=EAX, colour=ECX (both used before the opaque call), three on the stack, caller-pop.
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count,
                 const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_poly[0] = (int)corners;
    g_rectsColourShift <<= (int)colour;
    g_clob();
    g_poly[2] = (int)origin;
    g_poly[3] = count;
    g_poly[4] = (int)uvs;
}

void DrawFeMeter(CFeSpriteDef *spr, void *ctx);
// esc10: the game's caller (0xD2D50) is aligned, but SetupMeter takes d directly in EBX with three stack words. An
// aligned (AE) call into a W callee makes LTCG re-home a register parameter on the stack for parity (R7a/R7d), so
// HarnessEntry calls SetupMeter from an unaligned context (no ALIGN_PROVIDER, no CVec2 locals) and gives
// DrawFeMeter its aligned entry through ALIGN_TAKE instead (R7c).
CVec2 g_meterArgs[4];
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t, void *ctx)
{
    g_spr[0].SetupMeter(&g_meterArgs[0], &g_meterArgs[1], (int)t, (int)x, (int)y, 3);
    g_spr[1].SetupMeter(&g_meterArgs[2], &g_meterArgs[3], (int)x, (int)y, (int)t, (int)y);
    ALIGN_TAKE(g_alignTaken = (void *)&DrawFeMeter);
    g_spr[0].draw(&g_spr[0], ctx);
}
