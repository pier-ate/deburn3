// Stand-in callees and globals for ShowDiscError (0x214B0, src/app/discerror.cpp), shaped for the originals'
// conventions (copied from oneplayerstage.standins.cpp / oneplayerstage.font.cpp / feloadtask.drv.cpp).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "render/graphicsmgr.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "cg1/fenode.h"
#include "frontend/feview.h"
#include "frontend/feicons.h"
#include "audio/musicplayerdata.h"

static void (*volatile g_dsOp)();
static volatile int g_dsSink;
static const void *volatile g_dsPtr;

CGraphicsManager g_graphicsManager;     // 0x004D6170
unsigned int g_2dBatchCount;            // 0x004A1B9C

// 0x34C2E0 D3DDevice_Clear: plain __stdcall (non-LTCG library), ret 0x18.
void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_dsSink = (int)rects + count + flags + color + stencil + (int)z;
    g_dsOp();
}
PIN_FUNC(D3DDevice_Clear);

// 0x3D9E0 CGraphicsManager::StartView: this=ESI, pass=EDI (both arrive directly).
void CGraphicsManager::StartView(int pass)
{
    g_dsOp();
    if (pass == 0) {
        g_dsSink = m_trailPS;
        g_dsOp();
    }
    m_screenBlurPS = m_trailVS;
    g_dsOp();
    g_dsSink = pass + m_screenBlurPS2;
}

void Begin2D() { g_dsOp(); }
void End2D() { g_dsOp(); g_dsSink++; }
void Flush2D() { g_dsOp(); g_2dBatchCount = 0; }
// 0x1C82E0: mode=ESI.
void Set2DMode(int mode)
{
    g_dsOp();
    g_dsSink = mode;
    g_dsOp();
    g_dsSink += mode;
}

// 0x1C1250 DrawFontString: stdcall, ret 0x18.
void __stdcall DrawFontString(CFont *font, const wchar_t *text, float x, float y, float size, const float *colour)
{
    ALIGN_NEED();
    g_dsSink = (int)font + (int)text + (int)x + (int)y + (int)size + (int)colour;
    g_dsOp();
}
PIN_FUNC(DrawFontString);

// 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, result XMM0.
float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// 0x1D9280 (cdecl, one stack argument)
extern "C" RwCamera *RwCameraEndUpdate(RwCamera *camera) { g_dsPtr = camera; g_dsOp(); return (RwCamera *)g_dsPtr; }
PIN_FUNC(RwCameraEndUpdate);

// 0x1D9420 (cdecl)
extern "C" RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags) { g_dsSink = (int)camera + (int)dev + flags; g_dsOp(); return camera; }
PIN_FUNC(RwCameraShowRaster);
