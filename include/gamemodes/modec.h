// What the online game modes ("group C") need besides their classes (gamemodes/gamemode.h): the lobby client, network
// player records, rankings, and the globals and functions they use.
#ifndef GAMEMODES_MODEC_H
#define GAMEMODES_MODEC_H

#include "core/inobject.h"
#include "core/defs.h"
#include "cg1/raceclock.h"
#include "gamemodes/gamemode.h"
#include "net/netsession_min.h"
#include "gamemodes/racestats.h"
#include "vehicle/carentity.h"
#include "game/input.h"
#include "race/playerflow.h"
#include "rw/rwcore.h"
#include "frontend/fefade.h"


#define g_raceClock IN_OBJECT(g_world, 0, CRaceClock *)  // 0x0060EA00 (the clock object at the start of the entity manager)
#define g_raceClockHeld IN_OBJECT(g_world, 0x144330, bool *)  // 0x00752D30
#define g_racePaused IN_OBJECT(g_world, 0x144331, bool *)  // 0x00752D31
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
#define g_modeOnlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
// 0x005A375A is g_onlineMenus (net/sessionhost.h, frontend/online/onlinefe.h).
#define g_frameTimerMode IN_OBJECT(g_game, 0x2e1f0, int *)  // 0x004D5390 (app/racetask.h)


// The lobby client as the game modes call it: through its table of virtual functions (0x3AC6F8), so probably through a
// base class. CLobbyClient has none here; this view declares the slots that are used. Cast with LobbyIface().
class CLobbyIface
{
public:
    virtual void Slot00();
    virtual void Slot01();
    virtual void Slot02();
    virtual void Slot03();
    virtual void Slot04();
    virtual void Slot05();
    virtual void Slot06();
    virtual void Slot07();
    virtual void Slot08();
    virtual void Slot09();
    virtual void Slot10();
    virtual void Slot11();
    virtual void Slot12();
    virtual void Slot13();
    virtual void Slot14();
    virtual void Slot15();
    virtual void Slot16();
    virtual void Slot17();
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    virtual void Slot31();
    virtual void Slot32();
    virtual void Slot33();
    virtual void Slot34();
    virtual void Slot35();
    virtual void Slot36();
    virtual void Slot37();
    virtual void Slot38();
    virtual void Slot39();
    virtual void Slot40();
    virtual bool IsGameOwner();                                 // slot 41, 0x1BC7D0
    virtual void Slot42();
    virtual void Slot43();
    virtual void Slot44();
    virtual void Slot45();
    virtual void Slot46();
    virtual void Slot47();
    virtual void Slot48();
    virtual void Slot49();
    virtual void Slot50();
    virtual void Slot51();
    virtual bool IsConnected();                                 // slot 52, 0x1BC7F0
};
inline CLobbyIface &LobbyIface() { return reinterpret_cast<CLobbyIface &>(g_netSession.m_lobby); }


// The racer's flag at +0x15D6 and pointer at +0x15DC (0x28FF0: a target for the boost drain).
inline bool  RacerHasTarget(CRacer *racer) { return *((char *)racer + 0x15D6) != 0; }
inline int   RacerTarget(CRacer *racer) { return *(int *)((char *)racer + 0x15DC); }

// A racer's 16-bit value at +0x18C8 (copied into the mode's per-player table by 0x2BFE0).
inline short &RacerPoints(CRacer *racer) { return *(short *)((char *)racer + 0x18C8); }
// The racer's pointer at +0x1348 (an effect object; tested by 0x29D10 and 0x28FF0).
inline void *&RacerEffect(CRacer *racer) { return *(void **)((char *)racer + 0x1348); }
void UpdateComboCollidingPairs(void *effect);        // 0x0017ACE0 (effect=EAX)

bool ModeReturnTrue();                  // 0x00029800 (ICF'd `return true` override)

// Comparator of two ranking entries (0x2B330).
struct SRankEntry { int m_key; int m_pad; int m_tie; };
int CompareRankEntries(const SRankEntry *a, const SRankEntry *b);

extern unsigned char g_playerOrder[8];  // 0x003C84C0 (0..7)
extern int g_playerScore[8];            // 0x004A1CD4

// Local-player records (0x667E90, 0x677FB0; +0x218 holds a player id) and the counts that say
// whether each exists (0x731F90, 0x731F98).
struct CLocalSlot                       // 0x4AD0 bytes
{
    char m_pad[0x218];
    char m_id;                          // +0x218
    char m_pad219[0x4AD0 - 0x219];
};
#ifndef OWN_g_localSlotA
#define g_localSlotA IN_OBJECT(g_world, 0x59490, CLocalSlot *)  // 0x00667E90
#else
extern CLocalSlot g_localSlotA;  // 0x00667E90
#endif
#define g_localSlotB IN_OBJECT(g_world, 0x695b0, CLocalSlot *)  // 0x00677FB0
#define g_localCountA IN_OBJECT(g_world, 0x123590, int *)  // 0x00731F90
#define g_localCountB IN_OBJECT(g_world, 0x123598, int *)  // 0x00731F98

// Float-keyed ranking entry (0x2B370 comparator): descending float key, then descending tie value.
struct SRankEntryF { int m_pad; float m_key; int m_tie; };
int CompareRankEntriesF(const SRankEntryF *a, const SRankEntryF *b);   // 0x0002B370 (qsort comparator, cdecl)

#define g_netStartReceived IN_OBJECT(g_netSession, 0x30dec, bool *)  // 0x005A376C
#define g_netStartTime IN_OBJECT(g_netSession, 0x30de4, float *)  // 0x005A3764
#define g_sessionClock IN_OBJECT(g_netSession, 0x30d98, float *)  // 0x005A3718
#define g_netStartOwner IN_OBJECT(g_netSession, 0x30de8, int *)  // 0x005A3768 (player id the lobby step last handled)
void FeExitScreenWhenIdle();            // 0x00072480 (frontend/screens/screens_003.cpp)
#define g_localFinishState IN_OBJECT(g_world, 0x12cea8, int *)  // 0x0073B8A8 (inside racerPool[0]: +0x16D8)
#define g_noFrontEndReturn IN_OBJECT(g_world, 0x144333, bool *)  // 0x00752D33 (game/input.h)
#include "frontend/menuflow.h"          // 0x00567822 is g_menuFlow.m_state630.m_82

// Racer fields touched by 0x29780 (racer+0x111C and +0x1188: two running totals).
inline int &RacerTotalA(CRacer *racer) { return *(int *)((char *)racer + 0x111C); }
inline int &RacerTotalB(CRacer *racer) { return *(int *)((char *)racer + 0x1188); }

// Per-player send-control block of the network player record (0x2B100): byte flags at +0x1640
// (bit 0 pending, bit 1 resend), +0x1642/+0x1643/+0x1650 bytes, a stamp at +0x164C.
struct CNetPlayerCtl
{
    char           m_pad0000[0x1640];
    unsigned char  m_flags;             // +0x1640
    char           m_pad1641;
    unsigned char  m_1642;              // +0x1642
    unsigned char  m_1643;              // +0x1643
    char           m_pad1644[8];
    unsigned short m_stamp;             // +0x164C
    char           m_pad164e[2];
    unsigned char  m_1650;              // +0x1650
};
void MarkPlayersPending();              // 0x0002B100 (no arguments)
void MarkPlayersPending2();             // 0x0002B190 (as above, state byte 2)
void MarkPlayersPending4();             // 0x0002B220 (as above, state byte 4)
void ReceiveSnapshot();                 // 0x0002AEA0

// A record at 0x57C398 (or at a racer's +0x4B8 owner record) whose byte +0x32 picks the order
// 0x29830 hands out.
struct CPlayerKey
{
    char m_pad[0x32];
    bool m_32;                          // +0x32 (0x57C3CA)
};
#define g_localPlayerKey IN_OBJECT(g_netSession, 0x9a18, CPlayerKey *)  // 0x0057C398

// A view of CB3StageLogic's vtable with the signatures the base class leaves out: slot 29 takes a racer,
// slot 37 returns an int (CB3StageLogic declares them void / argument-less). Cast with ModeIface().
class CModeIface
{
public:
    virtual void Construct();
    virtual void Prepare();
    virtual void Update();
    virtual void UpdateCameras();
    virtual void Release();
    virtual void Destruct();
    virtual void StartLoadingTrack();
    virtual void Slot07();
    virtual void HasStageFinished();
    virtual void StartReplay();
    virtual void GetHUDType();
    virtual void GetRacePositionType();
    virtual void GetResultsPageType();
    virtual void GetTitleType();
    virtual void GetAIMode();
    virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags();
    virtual void GetResultsPageString();
    virtual void OnCrashStart();
    virtual void OnPreCrashReset();
    virtual void OnPostCrashReset();
    virtual void OnNonFatalCollision();
    virtual void OnPropHit();
    virtual void OnTakedown();
    virtual void OnBoostStart();
    virtual void OnRaceCarCollision();
    virtual void OnRaceCarStartNewLap();
    virtual void OnWorldPrepared();
    virtual void UpdateLoading();
    virtual void OnSlot29(CRacer *racer);                       // slot 29 (+0x74)
    virtual void OnNetworkCarDeath();
    virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged();
    virtual void ClearUpCrash();
    virtual void PlayerCarShouldResetAtFrontOfPack();
    virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual void GetOfflineGameModeType();
    virtual int  GetOnlineGameModeType();                                      // slot 37 (+0x94)
    virtual void IsTurnBased(); virtual void IsCooperative(); virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying();
    virtual void UseCrashBattleScoring(); virtual void Slot43(); virtual void IsRoadRage(); virtual void IsCrashType();
    virtual void Slot46(); virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered();
    virtual void Slot50b(); virtual void Slot51b(); virtual void AllowRestartButton(); virtual void CanEndEarly();
    virtual void SetFirstResultsPageContinuePressed(); virtual void SetSecondResultsPageContinuePressed(); virtual void IsUsingTakedownCamera(); virtual void GetGameModeScore();
    virtual void GetTotalScore();
    virtual void IncrementTotalScore(int value);                             // slot 59 (+0xEC; takes the slot 57 result)
};
inline CModeIface &ModeIface(CB3StageLogic *m) { return *reinterpret_cast<CModeIface *>(m); }

void HandleCrashReset(CRaceProgress *progress);  // 0x00197840 (progress=ESI)
void DetachNextPart(CRacer *racer);     // 0x00023CF0 (racer=EAX; gamemodes_003)
bool UpdateSyncResults();                      // 0x0002AB80 (no arguments): every recent player has a lobby slot; saves a block
void ReturnToFrontEndIfNeeded();        // 0x0002B030 (no arguments)
// 200-byte blocks copied by 0x2AB80 (0x0073B8A0 sits inside racerPool[0]).
struct SBlock200 { int m_d[50]; };
#define g_localFinishedScore IN_OBJECT(g_world, 0x12cea0, SBlock200 *)  // 0x0073B8A0
#define g_keptFinishedScore IN_OBJECT(g_screenMgr, 0xbcd4, SBlock200 *)  // 0x00565064

#define g_localFinishTime IN_OBJECT(g_world, 0x12ceac, float *)  // 0x0073B8AC (racerPool[0] +0x16DC: the local racer's score)
#define g_localCrashScore IN_OBJECT(g_world, 0x12cf38, int *)  // 0x0073B938 (racerPool[0] +0x1768)
#define g_worldReady IN_OBJECT(g_game, 0x2e1ec, bool *)  // 0x004D538C
#define g_race_4D0767 IN_OBJECT(g_game, 0x295c7, bool *)  // 0x004D0767 / 0x004D13B7
#define g_race_4D13B7 IN_OBJECT(g_game, 0x2a217, bool *)    // 0x004D13B7
#define g_40FC80 IN_OBJECT(g_soundMgr, 0x4970, bool *)  // 0x0040FC80
int __stdcall PlaceByScoreF(float key, int id);   // 0x0002B4C0 (ret 8): the local player's place among the lobby, 7 if absent

// Score functions called by the online modes' V25 (0x29F30); they are in score.cpp.
bool ConfirmGrinding(CRacer *a, CRacer *b);                                 // 0x00197EA0 (a=ECX, b=EAX; returns AL)
bool ConfirmTradePaint(CCarEntity *a, CCarEntity *b, int d, bool flag);       // 0x00197D20 (a=EAX, b=EBX, two stack arguments, caller pops; returns AL)
bool ConfirmSlam(CCarEntity *a, bool flag, CCarEntity *b, int d);       // 0x00197BE0 (flag=AL, a=ECX, b=EDI, d on the stack, caller pops; returns AL)
int __stdcall PlaceByScore(int key, int id);   // 0x0002B3B0 (ret 8): the place of (score, player id) among the lobby sorted by CompareRankEntries, 7 if absent
bool __stdcall UpdateWaitInitCountdownClient(CModeCOnline *mode);   // 0x0002A440 (mode on the stack, ret 4): per-frame online clock sync and host-migration check; returns g_netStartReceived
void PostMsg0A(CNetMsgHeader *m);       // 0x00102C70 (m=EAX; src/net/networkplayer.cpp)
bool UpdateRacing();                      // 0x0002A5D0: online lobby per-frame upkeep (race scores, pad wake-up, all racers finished?)
void ScoreUpdate(CRaceProgress *progress);   // 0x001935F0 (progress=EAX; CB3Score::Update)
void SyncSnapshotToSession();           // 0x0002AF10: copies the received snapshot's header into the session, then restarts the race clock


// Used by the state machines (V02) of the online crash modes.
bool __stdcall UpdateWaitInitCountdownHost(CModeCOnline *mode);  // 0x0002A180 (mode on the stack, ret 4): per-frame lobby step, returns true to advance
bool UpdateSyncReplay(CB3OnlineTurnBasedCrashLogic *mode);   // 0x0002AD10 (mode in EBX): snapshot received?
bool UpdateSendResults();                      // 0x0002A720: returns true when the front end is ready to continue
// Net message at +0x1640 of a network player: one event byte (src/net/netmsgcarevent.cpp has the same definition).
struct CNetMsgCarEvent : CNetMsgHeader
{
    unsigned char event;        // +0x10

    void Post(unsigned char ev);        // 0x000FBD50 (this=EAX, ev=DL)
};

struct CB3HUDManager;
void __stdcall HudInitModeWidgets(CB3HUDManager *hud);   // 0x00052CE0 (hud on the stack, ret 4; src/hud/hudmanager.cpp)
void UpdateCarDamage();                  // 0x00023DE0 (no arguments; src/gamemodes/gamemodes_003.cpp)

#endif
