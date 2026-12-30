// Harness driver for src/frontend/screenmgr.cpp.
#define SCREENMGR_REAL_SCREENS          // as the source (p5x)
#include "frontend/screenmgr.h"

// CRT stand-in (the harness links /NODEFAULTLIB).
extern "C" int __cdecl _purecall() { return 0; }

// Stand-ins for the screen virtuals (each lives in its own src/frontend/ TU). The empty ones (0x20CD0) are in the source (p5x).
#define SLOT0(C) void C::Update() {}
#define SLOT1(C) void C::Release() {}
#define SLOT2(C) void C::UpdateCrashScore() {}
#define SLOT2A(C) void C::AddRow(const SOnlineBoardRow *row) {}
#define SLOT3A(C) void C::ReplaceRow(const SOnlineBoardRow *row) {}
// The entries of the debug menu: their four virtuals are other functions than the screens'.
#define ENTRY0(C) void C::Decrease() {}
#define ENTRY1(C) void C::Increase() {}
#define ENTRY2(C) void C::Activate() {}
#define ENTRY3(C) void C::FormatText(int arg) {}

SLOT0(CB3ErrorPage) SLOT0(CB3OnlineRankingsMenuPage) SLOT0(CB3OnlineOpenLobbyPage) SLOT0(CB3OnlineMenuPage) SLOT0(CB3OnlineFeedbackPage)
SLOT0(CB3ReplayPage) SLOT0(CB3OnlineReadMailMenuPage) SLOT0(CB3GenericVSelectPage) SLOT0(CB3NFSConfirmPage) SLOT0(CB3MultiplayerModeSelectPage)
SLOT0(CB3OnlineSignInPage) SLOT0(CB3PostEventPage) SLOT0(CB3OnlineConnectingPage) SLOT0(CB3AutoSavePage) SLOT0(CB3OnlineGameCreateOptionsPage)
SLOT0(CB3MyBurnoutProfilePage) SLOT0(CB3OnlineUploadResultsPage) SLOT0(CB3EventFinishedPage) SLOT0(CB3OnlineOptimatchMenuPage) SLOT0(CB3OnlineJoinGamePage)
SLOT0(CB3OnlineSelectTrackPage) SLOT0(CB3OnlineGameCreatePage) SLOT0(CWaitForButtonPage) SLOT0(CB3MyBurnoutRewardsPage) SLOT0(CB3RaceResultsPage)
SLOT0(CB3MyBurnoutRewardsStatsPage) SLOT0(CB3CrashJunctionSelectPage) SLOT0(CB3MyBurnoutExtrasPage) SLOT0(CB3OnlineGameOptionsPage) SLOT0(CB3MyBurnoutSettingsEATraxPage)
SLOT0(CB3ConfirmPage) SLOT0(CB3MyBurnoutPage) SLOT0(CB3PausePage) SLOT0(CB3MyBurnoutProfileCreateNewPage) SLOT0(CB3MoviePage)
SLOT0(CB3RoadRageResultsPage) SLOT0(CB3TitleScreenPage) SLOT0(CB3SingleEventGameOptionsPage) SLOT0(CB3OnlineLobbyPage) SLOT0(CB3CreateAccount2MenuPage)
SLOT0(CB3MyBurnoutProgressPage) SLOT0(CB3EventPointsPage) SLOT0(CB3MyBurnoutProfileSavePage) SLOT0(CB3MyBurnoutRewardsCarPage) ENTRY0(CB3CheatTimeItem)
SLOT0(CB3InGameCheatPage) SLOT0(CB3RecordsSelectPage) SLOT0(CB3OnlineCrashResultsPage) SLOT0(CB3OnlineBuddiesMenuPage) SLOT0(CB3OnlineRecordsDisplayMenuPage)
SLOT0(CB3OnlineNewsMenuPage) SLOT0(CB3OnlineDupNameMenuPage) SLOT0(CB3MyBurnoutRecordsPage) SLOT0(CB3MyBurnoutDevelopmentPage) SLOT0(CB3CrashResultsPage)
SLOT0(CB3MyBurnoutSettingsAudioPage) SLOT0(CB3MultiplayerNamesPage) SLOT0(CB3MyBurnoutTrainingPage) SLOT0(CB3MainMenuPage) SLOT0(CB3CarAwardPage)
SLOT0(CB3MyBurnoutRewardsTrophiesPage) SLOT0(CB3CrashIntroPage) SLOT0(CB3LoadingScreenPage) ENTRY0(CB3CheatBoolItem) SLOT0(CB3CreateAccount1MenuPage)
SLOT0(CB3LanguageSelectPage) SLOT0(CB3MyBurnoutRewardsHeadlinesPage) SLOT0(CB3CarSelectPage) SLOT0(CB3MyBurnoutSettingsGameplayPage) SLOT0(CB3ChallengeInfoPage)
SLOT0(CB3MyBurnoutAutoSavePage) SLOT0(CB3AwardPresentationPage) SLOT0(CB3PlayVideoPage) ENTRY0(CB3CheatIntItem) SLOT0(CB3OnlineCrashRecordsMenuPage)
SLOT0(CB3OnlineLobbySelectPage) SLOT0(CB3OnlinePlayerStatsPage) SLOT0(CB3MyBurnoutProfileRenamePage) SLOT0(CB3CrashAftermathPage) SLOT0(CB3MyBurnoutProfileLoadPage)
SLOT0(CB3OnlineOptimatchOptionsPage) SLOT0(CB3OnlineLoginToLobbyPage) SLOT0(CB3MyBurnoutSettingsPage) SLOT0(CB3MyBurnoutSettingsControllerPage) SLOT0(CB3CrashNavPage)
SLOT0(CB3PartyCrashSetupPage) SLOT0(CB3BootMemoryCardPage) SLOT0(CB3OnlinePlayersMenuPage) SLOT0(CB3MultiplayerGameOptionsPage)

SLOT1(CB3OnlineOpenLobbyPage) SLOT1(CB3GenericVSelectPage) SLOT1(CB3AutoSavePage) SLOT1(CB3MyBurnoutSettingsEATraxPage) SLOT1(CB3PausePage)
SLOT1(CB3MyBurnoutProfileCreateNewPage) SLOT1(CB3OnlineLobbyPage) SLOT1(CB3CreateAccount2MenuPage) SLOT1(CB3MyBurnoutProfileSavePage) ENTRY1(CB3CheatTimeItem)
SLOT1(CB3OnlineNewsMenuPage) SLOT1(CB3MyBurnoutRecordsPage) SLOT1(CB3MyBurnoutSettingsAudioPage) SLOT1(CB3CarAwardPage) ENTRY1(CB3CheatBoolItem)
SLOT1(CB3LanguageSelectPage) SLOT1(CB3MyBurnoutRewardsHeadlinesPage) SLOT1(CB3CarSelectPage) SLOT1(CB3AwardPresentationPage) ENTRY1(CB3CheatIntItem)
SLOT1(CB3MyBurnoutProfileLoadPage) SLOT1(CB3OnlineLoginToLobbyPage) SLOT1(CB3MyBurnoutSettingsControllerPage) SLOT1(CB3CrashNavPage) SLOT1(CB3BootMemoryCardPage)

SLOT2A(CB3RaceResultsPage) SLOT2A(CB3RoadRageResultsPage) ENTRY2(CB3CheatFunctionItem) SLOT2A(CB3OnlineCrashResultsPage) SLOT2A(CB3CrashResultsPage)
SLOT2(CB3CrashAftermathPage)
SLOT3A(CB3RaceResultsPage) SLOT3A(CB3RoadRageResultsPage) ENTRY3(CB3CheatFunctionItem) ENTRY3(CB3CheatTimeItem) SLOT3A(CB3OnlineCrashResultsPage)
SLOT3A(CB3CrashResultsPage) ENTRY3(CB3CheatBoolItem) ENTRY3(CB3CheatIntItem)

// The game constructs g_screenMgr from its .CRT$XCU initialiser (0x26AED0: mov eax,0x559390; jmp 0x63B80).
extern "C" __declspec(dllexport) void *HarnessEntry()
{
    return &g_screenMgr;
}
