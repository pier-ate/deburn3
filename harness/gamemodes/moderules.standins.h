// Shared stand-ins for the game-mode TUs: every CGameMode virtual that the TU under test
// doesn't define, selected by NEED_* / HAVE_* macros, plus the placeholder slots.
#include "gamemodes/gamemode.h"

static int s_modeSink;
void CGameMode::V00() { s_modeSink = 0; }
bool CGameMode::V01() { s_modeSink = 1; return true; }
void CGameMode::V02() { s_modeSink = 2; }
void CGameMode::V03() { s_modeSink = 3; }
void CGameMode::V04() { s_modeSink = 4; }
void CGameMode::V05() { s_modeSink = 5; }
void CGameMode::V06() { s_modeSink = 6; }
#ifndef HAVE_BASE_V08
bool CGameMode::V08() { s_modeSink = 8; return s_modeSink != 0; }
#endif
bool CGameMode::V09() { s_modeSink = 9; return false; }
int  CGameMode::V10() { s_modeSink = 10; return 10; }
int  CGameMode::Slot11() { return s_modeSink; }
void CGameMode::V12() { s_modeSink = 12; }
void CGameMode::V14() { s_modeSink = 14; }
void CGameMode::V15() { s_modeSink = 15; }
int  CGameMode::ScoreFlags() { return s_modeSink + 16; }
void CGameMode::V17() { s_modeSink = 17; }
void CGameMode::V19(CCarEntity *) { s_modeSink = 19; }
void CGameMode::V20() { s_modeSink = 20; }
void CGameMode::V21() { s_modeSink = 21; }
void CGameMode::V22() { s_modeSink = 22; }
void CGameMode::V23() { s_modeSink = 23; }
void CGameMode::V24() { s_modeSink = 24; }
void CGameMode::V25() { s_modeSink = 25; }
void CGameMode::V26() { s_modeSink = 26; }
void CGameMode::V28() { s_modeSink = 28; }
void CGameMode::V29() { s_modeSink = 29; }
void CGameMode::V30(CRacer *) { s_modeSink = 30; }
void CGameMode::V31() { s_modeSink = 31; }
void CGameMode::V32(int, int) { s_modeSink = 32; }
#ifndef HAVE_BASE_V33
bool CGameMode::V33(int) { s_modeSink = 33; return false; }
#endif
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
void CGameMode::V49(int, int) { s_modeSink = 49; }
void CGameMode::V50(int, unsigned char) { s_modeSink = 50; }
void CGameMode::V51() { s_modeSink = 51; }
bool CGameMode::V52() { s_modeSink = 52; return false; }
void CGameMode::V53() { s_modeSink = 53; }
void CGameMode::V54() { s_modeSink = 54; }
void CGameMode::V55() { s_modeSink = 55; }
void CGameMode::V56() { s_modeSink = 56; }
void CGameMode::V58() { s_modeSink = 58; }
void CGameMode::V59() { s_modeSink = 59; }
void CGameMode::V61() { s_modeSink = 61; }
int  CGameMode::V62() { s_modeSink = 62; return 62; }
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

// Group C mode 0x3A9280's overrides, for the drivers that don't test them (HAVE_MODEC_<name> skips one).
#ifdef NEED_MODEC
#ifndef HAVE_MODEC_V00
void C_vt_003A9280::V00() { s_modeSink = 100; }
#endif
#ifndef HAVE_MODEC_V01
bool C_vt_003A9280::V01() { s_modeSink = 101; return true; }
#endif
#ifndef HAVE_MODEC_V02
void C_vt_003A9280::V02() { s_modeSink = 102; }
#endif
#ifndef HAVE_MODEC_V04
void C_vt_003A9280::V04() { s_modeSink = 104; }
#endif
#ifndef HAVE_MODEC_V05
void C_vt_003A9280::V05() { s_modeSink = 105; }
#endif
#ifndef HAVE_MODEC_OnQuit
void C_vt_003A9280::OnQuit() { s_modeSink = 107; }
#endif
#ifndef HAVE_MODEC_V32
void C_vt_003A9280::V32(int, int) { s_modeSink = 132; }
#endif
#ifndef HAVE_MODEC_V49
void C_vt_003A9280::V49(int, int) { s_modeSink = 149; }
#endif
#ifndef HAVE_MODEC_V50
void C_vt_003A9280::V50(int, unsigned char) { s_modeSink = 150; }
#endif
#ifndef HAVE_MODEC_V51
void C_vt_003A9280::V51() { s_modeSink = 151; }
#endif
#ifndef HAVE_MODEC_V52
bool C_vt_003A9280::V52() { s_modeSink = 152; return false; }
#endif
#ifndef HAVE_MODEC_ResetState
void CModeCOnline::ResetState() { s_modeSink = 153; }
#endif
#ifndef HAVE_MODEC_Func_29BF0
void CModeCOnline::Func_29BF0() { s_modeSink = 154; }
#endif
#endif

// The overrides the online group C base (CModeCOnline) adds (HAVE_COL_<name> skips one).
#if defined(NEED_MODEC) || defined(NEED_MODE98)
#ifndef HAVE_COL_V19
void CModeCOnline::V19(CCarEntity *) { s_modeSink = 219; }
#endif
#ifndef HAVE_COL_V28
void CModeCOnline::V28() { s_modeSink = 228; }
#endif
#ifndef HAVE_COL_OnRacerResult
void CModeCOnline::OnRacerResult(CRacer *, const CRaceResult *) { s_modeSink = 218; }
#endif
#ifndef HAVE_COL_GetQueryValue
void CModeCOnline::GetQueryValue(int, const CModeQuery *, int *) { s_modeSink = 257; }
#endif
#endif

// Group C mode 0x3A98A0's overrides (HAVE_M98_<name> skips one).
#ifdef NEED_MODE98
#ifndef HAVE_M98_V00
void C_vt_003A98A0::V00() { s_modeSink = 300; }
#endif
#ifndef HAVE_M98_V01
bool C_vt_003A98A0::V01() { s_modeSink = 301; return true; }
#endif
#ifndef HAVE_M98_V02
void C_vt_003A98A0::V02() { s_modeSink = 302; }
#endif
#ifndef HAVE_M98_V05
void C_vt_003A98A0::V05() { s_modeSink = 305; }
#endif
#ifndef HAVE_M98_V09
bool C_vt_003A98A0::V09() { s_modeSink = 309; return false; }
#endif
#ifndef HAVE_M98_V10
int  C_vt_003A98A0::V10() { s_modeSink = 310; return 0; }
#endif
#ifndef HAVE_M98_V33
bool C_vt_003A98A0::V33(int) { s_modeSink = 333; return false; }
#endif
#ifndef HAVE_M98_V49
void C_vt_003A98A0::V49(int, int) { s_modeSink = 349; }
#endif
#ifndef HAVE_M98_V50
void C_vt_003A98A0::V50(int, unsigned char) { s_modeSink = 350; }
#endif
#ifndef HAVE_M98_V51
void C_vt_003A98A0::V51() { s_modeSink = 351; }
#endif
#ifndef HAVE_M98_V03
void C_vt_003A98A0::V03() { s_modeSink = 303; }
#endif
#ifndef HAVE_M98_V04
void C_vt_003A98A0::V04() { s_modeSink = 304; }
#endif
#ifndef HAVE_M98_OnQuit
void C_vt_003A98A0::OnQuit() { s_modeSink = 307; }
#endif
#ifndef HAVE_M98_V32
void C_vt_003A98A0::V32(int, int) { s_modeSink = 332; }
#endif
#ifndef HAVE_M98_V52
bool C_vt_003A98A0::V52() { s_modeSink = 352; return false; }
#endif
#ifndef HAVE_M98_ClearFlags
void C_vt_003A98A0::ClearFlags() { s_modeSink = 399; }
#endif
#endif
