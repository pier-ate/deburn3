// Shared stand-ins for the game-mode TUs: every CGameMode virtual that the TU under test
// doesn't define, selected by NEED_* / HAVE_* macros, plus the placeholder slots.
#include "gamemodes/gamemode.h"
#include "gamemodes/modes007.h"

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
int  CGameMode::V12() { return s_modeSink + 12; }
#ifndef HAVE_GM007_SLOTS
int  CGameMode::V14() { return s_modeSink + 14; }
#endif
#ifndef HAVE_GAMEOBJ_SLOTS
int  CGameMode::V15() { return s_modeSink + 15; }
int  CGameMode::ScoreFlags() { return s_modeSink + 16; }
#endif
const unsigned short *CGameMode::V17() { s_modeSink = 17; return 0; }
void CGameMode::V19(CCarEntity *) { s_modeSink = 19; }
void CGameMode::V20(CCarEntity *) { s_modeSink = 20; }
void CGameMode::V21(CRacer *, int) { s_modeSink = 21; }
#ifndef HAVE_GM007_SLOTS
void CGameMode::V22(int) { s_modeSink = 22; }
#endif
void CGameMode::V23(CRacer *, CRacer *) { s_modeSink = 23; }
void CGameMode::V24(int) { s_modeSink = 24; }
bool CGameMode::V25(int, CCarEntity *, CCarEntity *, int) { s_modeSink = 25; return false; }
void CGameMode::V26(CRacer *) { s_modeSink = 26; }
void CGameMode::V28() { s_modeSink = 28; }
void CGameMode::V29(CRacer *) { s_modeSink = 29; }
void CGameMode::V30(CRacer *) { s_modeSink = 30; }
#ifndef HAVE_GM007_SLOTS
void CGameMode::V31(CRacer *, int) { s_modeSink = 31; }
#endif
void CGameMode::V32(int, int) { s_modeSink = 32; }
#ifndef HAVE_BASE_V33
bool CGameMode::V33(int) { s_modeSink = 33; return false; }
#endif
bool CGameMode::V34() { return s_modeSink == 34; }
bool CGameMode::V35() { return s_modeSink == 35; }
int  CGameMode::V36() { return s_modeSink + 36; }
#ifndef HAVE_GAMEOBJ_SLOTS
int  CGameMode::V37() { return s_modeSink + 37; }
#endif
bool CGameMode::V38() { return s_modeSink == 38; }
bool CGameMode::V39() { return s_modeSink == 39; }
bool CGameMode::V40() { return s_modeSink == 40; }
bool CGameMode::V41() { return s_modeSink == 41; }
bool CGameMode::V42() { return s_modeSink == 42; }
bool CGameMode::V45() { return s_modeSink == 45; }
bool CGameMode::CanRestart() { return s_modeSink == 46; }
bool CGameMode::V47() { return s_modeSink == 47; }
bool CGameMode::V48() { return s_modeSink == 48; }
void CGameMode::V49(int, int) { s_modeSink = 49; }
void CGameMode::V50(int, unsigned char) { s_modeSink = 50; }
void CGameMode::V51() { s_modeSink = 51; }
bool CGameMode::V52() { s_modeSink = 52; return false; }
bool CGameMode::V53() { return s_modeSink == 53; }
void CGameMode::V54() { s_modeSink = 54; }
void CGameMode::V55() { s_modeSink = 55; }
#ifndef HAVE_GM007_SLOTS
unsigned char CGameMode::SlotActive(int i) { return (unsigned char)(s_modeSink + i); }
#endif
int  CGameMode::V58() { return s_modeSink + 58; }
void CGameMode::V59(int value) { s_modeSink = value; }
bool CGameMode::V61() { return s_modeSink == 61; }
int  CGameMode::V62() { s_modeSink = 62; return 62; }
bool CGameMode::V66() { return s_modeSink == 66; }
#ifndef HAVE_ONRACERRESULT
void CGameMode::OnRacerResult(CRacer *, const CRaceResult *) { s_modeSink = 18; }
#endif
void CGameMode::OnQuit() { s_modeSink = 7; }
int  CGameMode::Slot13() { return s_modeSink; }
#ifndef HAVE_GAMEOBJ_SLOTS
float CGameMode::GetBoostEarnScale() { return 1.0f; }
#endif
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
#if defined(NEED_BOTHKINDZERO) && !defined(HAVE_GAMEOBJ_SLOTS)
bool CGameMode::BothKindZero(const CRacer *, const CRacer *) { return false; }
#endif
#ifndef HAVE_DRAINBOOST
static int s_drainSink;
void CGameMode::DrainBoost(CRacer *, int, int reason) { s_drainSink = reason; }
#endif
#ifdef NEED_BOTHKINDZERO_B
bool CGameModeB::BothKindZero(const CRacer *, const CRacer *) { return false; }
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
#endif

// The overrides the online group C base (CModeCOnline) adds (HAVE_COL_<name> skips one).
#if defined(NEED_MODEC) || defined(NEED_MODE98)
#ifndef HAVE_MODEC_ResetState
void CModeCOnline::V00() { s_modeSink = 153; }           // 0x29B40 ResetState (esc56: virtual)
#endif
#ifndef HAVE_MODEC_Func_29BF0
void CModeCOnline::OnQuit() { s_modeSink = 154; }        // 0x29BF0 (esc56: virtual)
#endif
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

// esc20: the tiny slot bodies that are now virtual overrides. Each one is defined by
// src/game/gameobj.cpp (HAVE_GAMEOBJ_SLOTS) or src/gamemodes/gamemodes_007.cpp (HAVE_GM007_SLOTS);
// these copies let any driver that emits one of the mode vtables link.
#ifndef HAVE_GAMEOBJ_SLOTS
unsigned char CModeCOnline::SlotActive(int) { return false; }
int  CModeCOnline::V36() { return 7; }
void CModeCOnline::V54() { m_49 = true; }
void CModeCOnline::V55() { m_4a = true; }
int  CModeCStates::V58() { return m_68; }
void CModeCStates::V59(int value) { m_68 += value; }
void C_vt_003A98A0::V59(int value) { m_70 += value; }
bool C_vt_003A9170::V41() { return m_40 == 1 || m_40 == 4; }
int  C_vt_003A9280::V10() { return 15; }
int  C_vt_003A9280::Slot13() { return 19; }
int  C_vt_003A9280::V62() { return m_64; }
int  C_vt_003A98A0::Slot13() { return 20; }
int  C_vt_003A98A0::V58() { return m_70; }
bool C_vt_003A98A0::V61() { return m_11e; }
int  C_vt_003A98A0::V62() { return m_6c; }
int  C_vt_003A9EA0::V10() { return 13; }
int  C_vt_003A9528::Slot13() { return 16; }
int  C_vt_003AA240::Slot13() { return 17; }
int  C_vt_003A9B18::V10() { return 8; }
int  C_vt_003A9048::V15() { return 18; }
bool C_vt_003A93E8::V38() { return s_modeSink == 138; }
bool CModeSlots::V66() { return m_40 == 2; }
bool C_vt_003A9170::V66() { return m_40 == 3; }
#endif
#ifndef HAVE_GM007_SLOTS
void C_vt_003A9048::V00() { s_modeSink = 500; }
void C_vt_003A9770::V00() { s_modeSink = 700; }
void C_vt_003A9B18::GetQueryValue(int, const CModeQuery *, int *out) { *out = 957; }
void C_vt_003A9170::GetQueryValue(int, const CModeQuery *, int *out) { *out = 957; }
void CModeSlots::V04() { m_04 = false; m_40 = 0; m_05 = false; }
bool C_vt_003A9048::V25(int, CCarEntity *, CCarEntity *, int) { return false; }
float C_vt_003A9048::GetBoostEarnScale() { return 3.0f; }
void C_vt_003A9170::V00() { m_51 = false; m_40 = 0; }
void C_vt_003A9170::V04() { m_51 = false; m_40 = 0; m_05 = false; }
bool C_vt_003A9170::V08() { return m_51; }
bool C_vt_003A9170::V25(int, CCarEntity *, CCarEntity *, int) { return true; }
bool C_vt_003A9170::Slot63() { return m_40 == 4; }
int  C_vt_003A9170::V10() { return 10; }
int  C_vt_003A93E8::V10() { return 14; }
int  C_vt_003A9770::Slot11() { return 2; }
bool C_vt_003A99A8::V01() { return m_4c; }
void C_vt_003A9048::V21(CRacer *, int) { s_modeSink = 521; }
void C_vt_003A9048::V23(CRacer *, CRacer *) { s_modeSink = 523; }
void C_vt_003A9048::V26(CRacer *) { s_modeSink = 526; }
bool C_vt_003A9048::V53() { return s_modeSink == 553; }
void C_vt_003A9D50::V26(CRacer *) { s_modeSink = 626; }
void C_vt_003A99A8::V23(CRacer *, CRacer *) { s_modeSink = 723; }
void C_vt_003A99A8::V29(CRacer *) { s_modeSink = 729; }
bool C_vt_003A99A8::V33(int) { return s_modeSink == 733; }
void CModeSlots::V23(CRacer *, CRacer *) { s_modeSink = 823; }
void C_vt_003A9048::V20(CCarEntity *) { s_modeSink = 520; }
void C_vt_003A9170::V20(CCarEntity *) { s_modeSink = 620; }
#endif
#ifndef HAVE_GM013_SLOTS
// esc20: the gamemodes_013 slot overrides (HAVE_GM013_SLOTS: the TU defines them).
void CModeCOnline::V20(CCarEntity *) { s_modeSink = 920; }
void CModeCOnline::V23(CRacer *, CRacer *) { s_modeSink = 923; }
bool CModeCOnline::V25(int, CCarEntity *, CCarEntity *, int) { return s_modeSink == 925; }
bool C_vt_003AA240::V25(int, CCarEntity *, CCarEntity *, int) { return s_modeSink == 1025; }
void C_vt_003AA240::V20(CCarEntity *) { s_modeSink = 1020; }
void C_vt_003AA240::V29(CRacer *) { s_modeSink = 1029; }
void C_vt_003AA240::V23(CRacer *, CRacer *) { s_modeSink = 1023; }
void C_vt_003AA240::V31(CRacer *, int) { s_modeSink = 1031; }
const unsigned short *C_vt_003A98A0::V17() { s_modeSink = 1117; return 0; }
#endif
