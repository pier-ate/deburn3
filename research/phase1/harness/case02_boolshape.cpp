// Phase 1.4 harness case 2: source shapes for bool-returning methods (0x17390 variants).
// TARGET 0x00017390 ?IsA@CRaceObj@@QAE_NXZ
// TARGET 0x00017390 ?IsB@CRaceObj@@QAE_NXZ
// TARGET 0x00017390 ?IsC@CRaceObj@@QAE_NXZ
// TARGET 0x00017390 ?IsD@CRaceObj@@QAE_NXZ
struct CLink { int x; };
struct CRaceObj {
    char pad0[0x2e1d0];
    CLink *current;
    bool IsA(); bool IsB(); bool IsC(); bool IsD();
};
CLink g_special;
CRaceObj g_race;
extern volatile int g_sink;
volatile int g_sink;

bool CRaceObj::IsA() { if (current && current == &g_special) return true; return false; }
bool CRaceObj::IsB() { if (current != 0) { if (current == &g_special) return true; } return false; }
bool CRaceObj::IsC() { bool r = false; if (current != 0 && current == &g_special) r = true; return r; }
bool CRaceObj::IsD() { return current ? current == &g_special : false; }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    if (g_race.IsA()) g_sink = 1;
    if (g_race.IsB()) g_sink = 2;
    if (g_race.IsC()) g_sink = 3;
    if (g_race.IsD()) g_sink = 4;
}
