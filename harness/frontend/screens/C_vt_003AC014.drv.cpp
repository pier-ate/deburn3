// Harness driver for src/frontend/screens/C_vt_003AC014.cpp.
extern const float g_k3A69B4 = 0.2f;        // 0x003A69B4 (rdataconst.h)
extern const float g_k3A5600 = 0.8f;        // 0x003A5600 (rdataconst.h)
#define SS_GLOBALS
#define SS_R7B
#define SS_SETTEXT
#define SS_ALLOC
#define SS_FADE
#define SS_SETUPRECT
#include "screen_standins.h"
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/random.h"

bool g_feFlag_55927C;
int g_fe_463AF0;
CCarSlots g_carSlots;
// esc329: re-escaped g_feFlag_55927C (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_p19Escape[] = { &g_fe_463AF0, &g_carSlots, &g_feFlag_55927C };

// 0x62EE0: this=EDI, returns al.
bool CCarSlots::Func_62EE0()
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
CRandom g_feRandom;
float g_fe_56FD58;
char g_feCameraTarget[16];
CFeUVRect g_feIconUVs[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FD58
// esc329: re-escaped g_feFlag_55927D (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_p19Escape2[] = { &g_feTexDict.m_textureId, &g_feCameraTarget, &g_feIconUVs, &g_feRandom, &g_feFlag_55927D };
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
void CB3BackgroundComponent::Func_BA1C0(float t)
{
    CONV_STACK(t);
    ALIGN_NEED();
    g_ssClob();
    g_ssSink[7] = (int)this;
    g_ssF[2] = t + (float)(int)this;
}
// 0xEDDC0: three stack arguments, ret 0xC.
bool __stdcall Func_EDDC0(C_vt_003AB548 *w, int kind, int textId)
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
void C_vt_003AB4B8::Reset() { ALIGN_NEED(); CONV_STACK_THIS(); g_ssSink[3] = 1; g_ssClob(); }
void C_vt_003AB4B8::Slot0(int arg) { g_ssSink[4] = arg; }
void C_vt_003AB4B8::Release() { g_ssClob(); }

// ---- 0x778D0 callees ----
CgsID g_raceMusicId;
float g_fe_56FDE8;
CVec4 g_feListColour;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FDE8
// esc312: re-escaped g_raceMusicId (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_p19Escape3[] = { &g_feListColour, &g_raceMusicId };
// 0xCB5F0: this=EBX, arg on the stack, ret 4.
bool C_vt_003AB5C0::Func_CB5F0(int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    g_ssClob();
    g_ssSink[10] = (int)this;
    g_ssClob();
    g_ssSink[11] = (int)this + arg;
    return true;
}

void C_vt_003AC014::Slot1() {}
C_vt_003AC014 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    g_screen.Activate();    // 0x67851 (the screen pointer on the stack)
}
