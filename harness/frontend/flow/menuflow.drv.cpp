// Harness driver for src/frontend/flow/menuflow.cpp.
#include "frontend/menuflow.h"

// The CStateMachine base (0x1B4170-0x1B42E0) is the matched src/cg1/fs/statemachine.cpp, linked
// as an extra stand-in (menuflow.statemachine.cpp). Slot 2 (0x15570) is owned by the game-object
// TU: send STATEMSG_UPDATE to the current state.
void CStateMachine::Update()
{
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, m_context, 0, 0);
}

// Stand-ins for the menu states (src/frontend/flow/ TUs).
void CB3LoadingState::OnMessage(int msg, int a, int b, int c) {}
void CB3GameState::OnMessage(int msg, int a, int b, int c) {}
void CB3PauseState::OnMessage(int msg, int a, int b, int c) {}
void CB3InGameCheatState::OnMessage(int msg, int a, int b, int c) {}
void CB3MainMenuState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnePlayerModeSelectState::OnMessage(int msg, int a, int b, int c) {}
void CB3TwoPlayerModeSelectState::OnMessage(int msg, int a, int b, int c) {}
void CB3CarSelectState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutState::OnMessage(int msg, int a, int b, int c) {}
void CB3PartyCrashSetupState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineEndOfRaceState::OnMessage(int msg, int a, int b, int c) {}
void CB3CrashNavState::OnMessage(int msg, int a, int b, int c) {}
void CB3ChallengeInfoState::OnMessage(int msg, int a, int b, int c) {}
void CB3CrashIntroState::OnMessage(int msg, int a, int b, int c) {}
void CB3EventState::OnMessage(int msg, int a, int b, int c) {}
void CB3EventFinishedState::OnMessage(int msg, int a, int b, int c) {}
void CB3ReplayState::OnMessage(int msg, int a, int b, int c) {}
void CB3PostEventState::OnMessage(int msg, int a, int b, int c) {}
void CB3AwardPresentationState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutExtrasState::OnMessage(int msg, int a, int b, int c) {}
void CB3NFSConfirmState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutRecordsState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutProgressState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutStatsState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutRewardsState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutProfileState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutProfileLoadState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutProfileSaveState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutProfileRenameState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutProfileCreateNewState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutDevelopmentState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutSettingsState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutSettingsEATraxState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutSettingsDetailState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutAutoSaveState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutTrainingState::OnMessage(int msg, int a, int b, int c) {}
void CB3MyBurnoutVideosState::OnMessage(int msg, int a, int b, int c) {}
void CB3PreEventVideosState::OnMessage(int msg, int a, int b, int c) {}
void CB3AutoSaveState::OnMessage(int msg, int a, int b, int c) {}
void CB3BootMemoryCardState::OnMessage(int msg, int a, int b, int c) {}
void CB3LogoVideosState::OnMessage(int msg, int a, int b, int c) {}
void CB3TitleScreenState::OnMessage(int msg, int a, int b, int c) {}
void CB3LanguageSelectState::OnMessage(int msg, int a, int b, int c) {}
void CB3TitleSequenceState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineLobbyState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineMenuState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineGameCreateState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineJoinGameState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineOpenConnectionState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineLoginToLobbyState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineNewsState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineRankingsState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineBuddiesState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineOptimatchState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineCreateAccountState::OnMessage(int msg, int a, int b, int c) {}
void CB3OnlineOpenLobbyState::OnMessage(int msg, int a, int b, int c) {}
void CB3ServerDisconnectState::OnMessage(int msg, int a, int b, int c) {}

extern "C" int __cdecl _purecall() { return 0; }

// The game constructs g_menuFlow from its .CRT$XCU initialiser (0x26B320: mov eax,0x567170; jmp 0x64230);
// Init and GetStates are only reached through the vtable.
extern "C" __declspec(dllexport) void HarnessEntry(int a, CStateClock *b)
{
    CB3MenuFlowFSM *flow = &g_menuFlow;
    flow->Init(a, flow->GetStates(), b);
}
