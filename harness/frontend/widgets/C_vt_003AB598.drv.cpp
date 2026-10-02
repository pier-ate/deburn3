// Harness driver for src/frontend/widgets/C_vt_003AB598.cpp.
#include "frontend/C_vt_003AB598.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "game/raceobj.h"

CRaceObj g_race;
void *volatile g_escapeRace = &g_race;          // the game takes its address
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_special@@3VCLink@@A=_g_specialStorage")

void C_vt_003AB598::Slot0(int arg) {}
C_vt_003AB598 g_w598;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
}
