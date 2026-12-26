// Harness driver for src/net/net_004_panelex.cpp (DrawFePanelEx 0xFAE00, a sprite draw callback: cdecl, address taken).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#define OWN_g_feArrowTexture            // (b6x) config/inobject_keep.txt
#include "net/fesprites.h"
#include "frontend/fetextures.h"
#include "cg1/twod.h"
#include "common/align.h"
#include "frontend/fefade.h"

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
CVec2 g_fePanelCorner[2] = { CVec2(32.0f, 32.0f), CVec2(16.0f, 16.0f) };
CVec2 g_fePanelUvOpen[2], g_fePanelUvFill[2], g_fePanelUvClosed[2];
float g_fePanelLineW = 1.9f;
float g_fePanelEdge = 1.0f;
struct CTexture *g_feArrowTexture[32];
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
void *volatile g_escPanelEx[] = { g_2dCorners, g_feArrowTexture };

CFeSpriteSetup g_spr[1];
extern "C" __declspec(dllexport) void HarnessEntry(void *ctx)
{
    ALIGN_PROVIDER();
    g_spr[0].draw = DrawFePanelEx;
    g_spr[0].draw(&g_spr[0], ctx);
}
