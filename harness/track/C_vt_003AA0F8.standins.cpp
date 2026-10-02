// Stand-ins: gamedata's own stand-ins plus the tournament's globals.
#include "gamedata.standins.cpp"

CgsID g_tourEvent;
CgsID g_tourTrack;
bool  g_tourPairs;
CgsID g_tourRaceIds[16];
int   g_tourRaceArgs[16];
CLink g_special;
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
