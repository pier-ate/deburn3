// Harness driver for src/frontend/render/render_003.cpp (0xF29B0 DrawFeMenuText, a draw callback
// installed through SetupFontText: no direct callers). Shaped like render_007's driver.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "common/align.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "core/conv.h"

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
CVec2        g_2dCorners[508];
CVec2        g_2dUVs[508];
CVec4        g_feMenuPulseColour;       // 0x00572470

static void (*volatile g_clob)();
static volatile int g_sink2[8];
void Flush2D() { g_clob(); g_2dBatchCount = 0; }
// esc429: d3d8ltcg's SetPalette took stage in EAX here (`xor eax,eax` vs the game's `push 0`);
// taking its address keeps it __stdcall, as in render_007's driver.
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
// 0x1C6AF0 Set2DTextureOutOfLine: tex=ESI (kept across the call).
void Set2DTextureOutOfLine(C2DTexture *tex) { g_clob(); g_sink2[0] = (int)tex; g_sink2[1] = (int)tex; }
// 0x1C1CB0 FeTextRectsA: spr=EAX, ctx on the stack (caller-pop).
int FeTextRectsA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    CONV_STACK(ctx);
    g_sink2[2] = (int)spr;
    g_clob();
    g_sink2[3] = (int)ctx;
    return g_sink2[4];
}
// 0x1C7710 in the game's order (esc99/esc100): corners=EAX (stored first), colour=ECX (pinned by a
// shift count), three on the stack, caller-pop.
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

void DrawFeMenuText(CFeSpriteDef *spr, void *ctxp);
CFeSpriteDef g_spr;
typedef void (*PFN_Draw)(CFeSpriteDef *, void *);
PFN_Draw volatile g_draw = &DrawFeMenuText;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feMenuPulseColour
void *volatile g_escape003[] = { g_2dCorners, g_2dUVs };
extern "C" __declspec(dllexport) void HarnessEntry(char *p)
{
    ALIGN_TAKE(g_alignTaken = (void *)&DrawFeMenuText);
    g_draw(&g_spr, p);
}
