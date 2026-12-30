// The classes of all online screens. Included by frontend/screenmgr.h in front of CScreenMgr when SCREENMGR_REAL_SCREENS is
// defined, which only src/frontend/screenmgr.cpp does: it constructs g_screenMgr and so writes the vtables, and their slots must
// be the functions the screens' own files define. For every other file CScreenMgr only has places of the same sizes (CScreenPlace).
#ifndef FRONTEND_ONLINE_SCREENCLASSES_H
#define FRONTEND_ONLINE_SCREENCLASSES_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/lobbyroom.h"
#include "frontend/online/reportplayer.h"
#include "frontend/online/messagereply.h"
#include "frontend/online/signin.h"
#include "frontend/online/connecting.h"
#include "frontend/online/creategame.h"
#include "frontend/online/gamebrowser.h"
#include "frontend/online/joingame.h"
#include "frontend/online/rankingchoice.h"
#include "frontend/online/gameoptions.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/createaccount.h"
#include "frontend/online/crashboard.h"
#include "frontend/online/friendslist.h"
#include "frontend/online/rankings.h"
#include "frontend/online/newsandterms.h"
#include "frontend/online/nameentry.h"
#include "frontend/online/lobbylist.h"
#include "frontend/online/playerstats.h"
#include "frontend/online/terms.h"
#include "frontend/online/playerlist.h"

// The second instance (g_screenMgr+0x9500) is a class of its own without overrides; the game shares one function table
// (0x3AC084) between the two. frontend/onlineflowscreens.h's CB3OnlineTrackRecordsMenuPage declares its Open.
class CB3OnlineTrackRecordsMenuPageObject : public CB3OnlineCrashRecordsMenuPage
{
};

#define CB3OnlineLoginToLobbyPageStorage   CB3OnlineLoginToLobbyPage

#endif
