// Harness driver for src/frontend/widgets/widgets_006.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "frontend/randomunlock.h"

const CgsID g_events[kNumEvents] = { 1 };
const CgsID g_ev0[2] = { 5, 6 };
const CgsID *const g_eventGroups[kNumEventGroups] = { g_ev0, g_ev0, g_ev0, g_ev0, g_ev0, g_ev0, g_ev0 };
const CgsID g_vehicleIds[kNumVehicleIds] = { 2 };
char g_eventUnlocked[kNumEvents];
char g_unlocked[kNumUnlockables];
int  g_feTextureId;

// 0x1582D0 GetEventTrack (cdecl, outside... in LTCG but address-taken: standard).
static volatile CgsID g_trackSink;
CgsID GetEventTrack(CgsID event) { g_trackSink = event; g_feClob(); return g_trackSink; }
PIN_FUNC(GetEventTrack);

CFeFade    g_feFade;
CVec4      g_feColourHighlight;
CFeUVRect  g_feIconUVs[20];
CTexture  *g_feArrowTexture;
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }

#include "frontend/widgets/fe_setimage.h"

void C_vt_003AB5D8::Slot0(int arg) { g_feClob(); }
void C_vt_003AB5D8::Release() { g_feClob(); }
C_vt_003AB5D8 g_scroll;
CFeListPos    g_scrollList;
CVec2         g_v1, g_v2;

extern "C" __declspec(dllexport) int HarnessEntry()
{
    C_vt_003AB4D0 *w = &g_widgetMgr.m_w0070;
    CgsID a = w->CurrentTrack();
    CgsID b = w->SelectedId();
    g_feSink[5] = (int)(a + b);
    CVec2 aligned(1.0f, 2.0f);
    g_feSink[3] = (int)&aligned;
    g_feSink[4] = (int)&g_feTextureId;
    g_scroll.Init(&g_scrollList, &g_v1, &g_v2, 300.0f);
    if (w->IsSelectedLocked())       // 0x7480C: test al,al
        g_feClob();
    return 0;
}
