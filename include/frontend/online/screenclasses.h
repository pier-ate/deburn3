// The online screens' real classes under the names CScreenMgr uses for them. Included by frontend/screenmgr.h in front of CScreenMgr
// when SCREENMGR_REAL_SCREENS is defined, which only src/frontend/screenmgr.cpp does: it constructs g_screenMgr and so writes the vtables, and
// their slots must be the functions the screens' own files define (CB3OnlineRankingsMenuPage::Update 0xAF610, not a second name CB3OnlineRankingsMenuPageStorage::Update
// that no file defines). Every other file keeps screenmgr.h's opaque classes of the same sizes.
#ifndef FRONTEND_ONLINE_SCREENCLASSES_H
#define FRONTEND_ONLINE_SCREENCLASSES_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/lobbyroom.h"
#include "frontend/online/reportplayer.h"
#include "frontend/online/messagereply.h"
#include "frontend/online/signin.h"
#include "frontend/online/screens_xblserver.h"
#include "frontend/online/creategame.h"
// Three of these headers use the same names for different row records of their own.
#define SOnlineCell  SOnlineCellE74
#define SOnlineLabel SOnlineLabelE74
#define SOnlineRow   SOnlineRowE74
#include "frontend/online/gamebrowser.h"
#undef SOnlineCell
#undef SOnlineLabel
#undef SOnlineRow
#define SOnlineCell  SOnlineCellE7C
#define SOnlineLabel SOnlineLabelE7C
#define SOnlineRow   SOnlineRowE7C
#include "frontend/online/joingame.h"
#undef SOnlineCell
#undef SOnlineLabel
#undef SOnlineRow
#include "frontend/online/rankingchoice.h"
#include "frontend/online/gameoptions.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/screens_eatos.h"
#include "frontend/online/crashboard.h"
#include "frontend/online/friendslist.h"
#include "frontend/online/rankings.h"
#include "frontend/online/newsandterms.h"
#include "frontend/online/nameentry.h"
#include "frontend/online/lobbylist.h"
#include "frontend/online/playerstats.h"
#include "frontend/online/terms.h"
#include "frontend/online/playerlist.h"

// The second instance (g_screenMgr+0x9500) is a class of its own without overrides (see CB3OnlineTrackRecordsMenuPageStorage in screenmgr.h).
class CB3OnlineTrackRecordsMenuPageObject : public CB3OnlineCrashRecordsMenuPage
{
};

#define CB3OnlineRankingsMenuPageStorage   CB3OnlineRankingsMenuPage
#define CB3OnlineOpenLobbyPageStorage   CB3OnlineOpenLobbyPage
#define CB3OnlineMenuPageStorage   CB3OnlineMenuPage
#define CB3OnlineFeedbackPageStorage   CB3OnlineFeedbackPage
#define CB3OnlineReadMailMenuPageStorage   CB3OnlineReadMailMenuPage
#define CB3OnlineSignInPageStorage   CB3OnlineSignInPage
#define CB3OnlineConnectingPageStorage   CB3OnlineConnectingPage
#define CB3OnlineGameCreateOptionsPageStorage   CB3OnlineGameCreateOptionsPage
#define CB3OnlineOptimatchMenuPageStorage   CB3OnlineOptimatchMenuPage
#define CB3OnlineJoinGamePageStorage   CB3OnlineJoinGamePage
#define CB3OnlineSelectTrackPageStorage   CB3OnlineSelectTrackPage
#define CB3OnlineGameCreatePageStorage   CB3OnlineGameCreatePage
#define CB3OnlineGameOptionsPageStorage   CB3OnlineGameOptionsPage
#define CB3OnlineLobbyPageStorage   CB3OnlineLobbyPage
#define CB3CreateAccount2MenuPageStorage   CB3CreateAccount2MenuPage
#define CB3OnlineCrashResultsPageStorage   CB3OnlineCrashResultsPage
#define CB3OnlineBuddiesMenuPageStorage   CB3OnlineBuddiesMenuPage
#define CB3OnlineRecordsDisplayMenuPageStorage   CB3OnlineRecordsDisplayMenuPage
#define CB3OnlineNewsMenuPageStorage   CB3OnlineNewsMenuPage
#define CB3OnlineDupNameMenuPageStorage   CB3OnlineDupNameMenuPage
#define CB3CreateAccount1MenuPageStorage   CB3CreateAccount1MenuPage
#define CB3OnlineCrashRecordsMenuPageStorage   CB3OnlineCrashRecordsMenuPage
#define CB3OnlineTrackRecordsMenuPageStorage CB3OnlineTrackRecordsMenuPageObject
#define CB3OnlineLobbySelectPageStorage   CB3OnlineLobbySelectPage
#define CB3OnlinePlayerStatsPageStorage   CB3OnlinePlayerStatsPage
#define CB3OnlineLoginToLobbyPageStorage   CB3OnlineLoginToLobbyPage
#define CB3OnlinePlayersMenuPageStorage   CB3OnlinePlayersMenuPage

#endif
