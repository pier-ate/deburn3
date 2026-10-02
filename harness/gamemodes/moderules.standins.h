// Shared stand-ins for the game-mode TUs: every CGameMode virtual that the TU under test
// doesn't define, selected by NEED_* / HAVE_* macros, plus the placeholder slots.
#include "gamemodes/gamemode.h"

static int s_modeSink;
void CGameMode::V00() { s_modeSink = 0; }
void CGameMode::V01() { s_modeSink = 1; }
void CGameMode::V02() { s_modeSink = 2; }
void CGameMode::V03() { s_modeSink = 3; }
void CGameMode::V04() { s_modeSink = 4; }
void CGameMode::V05() { s_modeSink = 5; }
void CGameMode::V06() { s_modeSink = 6; }
void CGameMode::V08() { s_modeSink = 8; }
void CGameMode::V09() { s_modeSink = 9; }
void CGameMode::V10() { s_modeSink = 10; }
int  CGameMode::Slot11() { return s_modeSink; }
void CGameMode::V12() { s_modeSink = 12; }
void CGameMode::V14() { s_modeSink = 14; }
void CGameMode::V15() { s_modeSink = 15; }
int  CGameMode::ScoreFlags() { return s_modeSink + 16; }
void CGameMode::V17() { s_modeSink = 17; }
void CGameMode::V19() { s_modeSink = 19; }
void CGameMode::V20() { s_modeSink = 20; }
void CGameMode::V21() { s_modeSink = 21; }
void CGameMode::V22() { s_modeSink = 22; }
void CGameMode::V23() { s_modeSink = 23; }
void CGameMode::V24() { s_modeSink = 24; }
void CGameMode::V25() { s_modeSink = 25; }
void CGameMode::V26() { s_modeSink = 26; }
void CGameMode::V28() { s_modeSink = 28; }
void CGameMode::V29() { s_modeSink = 29; }
void CGameMode::V30() { s_modeSink = 30; }
void CGameMode::V31() { s_modeSink = 31; }
void CGameMode::V32() { s_modeSink = 32; }
void CGameMode::V33() { s_modeSink = 33; }
void CGameMode::V34() { s_modeSink = 34; }
void CGameMode::V35() { s_modeSink = 35; }
void CGameMode::V36() { s_modeSink = 36; }
void CGameMode::V37() { s_modeSink = 37; }
void CGameMode::V38() { s_modeSink = 38; }
void CGameMode::V39() { s_modeSink = 39; }
void CGameMode::V40() { s_modeSink = 40; }
void CGameMode::V41() { s_modeSink = 41; }
void CGameMode::V42() { s_modeSink = 42; }
void CGameMode::V45() { s_modeSink = 45; }
bool CGameMode::CanRestart() { return s_modeSink == 46; }
void CGameMode::V47() { s_modeSink = 47; }
void CGameMode::V48() { s_modeSink = 48; }
void CGameMode::V49() { s_modeSink = 49; }
void CGameMode::V50() { s_modeSink = 50; }
void CGameMode::V51() { s_modeSink = 51; }
void CGameMode::V52() { s_modeSink = 52; }
void CGameMode::V53() { s_modeSink = 53; }
void CGameMode::V54() { s_modeSink = 54; }
void CGameMode::V55() { s_modeSink = 55; }
void CGameMode::V56() { s_modeSink = 56; }
void CGameMode::V58() { s_modeSink = 58; }
void CGameMode::V59() { s_modeSink = 59; }
void CGameMode::V61() { s_modeSink = 61; }
void CGameMode::V62() { s_modeSink = 62; }
void CGameMode::V66() { s_modeSink = 66; }
#ifndef HAVE_ONRACERRESULT
void CGameMode::OnRacerResult(CRacer *, const CRaceResult *) { s_modeSink = 18; }
#endif
void CGameMode::OnQuit() { s_modeSink = 7; }
int  CGameMode::Slot13() { return s_modeSink; }
float CGameMode::GetBoostEarnScale() { return 1.0f; }
#ifndef HAVE_SLOT44
bool CGameMode::Slot44() { return s_modeSink != 0; }
#endif
#ifndef HAVE_RESETFORRACE
void CGameMode::ResetForRace() { s_modeSink = 27; }
#endif
#ifndef HAVE_SLOT60
int  CGameMode::Slot60(int value) { return value + s_modeSink; }
#endif
#ifndef HAVE_RESETFORRACE_C
void CGameModeC::ResetForRace() { s_modeSink = 28; }
#endif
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
