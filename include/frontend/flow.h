// Shared declarations for the front-end menu-flow states (src/frontend/flow/).
#ifndef FRONTEND_FLOW_H
#define FRONTEND_FLOW_H

#include "core/inobject.h"
#include "game/raceobj.h"             // feLocalPlayer, resumeRequest

#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"

// The messages of a state machine (EStateMsg in cg1/statemachine.h), under the flow states' names.
enum
{
    FLOW_MSG_INIT   = STATEMSG_INIT,    // sent to every state by CStateMachine::Init
    FLOW_MSG_2      = STATEMSG_LEAVE,   // a = the next state
    FLOW_MSG_ENTER  = STATEMSG_ENTER,   // b = the state being left (CState *)
    FLOW_MSG_RESULT = STATEMSG_NOTIFY   // b = the screen's result code
};

// Menu-flow state ids (64-bit hashes; the source names are unknown). Named after the state's
// member offset in CB3MenuFlowFSM (table 0x38A8F0; the id of +0x610 is listed twice there).
const unsigned __int64 kMenuStateLoading = 0x94413FA737AAA797ui64;   // CB3LoadingState
const unsigned __int64 kMenuStateGame = 0x94413EDB6B01A028ui64;   // CB3GameState
const unsigned __int64 kMenuStatePause = 0x94413EE6EE66CE78ui64;   // CB3PauseState
const unsigned __int64 kMenuStateInGameCheat = 0x94413F33F6D41B00ui64;   // CB3InGameCheatState
const unsigned __int64 kMenuStateMainMenu = 0x94413FC035B0F871ui64;   // CB3MainMenuState
const unsigned __int64 kMenuStateOnePlayerModeSelect = 0x94413CAD86353F29ui64;   // CB3OnePlayerModeSelectState
const unsigned __int64 kMenuStateTwoPlayerModeSelect = 0x94413CD3ABD53F29ui64;   // CB3TwoPlayerModeSelectState
const unsigned __int64 kMenuStateCarSelect = 0x9441407ECBC88C0Fui64;   // CB3CarSelectState
const unsigned __int64 kMenuStateMyBurnout = 0x94413FD6EF6E02D9ui64;   // CB3MyBurnoutState
const unsigned __int64 kMenuStatePartyCrashSetup = 0x94414032DE75847Dui64;   // CB3PartyCrashSetupState
const unsigned __int64 kMenuStateOnlineEndOfRace = 0x943D84EEB02101E9ui64;   // CB3OnlineEndOfRaceState
const unsigned __int64 kMenuStateCrashNav = 0x94413E52C3BF9CAAui64;   // CB3CrashNavState
const unsigned __int64 kMenuStateChallengeInfo = 0x94413E497BA7576Bui64;   // CB3ChallengeInfoState
const unsigned __int64 kMenuStateCrashIntro = 0x94413E532FEFE99Eui64;   // CB3CrashIntroState
const unsigned __int64 kMenuStateEvent = 0x94413EA2F74259FFui64;   // CB3EventState
const unsigned __int64 kMenuStateEventFinished = 0x94413EA3518C496Cui64;   // CB3EventFinishedState
const unsigned __int64 kMenuStateReplay = 0x94414082ECC11C0Aui64;   // CB3ReplayState
const unsigned __int64 kMenuStatePostEvent = 0x944140403E74F2B0ui64;   // CB3PostEventState
const unsigned __int64 kMenuStateAwardPresentation = 0x94413E0BA2B41647ui64;   // CB3AwardPresentationState
const unsigned __int64 kMenuStateMyBurnoutExtras = 0x94413FC112F8BDA7ui64;   // CB3MyBurnoutExtrasState
const unsigned __int64 kMenuStateNFSConfirm = 0x94413FEB5B627369ui64;   // CB3NFSConfirmState
const unsigned __int64 kMenuStateMyBurnoutRecords = 0x94413FC15F5A6380ui64;   // CB3MyBurnoutRecordsState
const unsigned __int64 kMenuStateMyBurnoutProgress = 0x94413FC1552CB98Fui64;   // CB3MyBurnoutProgressState
const unsigned __int64 kMenuStateMyBurnoutStats = 0x94413FC15558865Fui64;   // CB3MyBurnoutStatsState
const unsigned __int64 kMenuStateMyBurnoutRewards = 0x94413FC15F6D9400ui64;   // CB3MyBurnoutRewardsState
const unsigned __int64 kMenuStateMyBurnoutProfile = 0x94413FC1552CB1E0ui64;   // CB3MyBurnoutProfileState
const unsigned __int64 kMenuStateMyBurnoutProfileLoad = 0x94413FC155240E48ui64;   // CB3MyBurnoutProfileLoadState
const unsigned __int64 kMenuStateMyBurnoutProfileSave = 0x94413FC1552437EAui64;   // CB3MyBurnoutProfileSaveState
const unsigned __int64 kMenuStateMyBurnoutProfileRename = 0x94413FC155243242ui64;   // CB3MyBurnoutProfileRenameState
const unsigned __int64 kMenuStateMyBurnoutProfileCreateNew = 0x94413FC15523D68Aui64;   // CB3MyBurnoutProfileCreateNewState
const unsigned __int64 kMenuStateMyBurnoutDevelopment = 0x94413FC109F9B21Bui64;   // CB3MyBurnoutDevelopmentState
const unsigned __int64 kMenuStateMyBurnoutSettings = 0x94413FC165859B62ui64;   // CB3MyBurnoutSettingsState
const unsigned __int64 kMenuStateMyBurnoutSettingsEATrax = 0x94413FC165853C68ui64;   // CB3MyBurnoutSettingsEATraxState
const unsigned __int64 kMenuStateMyBurnoutSettingsDetail = 0x94413FC165857D40ui64;   // CB3MyBurnoutSettingsDetailState
const unsigned __int64 kMenuStateMyBurnoutAutoSave = 0x94413E09C8DC7ACAui64;   // CB3MyBurnoutAutoSaveState
const unsigned __int64 kMenuStateMyBurnoutTraining = 0x94413FC16D891965ui64;   // CB3MyBurnoutTrainingState
const unsigned __int64 kMenuStateMyBurnoutVideos = 0x94413FC178615E97ui64;   // CB3MyBurnoutVideosState
const unsigned __int64 kMenuStatePreEventVideos = 0x94414036C5AD5E97ui64;   // CB3PreEventVideosState
const unsigned __int64 kMenuStateAutoSave = 0x94413E09C8514CA1ui64;   // CB3AutoSaveState
const unsigned __int64 kMenuStateBootMemoryCard = 0x94413E2ECD875C80ui64;   // CB3BootMemoryCardState
const unsigned __int64 kMenuStateLogoVideos = 0x94413FA75E03E9D1ui64;   // CB3LogoVideosState
const unsigned __int64 kMenuStateTitleScreen = 0x60D6B07214065F27ui64;   // CB3TitleScreenState
const unsigned __int64 kMenuStateLanguageSelect = 0x94413E2EC6D1AFF5ui64;   // CB3LanguageSelectState
const unsigned __int64 kMenuStateTitleSequence = 0x944140D320FEDE85ui64;   // CB3TitleSequenceState
const unsigned __int64 kMenuStateOnlineLobby = 0x94414018F8506AFEui64;   // CB3OnlineLobbyState
const unsigned __int64 kMenuStateOnlineMenu = 0x94414018F8512871ui64;   // CB3OnlineMenuState
const unsigned __int64 kMenuStateOnlineOpenConnection = 0x94414018F847A2EAui64;   // CB3OnlineOpenConnectionState
const unsigned __int64 kMenuStateOnlineGameCreate = 0x94414018F84B7CB7ui64;   // CB3OnlineGameCreateState
const unsigned __int64 kMenuStateOnlineJoinGame = 0x94414018F84E7822ui64;   // CB3OnlineJoinGameState
const unsigned __int64 kMenuStateOnlineLoginToLobby = 0x94414018F8506BD2ui64;   // CB3OnlineLoginToLobbyState
const unsigned __int64 kMenuStateOnlineNews = 0x94413FEA821D8028ui64;   // CB3OnlineNewsState
const unsigned __int64 kMenuStateOnlineRankings = 0x9441407F0FDC9797ui64;   // CB3OnlineRankingsState
const unsigned __int64 kMenuStateOnlineBuddies = 0x94413E2F8A91F137ui64;   // CB3OnlineBuddiesState
const unsigned __int64 kMenuStateOnlineOptimatch = 0x9441401B116D104Fui64;   // CB3OnlineOptimatchState
const unsigned __int64 kMenuStateOnlineCreateAccount = 0x94413E52D9756028ui64;   // CB3OnlineCreateAccountState
const unsigned __int64 kMenuStateOnlineOpenLobby = 0x94414018F8535FC2ui64;   // CB3OnlineOpenLobbyState
const unsigned __int64 kMenuStateServerDisconnect = 0x94413E70BF8E74AFui64;   // CB3ServerDisconnectState

// 0x463C48: the training film to play (CB3PlayVideoPage::Show), filled in by the flow states. Not a message.
struct CFlowMessage
{
    int   style;                        // +0x0 the film's number, one per language
    int   textId;                       // +0x4 the heading
    float value;                        // +0x8 the film's length in seconds
};
#define g_flowMessage IN_OBJECT(g_eventRequest, 0x158, CFlowMessage *)  // 0x00463C48

extern int g_language;                  // 0x0045B9BC
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_eventState IN_OBJECT(g_eventRequest, 0, int *)  // 0x00463AF0 (3 = the race ended with a result to show?)

// CStateMachine::Update (0x15570, vtable slot 2) for the flow states, where the game has it inlined
// on g_memCardMaster.
inline void UpdateStateMachine(CStateMachine *sm)
{
    if (sm->m_current)
        sm->m_current->OnMessage(STATEMSG_UPDATE, sm->m_context, 0, 0);
}

// Two CB3Game fields the flow states poll (g_game+0x2E1DC/+0x2E1E4; -1 = none)
// are CB3Game::pausedBy and CB3Game::resumeRequest.

#endif
