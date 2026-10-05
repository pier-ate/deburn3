// Harness driver for src/frontend/widgets/C_vt_003AB4D0.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_WIDGETMGR
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "game/savegame.h"
#include "frontend/C_vt_003AB5D8.h"
#include "net/fesprites.h"
#include "net/netsession_min.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "game/raceobj.h"
#include "common/align.h"
#include "audio/sfxplayer.h"
#include "camera/screenlayout.h"

SProfileRecord *g_profile;
char       g_feCameraTarget[16];
CVec4      g_feColourFade, g_feColourOn, g_feColourOff;
float      g_feBlendScale;
void *volatile g_drvEscape[] = { &g_feColourFade, &g_feColourOn, &g_feColourOff, &g_feBlendScale,
                                 g_feCameraTarget, &g_profile };
static volatile int g_sink[8];

// 0x158400 GetRegionCourseStatus: cdecl.
int GetRegionCourseStatus(int region, int course, CProfile *profile)
{
    CONV_STACK(region);
    CONV_STACK(course);
    CONV_STACK(profile);
    g_sink[0] = region + course;
    g_sink[1] = (int)profile;
    g_feClob();
    return g_sink[2];
}

// 0x157B40: profile=EBX, region and course on the stack (caller pops).
int GetCourseStatus(CProfile *profile, int region, int course)
{
    CONV_STACK(region);
    CONV_STACK(course);
    int u = g_sink[0], v = g_sink[1];
    g_sink[3] = region + course;
    g_feClob();
    g_sink[4] = (int)profile;
    g_sink[0] = u;
    g_sink[1] = v;
    g_feClob();
    g_sink[5] = (int)profile;
    g_sink[0] = u + v;
    g_sink[1] = u;
    return g_sink[6];
}

// 0xDD250: this on the stack (ret 4).
void C_vt_003AB4D0::Rebuild()
{
    CONV_STACK_THIS();
    g_sink[7] = (int)this;
    g_feClob();
}

void FeDrawFlash(CFeFlashSprite *spr, void *ctx) { g_sink[0] = (int)spr; }   // 0xD77A0
void *volatile g_drvEscape2[] = { (void *)FeDrawFlash };

// --- 0xD9730 Slot0 (in src): its callees and globals ---
static void *volatile g_psink0[4];
void C_vt_003AB4D0::Func_DE220(float t)     // this=ESI, t=XMM0, realigns the stack
{
    CVec4 al; al.x = t;
    g_psink0[0] = &al;
    g_feClob();
    g_sink[3] = (int)this;
    g_feClob();
    g_sink[2] += (int)this;
}
void C_vt_003AB4D0::Func_E1F10(int arg)     // this=EAX, arg on the stack, ret 4, 8-aligned frame
{
    CONV_STACK(arg);
    ALIGN_NEED();
    g_sink[4] = (int)this;
    g_feClob();
    g_sink[5] = arg;
}
void C_vt_003AB4D0::Func_E0440(int arg)     // this=ESI, arg on the stack, ret 4, realigns the stack
{
    CONV_STACK(arg);
    CVec4 al; al.x = (float)arg;
    g_psink0[1] = &al;
    g_sink[2] = (int)this;
    g_feClob();
    g_sink[0] = arg + (int)this;
    g_feClob();
    g_sink[1] += (int)this;
}
CFeLoader g_feLoader;
float g_fe_557A60;
int g_feScreenPhase;
CFeTexDict g_feTexDict;
void *g_fe4A1D58;
void *volatile g_drvEscapeSfx[] = { &g_feLoader, &g_fe_557A60, &g_feScreenPhase, &g_feTexDict, &g_fe4A1D58 };
// 0x154A0: this=EDI (kept), calls out.
void CFeLoader::Func_154A0()
{
    char *p = (char *)g_sink[6];
    g_feClob();
    p[0x60] = pad[0x230];
    g_feClob();
    p[0x61] = pad[0x231];
}
// 0x152E0: this on the stack, ret 4.
void CFeLoader::StopMovie() { CONV_STACK_THIS(); g_feClob(); g_sink[7] = 1; }
// 0x151D0: this=ESI (used twice after the call), returns AL.
bool CFeLoader::StreamReady()
{
    g_feClob();
    g_sink[0] = (int)this;
    g_feClob();
    g_sink[1] += (int)this;
    return g_sink[2] != 0;
}
// 0x1C68C0: mem=EAX, layer=ECX, this on the stack, ret 4.
void CFeTexDict::Free(void *mem, int layer) { CONV_STACK_THIS(); FreeInline(mem, layer); }
void C_vt_003AB4D0::Release() { g_feClob(); }
C_vt_003AB4D0 g_picker;
// The layout table is const data in the game; raw storage keeps LTCG from folding the index (R: 0xE1AF0).
extern "C" short g_layoutPointsStorage[64];
short g_layoutPointsStorage[64] = { 1, 2 };
#pragma comment(linker, "/alternatename:?g_layoutPoints@@3QBUCLayoutPoint@@B=_g_layoutPointsStorage")
void *volatile g_drvEscapeLayout[] = { g_layoutPointsStorage };
// 0xDA910: this=ESI, t on the stack, ret 4; calls out.
void C_vt_003AB4D0::Func_DA910(float t)
{
    CONV_STACK(t);
    g_sink[1] = (int)this;
    g_feClob();
    g_sink[2] += (int)this;
    g_psink0[2] = (void *)(int)t;
}

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
static void *volatile g_psink[4];
static volatile float g_fsink[4];
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink[7] = (int)spr; }
#include "../../../src/net/net_005.cpp"
// 0xD6D20: three stack args (ret 0xC), realigns the stack.
void __stdcall Func_D6D20(void *entry, float alpha, int flag)
{
    CONV_STACK(entry); CONV_STACK(alpha); CONV_STACK(flag);
    CVec4 al; al.x = 1.0f;
    g_psink[1] = &al;
    g_psink[2] = entry;
    g_fsink[0] = alpha;
    g_feClob();
    g_sink[2] = flag;
}
CFeFlashSprite g_flashA, g_flashB;
CFeSpritePair  g_pair;
CVec2 g_v[4];
CVec4 g_c;
float g_f;
void *volatile g_drvEscape3[] = { &g_f };

// The game's callers hold 16-aligned frames (0xDC3E0, 0xDD850, 0xE12D0).
CSfxPlayer g_sfx;
float g_fe4A1D68;
void *volatile g_drvEscapeDD850[] = { &g_sfx, &g_fe4A1D68 };
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sink[6] = channel;
    g_feClob();
    g_sink[7] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
static __declspec(noinline) void CallDD850(float t)
{
    g_picker.Func_DD850(t);
}
static __declspec(noinline) void CallBars(float t)
{
    CVec4 al;
    al.x = t;
    g_psink[3] = &al;
    g_picker.PlaceBar(t);
    g_picker.UpdateBars(t);
}

// 0xE09F0: this on the stack, ret 4. 0xDF960: this=EAX, holds an aligned frame.
void C_vt_003AB4D0::Func_E09F0() { CONV_STACK_THIS(); g_sink[1] = (int)this; g_feClob(); g_sink[2] += (int)this; }
void C_vt_003AB4D0::Func_DF960() { CVec4 al; al.x = 1.0f; g_psink[1] = &al; g_sink[3] = (int)this; g_feClob(); g_sink[4] += (int)this; }
// 0xD6670 / 0xD6980: p=ECX, slot=EDI, u=XMM0 (the second also a flag on the stack, ret 4); both realign the stack.
void FeSlotSlideTo(const CVec2 *p, CPickSlot *slot, float u)
{
    CVec4 al; al.x = u;
    g_psink[1] = &al; g_psink[2] = (void *)p; g_psink[3] = slot;
    g_feClob();
    g_sink[5] += (int)u;
}
void FeSlotSlideFrom(const CVec2 *p, CPickSlot *slot, float u, int flag)
{
    CONV_STACK(flag);
    CVec4 al; al.x = u;
    g_psink[1] = &al; g_psink[2] = (void *)p; g_psink[3] = slot;
    g_feClob();
    g_sink[5] += (int)u + flag;
}
static __declspec(noinline) void CallE0080(float t)
{
    CVec2 al(t, t);
    g_psink[3] = &al;
    g_picker.Func_E0080(t);
}

extern "C" __declspec(dllexport) int HarnessEntry(float t, int i)
{
    int r = 0;
    C_vt_003AB4D0 *p = &g_picker;
    r += p->IndexOfId(i);
    p->RefreshStatus();
    r += p->MovePrev();
    r += p->MoveNext();
    FeSetPairAlpha(&g_pair, t);
    g_flashA.CopyFrom(&g_flashB);
    g_flashA.Init(&g_v[0], &g_v[1], &g_v[2], &g_c, t, i, true, false, true);
    g_flashA.SetPhase(0.0f, t - g_f);
    FeSetPulseRect(&g_flashA, &g_v[1], &g_v[0], t - g_f);
    r += (int)FeBlend(t, i);
    g_picker.PlaceBar(t);
    g_picker.UpdateBars(t);
    g_picker.C_vt_003AB4D0::Slot0(i);
    CallDD850(t);
    p->Func_E1AF0(t);
    p->Init();
    CallE0080(t);
    return r;
}

CNetEventSink *g_netEventSink;
void *volatile g_drvEscape4[] = { &g_netEventSink };

int        g_feNextLayer;
CFeWidget *g_feWidgets;
void *volatile g_drvEscapeInit[] = { &g_feNextLayer, &g_feWidgets };
