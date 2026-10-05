// Harness driver for src/frontend/widgets/carstats.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_FEFREE
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "core/maths.h"
#include "common/conv.h"
#include "core/valuedb.h"
#include "audio/sfxplayer.h"
#include "core/matrix.h"
#include "camera/C_vt_003A93BC.h"
#include "cg1/viewcamera.h"
#include "frontend/widgets/widget_standins.h"

CValueDB *g_valueDB;
CFeHeapLayer *g_feHeapLayers;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

CVec4 g_feWhite;
CFeShowCar g_feShowCars[5];
void *volatile g_escape4E8[] = { g_feShowCars, &g_feHeapLayers, &g_feNextLayer, &g_feWidgets };
CSfxPlayer g_sfx;
void *volatile g_escapeSfx = &g_sfx;
char g_feCameraTarget[16];
CVec4 g_fe_406B70;
CViewCamera g_viewCamera;
float g_invViewWidth;
float g_audio4AE1FC;
void *volatile g_escapeView[] = { &g_fe_406B70, &g_viewCamera, &g_invViewWidth, &g_audio4AE1FC };
// 0x1C8A60 CViewCamera::Update (this=EDI, kept), calls out.
void CViewCamera::Update()
{
    for (int i = 0; i < g_feSink[4]; i++) {
        g_feClob();
        g_feSink[5 + i] = (int)m_target;
    }
    m_viewWindow.x = m_invWindow.x;
}
void *volatile g_escapeCam = g_feCameraTarget;
// 0x142160 CSfxPlayer::StopVoice (this=EDI): the real body (src/audio/audio_010.cpp).
void CSfxPlayer::StopVoice()
{
    CSfxVoice *voice = m_voice;
    if (voice) {
        RwSoundStop(voice->sound, 0);
        RwSoundSetCallback(voice->sound, 0);
        voice->active = false;
        voice->level = 0.0f;
        voice->flags &= 1;
        m_voice = 0;
    }
}
extern "C" void RwSoundStop(RwSound *sound, int flags) { g_feSink[0] = flags; g_feClob(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_feSink[1] = (int)cb; g_feClob(); g_feSink[2] = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);

extern "C" int __cdecl _purecall() { return 0; }
// Not decompiled: 0xC0230 (this=EDI), 0xC0960/0xC07E0/0xC1350 (this=ESI, dt on the stack, ret 4).
void C_vt_003AB4E8::Func_C0230()
{
    int v = g_feSink[10];
    g_feClob();
    g_feSink[11] = v + m_layer;
    g_feSink[12] = v + m_active;
    g_feSink[13] = v;
}
void C_vt_003AB4E8::Func_C0960(int dt)
{
    CONV_STACK(dt);
    g_feSink[14] = dt;
    g_feClob();
    g_feSink[15] = m_layer;
    g_feSink[15] = m_active;
}
void C_vt_003A9AEC::Reset() {}
void C_vt_003A9AEC::ClearFlag() {}
void C_vt_003A9AEC::Slot2() {}
void C_vt_003A9AEC::Slot3() {}
void C_vt_003A9AEC::Slot4(float dt) {}
void C_vt_003A9AEC::SetItems(void *, int) {}

static C_vt_003AB4E8 g_w4E8;
static volatile float g_sinkF;
CVec4 g_vecs[4];
CMatrix g_lookM, g_lookOut;
#pragma inline_depth(0)

// 0x126520 and others: LookBasis(dir=EAX, up=ECX, slot=EBX), called from a frame with no vector locals.
static __declspec(noinline) void CallLookBasis() { g_lookOut = LookBasis(g_vecs[0], g_vecs[1]); }

extern "C" __declspec(dllexport) void HarnessEntry(float t, int a, char flag, float len)
{
    g_w4E8.Init();                          // 0x60612: this=ESI
    g_w4E8.SetSelection(((CgsID)a << 32) | flag, a != 0);    // 0x71EDE: eax=this, three pushed
    g_w4E8.SetSlotFlag(flag);                  // 0x71E91
    g_w4E8.StartFlash(len);                // 0xC0A57: push 0.5; mov eax,esi
    g_w4E8.UpdateFlash(*(float *)&a);                  // 0xC1508: push edi; mov eax,esi
    RegisterVehicleValues(&g_w4E8, a);      // 0xC046D: push slot; push this
    g_w4E8.UnregisterValues(a);             // 0xC028B: this pushed, slot in ESI
    g_w4E8.UnregisterValues(a + 1);
    CVec4 va = g_vecs[0], vb = g_vecs[1];
    g_vecs[2] = va -= vb;                   // 0x106E5A
    g_sinkF = AtanDeg(t);
    CallLookBasis();
    g_lookOut = CamLookAt(&g_lookM, &g_vecs[2], &g_vecs[3]);   // 0xC08AD
    CFeWidget *w = &g_w4E8;
    w->Slot0(a);                            // vtable slot 0
    w->Release();                           // 0x71F15: this=ECX                   // 0xC0597
}
