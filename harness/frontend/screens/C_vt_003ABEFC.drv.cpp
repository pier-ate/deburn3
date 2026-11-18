// Harness driver for src/frontend/screens/C_vt_003ABEFC.cpp. Stand-in bodies are minimal:
// their LTCG conventions do not match the game's yet (see docs/research/pilot-frontend.md).
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "common/conv.h"

extern "C" char g_screenMgrStorage[0xDD70];
extern "C" char g_widgetMgrStorage[0x7640];
char g_screenMgrStorage[0xDD70];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CFeFade    g_feFade;
void      *g_feCurrentScreen;
float      g_feScreenTimer;
int        g_feScreenPhase;
bool       g_feFlag_55927D;
bool       g_feFlag_55927F;
CB3Game   g_game;                      // 0x004A71A0 (input at +0x706C)
CB3FrontEnd  g_frontEnd;
CFeCamera  g_feCamera;
CFeTexDict g_feTexDict;
char       g_feCameraTarget[0x40];
float      g_fe_56FD58;
float      g_fe_557A60;
int        g_fe_557A68;
int        g_fe_557A6C;
bool       g_fe_4D4239;
CSfxPlayer g_sfx;
int        g_sink[8];

static void (*volatile g_efOp)();
// esc355 (standinaudit DIFF rows): MenuAccept this=ESI, player=EAX (passed on to 0x17BB0); LoadMovie this on
// the stack, ret 4; StreamReady this=ESI.
bool CInput::MenuAccept(char player) { g_sink[0] = player; g_efOp(); g_sink[1] = (int)this; return pads[0].index != 0; }
// esc431: 0x179D0 player=AL, edge=BL, this=ESI, calls out (gamemodes_007.v02 / C_vt_003ABF14's SAME form; was a
// leaf with player=EAX, edge=ECX, ret 4).
static volatile int g_btnSink[2];
bool CInput::ButtonAPressed(bool edge, char player)
{
    g_btnSink[0] = player;
    g_efOp();
    g_btnSink[1] = (int)edge + *(int *)this;
    m_b38 = (char)edge;
    return g_btnSink[1] != 0;
}
bool CB3FrontEnd::LoadMovie() { CONV_STACK_THIS(); g_efOp(); pad[0] = 1; return pad[1] != 0; }
bool CB3FrontEnd::StreamReady() { g_efOp(); g_sink[2] = (int)this; return pad[2] != 0; }
// esc355: game this=EDI; this form gives ESI (was EAX; a pointer+counter loop form also ESI, same score).
// esc431: flow_003.stepb's esc77 form (SAME there): a callee-saved local loaded first takes ESI, `this` keeps EDI.
static volatile int g_154Sink[4];
#ifdef ABEFC_OLD_154A0
void CB3FrontEnd::Func_154A0() { g_efOp(); for (int i = g_sink[6]; i; i--) g_efOp(); pad[3] = 0; g_sink[7] = (int)this; }
#else
void CB3FrontEnd::Func_154A0()
{
    int v = g_154Sink[0];
    g_efOp();
    g_154Sink[1] = (int)this;
    g_154Sink[0] = v;
    g_efOp();
    g_154Sink[2] = (int)this;
    g_154Sink[3] = v;
}
#endif
// esc366: 0x152E0 takes this on the stack (ret 4) and calls out (0x1A1 bytes): LoadMovie's form (was this=EAX, leaf)
void CB3FrontEnd::StopMovie() { CONV_STACK_THIS(); g_efOp(); pad[4] = 0; }
void DrawFeCameraSprite(CFeSpriteDef *spr, void *ctx) { g_sink[1] = (int)spr + (int)ctx; }
// 0x1C57C0: the real body (render2d_006, MATCH; this=ESI, out=EAX, size=ECX, pivot=EDI, anchor/colour on the
// stack, ret 8). A sink body gave regs[eax ecx] + 3 stack args (esc209 standinaudit).
void __stdcall FeCameraSetup(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CFeCamera *camera)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const SFeViewport *vp = camera->m_fixed ? 0 : &camera->m_views[camera->m_cur];
    out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width, (float)vp->height);
    *(const CFeCamera **)&out->m_30 = camera;
    *((unsigned char *)out + 0x34) = 0;
    out->pos = *anchor - *size * *pivot;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawFeCameraSprite;
}
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4), a leaf.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeBlock *b = m_layers[layer].blocks.heap->freeList;
    ((int *)b)[0x38 / 4] = parent;
    return (CFeSpriteDef *)(b + 1);
}
void CSfxPlayer::Func_141440() { g_sink[3] = (int)this; g_efOp(); }   // esc355: this=EAX (was unused)
// w25d: 0xBA990 reads m_layer (+8) and writes +0x65..+0x67, never m_active: an opaque body keeps the caller's
// `m_active = false` before it (the old `m_active = false; m_handle = 0` stand-in made it a dead store).
void CB3BackgroundComponent::Close() { g_sink[7] = m_layer; g_efOp(); }
// esc355: 0xB9D10 this=ESI, target on the stack, ret 4 (the plain store made it EAX + XMM0).
static void (*volatile g_fadeOp)();
void CB3BackgroundComponent::FadeTo(float target) { CONV_STACK(target); g_fadeOp(); m_fade = target; m_fadeTime = target; }
// esc355: Start / Update this=ESI (Start: mode on the stack, ret 4).
void CB3BackgroundComponent::Start(int mode) { CONV_STACK(mode); g_fadeOp(); m_style = (char)mode; g_sink[4] = (int)this; }
void CB3BackgroundComponent::Update() { g_fadeOp(); m_fade += m_fadeTime; }
bool C_vt_003AB518::IsDone() { g_sink[5] = (int)this; g_efOp(); return g_sink[6] != 0; }   // esc355: this=EAX (was ECX)

void C_vt_003ABEFC::Slot1() {}       // 0x20CD0, the shared empty function

C_vt_003ABEFC g_movieScreen;

// Reached through the vtable (slot 0).
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_movieScreen;
    s->Slot0();
}
