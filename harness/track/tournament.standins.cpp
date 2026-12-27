// Stand-ins: gamedata's own stand-ins plus the tournament's globals.
#include "gamedata.standins.cpp"

#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
#define g_tourTrack IN_OBJECT(g_eventRequest, 0xe8, CgsID *)  // 0x00463BD8
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64
void CLink::V00() {}
void CLink::V01() { pad004[1] = 1; }
void CLink::V02() { pad004[2] = 2; }
void CLink::V03() { pad004[3] = 3; }
void CLink::V04() { pad004[4] = 4; }
void CLink::V05() { pad004[5] = 5; }
int  CLink::GetLapCount() { return pad004[6]; }

// These globals are address-taken in the game (stores to them make LTCG re-read members
// through unknown pointers; see wave2-game-assets.md, the loadqueue finding).
CgsID *volatile g_tourEventAddr = &g_tourEvent;
CgsID *volatile g_tourTrackAddr = &g_tourTrack;
bool *volatile g_tourPairsAddr = &g_tourPairs;
