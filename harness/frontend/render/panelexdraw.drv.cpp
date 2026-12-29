// Harness driver for src/frontend/render/panelexdraw.cpp (DrawFePanelEx 0xFAE00, a sprite draw callback: cdecl, address taken).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#define OWN_g_feSharedIconTextures            // (b6x) config/inobject_keep.txt
#include "frontend/barsprites.h"
#include "frontend/fetextures.h"
#include "cg1/twod.h"
#include "common/align.h"
#include "frontend/fefade.h"
#include "core/consts/barrier.h"        // the constants of panelexsprite.cpp are start-up values
#include "core/consts/unitscale.h"
#include "render/texrect.h"

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
extern const CVec2 kPanelCorner[2] = { CVec2(32.0f, 32.0f), CVec2(16.0f, 16.0f) };
extern const CTexRect kOpenUVs(CVec2(0.0f, 0.0f), kPanelCorner[0], kPanelCorner[0]);
extern const CTexRect kPanelRect(CVec2(31.0f, 31.0f), CVec2(32.0f, 32.0f), kPanelCorner[0]);
extern const CTexRect kFrameClosedUVs(kPanelCorner[0], CVec2(0.0f, 0.0f), kPanelCorner[0]);
extern const float krPanelLine = krUnitScale * 1.9f;
extern const float krPanelRim = krUnitScale;
struct CTexture *g_feSharedIconTextures[32];
void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;
void *volatile g_escPanelEx[] = { g_2dCorners, g_feSharedIconTextures };

CFeSpriteSetup g_spr[1];
extern "C" __declspec(dllexport) void HarnessEntry(void *ctx)
{
    ALIGN_PROVIDER();
    g_spr[0].draw = DrawFePanelEx;
    g_spr[0].draw(&g_spr[0], ctx);
}
