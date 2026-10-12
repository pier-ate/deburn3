// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB578.cpp.
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k3A69C4 = 0.1f;
extern const float g_k395D54 = 140.0f;
extern const float g_k3A2808 = 500.0f;
extern const float g_k3A7F34 = 10.0f;
#include "frontend/widgets/w3b_feheap.h"
#define FE_REAL_FREEROOT
#include "widget_standins.h"
#include "frontend/felobby.h"

CFeLobby       g_feLobby;
CFeLobbyPair   g_feLobbyPairs[8];
int            g_feLobbyBusy;
signed char    g_feLobbyCursor;
float          g_feTune[0x24];
CVec2          g_carCursorPos[2];
float          g_fe_557A60;
int            g_feScreenPhase;
void *volatile g_escape578[] = { &g_feLobby, g_feLobbyPairs, &g_feLobbyBusy, &g_feLobbyCursor,
                                 &g_fe_557A60, &g_feScreenPhase };

C_vt_003AB578 g_w578;

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int slot, float dt)
{
    g_w578.Open(slot != 0);              // p567: keeps the Open draft (0xBEC10) linked
    g_w578.Init();                  // 0x60A76: lea eax,[edi+0x6428]
    w->Release();
    w->Slot0(*(int *)&dt);
    return g_feLobby.SlotIndex(slot);    // 0x71A2C: eax=slot, ecx=0x5560F0
}
