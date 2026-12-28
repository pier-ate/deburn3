// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/playvideo.cpp (m19: CB3PlayVideoPage::Show 0x86F70; Update 0x871D0
// is the real draft body (p559), its callees left unresolved).
#define SS_GLOBALS
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_ALLOC
#define SS_FADE
#include "core/inobject.h"
#include "screen_standins.h"
#include "app/feloader.h"
#include "core/textbank.h"

#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248
static volatile float s_krBackgroundMenuExtentY[1]; extern const float krBackgroundMenuExtentY = s_krBackgroundMenuExtentY[0];
float g_feBackgroundWidth;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feBackgroundWidth
void *volatile g_ac06cEscape[] = { &g_movieNumber, (void *)&krBackgroundMenuExtentY,&g_feFade.m_black, &g_frontEnd };

// 0x1C57C0 CFeCamera::Setup: the real body (render2d/batch2d, MATCH; this=ESI, out=EAX, size=ECX, pivot=EDI,
// anchor/colour on the stack, ret 8). Unresolved, the call took the default all-stack convention (esc209).
void __stdcall FeCameraSetup(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CFeCamera *camera)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const SFeViewport *vp = camera->m_fixed ? 0 : &camera->m_views[camera->m_cur];
    out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width, (float)vp->height);
    *(const CFeCamera **)&out->vehicleId = camera;
    *((unsigned char *)out + 0x34) = 0;
    out->pos = *anchor - *size * *pivot;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawFeCameraSprite;
}

// 0x154A0 CB3FrontEnd::CloseMovie: this=EDI, calls out.
void CB3FrontEnd::CloseMovie()
{
    // A local live across the calls takes ESI, leaving EDI to `this` (languageselect.drv.cpp).
    char *p = (char *)g_ssSink[27];
    g_ssClob();
    p[0x60] = ((char *)this)[0x234];
    g_ssClob();
    p[0x61] = ((char *)this)[0x235];
}
// 0x152E0 CB3FrontEnd::StopMovie: this on the stack.
void CB3FrontEnd::StopMovie()
{
    CONV_STACK_THIS();
    g_ssClob();
    g_ssSink[7] = (int)this;
}
// 0x1C18A0 SetupRect (16-class like the original's `and esp,-16`): size=ECX and pivot=EDX through a pinned
// __fastcall; anchor used twice after the call (ESI).
static void __fastcall SsSinkPair(const CVec2 *a, const CVec2 *b) { g_ssSink[22] = (int)a + (int)b; g_ssClob(); }
PIN_FUNC(SsSinkPair);
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    CONV_STACK_THIS();
    CONV_STACK(colour);
    __declspec(align(16)) float r[4];
    r[0] = g_ssF[5]; r[1] = g_ssF[6]; r[2] = r[3] = 0.0f;
    g_ssPtr = r;
    SsSinkPair(size, pivot);
    g_ssSink[23] = *(const int *)&anchor->x;
    g_ssClob();
    g_ssSink[24] = *(const int *)&anchor->y + (int)colour + (int)this;
}
// 0xB9C30 Start (this=ESI, mode on the stack, ret 4; holds a 16-aligned object) and 0xBA100 Update (this=ESI).
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    __declspec(align(16)) float r[4];
    r[0] = g_ssF[1]; r[1] = g_ssF[2]; r[2] = r[3] = 0.0f;
    g_ssPtr = r;
    g_ssClob();
    m_style = (char)mode;
    g_ssSink[8] = (int)this;
}
void CB3BackgroundComponent::LayPattern()
{
    ALIGN_NEED();                           // EBP frame without `and` in the original: W
    g_ssClob();
    g_ssSink[9] = (int)this;
    g_ssClob();
    g_ssSink[10] = (int)this;
}
// 0xCB5F0: this=EBX, arg on the stack, ret 4.
// Two volatile-loaded values live across the calls take ESI/EDI, leaving EBX to `this` (RULES: EBX stand-in);
// Show then writes EBX for the call, so its own `this` arrives in ECX and is copied (`mov ebx,ecx`).
bool CB3LoadingBarComponent::Prepare(int arg)
{
    CONV_STACK(arg);
    int a = g_ssSink[13], b = g_ssSink[14];
    __declspec(align(16)) float r[4];
    r[0] = g_ssF[3]; r[1] = g_ssF[4]; r[2] = r[3] = 0.0f;
    g_ssPtr = r;
    g_ssClob();
    g_ssSink[11] = (int)this + a;
    g_ssClob();
    g_ssSink[12] = (int)this + arg + b;
    g_ssSink[15] = a + b;
    return true;
}

CB3PlayVideoPage g_noticeScreen;           // keeps the vtable (and Update) alive
CB3PlayVideoPage *volatile g_pNotice = &g_noticeScreen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CB3PlayVideoPage *s = &g_screenMgr.m_playVideo;
    s->Show(g_ssSink[0], g_ssSink[1], g_ssSink[2] != 0, g_ssF[0]);     // 0x67880-style call: this=ECX, text=EAX
    s->Show(0xF90, 1, true, 0.5f);
    g_pNotice->Update();                             // 0x871D0 (virtual slot 0, through the vtable)
}
