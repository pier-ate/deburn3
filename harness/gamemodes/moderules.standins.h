// Shared stand-ins for the game-mode TUs: every CB3StageLogic virtual that the TU under test
// doesn't define, selected by NEED_* / HAVE_* macros, plus the placeholder slots.
#include "gamemodes/gamemode.h"
#include "gamemodes/offlinemodes.h"

static int s_modeSink;
void CB3StageLogic::V00() { s_modeSink = 0; }
bool CB3StageLogic::V01() { s_modeSink = 1; return true; }
void CB3StageLogic::V02() { s_modeSink = 2; }
void CB3StageLogic::V03() { s_modeSink = 3; }
void CB3StageLogic::V04() { s_modeSink = 4; }
void CB3StageLogic::V05() { s_modeSink = 5; }
void CB3StageLogic::V06() { s_modeSink = 6; }
#ifndef HAVE_BASE_V08
bool CB3StageLogic::V08() { s_modeSink = 8; return s_modeSink != 0; }
#endif
bool CB3StageLogic::V09() { s_modeSink = 9; return false; }
int  CB3StageLogic::V10() { s_modeSink = 10; return 10; }
int  CB3StageLogic::Slot11() { return s_modeSink; }
int  CB3StageLogic::V12() { return s_modeSink + 12; }
#ifndef HAVE_GM007_SLOTS
int  CB3StageLogic::V14() { return s_modeSink + 14; }
#endif
#ifndef HAVE_GAMEOBJ_SLOTS
int  CB3StageLogic::V15() { return s_modeSink + 15; }
int  CB3StageLogic::ScoreFlags() { return s_modeSink + 16; }
#endif
const unsigned short *CB3StageLogic::V17() { s_modeSink = 17; return 0; }
#ifndef HAVE_COL_V19
void CB3StageLogic::V19(CCarEntity *) { s_modeSink = 19; }
#endif
void CB3StageLogic::V20(CCarEntity *) { s_modeSink = 20; }
#ifndef HAVE_GM007_SLOTS
void CB3StageLogic::V21(CRacer *, int) { s_modeSink = 21; }
void CB3StageLogic::V22(int) { s_modeSink = 22; }
#endif
void CB3StageLogic::V23(CRacer *, CRacer *) { s_modeSink = 23; }
void CB3StageLogic::V24(int) { s_modeSink = 24; }
bool CB3StageLogic::V25(int, CCarEntity *, CCarEntity *, int) { s_modeSink = 25; return false; }
void CB3StageLogic::V26(CRacer *) { s_modeSink = 26; }
void CB3StageLogic::V28() { s_modeSink = 28; }
void CB3StageLogic::V29(CRacer *) { s_modeSink = 29; }
void CB3StageLogic::V30(CRacer *) { s_modeSink = 30; }
#ifndef HAVE_GM007_SLOTS
void CB3StageLogic::V31(CRacer *, int) { s_modeSink = 31; }
#endif
void CB3StageLogic::V32(int, int) { s_modeSink = 32; }
#ifndef HAVE_BASE_V33
bool CB3StageLogic::V33(int) { s_modeSink = 33; return false; }
#endif
bool CB3StageLogic::V34() { return s_modeSink == 34; }
bool CB3StageLogic::V35() { return s_modeSink == 35; }
int  CB3StageLogic::V36() { return s_modeSink + 36; }
#ifndef HAVE_GAMEOBJ_SLOTS
int  CB3StageLogic::V37() { return s_modeSink + 37; }
#endif
bool CB3StageLogic::V38() { return s_modeSink == 38; }
bool CB3StageLogic::V39() { return s_modeSink == 39; }
bool CB3StageLogic::V40() { return s_modeSink == 40; }
bool CB3StageLogic::V41() { return s_modeSink == 41; }
bool CB3StageLogic::V42() { return s_modeSink == 42; }
bool CB3StageLogic::V45() { return s_modeSink == 45; }
bool CB3StageLogic::CanRestart() { return s_modeSink == 46; }
bool CB3StageLogic::V47() { return s_modeSink == 47; }
bool CB3StageLogic::V48() { return s_modeSink == 48; }
void CB3StageLogic::V49(int, int) { s_modeSink = 49; }
void CB3StageLogic::V50(int, unsigned char) { s_modeSink = 50; }
void CB3StageLogic::V51() { s_modeSink = 51; }
bool CB3StageLogic::V52() { s_modeSink = 52; return false; }
bool CB3StageLogic::V53() { return s_modeSink == 53; }
void CB3StageLogic::V54() { s_modeSink = 54; }
void CB3StageLogic::V55() { s_modeSink = 55; }
#ifndef HAVE_GM007_SLOTS
unsigned char CB3StageLogic::SlotActive(int i) { return (unsigned char)(s_modeSink + i); }
#endif
int  CB3StageLogic::V58() { return s_modeSink + 58; }
void CB3StageLogic::V59(int value) { s_modeSink = value; }
bool CB3StageLogic::V61() { return s_modeSink == 61; }
int  CB3StageLogic::V62() { s_modeSink = 62; return 62; }
#ifndef HAVE_ONRACERRESULT
void CB3StageLogic::OnRacerResult(CRacer *, const CRaceResult *) { s_modeSink = 18; }
#endif
void CB3StageLogic::OnQuit() { s_modeSink = 7; }
int  CB3StageLogic::Slot13() { return s_modeSink; }
#ifndef HAVE_GAMEOBJ_SLOTS
float CB3StageLogic::GetBoostEarnScale() { return 1.0f; }
#endif
#ifndef HAVE_SLOT44
bool CB3StageLogic::Slot44() { return s_modeSink != 0; }
#endif
#ifndef HAVE_RESETFORRACE
void CB3StageLogic::ResetForRace() { s_modeSink = 27; }
#endif
#ifndef HAVE_SLOT60
int  CB3StageLogic::Slot60(int value) { return value + s_modeSink; }
#endif
#ifndef HAVE_RESETFORRACE_C
void CModeCRacing::ResetForRace() { s_modeSink = 28; }
#endif
#ifdef NEED_GETQUERYVALUE
void CB3StageLogic::GetQueryValue(int, const CModeQuery *, int *) {}
#endif
#ifdef NEED_SLOT63
bool CB3StageLogic::Slot63() { return false; }
#endif
#if defined(NEED_BOTHKINDZERO) && !defined(HAVE_GAMEOBJ_SLOTS)
bool CModeSlotsBase::BothKindZero(const CRacer *, const CRacer *) { return false; }
#endif
#ifndef HAVE_DRAINBOOST
static int s_drainSink;
void CB3StageLogic::DamageRaceCar(CRacer *, int, int reason) { s_drainSink = reason; }
#endif
#ifdef NEED_BOTHKINDZERO_B
bool CB3Offline2PRoadRageLogic::BothKindZero(const CRacer *, const CRacer *) { return false; }
#endif

// Group C mode 0x3A9280's overrides, for the drivers that don't test them (HAVE_MODEC_<name> skips one).
#ifdef NEED_MODEC
#ifndef HAVE_MODEC_V00
void CModeCRun::V00() { s_modeSink = 100; }
#endif
#ifndef HAVE_MODEC_V01
bool CB3OnlineCompCrashLogic::V01() { s_modeSink = 101; return true; }
#endif
#ifndef HAVE_MODEC_V02
void CB3OnlineCompCrashLogic::V02() { s_modeSink = 102; }
#endif
#ifndef HAVE_MODEC_V04
void CModeCStates::V04() { s_modeSink = 104; }
#endif
#ifndef HAVE_MODEC_V05
void CModeCRun::V05() { s_modeSink = 105; }
#endif
#ifndef HAVE_MODEC_V33
bool CModeCStates::V33(int) { s_modeSink = 133; return false; }
#endif
#ifndef HAVE_MODEC_OnQuit
void CB3OnlineCompCrashLogic::OnQuit() { s_modeSink = 107; }
#endif
#ifndef HAVE_MODEC_V32
void CB3OnlineCompCrashLogic::V32(int, int) { s_modeSink = 132; }
#endif
#ifndef HAVE_MODEC_V49
void CB3OnlineCompCrashLogic::V49(int, int) { s_modeSink = 149; }
#endif
#ifndef HAVE_MODEC_V50
void CB3OnlineCompCrashLogic::V50(int, unsigned char) { s_modeSink = 150; }
#endif
#ifndef HAVE_MODEC_V51
void CB3OnlineCompCrashLogic::V51() { s_modeSink = 151; }
#endif
#ifndef HAVE_MODEC_V52
bool CB3OnlineCompCrashLogic::V52() { s_modeSink = 152; return false; }
#endif
#endif

// The overrides the online group C base (CModeCOnline) adds (HAVE_COL_<name> skips one).
#if defined(NEED_MODEC) || defined(NEED_MODE98)
#ifndef HAVE_MODEC_ResetState
void CModeCOnline::V00() { s_modeSink = 153; }           // 0x29B40 ResetState (esc56: virtual)
#endif
#ifndef HAVE_MODEC_Func_29BF0
void CModeCOnline::OnQuit() { s_modeSink = 154; }        // 0x29BF0 (esc56: virtual)
#endif
#ifndef HAVE_COL_V28
void CModeCOnline::V28() { s_modeSink = 228; }
#endif
#ifndef HAVE_COL_OnRacerResult
void CModeCRacing::OnRacerResult(CRacer *, const CRaceResult *) { s_modeSink = 218; }
#endif
#ifndef HAVE_COL_GetQueryValue
void CModeCRacing::GetQueryValue(int, const CModeQuery *, int *) { s_modeSink = 257; }
#endif
#endif

// Group C mode 0x3A98A0's overrides (HAVE_M98_<name> skips one).
#ifdef NEED_MODE98
#ifndef HAVE_M98_V00
void CB3OnlineTurnBasedCrashLogic::V00() { s_modeSink = 300; }
#endif
#ifndef HAVE_M98_V01
bool CB3OnlineTurnBasedCrashLogic::V01() { s_modeSink = 301; return true; }
#endif
#ifndef HAVE_M98_V02
void CB3OnlineTurnBasedCrashLogic::V02() { s_modeSink = 302; }
#endif
#ifndef HAVE_M98_V05
void CB3OnlineTurnBasedCrashLogic::V05() { s_modeSink = 305; }
#endif
#ifndef HAVE_M98_V09
bool CB3OnlineTurnBasedCrashLogic::V09() { s_modeSink = 309; return false; }
#endif
#ifndef HAVE_M98_V10
int  CB3OnlineTurnBasedCrashLogic::V10() { s_modeSink = 310; return 0; }
#endif
#ifndef HAVE_M98_V33
bool CB3OnlineTurnBasedCrashLogic::V33(int) { s_modeSink = 333; return false; }
#endif
#ifndef HAVE_M98_V49
void CB3OnlineTurnBasedCrashLogic::V49(int, int) { s_modeSink = 349; }
#endif
#ifndef HAVE_M98_V50
void CB3OnlineTurnBasedCrashLogic::V50(int, unsigned char) { s_modeSink = 350; }
#endif
#ifndef HAVE_M98_V51
void CB3OnlineTurnBasedCrashLogic::V51() { s_modeSink = 351; }
#endif
#ifndef HAVE_M98_V03
void CB3OnlineTurnBasedCrashLogic::V03() { s_modeSink = 303; }
#endif
#ifndef HAVE_M98_V04
void CB3OnlineTurnBasedCrashLogic::V04() { s_modeSink = 304; }
#endif
#ifndef HAVE_M98_OnQuit
void CB3OnlineTurnBasedCrashLogic::OnQuit() { s_modeSink = 307; }
#endif
#ifndef HAVE_M98_V32
void CB3OnlineTurnBasedCrashLogic::V32(int, int) { s_modeSink = 332; }
#endif
#ifndef HAVE_M98_V52
bool CB3OnlineTurnBasedCrashLogic::V52() { s_modeSink = 352; return false; }
#endif
#ifndef HAVE_M98_ClearFlags
void CB3OnlineTurnBasedCrashLogic::ClearFlags() { s_modeSink = 399; }
#endif
#endif

// esc20: the tiny slot bodies that are now virtual overrides. Each one is defined by
// src/game/gameobj.cpp (HAVE_GAMEOBJ_SLOTS) or src/gamemodes/crashmode.cpp (HAVE_GM007_SLOTS);
// these copies let any driver that emits one of the mode vtables link.
#ifndef HAVE_GAMEOBJ_SLOTS
unsigned char CModeCOnline::SlotActive(int) { return false; }
int  CModeCOnline::V36() { return 7; }
void CModeCOnline::V54() { m_49 = true; }
void CModeCOnline::V55() { m_4a = true; }
int  CModeCStates::V58() { return m_68; }
void CModeCStates::V59(int value) { m_68 += value; }
void CB3OnlineTurnBasedCrashLogic::V59(int value) { m_70 += value; }
bool CB3OfflineSingleCrashLogic::V41() { return m_40 == 1 || m_40 == 4; }
int  CB3OnlineCompCrashLogic::V10() { return 15; }
int  CB3OnlineCompCrashLogic::Slot13() { return 19; }
int  CB3OnlineCompCrashLogic::V62() { return m_64; }
int  CB3OnlineTurnBasedCrashLogic::Slot13() { return 20; }
int  CB3OnlineTurnBasedCrashLogic::V58() { return m_70; }
bool CB3OnlineTurnBasedCrashLogic::V61() { return m_11e; }
int  CB3OnlineTurnBasedCrashLogic::V62() { return m_6c; }
int  CB3OnlineCoOpCrashLogic::V10() { return 13; }
int  CB3OnlineSingleRaceLogic::Slot13() { return 16; }
int  CB3OnlineRoadRageRaceLogic::Slot13() { return 17; }
int  CB3Offline2PRoadRageLogic::V10() { return 8; }
int  CB3OfflineBurningLapLogic::V15() { return 18; }
bool CB3Offline2PCrashPartyLogic::V38() { return s_modeSink == 138; }
bool CModeSlots::V66() { return m_40 == 2; }
bool CB3OfflineSingleCrashLogic::V66() { return m_40 == 3; }
#endif
#ifndef HAVE_GM007_SLOTS
void CB3OfflineBurningLapLogic::V00() { s_modeSink = 500; }
void CModeRaceSlots::V00() { s_modeSink = 700; }
void CB3OfflineRoadRageLogic::GetQueryValue(int, const CModeQuery *, int *out) { *out = 957; }
void CB3OfflineSingleCrashLogic::GetQueryValue(int, const CModeQuery *, int *out) { *out = 957; }
void CModeSlots::V04() { m_04 = false; m_40 = 0; m_05 = false; }
bool CB3OfflineBurningLapLogic::V25(int, CCarEntity *, CCarEntity *, int) { return false; }
float CB3OfflineBurningLapLogic::GetBoostEarnScale() { return 3.0f; }
void CB3OfflineSingleCrashLogic::V00() { m_51 = false; m_40 = 0; }
void CB3OfflineSingleCrashLogic::V04() { m_51 = false; m_40 = 0; m_05 = false; }
bool CB3OfflineSingleCrashLogic::V08() { return m_51; }
bool CB3OfflineSingleCrashLogic::V25(int, CCarEntity *, CCarEntity *, int) { return true; }
bool CB3OfflineSingleCrashLogic::Slot63() { return m_40 == 4; }
int  CB3OfflineSingleCrashLogic::V10() { return 10; }
int  CB3Offline2PCrashPartyLogic::V10() { return 14; }
int  CB3OfflineSingleRaceLogic::Slot11() { return 2; }
bool CB3OfflineRoadRageLogic::V01() { return m_4c; }
void CB3OfflineBurningLapLogic::V23(CRacer *, CRacer *) { s_modeSink = 523; }
void CB3OfflineBurningLapLogic::V26(CRacer *) { s_modeSink = 526; }
bool CB3OfflineBurningLapLogic::V53() { return s_modeSink == 553; }
void CB3OfflineLapEliminatorLogic::V26(CRacer *) { s_modeSink = 626; }
void CB3OfflineRoadRageLogic::V23(CRacer *, CRacer *) { s_modeSink = 723; }
void CB3OfflineRoadRageLogic::V29(CRacer *) { s_modeSink = 729; }
bool CB3OfflineRoadRageLogic::V33(int) { return s_modeSink == 733; }
void CModeSlots::V23(CRacer *, CRacer *) { s_modeSink = 823; }
void CModeSlotsBase::V23(CRacer *, CRacer *) { s_modeSink = 923; }      // 0x278B0 (esc680)
void CModeSlots::V20(CCarEntity *) { s_modeSink = 520; }
void CB3OfflineSingleCrashLogic::V20(CCarEntity *) { s_modeSink = 620; }
#endif
#ifndef HAVE_GM013_SLOTS
// esc20: the gamemodes/onlinemode slot overrides (HAVE_GM013_SLOTS: the TU defines them).
void CModeCRun::V03() { s_modeSink = 903; }
void CModeCRun::V32(int, int) { s_modeSink = 932; }
void CModeCOnline::V20(CCarEntity *) { s_modeSink = 920; }
void CModeCOnline::V23(CRacer *, CRacer *) { s_modeSink = 923; }
bool CModeCOnline::V25(int, CCarEntity *, CCarEntity *, int) { return s_modeSink == 925; }
bool CB3OnlineRoadRageRaceLogic::V25(int, CCarEntity *, CCarEntity *, int) { return s_modeSink == 1025; }
void CB3OnlineRoadRageRaceLogic::V20(CCarEntity *) { s_modeSink = 1020; }
void CB3OnlineRoadRageRaceLogic::V29(CRacer *) { s_modeSink = 1029; }
void CB3OnlineRoadRageRaceLogic::V23(CRacer *, CRacer *) { s_modeSink = 1023; }
void CB3OnlineRoadRageRaceLogic::V31(CRacer *, int) { s_modeSink = 1031; }
const unsigned short *CB3OnlineTurnBasedCrashLogic::V17() { s_modeSink = 1117; return 0; }
#endif
