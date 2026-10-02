// Harness driver for src/frontend/widgets/carstats.cpp.
#define FE_FEFREE
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "core/maths.h"
#include "common/conv.h"
#include "core/valuedb.h"
#include "audio/sfxplayer.h"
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
extern "C" void RwSoundStop(RwSound *sound, int flags) { g_feSink[0] = flags; g_feClob(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_feSink[1] = (int)cb; g_feClob(); g_feSink[2] = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);

extern "C" int __cdecl _purecall() { return 0; }
void C_vt_003AB4E8::Slot0(int arg) {}
void C_vt_003A9AEC::Reset() {}
void C_vt_003A9AEC::ClearFlag() {}
void C_vt_003A9AEC::Slot2() {}
void C_vt_003A9AEC::Slot3() {}
void C_vt_003A9AEC::Slot4() {}
void C_vt_003A9AEC::SetItems(void *, int) {}

static C_vt_003AB4E8 g_w4E8;
static volatile float g_sinkF;
CVec4 g_vecs[4];
#pragma inline_depth(0)

extern "C" __declspec(dllexport) void HarnessEntry(float t, int a, char flag, float len)
{
    g_w4E8.Init();                          // 0x60612: this=ESI
    g_w4E8.SetSelection(((CgsID)a << 32) | flag, a != 0);    // 0x71EDE: eax=this, three pushed
    g_w4E8.SetSlotFlag(flag);                  // 0x71E91
    g_w4E8.StartFlash(len);                // 0xC0A57: push 0.5; mov eax,esi
    g_w4E8.UpdateFlash(*(float *)&a);                  // 0xC1508: push edi; mov eax,esi
    g_w4E8.UnregisterValues(a);             // 0xC028B: this pushed, slot in ESI
    g_w4E8.UnregisterValues(a + 1);
    CVec4 va = g_vecs[0], vb = g_vecs[1];
    g_vecs[2] = va -= vb;                   // 0x106E5A
    g_sinkF = AtanDeg(t);
    CFeWidget *w = &g_w4E8;
    w->Release();                           // 0x71F15: this=ECX                   // 0xC0597
}
