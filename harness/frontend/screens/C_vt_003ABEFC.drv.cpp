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
CRaceObj   g_race;                      // 0x004A71A0 (input at +0x706C)
CFeLoader  g_feLoader;
CFeCamera  g_feCamera;
CFeTexDict g_feTexDict;
CFeHeapLayer *g_feHeapLayers;
int        g_feTextureId;
char       g_feCameraTarget[0x40];
float      g_fe_56FD58;
float      g_fe_557A60;
int        g_fe_557A68;
int        g_fe_557A6C;
bool       g_fe_4D4239;
CSfxPlayer g_sfx;
int        g_sink[8];

bool CInput::MenuAccept(char player) { return pads[0].index != 0 || player; }
bool CInput::ButtonAPressed(char player, bool edge) { return pads[1].index != player && edge; }
bool CFeLoader::LoadMovie() { pad[0] = 1; return pad[1] != 0; }
bool CFeLoader::StreamReady() { return pad[2] != 0; }
void CFeLoader::Func_154A0() { pad[3] = 0; }
void CFeLoader::StopMovie() { pad[4] = 0; }
void CFeCamera::Setup(CFeSpriteDef *out, const CVec2 *size, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot)
{
    g_sink[0] = (int)out + (int)size + (int)pivot + (int)anchor + (int)colour;
}
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4), a leaf.
CFeSpriteDef *CFeTexDict::Alloc(int layer, int parent)
{
    CONV_STACK(parent);
    CFeBlock *b = m_layers[layer].blocks.heap->freeList;
    ((int *)b)[0x38 / 4] = parent;
    return (CFeSpriteDef *)(b + 1);
}
void CSfxPlayer::Func_141440() { g_sink[3] = 0; }
void C_vt_003AB4F0::Close() { m_active = false; m_handle = 0; }
void C_vt_003AB4F0::FadeTo(float target) { m_fade = target; }
void C_vt_003AB4F0::Start(int mode) { m_style = (char)mode; }
void C_vt_003AB4F0::Update() { m_fade += m_fadeTime; }
bool C_vt_003AB518::IsDone() { return m_data[0] != 0; }

void C_vt_003ABEFC::Slot1() {}       // 0x20CD0, the shared empty function

C_vt_003ABEFC g_movieScreen;

// Reached through the vtable (slot 0).
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_movieScreen;
    s->Slot0();
}
