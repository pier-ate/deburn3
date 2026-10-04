// Harness driver for src/frontend/widgets/C_vt_003AB5B0.cpp.
#include "frontend/widgets/w3b_feheap.h"
#include "frontend/C_vt_003AB5B0.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#define FE_ALLOC
#include "frontend/widgets/widget_standins.h"
#include "frontend/widgets/fe_setimage.h"

void C_vt_003AB5B0::Slot0(int arg) {}
C_vt_003AB5B0 g_w5B0;
int g_feTextureId;
void *volatile g_escTex[] = { &g_feTextureId };
C2DTexture *g_feIconTextures[256];
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[8] = (int)spr; }

static const float kColours[4][4] = {{1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}};
extern const int kIds[4];
const int kIds[4] = {1, 2, 3, 4};
extern const float kTabA[8], kTabB[8], kTabC[8], kTabD[8], kTabE[8];
const float kTabA[8] = {1, 2, 3, 4, 5, 6, 7, 8};
const float kTabB[8] = {2, 3, 4, 5, 6, 7, 8, 9};
const float kTabC[8] = {3, 4, 5, 6, 7, 8, 9, 10};
const float kTabD[8] = {4, 5, 6, 7, 8, 9, 10, 11};
const float kTabE[8] = {5, 6, 7, 8, 9, 10, 11, 12};

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
    g_w5B0.Setup(&kColours[0][0], 1, kIds, kTabA, kTabB, kTabC, kTabD, kTabE);  // 0x7CC63 (count=EAX, colours=EDX)
}
