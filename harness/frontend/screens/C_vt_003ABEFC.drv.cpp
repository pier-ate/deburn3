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

bool CInput::MenuAccept(char player) { return pads[0].index != 0 || player; }
bool CInput::ButtonAPressed(bool edge, char player) { return pads[1].index != player && edge; }
bool CB3FrontEnd::LoadMovie() { pad[0] = 1; return pad[1] != 0; }
bool CB3FrontEnd::StreamReady() { return pad[2] != 0; }
void CB3FrontEnd::Func_154A0() { pad[3] = 0; }
void CB3FrontEnd::StopMovie() { pad[4] = 0; }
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
void CSfxPlayer::Func_141440() { g_sink[3] = 0; }
void CB3BackgroundComponent::Close() { m_active = false; m_handle = 0; }
void CB3BackgroundComponent::FadeTo(float target) { m_fade = target; }
void CB3BackgroundComponent::Start(int mode) { m_style = (char)mode; }
void CB3BackgroundComponent::Update() { m_fade += m_fadeTime; }
bool C_vt_003AB518::IsDone() { return m_data[0] != 0; }

void C_vt_003ABEFC::Slot1() {}       // 0x20CD0, the shared empty function

C_vt_003ABEFC g_movieScreen;

// Reached through the vtable (slot 0).
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_movieScreen;
    s->Slot0();
}
