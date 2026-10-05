// Harness driver for src/frontend/widgets/C_vt_003AB598.cpp.
#include "frontend/C_vt_003AB598.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "game/raceobj.h"

CRaceObj g_race;
char g_feCameraTarget[16];              // 0x00557990
int g_feScreenPhase;                    // 0x00557A64
float g_fe_557A60;                      // 0x00557A60
void *volatile g_escapeCam[] = { g_feCameraTarget, &g_feScreenPhase, &g_fe_557A60 };
void *volatile g_escapeRace = &g_race;          // the game takes its address
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_special@@3VCLink@@A=_g_specialStorage")

#include "common/xmmparam.h"
#include "common/align.h"
// 0xD5F30: this=ECX, phase=XMM4; holds an 8-aligned frame (realign16).
static void (*volatile g_slideClob)();
static volatile float g_slideSink[2];
static volatile int g_slideThis;
void C_vt_003AB598::SlideBars(float phase)
{
    g_slideThis = g_slideThis << (int)this;     // this=ECX (shift count)
    ALIGN_NEED();
    g_slideSink[0] = phase;
    XmmBusy4();
    g_slideSink[1] = phase;
    g_slideClob();
}
C_vt_003AB598 g_w598;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Slot0(0);
    w->Release();
}
