// Shared stand-ins for the wave-1 game-mode TUs: every CGameMode virtual that the TU under test
// doesn't define, selected by NEED_* macros, plus the globals the rules read.
#include "gamemodes/gamemode.h"

#ifdef NEED_GETQUERYVALUE
void CGameMode::GetQueryValue(int, const CModeQuery *, int *) {}
#endif
#ifdef NEED_SLOT63
bool CGameMode::Slot63() { return false; }
#endif
#ifdef NEED_BOTHKINDZERO
int CGameMode::BothKindZero(const CRacer *, const CRacer *) { return 0; }
#endif
#ifndef HAVE_DRAINBOOST
static int s_drainSink;
void CGameMode::DrainBoost(CRacer *, int, int reason) { s_drainSink = reason; }
#endif
#ifdef NEED_BOTHKINDZERO_B
int CGameModeB::BothKindZero(const CRacer *, const CRacer *) { return 0; }
#endif
