// The sound-effect player at 0x00411560: the sounds of the menus, of the HUD's messages, counts and awards, and of the sound
// test in the options.
#ifndef AUDIO_SFXPLAYER_H
#define AUDIO_SFXPLAYER_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID
#include "audio/soundids.h"             // SOUND_SELECT ..

struct RwSound;                         // RenderWare audio voice handle
struct CVoice;                          // audio engine voice (audio/soundparams.h)
struct CCarEntity;                      // vehicle/carentity.h
struct CVec4;                           // core/vec4.h

// The first local racer's car (0x0073C610 = g_raceState.racerPool[0] + 0x2440, i.e. its
// CRaceProgress + 0x1370).
#define g_playerCar IN_OBJECT(g_world, 0x12dc10, CCarEntity **)  // 0x0073C610

// The kinds of award messages (SAwardRow::kind, hud/primarymessage.cpp): they choose the animation and the sound (PlayAward).
enum EAwardKind
{
    AWARDKIND_GOOD_NEWS    = 1,         // LAP LEADER, TOOK 1st
    AWARDKIND_CRASHED      = 3,         // the player crashed or was taken out
    AWARDKIND_TAKEDOWN     = 4,         // by the player
    AWARDKIND_ESCAPE       = 5,
    AWARDKIND_CRASH_STUNT  = 6,
    AWARDKIND_HIT          = 7,         // by the player: SLAM, SHUNT, SIDESWIPE
    AWARDKIND_CONTACT      = 8,         // RUBBIN', TAILGATING, NUDGE
    AWARDKIND_BAD_NEWS     = 9,         // SLAM by another, ELIMINATED; SPEED UP is one too
    AWARDKIND_BRONZE_MEDAL = 10,
    AWARDKIND_SILVER_MEDAL = 11,
    AWARDKIND_GOLD_MEDAL   = 12,
    AWARDKIND_BOOST_SKILL  = 13,        // DRIFT, AIR, ONCOMING, NEAR MISS
    AWARDKIND_TARGET       = 14,        // a target or trophy reached
    AWARDKIND_CASH_1       = 15,        // 15 to 23: what a pick-up of a crash event gives, from the smallest cash bonus up
    AWARDKIND_CASH_2       = 16,
    AWARDKIND_CASH_3       = 17,
    AWARDKIND_MULTIPLIER_1 = 18,
    AWARDKIND_MULTIPLIER_2 = 19,
    AWARDKIND_BOOST        = 20,
    AWARDKIND_CRASHBREAKER = 21,
    AWARDKIND_HEARTBREAKER = 22,
    AWARDKIND_STEALER      = 23,
    AWARDKIND_TEXT_BOX     = 24         // only a text of the small message bar: may take several lines (hud/hudscore.cpp)
};

// The level of a takedown (PlayTakedown, PlayTakedownHit): how many cars at once, in the order of the messages from
// AWARD_DOUBLE_TAKEDOWN and AWARD_AFTERTOUCH_TAKEDOWN on. In a World Tour Road Rage the takedowns beyond the third target count
// as levels too.
enum ETakedownLevel
{
    TAKEDOWNLEVEL_SINGLE   = 0,
    TAKEDOWNLEVEL_DOUBLE   = 1,
    TAKEDOWNLEVEL_TRIPLE   = 2,
    TAKEDOWNLEVEL_FOUR_WAY = 3,
    TAKEDOWNLEVEL_TOTAL    = 4
};

// One of the sound player's voices, looped or not (the same object as audio/soundparams.h's CVoice).
struct CSfxVoice
{
    char          pad00[0x0C];
    RwSound      *sound;                // +0x0C
    char          pad10[0x30 - 0x10];
    float         startDelay;                // +0x30
    bool          active;               // +0x34
    char          pad35[2];
    unsigned char flags;                // +0x37 bit 0 kept on stop
};

// RenderWare audio (cdecl).
extern "C" void RwSoundPlay(RwSound *sound, int flags);        // 0x001FB100
extern "C" void RwSoundSetWave(RwSound *sound, void *cb);  // 0x001FB140

// Stops a voice, detaches it and clears the owner's pointer (inlined at 0x142160, 0x1521C0).
inline void ReleaseVoice(CSfxVoice *&voice)
{
    CSfxVoice *v = voice;
    if (v) {
        RwSoundPlay(v->sound, 0);
        RwSoundSetWave(v->sound, 0);
        v->active = false;
        v->startDelay = 0.0f;
        v->flags &= 1;
        voice = 0;
    }
}

// The player. The ids of its sounds are their names in base 40 (CgsID), given in capitals below.
struct CSfxPlayer
{
    bool       m_inGame;               // +0x00 in an event, not in the menus (LoadBanks): which bank the cues of the menus come from
    char       m_01;                    // +0x01 only cleared
    char       pad02[2];
    CSfxVoice *m_noiseVoice;                // +0x04 the noise of the car viewer: PlayStaticNoise starts it, StopStaticNoise stops it
    CVoice    *m_testVoiceA;            // +0x08 front-end sound test voices (0x141B00, 0x141D20)
    CVoice    *m_testVoiceB;            // +0x0C
    bool       m_verticalStarted;       // +0x10 VERTICAL has been started in this frame: not twice (Update clears these three)
    bool       m_selectStarted;               // +0x11 the same for SELECT
    bool       m_backStarted;           // +0x12 the same for BACK
    bool       m_swooshAlt;             // +0x13 alternates the two swoosh cues (0x142340)
    int        m_unusedTimer;                    // +0x14 counted down by Update, never set
    char       pad18[4];
    float      m_testLevel;             // +0x1C volume of the sound test: the speaker test starts at 1, the effects test fades in from 0 (20 frames)
    // The volumes of the messages. They must be real members: the compiler then knows that two of them never overlap.
    float      m_popup;                 // +0x20 "Popup Message Volume" and so on: the names of Sound/HUD.cfg
    float      m_position;              // +0x24
    float      m_lap;                   // +0x28
    float      m_touch;                 // +0x2C
    float      m_slam;                  // +0x30
    float      m_slammed;               // +0x34
    float      m_takenDown;             // +0x38
    float      m_takenOut;              // +0x3C
    float      m_crashEscape;           // +0x40
    float      m_crashBonus;            // +0x44
    int        m_testTimer;             // +0x48 frames left in the sound test (3600)
    char       pad4C[0x50 - 0x4C];
    int        m_cooldown;              // +0x50 frames before the slam sound (and 0x141F90) may play again
    int        m_shuntCooldown;         // +0x54 frames before the shunt sound may play again
    float      m_shunt3D;               // +0x58 "3d Shunt Vol"
    float      m_slam3D;                // +0x5C "3d Slam Vol"
    int        m_lastTick;             // +0x60 last countdown second ticked (999 = none)
    int        m_tickCount;             // +0x64 ticks of PlayTimerTick played (every 10th is loud)
    char       m_paint2Delay;                    // +0x68 frames until PAINT2 follows PAINT1
    char       m_busy;                  // +0x69 frames in which some of the cues are not started again (1 to 20, whatever their length)
    char       m_satNavDelay;           // +0x6A frames before the sat nav's opening sound may play again (30)
    char       m_unusedDelay;                    // +0x6B counted down by Update, never set
    char       m_countBusy;             // +0x6C frames before the COUNT cue may play again (2; 0x140FE0)
    char       pad6D[0x70 - 0x6D];
    int        m_lastPlayers;           // +0x70 players in the lobby last frame (-1: not known yet)
    int        m_timeMark;              // +0x74 the time mark the last mark cue was for (hud/timewidget.cpp; 2 at the start)
    void      *m_gameBank;              // +0x78 the bank of the game mode's sounds, and
    void      *m_frontEndBank;          // +0x7C of the front end's; one of the two is loaded, the other is 0

    // 0x00140110 (this=ESI, inGame=AL): resets the cues and swaps the front-end bank (m_frontEndBank)
    // for the game mode's bank (m_gameBank) or back; false while a bank is still being released.
    bool LoadBanks(bool inGame);
    void Init();                        // 0x0013FE10 (this=EAX; registers Sound/HUD.cfg)

    // 0x00141010: plays a sound of a bank, or with 0 of any loaded bank (bank=EAX; `this` unused; ret 0x18). onVoice: on one of
    // the 140 voices, else on one of the 16 channels; delay: seconds before it starts.
    void Play(void *bank, CgsID id, float volume, float pitch, bool onVoice, float delay);

    void PlayVertical();                 // 0x00141400 (this=EAX; front end)
    void PlaySelect();                 // 0x00141440 (this=EAX; front end)
    void PlayBack();                 // 0x00141480 (this=EAX; front end, the "back" counterpart)
    void PlayTallySwoosh(float volume, float pitch);    // 0x00141F90 (this=ESI, ret 8)
    void PlayTallyCount();                 // 0x00141FF0 (this=ESI) COUNT once; no loop
    void PlayStaticNoise();                   // 0x00142020 (this on the stack, ret 4)
    void StopStaticNoise();                   // 0x00142160 (this=EDI)
    void PlayPointsCount();                 // 0x001421A0 (this=ESI)
    void PlayPointsTotal();                 // 0x001421D0 (this=EAX)
    void PlayPointsMulti();                 // 0x001423C0 (this=EAX)
    void PlayTrophy();                 // 0x001423F0 (this=EAX)
    void PlayDing();                 // 0x00142420 (this=EAX)
    void PlayPaint();                 // 0x00142450 (this=ESI)
    void PlayTickBox();                 // 0x00142480 (this=EAX)
    void PlayTakedownRow(int row);        // 0x001424B0 (this=EAX, row=ECX) the row 1 to 4 of the takedown summary

    // sfxplayer.cpp cues (sound ids decoded from base 40).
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
    void PlayTakedownHit(int level);    // 0x00140D30 (this=ESI, level=EAX) TDOWN, pitch by level
    // 0x00140480: a positional cue for two cars (this on the stack, pos=EAX, other on the stack,
    // car=EDX, ret 8). Sets +0x54 to 30 frames.
    void PlayShunt(const CVec4 &pos, CCarEntity *other, CCarEntity *car);
    // 0x00140610: the same cue with the second sound (kSlamSound), cooldown +0x50, volume +0x5C (this and other on the stack, pos=EAX, car=EDX, ret 8).
    void PlaySlam(const CVec4 &pos, CCarEntity *other, CCarEntity *car);
    // 0x00141700: PlayShunt at `car`'s position (this and other on the stack, car=EDX, ret 8).
    void PlayShuntAtCar(CCarEntity *other, CCarEntity *car);

    void Update();                     // 0x001401F0 (this on the stack, ret 4): per-frame tick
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

// g_sfx.Play from an inline function. Must be used instead of a direct call by callers that align their stack frame to 16
// bytes: a direct call there changes the registers of FindSound 0x1C9E50 for the whole program.
static __forceinline void SfxPlayInline(void *bank, CgsID id, float volume, float pitch, bool onVoice, float delay)
{
    g_sfx.Play(bank, id, volume, pitch, onVoice, delay);
}
// The cue members need a plain helper each, next to the caller (`static __forceinline void RowMoveCue() {
// g_sfx.PlayVertical(); }`); a template over the member pointer does not do.

#endif
