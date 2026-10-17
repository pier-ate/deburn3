// Stand-in callees and globals for ShowDiscError (0x214B0, src/app/discerror.cpp), shaped for the originals'
// conventions (copied from worldtime.standins.cpp / worldtime.font.cpp / feloadtask.drv.cpp).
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

int g_language;                         // 0x0045B9BC
CGraphicsManager g_graphicsManager;     // 0x004D6170
int g_gm4D64D8;                         // 0x004D64D8
CFont *g_font;                          // 0x004D6180
CViewCamera *g_currentView;             // 0x004D6520
void *g_currentView2;                   // 0x004D6524
bool g_feClearedFlag;                   // 0x004D6B30
int g_screenWidth;                      // 0x004D652C
int g_safeAreaLeft;                     // 0x004D6B24
int g_safeAreaRight;                    // 0x004D6B20
unsigned int g_2dBatchCount;            // 0x004A1B9C

// 0x34C2E0 D3DDevice_Clear: plain __stdcall (non-LTCG library), ret 0x18.
void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_dsSink = (int)rects + count + flags + color + stencil + (int)z;
    g_dsOp();
}
PIN_FUNC(D3DDevice_Clear);

// 0x3D9E0 CGraphicsManager::RenderWater: this=ESI, pass=EDI (both arrive directly).
void CGraphicsManager::RenderWater(int pass)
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

void HudBeginBatch() { g_dsOp(); }
void HudEndBatch() { g_dsOp(); g_dsSink++; }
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
void RwObjectRelease(int handle) { g_dsPtr = (void *)handle; g_dsOp(); }     // esc230: was FeReleaseHandle
PIN_FUNC(RwObjectRelease);

// 0x1D9420 (cdecl)
void RwCameraSetup(int gm, int a, int b) { g_dsSink = gm + a + b; g_dsOp(); }
PIN_FUNC(RwCameraSetup);
