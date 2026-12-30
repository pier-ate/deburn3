// Harness driver for src/frontend/screens/loadingscreen.cpp.
extern const float g_k3A69B4 = 0.2f;        // 0x003A69B4 (rdataconst.h)
extern const float g_k3A5600 = 0.8f;        // 0x003A5600 (rdataconst.h)
#define SS_GLOBALS
#define SS_R7B
#define SS_SETTEXT
#define SS_ALLOC
#define SS_FADE
#define SS_SETUPRECT
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include "frontend/scrollbar.h"
#include "core/random.h"

CCarSlots g_carSlots;
// esc329: re-escaped g_frontEndShared.m_loadPictureWait (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_p19Escape[] = { &g_eventState, &g_carSlots, &g_frontEndShared.m_loadPictureWait };

// 0x62EE0: this=EDI, returns al.
bool CCarSlots::UpdateLoadPicture()
{
    ALIGN_NEED();
    volatile int *p = &g_ssSink[g_ssSink[5]];
    g_ssClob();
    p[0] = (int)this;
    g_ssClob();
    p[1] = (int)this;
    return g_ssSink[1] != 0;
}
// ---- 0x77BC0 callees ----
#define g_feRandom IN_OBJECT(g_game, 0x2ae38, CRandom *)  // 0x004D1FD8
float g_feBackgroundWidth;
CFeUVRect g_iconRects[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feBackgroundWidth
// esc329: re-escaped g_frontEndShared.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_p19Escape2[] = { &g_frontEndShared.m_spritePool.m_rootNode, &g_frontEndShared.m_white, &g_iconRects, &g_feRandom, &g_frontEndShared.m_loading };
// 0xBA990 Close: this=EAX.
void CB3BackgroundComponent::Close() { g_ssSink[6] = m_layer; g_ssClob(); }
// 0xB9D10 FadeTo and 0xBA1C0: this=ESI, t on the stack, ret 4.
void CB3BackgroundComponent::FadeTo(float target)
{
    CONV_STACK(target);
    ALIGN_NEED();
    g_ssClob();
    m_fade = target;
    m_fadeTime = target;
}
void CB3BackgroundComponent::FadePatternTo(float t)
{
    CONV_STACK(t);
    ALIGN_NEED();
    g_ssClob();
    g_ssSink[7] = (int)this;
    g_ssF[2] = t + (float)(int)this;
}
// 0xEDDC0: three stack arguments, ret 0xC.
bool __stdcall ShowHintPanel(CB3TipComponent *w, int kind, int textId)
{
    CONV_STACK(w);
    CONV_STACK(kind);
    CONV_STACK(textId);
    ALIGN_NEED();
    g_ssSink[8] = (int)w + kind + textId;
    g_ssClob();
    return true;
}
// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_ssSink[9] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
// 0x2F650: t on the stack, ret 4.
void __stdcall RenderLoadingFrame(float t) { ALIGN_NEED(); CONV_STACK(t); g_ssF[0] = t; g_ssClob(); }
// 0xC2ED0: this on the stack, ret 4.
void CB3ControllerRemovedComponent::Reset() { ALIGN_NEED(); CONV_STACK_THIS(); g_ssSink[3] = 1; g_ssClob(); }
void CB3ControllerRemovedComponent::UpdateFrame(int arg) { g_ssSink[4] = arg; }
void CB3ControllerRemovedComponent::Release() { g_ssClob(); }

// ---- 0x778D0 callees ----
#define g_initialMenuState IN_OBJECT(g_game, 0x2d0b0, CgsID *)  // 0x004D4250
static volatile float s_krBackgroundMenuExtentY[1]; extern const float krBackgroundMenuExtentY = s_krBackgroundMenuExtentY[0];
// esc312: re-escaped g_initialMenuState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_p19Escape3[] = { &g_frontEndShared.m_black, &g_initialMenuState };
// 0xCB5F0: the real body, loadingscreen.cb5f0.cpp.

void CB3LoadingScreenPage::Release() {}
CB3LoadingScreenPage g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Update();
    g_screen.Activate();    // 0x67851 (the screen pointer on the stack)
}
