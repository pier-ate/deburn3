// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// Harness driver for src/audio/C_vt_003AD188.cpp (CSfxPlayer::Play and the cue tail).
#include "audio/ambientaudio.h"
#include "soundcore.standins.h"
#include "audio/sfxplayer.h"
#include "core/rdataconst.h"
extern const float g_k387C04 = 0.06f;
extern const float g_k3A69BC = 0.05f;
#include "debug/entitymgr.h"
#include "vehicle/carentity.h"
#include "game/raceobj.h"
#include "audio/audiogame.h"
#include "audio/listener.h"
#include "cg1/audioengine.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "gamemodes/modec.h"
#include "frontend/C_vt_003AB4E8.h"
#include "net/netsession_min.h"
#include "common/conv.h"
#include "audio/vehicleaudiomgr.h"
extern C_vt_003AD188 g_listenerCtl[2];
C_vt_003AD188 *volatile g_listenerPtr = &g_listenerCtl[1];
volatile bool g_resetOk;
CAudioGame *volatile g_audioGamePtr;

CB3Game g_game;
void *volatile harness_escape_race_ad188 = &g_game;
const char *GetGameBankName();
const char *volatile g_bankOut;

extern float g_boostLossVolume, g_boostGainVolume;
CSfxPlayer g_sfx;
float g_engineDuckTime, g_worldTime;
int g_audio4D53AC;
float g_audio4AE1FC, g_audio3EBFD0 = 1.0f;
float g_audio5A8558, g_audio3EC22C = 2.0f;
void *volatile harness_escape_take[] = {&g_audio5A8558, &g_audio3EC22C};
void *volatile harness_escape_ad188[] = {&g_sfx, &g_engineDuckTime, &g_worldTime, &g_boostLossVolume, &g_boostGainVolume};

SStreamGroupDef g_streamGroupDefs[22 * 15];
SStreamGroupLevel g_streamGroupLevels[15];
SStreamGroupSet *volatile g_streamSet;
void *volatile harness_escape_sg[] = {&g_streamGroupDefs, &g_streamGroupLevels};
CVec4 g_cuePos;
volatile int g_sink;
volatile int g_level, g_medal;
volatile bool g_ding;
CCarEntity *volatile g_carOther, *volatile g_carSelf;

// Globals read by UpdateStreamGroupMask (0x13F610).
CSnapSession *g_session;
char g_mode_4D4C28[0x10];
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_current is the old g_netEventSink, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_netSessionStorage[sizeof(CNetSession)];
char g_netSessionStorage[sizeof(CNetSession)];     // CNetSession has virtual members: raw storage
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CRandom g_rand4A1BE0;
void *volatile harness_escape_ev[] = {g_menuFlowStorage, g_netSessionStorage, &g_rand4A1BE0};
// 0x1ccda0: this=ESI (used twice after a call).
void CVoice::Stop() { g_coreFp(); g_coreSink = m_id; g_coreFp(); g_coreSink = m_id + flags37; }
// 0x1419a0: this=EDI (used twice after a call), left on the stack, ret 4.
void CSfxPlayer::PlayCountdownTick10(float left) { CONV_STACK(left); int v = (int)left; g_coreFp(); g_coreSink = m_tickCount + v; g_coreFp(); g_coreSink = v + (int)m_busy; g_coreFp(); g_coreSink = v; }
CRaceSetup g_tracker;
CB3FrontEnd g_frontEnd;
CLocalSlot g_localSlotA;
int g_localCountA;
CFeShowCar g_feShowCars[5];
int g_clockState;
float g_streamNearDist;
bool g_752D30, g_752D31;
signed char g_audioVolumeA;
CAudioGame *volatile g_audioPtr;
void *volatile harness_escape_mask[] = {&g_session, &g_tracker, &g_frontEnd, &g_raceState, &g_localSlotA, &g_localCountA, g_feShowCars, &g_clockState, &g_752D30, &g_752D31, &g_audioVolumeA};

// 0x54a9c: the caller (0x54700) is a realigning provider; PlayAward gets an aligned entry (R7d: its params stay on the stack).
// esc59: 0x54700 realigns to 8 (`and esp,-8`), so the provider holds a double, not a CVec4: a 16-aligned
// object here took EBX away from every callee below (esc57), moving 0x1C9E50's EBX param inside the matched
// Play 0x141010 to the stack.
static __declspec(noinline) void PlayAwardAligned()
{
    CONV_ALIGN_NEED();
    g_sfx.PlayAward(g_level, g_medal, g_level);
}

extern "C" __declspec(dllexport) void HarnessEntry(CgsID id, float vol, float pitch, int channel)
{
    SelectStreamGroupLevels(g_streamSet);    // 0x13F82E (set=EAX)
    UpdateStreamGroupMask(g_audioPtr);       // 0x13EFF2 / 0x13F0AB (one push)
    g_sfx.Play(channel, id, vol, pitch, true, 0.0f);
    g_sfx.Play(g_sfx.m_channelA, id, vol, pitch, false, 0.5f);
    g_sfx.PlayTakedownHit(0);
    g_sfx.PlayTakedownHit(g_level);
    g_sfx.Func_1401F0();
    g_sfx.PlayCount();
    g_sfx.PlayBoostLoss();              // 0x4CD13 (this=EAX)
    g_sfx.PlayBoostGain();              // 0x4CC8A (this=EAX)
    g_sfx.PlayTakedown(g_level);
    g_sfx.PlayTakedown(4);
    g_sfx.PlayMedal(g_medal, g_ding);
    g_sfx.PlayKbDelete();
    g_sfx.PlayKbMove();
    g_sfx.PlayKbSelect();
    g_sfx.Func_141400();
    g_sfx.Func_141440();
    g_sfx.Func_141480();
    g_sfx.PlayGTurn();
    g_sfx.PlayRoadshow();
    g_sfx.PlayGlobeHigh();
    g_sfx.PlayResolve();
    g_sfx.PlayIconHilite();
    g_sfx.PlayGSweep();
    g_sfx.PlayGameMade();
    g_sfx.PlayGameShut();
    g_sfx.PlayJoinedGame();
    g_sfx.PlayPlayerJoin();
    g_sfx.PlayPlayerLeft();
    g_sfx.PlayGameStart();
    g_sfx.Func_141700(g_carOther, g_carSelf);
    g_sfx.Func_140610(g_cuePos, g_carOther, g_carSelf);   // 0x198a3d (pos=EAX, other=EDX)
    g_sfx.PlayMulti();
    g_sfx.PlayNMulti();
    g_sfx.PlaySteal();
    g_sfx.PlayCashBonus();
    g_sfx.PlayHBreak();
    g_sfx.PlayCBreak();
    g_sfx.PlaySpeedUp();
    PlayAwardAligned();   // 0x1407B0 (harness-visible since esc59)
    g_bankOut = GetGameBankName();
    g_audioGamePtr->Init();
    g_resetOk = g_audioGamePtr->Func_13EA20();   // 0x1AA197: push 0x40E120
    ((CVehicleAudioMgr *)g_audioPtr)->Func_13EF40();     // 0x170e3: mov eax,0x40E120
    g_resetOk = g_listenerPtr->Reset(g_level);
    g_listenerPtr->Update();
    if (g_sfx.LoadBanks(false))
        g_sink++;
    if (g_sfx.LoadBanks(g_ding))
        g_sink++;
    g_sink++;
    g_audioGamePtr->StartTakeLoop();    // 0x1685D6 (this=EDI)
    g_audioGamePtr->UpdateTakeLoop();   // 0x13F12E: mov eax,[esp+0x18] after (this=EDI)
    g_audioGamePtr->Release();
}
const CgsID kCarPosCueB = 0xB7FC61C5E1FFF9C0ui64;
const CgsID kCarPosCue = 0xB77A0416DB9FF9C0ui64;
