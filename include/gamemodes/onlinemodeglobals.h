// What the online game modes ("group C") need besides their classes (gamemodes/gamemode.h): the lobby client, network
// player records, rankings, and the globals and functions they use.
#ifndef GAMEMODES_ONLINEMODEGLOBALS_H
#define GAMEMODES_ONLINEMODEGLOBALS_H

#include "core/inobject.h"
#include "core/defs.h"
#include "cg1/raceclock.h"
#include "gamemodes/gamemode.h"
#include "net/netsession.h"
#include "gamemodes/racestats.h"
#include "vehicle/carentity.h"
#include "game/input.h"
#include "race/playerflow.h"
#include "rw/rwcore.h"
#include "frontend/fefade.h"


#define g_raceClock IN_OBJECT(g_world, 0, CRaceClock *)  // 0x0060EA00 (the clock object at the start of the entity manager)
#define g_raceClockHeld IN_OBJECT(g_world, 0x144330, bool *)  // 0x00752D30
#define g_waitsForTrack IN_OBJECT(g_world, 0x144331, bool *)  // 0x00752D31
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
#define g_modeOnlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
// 0x005A375A is g_onlineMenus (net/sessionhost.h, frontend/online/onlinefe.h).
#define g_frameTimerMode IN_OBJECT(g_game, 0x2e1f0, int *)  // 0x004D5390 (app/racetask.h)


// The lobby client as the game modes call it: through its table of virtual functions (0x3AC6F8), so probably through a
// base class. CLobbyClient has none here; this view declares the slots that are used. Cast with LobbyIface().
class CLobbyIface
{
public:
    virtual void Construct();
    virtual void Destruct();
    virtual void Update();
    virtual void GetLobbyStatus();
    virtual void Prepare();
    virtual void Release();
    virtual void GetMemoryRequirements();
    virtual void SetMemoryBuffer();
    virtual void ConnectToServer();
    virtual void DisconnectFromServer();
    virtual void LogInToServer();
    virtual void CreateGame();
    virtual void Join();
    virtual void LeaveCurrentGame();
    virtual void EndGame();
    virtual void ForAllGames();
    virtual void GetNumPlayersInLobby();
    virtual void GetPlayerInLobby();
    virtual void ForAllPlayersInLobby();
    virtual void ForAllPlayers();
    virtual void AbortRequest();
    virtual void GetAddressText();
    virtual void GetLobbyStatusAgain();
    virtual void IsLoggedIn();
    virtual void GetGameID();
    virtual void StartGame();
    virtual void HasLaunched();
    virtual void LaunchComplete();
    virtual void SendBytesChat();
    virtual void PopMessage();
    virtual void GetHostPlayerId();
    virtual void GetOwnPlayerId();
    virtual void FindUserByMail();
    virtual void FindUserByName();
    virtual void RegisterServerDisconnectCallback();
    virtual void GetSessionKey();
    virtual void GetRoomUserIn();
    virtual void ForAllLobbys();
    virtual void SelectRoom();
    virtual void RequestNews();
    virtual void GetAlternateAccountName();
    virtual bool IsGameOwner();                                 // slot 41, 0x1BC7D0
    virtual void SetGameParams();
    virtual void ChangeGame();
    virtual void GetGameParams();
    virtual void GetGameInfo();
    virtual void StartListGames();
    virtual void ListGames();
    virtual void SendChat();
    virtual void RegisterChatMessageCallback();
    virtual void KickPlayer();
    virtual void GetCurrentLobbyName();
    virtual bool AmIInGame();                                 // slot 52, 0x1BC7F0
};
inline CLobbyIface &LobbyIface() { return reinterpret_cast<CLobbyIface &>(g_netSession.m_lobby); }

void UpdateComboCollidingPairs(struct SFxObj *recorder);        // 0x0017ACE0 (recorder=EAX: CRaceProgress::crashRecorder)

bool ModeReturnTrue();                  // 0x00029800 (ICF'd `return true` override)

// Comparator of two ranking entries (0x2B330): the higher key first, at equal keys the lower tie value.
struct SRankEntry { int m_key; int m_pad; int m_tie; };
int CompareRankEntries(const SRankEntry *a, const SRankEntry *b);

extern unsigned char g_playerOrder[8];  // 0x003C84C0 (0..7)
extern int g_playerScore[8];            // 0x004A1CD4

// Two cars, seen through a few of their members: g_firstPlayerCar is the first car of the players on this console, g_firstNetworkCar
// the first car of the players on other consoles; the counts say how many of each kind there are. They are
// m_localCars, m_networkCars and m_numCars of the entity table (CVehicleBank, vehicle/vehiclebank.h). m_racerIndex: the racer whose crash the car is in.
// A CPlayerCarView is a car (CPlayerCar, vehicle/playercar.h) with only three members named; the sound, the world and the entity
// table use it as well as the network code. Both globals have this type, but a network car takes 0x1560 bytes (CBankCarB,
// vehicle/vehiclebank.h), not 0x4AD0: do not index g_firstNetworkCar.
struct CPlayerCarView                       // 0x4AD0 bytes
{
    char m_pad[0x210];
    char m_crashed;                     // +0x210 (CCarEntity::m_crashed, m_streamSection: the slot is the player's car)
    char m_pad211[0x216 - 0x211];
    signed char m_streamSection;        // +0x216
    char m_pad217;
    char m_racerIndex;                          // +0x218
    char m_pad219[0x4AD0 - 0x219];
};
#ifndef OWN_g_firstPlayerCar
#define g_firstPlayerCar IN_OBJECT(g_world, 0x59490, CPlayerCarView *)  // 0x00667E90
#else
extern CPlayerCarView g_firstPlayerCar;  // 0x00667E90
#endif
#define g_firstNetworkCar IN_OBJECT(g_world, 0x695b0, CPlayerCarView *)  // 0x00677FB0
#define g_numPlayers IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90
#define g_numNetworkCars IN_OBJECT(g_world, 0x123598, int *)  // 0x00731F98

// Ranking entry with a time as its key (0x2B370 comparator): the lower key first, at equal keys the lower tie value.
struct SRankEntryF { int m_pad; float m_key; int m_tie; };
int CompareRankEntriesF(const SRankEntryF *a, const SRankEntryF *b);   // 0x0002B370 (qsort comparator, cdecl)

#define g_netStartReceived IN_OBJECT(g_netSession, 0x30dec, bool *)  // 0x005A376C
#define g_netStartTime IN_OBJECT(g_netSession, 0x30de4, float *)  // 0x005A3764
#define g_netClockSync IN_OBJECT(g_netSession, 0x30d10, class CNetClockSync *)  // 0x005A3690 (cg1/netclock.h)
#define g_netMsgPairs IN_OBJECT(g_netSession, 0x30d90, class CNetMsgPairTable *)  // 0x005A3710 (cg1/netclock.h)
#define g_sessionClock IN_OBJECT(g_netSession, 0x30d98, float *)  // 0x005A3718
#define g_netStartOwner IN_OBJECT(g_netSession, 0x30de8, int *)  // 0x005A3768 (player id the lobby step last handled)
void FeExitScreenWhenIdle();            // 0x00072480 (frontend/screens/raceintro.cpp)
#define g_localFinishState IN_OBJECT(g_world, 0x12cea8, int *)  // 0x0073B8A8 (inside racerPool[0]: +0x16D8)
#define g_replayPlaying IN_OBJECT(g_world, 0x144333, bool *)  // 0x00752D33 (game/input.h)
#include "frontend/menuflow.h"          // 0x00567822 is g_menuFlow.m_onlineLoginToLobby.m_returnToLobby

// The game mode message of a network player (CNetPlayer::m_modeMsg) as 0x2B100 writes it: the flags at +0x1640
// (bit 0 pending, bit 1 stale), +0x1642/+0x1643/+0x1650 bytes, a stamp at +0x164C.
struct CNetPlayerCtl
{
    char           m_pad0000[0x1640];
    unsigned char  m_flags;             // +0x1640
    char           m_pad1641;
    unsigned char  m_reliable;              // +0x1642
    unsigned char  m_type;              // +0x1643
    char           m_pad1644[8];
    unsigned short m_stamp;             // +0x164C
    char           m_pad164e[2];
    unsigned char  m_event;              // +0x1650
};
// Send all players a game mode status (what each bit does: COnlineRaceMode::SetGameModeStatusMessageArrived 0x2B0D0).
void SendLeaveCountdown();              // 0x0002B100 (no arguments): status 1
void SendLeaveNow();             // 0x0002B190 status 2, all leave for the menus
void SendLeaveCancelled();             // 0x0002B220 status 4, takes status 1 back
void ReceiveSnapshot();                 // 0x0002AEA0

// A player's lobby record (the local player's at 0x57C398, another's at CNetPlayer +0x4B8). It begins with the player's name, which
// is read through casts; only the team is named here.
struct CPlayerKey
{
    char m_pad[0x32];
    bool m_onRedTeam;                          // +0x32 (0x57C3CA)
};
#define g_localPlayerKey IN_OBJECT(g_netSession, 0x9a18, CPlayerKey *)  // 0x0057C398

void HandleCrashReset(CRaceProgress *progress);  // 0x00197840 (progress=ESI)
void DetachNextPart(CRacer *racer);     // 0x00023CF0 (racer=EAX; gamemodes/gamemode.cpp)
bool UpdateSyncResults();                      // 0x0002AB80 (no arguments): the results of all players are in; keeps our own
void ReturnToFrontEndIfNeeded();        // 0x0002B030 (no arguments)
// 200-byte blocks copied by 0x2AB80 (0x0073B8A0 sits inside racerPool[0]).
struct SBlock200 { int m_d[50]; };
#define g_localFinishedScore IN_OBJECT(g_world, 0x12cea0, SBlock200 *)  // 0x0073B8A0
#define g_keptFinishedScore IN_OBJECT(g_screenMgr, 0xbcd4, SBlock200 *)  // 0x00565064

#define g_localFinishTime IN_OBJECT(g_world, 0x12ceac, float *)  // 0x0073B8AC (racerPool[0] +0x16DC: the local racer's finish time)
#define g_localCrashScore IN_OBJECT(g_world, 0x12cf38, int *)  // 0x0073B938 (racerPool[0] +0x1768)
#define g_worldReady IN_OBJECT(g_game, 0x2e1ec, bool *)  // 0x004D538C
#define g_introRunning1 IN_OBJECT(g_game, 0x295c7, bool *)  // 0x004D0767
#define g_introRunning2 IN_OBJECT(g_game, 0x2a217, bool *)    // 0x004D13B7
#define g_ambientMuted IN_OBJECT(g_soundMgr, 0x4970, bool *)  // 0x0040FC80
int __stdcall PlaceByFinishTime(float key, int id);   // 0x0002B4C0 (ret 8): the place of player `id` with the finish time `key`, 7 if absent

// Score functions called by the online modes' OnRaceCarCollision (0x29F30); they are in score.cpp.
bool ConfirmGrinding(CRacer *a, CRacer *b);                                 // 0x00197EA0 (a=ECX, b=EAX; returns AL)
bool ConfirmTradePaint(CCarEntity *a, CCarEntity *b, float strength, bool flag);     // 0x00197D20 (a=EAX, b=EBX, two stack arguments, caller pops; returns AL)
bool ConfirmSlam(CCarEntity *a, bool shunt, CCarEntity *b, float strength);      // 0x00197BE0 (shunt=AL, a=ECX, b=EDI, strength on the stack, caller pops; returns AL)
int __stdcall PlaceByScore(int key, int id);   // 0x0002B3B0 (ret 8): the place of (score, player id) among the lobby sorted by CompareRankEntries, 7 if absent
bool __stdcall UpdateWaitInitCountdownClient(CB3OnlineStageLogic *mode);   // 0x0002A440 (mode on the stack, ret 4): clock sync once per frame; returns whether the start time has come (g_netStartReceived)
void PostHello(CNetMsgHeader *m);       // 0x00102C70 (m=EAX; src/net/networkplayer.cpp)
bool UpdateRacing();                      // 0x0002A5D0: the race online, once per frame; returns whether the player here has finished
void ScoreUpdate(CRaceProgress *progress);   // 0x001935F0 (progress=EAX; CB3Score::Update)
void SyncSnapshotToSession();           // 0x0002AF10: copies the received snapshot's header into the session, then restarts the race clock


// Used by the state machines (Update) of the online crash modes.
bool __stdcall UpdateWaitInitCountdownHost(CB3OnlineStageLogic *mode);  // 0x0002A180 (mode on the stack, ret 4): per-frame lobby step, returns true to advance
bool UpdateSyncReplay(CB3OnlineTurnBasedCrashLogic *mode);   // 0x0002AD10 (mode in EBX): passes the best replay round; true when done
bool UpdateSendResults();                      // 0x0002A720: sends our result to all players; always returns true
// Net message at +0x1640 of a network player: one event byte (src/net/netmsggamemodestatus.cpp has the same definition).
struct CNetMsgGameModeStatus : CNetMsgHeader
{
    unsigned char status;        // +0x10

    void Post(unsigned char ev);        // 0x000FBD50 (this=EAX, ev=DL)
};

struct CB3HUDManager;
void __stdcall HudInitModeWidgets(CB3HUDManager *hud);   // 0x00052CE0 (hud on the stack, ret 4; src/hud/hudmanager.cpp)
void UpdateCarDamage();                  // 0x00023DE0 (no arguments; src/gamemodes/gamemode.cpp)

#endif
