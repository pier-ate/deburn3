// Harness driver for src/render/skids.cpp (run with skids.d3d.cpp and skids.rw.cpp).
// Call sites: 0x17F24B Init (mgr in EDX), 0x17F33C Update (EDI), 0x17F7B1 Render (pushed),
// 0x1808B3/0x18090C CSkidTrail::AddPoint (trail in EDI, type in EDX, 4 pushes), 0x44E87 BeginSkids.
#include "render/skids.h"
#include "common/conv.h"

CSkidType g_skidTypes[SKID_NUM_TYPES];
float g_frameTime;
float g_worldTime;
void *volatile g_pinClock[] = { &g_frameTime, &g_worldTime };

struct CEffects
{
    char       pad[0x3A370];
    CSkidMgr   skids;
};
CEffects *g_effectsManager;

struct CWheel
{
    char        pad00[0x10];
    CVec4       pos;            // +0x10
    CVec4       normal;         // +0x20
    char        pad30[0x80 - 0x30];
    CSkidTrail  trail;          // +0x80
};
CWheel *g_wheel;
CMatrix *g_mat;
int g_type;
static void (*volatile g_fp)();

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    CEffects *fx = g_effectsManager;
    if (which == 0) {
        fx->skids.Init();
        g_fp();
    } else if (which == 1) {
        fx->skids.Update();
        g_fp();
    } else if (which == 2) {
        fx->skids.Render();
    } else if (which == 3) {
        CWheel *w = g_wheel;
        w->trail.AddPoint(&fx->skids, g_type, w->pos, w->normal, g_mat);
        w->trail.AddPoint(&fx->skids, 1, w->pos, w->normal, g_mat);
    } else {
        BeginSkids();
    }
}
