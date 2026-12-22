// Harness driver for src/frontend/widgets/C_vt_003AB478.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/C_vt_003AB478.h"
#include "frontend/femisc.h"
#include "core/textbank.h"
#include "common/align.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

int g_fe_4D4244;

// Data read by 0xB8BC0 (the function itself is real source now).
extern const int g_fe395710[8][2] = { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 }, { 9, 10 }, { 11, 12 }, { 13, 14 }, { 15, 16 } };
extern const int g_fe395728[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
extern const int g_carTextIds[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
CVec2 g_fe4065A0[5];
CTextBank *g_textBank;
CFont *g_font;
CVec4 g_feTextColour, g_feTextColour2;
float g_fe_56FCA4;
#include "render/trails.h"
CTrailDef g_trailDefs[7];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FCA4
void *volatile g_trailEsc[] = { g_trailDefs };
C_vt_003AB478 g_w478;

static __declspec(noinline) void CallSetup() { ALIGN_PROVIDER(); g_w478.Setup(g_feSink[0], g_feSink[1]); }

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    g_w478.Init();
    CallSetup();
}
