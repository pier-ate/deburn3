// Shared stand-ins for the game-mode TUs: every CB3GameMode virtual that the TU under test
// doesn't define, selected by NEED_* / HAVE_* macros, plus the placeholder slots.
#include "gamemodes/gamemode.h"
#include "gamemodes/offlinemodes.h"

static int s_modeSink;
void CB3GameMode::V00() { s_modeSink = 0; }
bool CB3GameMode::V01() { s_modeSink = 1; return true; }
void CB3GameMode::V02() { s_modeSink = 2; }
void CB3GameMode::V03() { s_modeSink = 3; }
void CB3GameMode::V04() { s_modeSink = 4; }
void CB3GameMode::V05() { s_modeSink = 5; }
void CB3GameMode::V06() { s_modeSink = 6; }
#ifndef HAVE_BASE_V08
bool CB3GameMode::V08() { s_modeSink = 8; return s_modeSink != 0; }
#endif
bool CB3GameMode::V09() { s_modeSink = 9; return false; }
int  CB3GameMode::V10() { s_modeSink = 10; return 10; }
int  CB3GameMode::Slot11() { return s_modeSink; }
int  CB3GameMode::V12() { return s_modeSink + 12; }
#ifndef HAVE_GM007_SLOTS
int  CB3GameMode::V14() { return s_modeSink + 14; }
#endif
#ifndef HAVE_GAMEOBJ_SLOTS
int  CB3GameMode::V15() { return s_modeSink + 15; }
int  CB3GameMode::ScoreFlags() { return s_modeSink + 16; }
#endif
const unsigned short *CB3GameMode::V17() { s_modeSink = 17; return 0; }
#ifndef HAVE_COL_V19
void CB3GameMode::V19(CCarEntity *) { s_modeSink = 19; }
#endif
void CB3GameMode::V20(CCarEntity *) { s_modeSink = 20; }
#ifndef HAVE_GM007_SLOTS
void CB3GameMode::V21(CRacer *, int) { s_modeSink = 21; }
void CB3GameMode::V22(int) { s_modeSink = 22; }
#endif
void CB3GameMode::V23(CRacer *, CRacer *) { s_modeSink = 23; }
void CB3GameMode::V24(int) { s_modeSink = 24; }
bool CB3GameMode::V25(int, CCarEntity *, CCarEntity *, int) { s_modeSink = 25; return false; }
void CB3GameMode::V26(CRacer *) { s_modeSink = 26; }
void CB3GameMode::V28() { s_modeSink = 28; }
void CB3GameMode::V29(CRacer *) { s_modeSink = 29; }
void CB3GameMode::V30(CRacer *) { s_modeSink = 30; }
#ifndef HAVE_GM007_SLOTS
void CB3GameMode::V31(CRacer *, int) { s_modeSink = 31; }
#endif
void CB3GameMode::V32(int, int) { s_modeSink = 32; }
#ifndef HAVE_BASE_V33
bool CB3GameMode::V33(int) { s_modeSink = 33; return false; }
#endif
bool CB3GameMode::V34() { return s_modeSink == 34; }
bool CB3GameMode::V35() { return s_modeSink == 35; }
int  CB3GameMode::V36() { return s_modeSink + 36; }
#ifndef HAVE_GAMEOBJ_SLOTS
int  CB3GameMode::V37() { return s_modeSink + 37; }
#endif
bool CB3GameMode::V38() { return s_modeSink == 38; }
bool CB3GameMode::V39() { return s_modeSink == 39; }
bool CB3GameMode::V40() { return s_modeSink == 40; }
bool CB3GameMode::V41() { return s_modeSink == 41; }
bool CB3GameMode::V42() { return s_modeSink == 42; }
bool CB3GameMode::V45() { return s_modeSink == 45; }
bool CB3GameMode::CanRestart() { return s_modeSink == 46; }
bool CB3GameMode::V47() { return s_modeSink == 47; }
bool CB3GameMode::V48() { return s_modeSink == 48; }
void CB3GameMode::V49(int, int) { s_modeSink = 49; }
void CB3GameMode::V50(int, unsigned char) { s_modeSink = 50; }
void CB3GameMode::V51() { s_modeSink = 51; }
bool CB3GameMode::V52() { s_modeSink = 52; return false; }
bool CB3GameMode::V53() { return s_modeSink == 53; }
void CB3GameMode::V54() { s_modeSink = 54; }
void CB3GameMode::V55() { s_modeSink = 55; }
#ifndef HAVE_GM007_SLOTS
unsigned char CB3GameMode::SlotActive(int i) { return (unsigned char)(s_modeSink + i); }
#endif
int  CB3GameMode::V58() { return s_modeSink + 58; }
void CB3GameMode::V59(int value) { s_modeSink = value; }
bool CB3GameMode::V61() { return s_modeSink == 61; }
int  CB3GameMode::V62() { s_modeSink = 62; return 62; }
#ifndef HAVE_ONRACERRESULT
void CB3GameMode::OnRacerResult(CRacer *, const CRaceResult *) { s_modeSink = 18; }
#endif
void CB3GameMode::OnQuit() { s_modeSink = 7; }
int  CB3GameMode::Slot13() { return s_modeSink; }
#ifndef HAVE_GAMEOBJ_SLOTS
float CB3GameMode::GetBoostEarnScale() { return 1.0f; }
#endif
#ifndef HAVE_SLOT44
bool CB3GameMode::Slot44() { return s_modeSink != 0; }
#endif
#ifndef HAVE_RESETFORRACE
void CB3GameMode::ResetForRace() { s_modeSink = 27; }
#endif
#ifndef HAVE_SLOT60
int  CB3GameMode::Slot60(int value) { return value + s_modeSink; }
#endif
#ifndef HAVE_RESETFORRACE_C
void CModeCRacing::ResetForRace() { s_modeSink = 28; }
#endif
#ifdef NEED_GETQUERYVALUE
void CB3GameMode::GetQueryValue(int, const CModeQuery *, int *) {}
#endif
#ifdef NEED_SLOT63
bool CB3GameMode::Slot63() { return false; }
#endif
#if defined(NEED_BOTHKINDZERO) && !defined(HAVE_GAMEOBJ_SLOTS)
bool CModeSlotsBase::BothKindZero(const CRacer *, const CRacer *) { return false; }
#endif
#ifndef HAVE_DRAINBOOST
static int s_drainSink;
void CB3GameMode::DrainBoost(CRacer *, int, int reason) { s_drainSink = reason; }
#endif
#ifdef NEED_BOTHKINDZERO_B
bool C_vt_003A9B18::BothKindZero(const CRacer *, const CRacer *) { return false; }
#endif

// Group C mode 0x3A9280's overrides, for the drivers that don't test them (HAVE_MODEC_<name> skips one).
#ifdef NEED_MODEC
#ifndef HAVE_MODEC_V00
void CModeCRun::V00() { s_modeSink = 100; }
#endif
#ifndef HAVE_MODEC_V01
bool C_vt_003A9280::V01() { s_modeSink = 101; return true; }
#endif
#ifndef HAVE_MODEC_V02
void C_vt_003A9280::V02() { s_modeSink = 102; }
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
// src/game/gameobj.cpp (HAVE_GAMEOBJ_SLOTS) or src/gamemodes/crashmode.cpp (HAVE_GM007_SLOTS);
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
void CModeRaceSlots::V00() { s_modeSink = 700; }
void C_vt_003A99A8::GetQueryValue(int, const CModeQuery *, int *out) { *out = 957; }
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
void C_vt_003A9048::V23(CRacer *, CRacer *) { s_modeSink = 523; }
void C_vt_003A9048::V26(CRacer *) { s_modeSink = 526; }
bool C_vt_003A9048::V53() { return s_modeSink == 553; }
void C_vt_003A9D50::V26(CRacer *) { s_modeSink = 626; }
void C_vt_003A99A8::V23(CRacer *, CRacer *) { s_modeSink = 723; }
void C_vt_003A99A8::V29(CRacer *) { s_modeSink = 729; }
bool C_vt_003A99A8::V33(int) { return s_modeSink == 733; }
void CModeSlots::V23(CRacer *, CRacer *) { s_modeSink = 823; }
void CModeSlotsBase::V23(CRacer *, CRacer *) { s_modeSink = 923; }      // 0x278B0 (esc680)
void CModeSlots::V20(CCarEntity *) { s_modeSink = 520; }
void C_vt_003A9170::V20(CCarEntity *) { s_modeSink = 620; }
#endif
#ifndef HAVE_GM013_SLOTS
// esc20: the gamemodes/onlinemode slot overrides (HAVE_GM013_SLOTS: the TU defines them).
void CModeCRun::V03() { s_modeSink = 903; }
void CModeCRun::V32(int, int) { s_modeSink = 932; }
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
