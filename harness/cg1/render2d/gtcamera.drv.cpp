// Harness driver for src/cg1/render2d/gtcamera.cpp.
#include "cg1/gtcamerabehaviour.h"

const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4 g_vecOrigin;

int g_sink;
void CGtCameraBehaviour::Construct() { g_sink = 0; }
void CGtCameraBehaviour::Destruct() { g_sink = 1; }
bool CGtCameraBehaviour::Prepare(void *data) { g_sink = (int)data; return g_sink != 2; }
void CGtCameraBehaviour::Release(void *data) { g_sink = (int)data + 3; }
void CGtCameraBehaviour::Update(CGtCamera *group, float dt) { g_sink = (int)group + *(int *)&dt; }

CGtCamera  g_group;
CGtCameraBehaviour  g_child;
CGtCameraBehaviourDef  g_children[2] = { { &g_child, 0 }, { &g_child, 0 } };
CGtCamera *g_pGroup = &g_group;
bool         g_result;

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    CGtCamera *g = g_pGroup;
    switch (which) {
    case 0: g->Construct(); break;
    case 1: g->Destruct(); break;
    case 2: g_result = g->Prepare(); break;
    case 3: g->Release(); break;
    case 4: g->Update(*(float *)&which); break;
    case 5: g->SetBehaviours(g_children, 2); break;
    }
}
