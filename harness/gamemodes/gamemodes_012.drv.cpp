// Harness driver for src/gamemodes/gamemodes_012.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_RESETFORRACE_C
#include "gamemodes/moderules.standins.h"
extern const float g_k3A7964 = 30.0f;   // 0x003A7964 (rdataconst.h)

CRaceState g_raceState;                 // 0x0073A184
void *volatile harness_escape[] = { &g_raceState };

// The base reset (0x241E0) is a real function with stores, so the tail call stays a call.
int g_resetSink;
bool C_vt_003A9280::Slot63() { return false; }
bool C_vt_003A98A0::Slot63() { return false; }

C_vt_003A9280 g_modeC;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3GameMode *mode)
{
    mode->ResetForRace();
    g_sink++;
}
