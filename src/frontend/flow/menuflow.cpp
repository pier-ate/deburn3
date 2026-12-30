// g_menuFlow, the state machine that drives the menus: the table of its states. frontend/menuflow.h describes the states and how
// one follows another; SetState itself is in src/app/setstate.cpp.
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
// (0x567174 m_current, 0x567178 m_context, 0x567820 and 0x567822 m_onlineLoginToLobby.m_gamertagCopied and m_returnToLobby).
// Our constructor runs there.
#include <new>
static struct SMenuFlowMvpInit
{
    SMenuFlowMvpInit() { new (&g_menuFlow) CB3MenuFlowFSM; }
} s_menuFlowMvpInit;
#endif

// 0x0038A8F0: the id of each state (its name packed into 64 bits, frontend/menustates.h) and where the state lies in the
// machine. kMenuStateOnlineOpenConnection is listed twice, both times with the same state.
const CStateEntry CB3MenuFlowFSM::ms_states[] =
{
    { kMenuStateLoading, offsetof(CB3MenuFlowFSM, m_loading) },
    { kMenuStateGame, offsetof(CB3MenuFlowFSM, m_game) },
    { kMenuStatePause, offsetof(CB3MenuFlowFSM, m_pause) },
    { kMenuStateInGameCheat, offsetof(CB3MenuFlowFSM, m_inGameCheat) },
    { kMenuStateMainMenu, offsetof(CB3MenuFlowFSM, m_mainMenu) },
    { kMenuStateOnePlayerModeSelect, offsetof(CB3MenuFlowFSM, m_onePlayerModeSelect) },
    { kMenuStateTwoPlayerModeSelect, offsetof(CB3MenuFlowFSM, m_twoPlayerModeSelect) },
    { kMenuStateCarSelect, offsetof(CB3MenuFlowFSM, m_carSelect) },
    { kMenuStateMyBurnout, offsetof(CB3MenuFlowFSM, m_myBurnout) },
    { kMenuStatePartyCrashSetup, offsetof(CB3MenuFlowFSM, m_partyCrashSetup) },
    { kMenuStateOnlineEndOfRace, offsetof(CB3MenuFlowFSM, m_onlineEndOfRace) },
    { kMenuStateCrashNav, offsetof(CB3MenuFlowFSM, m_crashNav) },
    { kMenuStateChallengeInfo, offsetof(CB3MenuFlowFSM, m_challengeInfo) },
    { kMenuStateCrashIntro, offsetof(CB3MenuFlowFSM, m_crashIntro) },
    { kMenuStateEvent, offsetof(CB3MenuFlowFSM, m_event) },
    { kMenuStateEventFinished, offsetof(CB3MenuFlowFSM, m_eventFinished) },
    { kMenuStateReplay, offsetof(CB3MenuFlowFSM, m_replay) },
    { kMenuStatePostEvent, offsetof(CB3MenuFlowFSM, m_postEvent) },
    { kMenuStateAwardPresentation, offsetof(CB3MenuFlowFSM, m_awardPresentation) },
    { kMenuStateMyBurnoutExtras, offsetof(CB3MenuFlowFSM, m_myBurnoutExtras) },
    { kMenuStateNFSConfirm, offsetof(CB3MenuFlowFSM, m_nfsConfirm) },
    { kMenuStateMyBurnoutRecords, offsetof(CB3MenuFlowFSM, m_myBurnoutRecords) },
    { kMenuStateMyBurnoutProgress, offsetof(CB3MenuFlowFSM, m_myBurnoutProgress) },
    { kMenuStateMyBurnoutStats, offsetof(CB3MenuFlowFSM, m_myBurnoutStats) },
    { kMenuStateMyBurnoutRewards, offsetof(CB3MenuFlowFSM, m_myBurnoutRewards) },
    { kMenuStateMyBurnoutProfile, offsetof(CB3MenuFlowFSM, m_myBurnoutProfile) },
    { kMenuStateMyBurnoutProfileLoad, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileLoad) },
    { kMenuStateMyBurnoutProfileSave, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileSave) },
    { kMenuStateMyBurnoutProfileRename, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileRename) },
    { kMenuStateMyBurnoutProfileCreateNew, offsetof(CB3MenuFlowFSM, m_myBurnoutProfileCreateNew) },
    { kMenuStateMyBurnoutDevelopment, offsetof(CB3MenuFlowFSM, m_myBurnoutDevelopment) },
    { kMenuStateMyBurnoutSettings, offsetof(CB3MenuFlowFSM, m_myBurnoutSettings) },
    { kMenuStateMyBurnoutSettingsEATrax, offsetof(CB3MenuFlowFSM, m_myBurnoutSettingsEATrax) },
    { kMenuStateMyBurnoutSettingsDetail, offsetof(CB3MenuFlowFSM, m_myBurnoutSettingsDetail) },
    { kMenuStateMyBurnoutAutoSave, offsetof(CB3MenuFlowFSM, m_myBurnoutAutoSave) },
    { kMenuStateMyBurnoutTraining, offsetof(CB3MenuFlowFSM, m_myBurnoutTraining) },
    { kMenuStateMyBurnoutVideos, offsetof(CB3MenuFlowFSM, m_myBurnoutVideos) },
    { kMenuStatePreEventVideos, offsetof(CB3MenuFlowFSM, m_preEventVideos) },
    { kMenuStateAutoSave, offsetof(CB3MenuFlowFSM, m_autoSave) },
    { kMenuStateBootMemoryCard, offsetof(CB3MenuFlowFSM, m_bootMemoryCard) },
    { kMenuStateLogoVideos, offsetof(CB3MenuFlowFSM, m_logoVideos) },
    { kMenuStateTitleScreen, offsetof(CB3MenuFlowFSM, m_titleScreen) },
    { kMenuStateLanguageSelect, offsetof(CB3MenuFlowFSM, m_languageSelect) },
    { kMenuStateTitleSequence, offsetof(CB3MenuFlowFSM, m_titleSequence) },
    { kMenuStateOnlineLobby, offsetof(CB3MenuFlowFSM, m_onlineLobby) },
    { kMenuStateOnlineMenu, offsetof(CB3MenuFlowFSM, m_onlineMenu) },
    { kMenuStateOnlineOpenConnection, offsetof(CB3MenuFlowFSM, m_onlineOpenConnection) },
    { kMenuStateOnlineGameCreate, offsetof(CB3MenuFlowFSM, m_onlineGameCreate) },
    { kMenuStateOnlineJoinGame, offsetof(CB3MenuFlowFSM, m_onlineJoinGame) },
    { kMenuStateOnlineOpenConnection, offsetof(CB3MenuFlowFSM, m_onlineOpenConnection) },
    { kMenuStateOnlineLoginToLobby, offsetof(CB3MenuFlowFSM, m_onlineLoginToLobby) },
    { kMenuStateOnlineNews, offsetof(CB3MenuFlowFSM, m_onlineNews) },
    { kMenuStateOnlineRankings, offsetof(CB3MenuFlowFSM, m_onlineRankings) },
    { kMenuStateOnlineBuddies, offsetof(CB3MenuFlowFSM, m_onlineBuddies) },
    { kMenuStateOnlineOptimatch, offsetof(CB3MenuFlowFSM, m_onlineOptimatch) },
    { kMenuStateOnlineCreateAccount, offsetof(CB3MenuFlowFSM, m_onlineCreateAccount) },
    { kMenuStateOnlineOpenLobby, offsetof(CB3MenuFlowFSM, m_onlineOpenLobby) },
    { kMenuStateServerDisconnect, offsetof(CB3MenuFlowFSM, m_serverDisconnect) },
    { 0, 0 },
};

// FUNCTION: 0x00064230 ??0CB3MenuFlowFSM@@
// Only installs the vtables; called from the dynamic initialiser 0x26B320.
CB3MenuFlowFSM::CB3MenuFlowFSM()
{
}

// FUNCTION: 0x00064470
// Slot 0 override: clears m_menuFlowType, then the base.
void CB3MenuFlowFSM::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    m_menuFlowType = 0;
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
