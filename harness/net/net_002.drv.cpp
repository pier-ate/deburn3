// Harness driver for src/net/net_002.cpp (shaped like render_010's driver).
#include "net/fesprites.h"
#include "frontend/feview.h"
#include "core/conv.h"
#include "common/pin.h"

CVec4 g_feWhite;
float g_barHeight;
static volatile int g_sink;
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr - (int)ctx; }
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr ^ (int)ctx; }

CFeSpriteSetup g_spr[2];
CVec4 g_colour;
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t)
{
    CVec2 size(x, y), pivot(0.0f, 0.0f), anchor(t, x);
    g_spr[0].SetupPanel(&anchor, &pivot, &size);
    CVec2 size2(y, y), pivot2(0.5f, t), anchor2(x, 0.5f);
    g_spr[1].SetupPanel(&anchor2, &pivot2, &size2);
}

// Stand-ins for the 2D library and the 3D passes the view end calls.
static void (*volatile g_clob)();
static volatile int g_sink2;
CFeView       *g_feView;
CFeViewRecord *g_feViewRecord;
bool           g_feViewPasses;
unsigned int   g_feViewHeader[2];
CRaceObj       g_race;
CLink          g_special;
CGraphicsManager g_graphicsManager;
C2DTexture    *g_2dTexture;
unsigned int   g_2dBatchCount;
C2DTexture    *g_2dBoundTexture;
void CLink::V00() {}
void CLink::V01() {}
void CLink::V02() {}
void CLink::V03() {}
void CLink::V04() {}
void CLink::V05() {}
int  CLink::GetLapCount() { return 0; }
void Flush2D() { g_clob(); g_2dBatchCount = 0; }
void Finish2D() { g_clob(); }
// 0x41480: record in EBX (used twice after the opaque call, so it arrives in a callee-saved register)
void FeViewPassA(CFeViewRecord *rec) { g_clob(); g_sink2 = (int)rec; g_sink2 += rec->m_2C; }
// 0x41EC0: record in ESI
void FeViewPassB(CFeViewRecord *rec) { g_clob(); g_sink2 = (int)rec; g_clob(); g_sink2 += rec->m_2C; }
void FeReleaseHandle(void *handle) { g_sink2 = (int)handle; g_clob(); }
PIN_FUNC(FeReleaseHandle);
void Present2D() { g_clob(); g_sink2 = 1; }
void CGraphicsManager::RenderWater(int pass) { g_clob(); g_sink2 = pass + (int)this; }
extern "C" long __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink2 = (int)palette + stage;
    g_clob();
    return 0;
}
PIN_FUNC(D3DDevice_SetPalette);

extern "C" __declspec(dllexport) void HarnessEndView(int a, const CFeBounds *b)
{
    FeEndView(a, b);
}
