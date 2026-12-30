// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// Harness driver for src/audio/sfxplayer.cpp (CSfxPlayer::Play and the cue tail).
#include "core/inobject.h"
#include "audio/carscrape.h"
#include "soundcore.standins.h"
#include "audio/sfxplayer.h"
#include "core/rdataconst.h"
extern const float g_k387C04 = 0.06f;       // (q37x: no longer defined in sfxplayer.cpp)
extern const float g_k3A69BC = 0.05f;
#include "world/entitymgr.h"
#include "vehicle/carentity.h"
#include "game/b3game.h"
#include "audio/audiogame.h"
#include "audio/listener.h"
#include "cg1/audioengine.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "gamemodes/onlinemodeglobals.h"
#include "frontend/carview.h"
#include "net/netsession.h"
#include "common/conv.h"
#include "audio/vehicleaudiomgr.h"
extern CB3SoundListener g_listenerCtl[2];
CB3SoundListener *volatile g_listenerPtr = &g_listenerCtl[1];
volatile bool g_resetOk;
CAudioGame *volatile g_audioGamePtr;

CB3Game g_game;
void *volatile harness_escape_race_ad188 = &g_game;
const char *GetGameBankName();
const char *volatile g_bankOut;

extern float g_boostLossVolume, g_boostGainVolume;
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C
float g_soundPitchScale = 1.0f;
extern float g_takeFadeSeconds;
void *volatile harness_escape_take[] = {&g_takeFadeSeconds};
void *volatile harness_escape_ad188[] = {&g_sfx, &g_engineDuckTime, &g_worldTime, &g_boostLossVolume, &g_boostGainVolume};

extern SStreamGroupDef g_streamGroupDefs[];     // q18x: src/audio/audiogame.cpp has it
SStreamGroupLevel g_streamGroupLevels[16];
SStreamGroupSet *volatile g_streamSet;
void *volatile harness_escape_sg[] = {&g_streamGroupDefs, &g_streamGroupLevels};
CVec4 g_cuePos;
volatile int g_sink;
volatile int g_level, g_medal;
volatile bool g_ding;
CCarEntity *volatile g_carOther, *volatile g_carSelf;

// Globals read by UpdateStreamGroupMask (0x13F610).
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_current is the old g_netEventSink, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_netSessionStorage[sizeof(CNetSession)];
char g_netSessionStorage[sizeof(CNetSession)];     // CNetSession has virtual members: raw storage
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CRandom g_soundRandom;
void *volatile harness_escape_ev[] = {g_menuFlowStorage, g_netSessionStorage, &g_soundRandom};
// 0x1ccda0: this=ESI (used twice after a call).
void CVoice::Stop() { g_coreFp(); g_coreSink = m_id; g_coreFp(); g_coreSink = m_id + flags37; }
// 0x1419a0: this=EDI (used twice after a call), left on the stack, ret 4.
void CSfxPlayer::PlayCountdownTick10(float left) { CONV_STACK(left); int v = (int)left; g_coreFp(); g_coreSink = m_tickCount + v; g_coreFp(); g_coreSink = v + (int)m_busy; g_coreFp(); g_coreSink = v; }
#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18
extern float g_streamNearDist;
#define g_optionMusicVolume IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5
CAudioGame *volatile g_audioPtr;
void *volatile harness_escape_mask[] = {&g_session, &g_carViewer, &g_frontEnd, &g_raceState, &g_firstPlayerCar, &g_numPlayers, g_feShowCars, &g_clockState, &g_raceClockHeld, &g_waitsForTrack, &g_optionMusicVolume};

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
    g_sfx.Play((void *)channel, id, vol, pitch, true, 0.0f);
    g_sfx.Play(g_sfx.m_gameBank, id, vol, pitch, false, 0.5f);
    g_sfx.PlayTakedownHit(0);
    g_sfx.PlayTakedownHit(g_level);
    g_sfx.Update();
    g_sfx.PlayCount();
    g_sfx.PlayBoostLoss();              // 0x4CD13 (this=EAX)
    g_sfx.PlayBoostGain();              // 0x4CC8A (this=EAX)
    g_sfx.PlayTakedown(g_level);
    g_sfx.PlayTakedown(4);
    g_sfx.PlayMedal(g_medal, g_ding);
    g_sfx.PlayKbDelete();
    g_sfx.PlayKbMove();
    g_sfx.PlayKbSelect();
    g_sfx.PlayVertical();
    g_sfx.PlaySelect();
    g_sfx.PlayBack();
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
    g_sfx.PlayShuntAtCar(g_carOther, g_carSelf);
    g_sfx.PlaySlam(g_cuePos, g_carOther, g_carSelf);   // 0x198a3d (pos=EAX, other=EDX)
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
    g_resetOk = g_audioGamePtr->PrepareStep();   // 0x1AA197: push 0x40E120
    ((CVehicleAudioMgr *)g_audioPtr)->UpdateGameAudio();     // 0x170e3: mov eax,0x40E120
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
extern const CgsID kSlamSound;
extern const CgsID kShuntSound;

// ---- the driver of audio_005.cpp before the merge (tools/filemerge.py) ----
extern "C" __declspec(dllexport) void HarnessEntry_audio_005()
{
    PlayFlash();                     // 0x168483
    g_sink++;
}
// ---- the driver of audio_006.cpp before the merge (tools/filemerge.py) ----
extern void *volatile harness_escape_sfx;
extern "C" __declspec(dllexport) void HarnessEntry_audio_006()
{
    g_sfx.StartSpeakerTest();           // 0x82B3F: push 0x411560
    g_sink++;
}

// ---- the driver of audio_007.cpp before the merge (tools/filemerge.py) ----
extern "C" __declspec(dllexport) void HarnessEntry_audio_007()
{
    g_sfx.StartEffectsTest();           // 0x82B00: push 0x411560
    g_sink++;
}

// ---- the driver of audio_008.cpp before the merge (tools/filemerge.py) ----
float g_vol, g_pitch;

extern "C" __declspec(dllexport) void HarnessEntry_audio_008(int k)
{
    g_sfx.PlayTallySwoosh(1.0f, 1.0f);      // 0xB5DF3: mov esi,0x411560
    g_sfx.PlayTallySwoosh(g_vol, g_pitch);
    g_sfx.PlayTallyCount();
    g_sink++;
}

// ---- the driver of audio_009.cpp before the merge (tools/filemerge.py) ----
extern const CgsID kStaticLoopSound;
void *volatile harness_escape2 = &g_audioRandom;
extern "C" __declspec(dllexport) void HarnessEntry_audio_009(CSfxPlayer *o)
{
    o->PlayStaticNoise();                     // 0xC07CF
    g_sink++;
}

// ---- the driver of audio_011.cpp before the merge (tools/filemerge.py) ----
extern "C" __declspec(dllexport) void HarnessEntry_audio_011()
{
    g_sfx.PlayIntro();                  // 0xE48CA: push 0x411560
    g_sfx.PlaySwoosh();                 // 0xE8EB5: mov esi,0x411560
    g_sfx.PlayCash();                   // 0xE8F5C: mov eax,0x411560
    g_sink++;
}

// ---- the driver of audio_012.cpp before the merge (tools/filemerge.py) ----
extern "C" __declspec(dllexport) void HarnessEntry_audio_012(int k)
{
    g_sfx.PlayPointsMulti();
    g_sfx.PlayTrophy();
    g_sfx.PlayDing();
    g_sfx.PlayPaint();
    g_sfx.PlayTickBox();
    g_sink++;
}
