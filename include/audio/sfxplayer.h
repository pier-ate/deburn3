// The sound-effect player at 0x00411560 (placeholder names). Also the front end's sound object
// (was include/frontend/fecommon.h's CFe411560 / g_fe411560).
#ifndef AUDIO_SFXPLAYER_H
#define AUDIO_SFXPLAYER_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID

struct RwSound;                         // RenderWare audio voice handle
struct CVoice;                          // audio engine voice (audio/soundparams.h)
struct CCarEntity;                      // vehicle/carentity.h
struct CVec4;                           // core/vec4.h

// The first local racer's car (0x0073C610 = g_raceState.racerPool[0] + 0x2440, i.e. its
// CRaceProgress + 0x1370). TODO(merge): a field of game/racers.h's CRaceProgress.
#define g_playerCar IN_OBJECT(g_world, 0x12dc10, CCarEntity **)  // 0x0073C610

// A playing looped voice (+0x04 of the player).
struct CSfxVoice
{
    char          pad00[0x0C];
    RwSound      *sound;                // +0x0C
    char          pad10[0x30 - 0x10];
    float         level;                // +0x30
    bool          active;               // +0x34
    char          pad35[2];
    unsigned char flags;                // +0x37 bit 0 kept on stop
};

// RenderWare audio (cdecl, outside LTCG; placeholder names).
extern "C" void RwSoundStop(RwSound *sound, int flags);        // 0x001FB100
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb);  // 0x001FB140

// Stops a voice, detaches it and clears the owner's pointer (inlined at 0x142160, 0x1521C0).
inline void ReleaseVoice(CSfxVoice *&voice)
{
    CSfxVoice *v = voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        voice = 0;
    }
}

struct CSfxPlayer
{
    bool       m_enabled;               // +0x00
    char       pad01[3];
    CSfxVoice *m_voice;                 // +0x04
    CVoice    *m_testVoiceA;            // +0x08 front-end sound test voices (0x141B00, 0x141D20)
    CVoice    *m_testVoiceB;            // +0x0C
    bool       m_verticalStarted;       // +0x10 front-end vertical-move cue played once (0x141400)
    bool       m_started;               // +0x11 front-end start cue played once (0x411571)
    bool       m_backStarted;           // +0x12 front-end back cue played once (0x411572)
    bool       m_swooshAlt;             // +0x13 alternates the two swoosh cues (0x142340)
    char       pad14[0x1C - 0x14];
    float      m_testLevel;             // +0x1C 1 for the speaker test, 0 for the effects test
    char       pad20[0x48 - 0x20];
    int        m_testTimer;             // +0x48 frames left in the sound test (3600)
    char       pad4C[0x50 - 0x4C];
    int        m_cooldown;              // +0x50 frames before 0x141F90 may play again
    char       pad54[0x60 - 0x54];
    int        m_lastTick;              // +0x60 last countdown second ticked (999 = none)
    int        m_tickCount;             // +0x64 timer ticks played (every 10th is loud)
    char       m_68;                    // +0x68
    char       m_busy;                  // +0x69 nonzero while a one-shot cue is playing
    char       pad6A[0x6C - 0x6A];
    char       m_countBusy;             // +0x6C nonzero while the COUNT cue is playing (0x140FE0)
    char       pad6D[0x78 - 0x6D];
    // +0x78/+0x7C are sound banks (Play passes them to FindBankSound 0x1C99D0); kept as int for
    // the existing cue sources. TODO(merge): make them void *m_bankA/m_bankB.
    int        m_channelA;              // +0x78
    int        m_channelB;              // +0x7C

    // 0x00140110 (this=ESI, inGame=AL): resets the cues and swaps the front-end bank (m_channelB)
    // for the game mode's bank (m_channelA) or back; false while a bank is still being released.
    bool LoadBanks(bool inGame);
    void Init();                        // 0x0013FE10 (this=EAX; registers Sound/HUD.cfg)

    // 0x00141010: plays a sound id on a channel (channel=EAX; `this` unused; ret 0x18).
    void Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade);

    void Func_141400();                 // 0x00141400 (this=EAX; front end)
    void Func_141440();                 // 0x00141440 (this=EAX; front end)
    void Func_141480();                 // 0x00141480 (this=EAX; front end, the "back" counterpart)
    void Func_141F90(float volume, float pitch);    // 0x00141F90 (this=ESI, ret 8)
    void Func_141FF0();                 // 0x00141FF0 (this=ESI)
    void StopVoice();                   // 0x00142160 (this=EDI)
    void Func_1421A0();                 // 0x001421A0 (this=ESI)
    void Func_1421D0();                 // 0x001421D0 (this=EAX)
    void Func_1423C0();                 // 0x001423C0 (this=EAX)
    void Func_1423F0();                 // 0x001423F0 (this=EAX)
    void Func_142420();                 // 0x00142420 (this=EAX)
    void Func_142450();                 // 0x00142450 (this=ESI)
    void Func_142480();                 // 0x00142480 (this=EAX)
    void PlayCountdown(int step);       // 0x001424B0 (this=EAX, step=ECX)

    // C_vt_003AD188.cpp cues (sound ids decoded from base 40).
    void PlayCount();                   // 0x00140FE0 (this=ESI) COUNT
    void PlayTakedown(int level);       // 0x00141150 (this=ESI, level=EAX) TDOWNSP, pitch by level
    void PlayMedal(int medal, bool ding);   // 0x001412B0 (this=ESI, medal=EAX, ding=CL)
    void PlayKbDelete();                // 0x00141370 (this=EAX) KBDEL
    void PlayKbMove();                  // 0x001413A0 KBMOVE
    void PlayKbSelect();                // 0x001413D0 KBSELECT
    void PlayGTurn();                   // 0x001414C0 GTURN
    void PlayRoadshow();                // 0x001414F0 ROADSHOW
    void PlayGlobeHigh();               // 0x00141520 GLOBEHIGH
    void PlayResolve();                 // 0x00141550 RESOLVE
    void PlayIconHilite();              // 0x00141580 ICONHILITE
    void PlayGSweep();                  // 0x001415B0 GSWEEP
    void PlayGameMade();                // 0x001415E0 GAMEMADE
    void PlayGameShut();                // 0x00141610 GAMESHUT
    void PlayJoinedGame();              // 0x00141640 JOINEDGAME
    void PlayPlayerJoin();              // 0x00141670 PLAYERJOIN
    void PlayPlayerLeft();              // 0x001416A0 PLAYERLEFT
    void PlayGameStart();               // 0x001416D0 GAMESTART
    void PlayMulti();                   // 0x00141750 MULTI
    void PlayNMulti();                  // 0x00141780 NMULTI
    void PlaySteal();                   // 0x001417B0 STEAL
    void PlayCashBonus();               // 0x001417E0 (this=ESI) CASH
    void PlayHBreak();                  // 0x00141810 (this=ESI) HBREAK
    void PlayCBreak();                  // 0x00141840 CBREAK
    void PlaySpeedUp();                 // 0x00141870 SPEEDUP
    // +0x38: the takedown cue's volume (0x140D30). TODO(header): a float field inside pad20.
    float &TakedownVolume() { return *(float *)(pad20 + (0x38 - 0x20)); }
    void PlayTakedownHit(int level);    // 0x00140D30 (this=ESI, level=EAX) TDOWN, pitch by level
    // 0x00140480: a positional cue for two cars (this on the stack, pos=EAX, other on the stack,
    // car=EDX, ret 8). Sets +0x54 to 30 frames.
    void Func_140480(const CVec4 &pos, CCarEntity *other, CCarEntity *car);
    // 0x00140610: the same cue with the second sound (kCarPosCueB), cooldown +0x50, volume +0x5C (this and other on the stack, pos=EAX, car=EDX, ret 8).
    void Func_140610(const CVec4 &pos, CCarEntity *other, CCarEntity *car);
    // 0x00141700: Func_140480 at `car`'s position (this and other on the stack, car=EDX, ret 8).
    void Func_141700(CCarEntity *other, CCarEntity *car);

    void Func_1401F0();                     // 0x001401F0 (this on the stack, ret 4): per-frame tick
    void PlayTimerTick(float volume);       // 0x001418A0 (this=ESI, ret 4)
    void PlayAward(int kind, int award, int extra);   // 0x001407B0 (this=EAX, ret 0xC; called by CB3HUDPrimaryMessage::Refresh)
    void PlayCountdownTick5(float left);    // 0x00141950 (this=EDI, ret 4)
    void PlayCountdownTick10(float left);   // 0x001419A0 (this=EDI, ret 4)
    void StartSpeakerTest();                // 0x00141B00 (this on the stack, ret 4)
    void StartEffectsTest();                // 0x00141D20 (this on the stack, ret 4)
    void PlayIntro();                       // 0x00142200 (this on the stack, ret 4)
    void PlaySwoosh();                      // 0x00142340 (this=ESI)
    void PlayCash();                        // 0x00142390 (this=EAX)
    void PlayBoostLoss();                   // 0x00140EF0 (this=EAX) BOOSTLOSS
    void PlayBoostGain();                   // 0x00140DF0 (this=EAX) boost bar cue played twice
};

#define g_sfx IN_OBJECT(g_soundMgr, 0x6250, CSfxPlayer *)  // 0x00411560

// esc683: g_sfx.Play through an inline candidate, for callers with a realigned (`and esp`) frame. Such a caller
// calling Play (or a cue member) directly takes FindSound 0x1C9E50's id out of EBX in the whole-program link
// (tools/hubscan.py named 21 objects); the call expanded from a __forceinline helper does not (esc568's rule).
// The caller's own code is the same either way.
static __forceinline void SfxPlayInline(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    g_sfx.Play(channel, id, volume, pitch, loop, fade);
}
// The cue members need a plain helper each, next to the caller (`static __forceinline void RowMoveCue() {
// g_sfx.Func_141400(); }`). A template over the member pointer (`template <void (CSfxPlayer::*Cue)()> ..
// (g_sfx.*Cue)();`) expands to the same call but does NOT give the register back (measured: C_vt_003AC06C Slot0
// 0x871D0, widgets_007 Slot0 0xEA220).

#endif
