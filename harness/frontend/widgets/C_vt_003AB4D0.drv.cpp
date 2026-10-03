// Harness driver for src/frontend/widgets/C_vt_003AB4D0.cpp.
#define FE_WIDGETMGR
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "game/savegame.h"
#include "frontend/C_vt_003AB5D8.h"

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

void C_vt_003AB4D0::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
void C_vt_003AB4D0::Release() { g_feClob(); }
C_vt_003AB4D0 g_picker;
CFeFlashSprite g_flashA, g_flashB;
CFeSpritePair  g_pair;
CVec2 g_v[4];
CVec4 g_c;
float g_f;
void *volatile g_drvEscape3[] = { &g_f };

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
    return r;
}
