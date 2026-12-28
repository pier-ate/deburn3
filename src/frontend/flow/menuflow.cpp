// g_menuFlow, the state machine that drives the front-end's menus: one state for each group of screens.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "frontend/menuflow.h"

#ifndef B3_MVP
CB3MenuFlowFSM g_menuFlow;                   // 0x00567170
#else
// Playable test build: g_menuFlow stays where the original has it, because original code also reads its fields
// (0x567174 m_current, 0x567178 m_context, 0x567820 and 0x567822 m_onlineLoginToLobby.m_80/m_82). Our constructor runs there.
#include <new>
static struct SMenuFlowMvpInit
{
    SMenuFlowMvpInit() { new (&g_menuFlow) CB3MenuFlowFSM; }
} s_menuFlowMvpInit;
#endif

// 0x0038A8F0: state ids (64-bit hashes of names that are not known) and where each state lives. One id
// (0x94414018F847A2EA, the state at +0x610) appears twice.
const CStateEntry CB3MenuFlowFSM::ms_states[] =
{
    { 0x94413FA737AAA797ui64, offsetof(CB3MenuFlowFSM, m_loading) },
    { 0x94413EDB6B01A028ui64, offsetof(CB3MenuFlowFSM, m_game) },
    { 0x94413EE6EE66CE78ui64, offsetof(CB3MenuFlowFSM, m_pause) },
    { 0x94413F33F6D41B00ui64, offsetof(CB3MenuFlowFSM, m_inGameCheat) },
    { 0x94413FC035B0F871ui64, offsetof(CB3MenuFlowFSM, m_mainMenu) },
    { 0x94413CAD86353F29ui64, offsetof(CB3MenuFlowFSM, m_onePlayerModeSelect) },
    { 0x94413CD3ABD53F29ui64, offsetof(CB3MenuFlowFSM, m_twoPlayerModeSelect) },
    { 0x9441407ECBC88C0Fui64, offsetof(CB3MenuFlowFSM, m_carSelect) },
    { 0x94413FD6EF6E02D9ui64, offsetof(CB3MenuFlowFSM, m_myBurnout) },
    { 0x94414032DE75847Dui64, offsetof(CB3MenuFlowFSM, m_partyCrashSetup) },
    { 0x943D84EEB02101E9ui64, offsetof(CB3MenuFlowFSM, m_onlineEndOfRace) },
    { 0x94413E52C3BF9CAAui64, offsetof(CB3MenuFlowFSM, m_crashNav) },
    { 0x94413E497BA7576Bui64, offsetof(CB3MenuFlowFSM, m_challengeInfo) },
    { 0x94413E532FEFE99Eui64, offsetof(CB3MenuFlowFSM, m_crashIntro) },
    { 0x94413EA2F74259FFui64, offsetof(CB3MenuFlowFSM, m_event) },
    { 0x94413EA3518C496Cui64, offsetof(CB3MenuFlowFSM, m_eventFinished) },
    { 0x94414082ECC11C0Aui64, offsetof(CB3MenuFlowFSM, m_replay) },
    { 0x944140403E74F2B0ui64, offsetof(CB3MenuFlowFSM, m_postEvent) },
    { 0x94413E0BA2B41647ui64, offsetof(CB3MenuFlowFSM, m_awardPresentation) },
    { 0x94413FC112F8BDA7ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutExtras) },
    { 0x94413FEB5B627369ui64, offsetof(CB3MenuFlowFSM, m_nfsConfirm) },
    { 0x94413FC15F5A6380ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutRecords) },
    { 0x94413FC1552CB98Fui64, offsetof(CB3MenuFlowFSM, m_myBurnoutProgress) },
    { 0x94413FC15558865Fui64, offsetof(CB3MenuFlowFSM, m_myBurnoutStats) },
    { 0x94413FC15F6D9400ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutRewards) },
    { 0x94413FC1552CB1E0ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutProfile) },
    { 0x94413FC155240E48ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileLoad) },
    { 0x94413FC1552437EAui64, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileSave) },
    { 0x94413FC155243242ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileRename) },
    { 0x94413FC15523D68Aui64, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileCreateNew) },
    { 0x94413FC109F9B21Bui64, offsetof(CB3MenuFlowFSM, m_myBurnoutDevelopment) },
    { 0x94413FC165859B62ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutSettings) },
    { 0x94413FC165853C68ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutSettingsEATrax) },
    { 0x94413FC165857D40ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutSettingsDetail) },
    { 0x94413E09C8DC7ACAui64, offsetof(CB3MenuFlowFSM, m_myBurnoutAutoSave) },
    { 0x94413FC16D891965ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutTraining) },
    { 0x94413FC178615E97ui64, offsetof(CB3MenuFlowFSM, m_myBurnoutVideos) },
    { 0x94414036C5AD5E97ui64, offsetof(CB3MenuFlowFSM, m_preEventVideos) },
    { 0x94413E09C8514CA1ui64, offsetof(CB3MenuFlowFSM, m_autoSave) },
    { 0x94413E2ECD875C80ui64, offsetof(CB3MenuFlowFSM, m_bootMemoryCard) },
    { 0x94413FA75E03E9D1ui64, offsetof(CB3MenuFlowFSM, m_logoVideos) },
    { 0x60D6B07214065F27ui64, offsetof(CB3MenuFlowFSM, m_titleScreen) },
    { 0x94413E2EC6D1AFF5ui64, offsetof(CB3MenuFlowFSM, m_languageSelect) },
    { 0x944140D320FEDE85ui64, offsetof(CB3MenuFlowFSM, m_titleSequence) },
    { 0x94414018F8506AFEui64, offsetof(CB3MenuFlowFSM, m_onlineLobby) },
    { 0x94414018F8512871ui64, offsetof(CB3MenuFlowFSM, m_onlineMenu) },
    { 0x94414018F847A2EAui64, offsetof(CB3MenuFlowFSM, m_onlineOpenConnection) },
    { 0x94414018F84B7CB7ui64, offsetof(CB3MenuFlowFSM, m_onlineGameCreate) },
    { 0x94414018F84E7822ui64, offsetof(CB3MenuFlowFSM, m_onlineJoinGame) },
    { 0x94414018F847A2EAui64, offsetof(CB3MenuFlowFSM, m_onlineOpenConnection) },
    { 0x94414018F8506BD2ui64, offsetof(CB3MenuFlowFSM, m_onlineLoginToLobby) },
    { 0x94413FEA821D8028ui64, offsetof(CB3MenuFlowFSM, m_onlineNews) },
    { 0x9441407F0FDC9797ui64, offsetof(CB3MenuFlowFSM, m_onlineRankings) },
    { 0x94413E2F8A91F137ui64, offsetof(CB3MenuFlowFSM, m_onlineBuddies) },
    { 0x9441401B116D104Fui64, offsetof(CB3MenuFlowFSM, m_onlineOptimatch) },
    { 0x94413E52D9756028ui64, offsetof(CB3MenuFlowFSM, m_onlineCreateAccount) },
    { 0x94414018F8535FC2ui64, offsetof(CB3MenuFlowFSM, m_onlineOpenLobby) },
    { 0x94413E70BF8E74AFui64, offsetof(CB3MenuFlowFSM, m_serverDisconnect) },
    { 0, 0 },
};

// FUNCTION: 0x00064230 ??0CB3MenuFlowFSM@@
// Only installs the vtables; called from the dynamic initialiser 0x26B320.
CB3MenuFlowFSM::CB3MenuFlowFSM()
{
}

// FUNCTION: 0x00064470
// Slot 0 override: clears m_968, then the base.
void CB3MenuFlowFSM::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    m_968 = 0;
    CStateMachine::Init(context, table, clock);
}

// FUNCTION: 0x00064480
const CStateEntry *CB3MenuFlowFSM::GetStates()
{
    return ms_states;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// ==== end datadefs ====
