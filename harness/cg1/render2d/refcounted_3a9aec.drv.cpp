// Harness driver for src/cg1/render2d/refcounted_3a9aec.cpp.
#include "cg1/groupchild.h"

const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4 g_vecOrigin;

int g_sink;
void IGroupChild::Slot0() { g_sink = 0; }
void IGroupChild::Slot1() { g_sink = 1; }
bool IGroupChild::Start(void *data) { g_sink = (int)data; return g_sink != 2; }
void IGroupChild::Stop(void *data) { g_sink = (int)data + 3; }
void IGroupChild::Notify(CChildGroup *group, float dt) { g_sink = (int)group + *(int *)&dt; }

CChildGroup  g_group;
IGroupChild  g_child;
SGroupChild  g_children[2] = { { &g_child, 0 }, { &g_child, 0 } };
CChildGroup *g_pGroup = &g_group;
bool         g_result;

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    CChildGroup *g = g_pGroup;
    switch (which) {
    case 0: g->Init(); break;
    case 1: g->Deactivate(); break;
    case 2: g_result = g->Activate(); break;
    case 3: g->Stop(); break;
    case 4: g->Notify(*(float *)&which); break;
    case 5: g->SetChildren(g_children, 2); break;
    }
}
