// The music player at 0x004115E8 = CSoundMgr+0x62D8 (methods around 0x153000-0x155720,
// src/audio/audio_020.cpp, not decompiled yet). It owns the CMusicStream at +8
// (audio/musicstream.h). Only what the front end and the audio TUs touch; names are placeholders.
// Was include/frontend/musicplayer.h.
#ifndef AUDIO_MUSICPLAYER_H
#define AUDIO_MUSICPLAYER_H
#include "core/inobject.h"
#include "core/conv.h"                  // MATCH_VOLATILE

// m_mode is MATCH_VOLATILE in every TU (one class layout for the whole program); a caller whose inlined
// SetMode forwards the just-stored mode uses SetModeForwarded.

#define g_musicFlag_40FBAE IN_OBJECT(g_soundMgr, 0x489e, bool *)  // 0x0040FBAE
extern float g_sfxScaleC;               // 0x003EC930 (0.455, .data: the normal music fade)
extern float g_sfxScaleD;               // 0x003EC934 (0.6, .data: the fast fade, modes 4/5/6)

struct CMusicPreset;                    // audio/musicpreset.h

class CMusicPlayer
{
public:
    // 0x155CB0 (out in EAX, index on the stack, ret 4; `this` is unused): reads the user soundtrack `index` of the
    // dashboard into `out`. The unused `this` is what the callers spill (0x84B10, 0x84BA0).
    void LoadSoundtrack(int index, CMusicPreset *out);
    void Init();                        // 0x153B00 (this in ESI; CAudioGame::Init)
    bool Func_153F80();                 // 0x153F80 (this in EDI; CAudioGame::Release)
    void Func_155330();                 // 0x155330 (this in EAX)
    bool IsIdle();                      // 0x153A20 (this in EAX)
    bool IsReady();                     // 0x153A40 (this in ESI)
    void Update();                      // 0x153E50 (this in EAX; p112_aud)
    void Restart();                     // 0x155420 (this on the stack, ret 4)
    void Func_153230();                 // 0x153230 (this in EAX)
    void Func_1552E0();                 // 0x1552E0 (this on the stack, ret 4)
    bool Func_153BE0(int a);            // 0x153BE0 (this=EAX, a on the stack, ret 4; p314_audi)
    void Func_1553D0();                 // 0x1553D0 (this in ECX; 0x155330's tail call)
    void Stop();                        // 0x153310 (this in EBX; CSoundMgr::StopAll)
    int  NextSong();                    // 0x153660 (this in EAX; returns the song index)
    void SetModeOol(int mode);          // 0x154110 (this=ECX, mode=EAX; the out-of-line copy of SetMode, called by the group C modes; p43_hot)

    // Inlined with a constant mode (0x152E0, 0x14D80, 0x67880, 0x69B90 twice, 0x848A0, ...); the same
    // general body as the out-of-line 0x154110 (SetModeOol). Matching rule (m18, esc17): the old modes
    // share ONE stop body behind a distinct `case 4:` arm. With a constant mode that arm folds to
    // nothing but keeps the 5-entry jump table, and the stop body exists once, so the mode constant is
    // counted once and stays an immediate. Five per-case StopTrack copies (the earlier header) put
    // the constant in a callee-saved register; shared labels alone lower to a range check.
    __forceinline void SetMode(int mode) { SetModeAs<MATCH_VOLATILE int>(mode); }

    // The copy whose just-stored mode the compiler forwards: the game skips the `m_mode == 4` test on
    // the paths with no call after `m_mode = mode` (0x74940, 0x8D790). g1: it was the same SetMode
    // with the field's volatile dropped per TU (MUSIC_MODE_VOLATILE defined empty), which gives the
    // class two layouts: the whole-program link keeps one and both callers lost the forwarding.
    __forceinline void SetModeForwarded(int mode) { SetModeAs<int>(mode); }

    // (f43d) The copy that reads the mode twice before the store: `old` is set after `restarted` and the
    // "no change" test reads the member again (`if (m_mode == mode) return;`, as the out-of-line 0x154110
    // does with its `cmp eax,[esi+0x5F8]`), both as plain int reads, so they are one load whose value is
    // copied into old's register: `mov eax,[m_mode]; cmp eax,edi; mov byte [restarted],0; mov esi,eax` ..
    // `lea eax,[esi-1]` for the switch (0x871D0 SetMode(0), 0x787C0 SetMode(3)). SetMode's single read gives
    // `dec eax` and no copy (0x14860, 0x14D80, 0x67880, 0x6C280, 0x8D790 MATCH with it). The later tests
    // stay volatile reads.
    __forceinline void SetModeReread(int mode) { SetModeAs2<MATCH_VOLATILE int, 1>(mode); }

    // TMode = how the body reads and writes m_mode (MATCH_VOLATILE int, or int).
    template <typename TMode> __forceinline void SetModeAs(int mode) { SetModeAs2<TMode, 0>(mode); }

    // kReread = 1: SetModeReread's two plain reads (the conditions on it fold in the front end, so the
    // kReread = 0 body is the old single-read one).
    template <typename TMode, int kReread> __forceinline void SetModeAs2(int mode)
    {
        TMode &m_mode = (TMode &)this->m_mode;
        int old;
        if (!kReread)
            old = m_mode;
        bool restarted = false;
        if (kReread)
            old = *(int *)&this->m_mode;
        bool stopB = true;
        bool stopA = stopB;
        float fade;
        if (mode == 5) {
            m_paused = 1;
            fade = g_sfxScaleD;
        } else {
            m_paused = 0;
            if (mode == 4 || mode == 6)
                fade = g_sfxScaleD;
            else
                fade = g_sfxScaleC;
        }
        m_fade = fade;
        g_musicFlag_40FBAE = (mode == 5 || mode == 6);
        if (kReread ? *(int *)&this->m_mode == mode : old == mode)
            return;

        m_mode = mode;
        switch (old) {
        case 4:
            if (mode == 5 && m_state != 13) {
                stopB = false;
                stopA = false;
            }
            // fall through
        case 1:
        case 2:
        case 3:
        case 5:
            if (m_state != 1 || mode == 4) {
                if (stopA)
                    Func_155330();
                if (m_mode != 3 && stopB) {
                    if (IsIdle() || !IsReady()) {
                        Restart();
                        restarted = true;
                    }
                    if (m_d0)
                        m_state = 11;
                    else {
                        Func_153230();
                        m_state = 0;
                    }
                }
            }
            break;
        }
        if (m_mode == 4) {
            Func_1552E0();
            if (!restarted && (!m_538 || m_566 || !IsReady()))
                Restart();
            m_state = 0;
        }
    }

    __forceinline void StopTrack(bool &restarted)
    {
        if (m_state != 1) {
            Func_155330();
            if (m_mode != 3) {
                if (IsIdle() || !IsReady()) {
                    Restart();
                    restarted = true;
                }
                if (m_d0)
                    m_state = 11;
                else {
                    Func_153230();
                    m_state = 0;
                }
            }
        }
    }

    char           m_00[4];
    float          m_fade;              // +0x004
    char           m_08[0xd0 - 0x08];
    bool           m_d0;                // +0x0D0
    char           m_d1[0x4e8 - 0xd1];
    unsigned       m_4e8;               // +0x4E8
    char           m_4ec[0x530 - 0x4ec];
    char          *m_530;               // +0x530
    char           m_534[4];
    bool           m_538;               // +0x538
    char           m_539[0x554 - 0x539];
    int            m_554;               // +0x554
    char           m_558[0x564 - 0x558];
    unsigned char  m_564_0  : 1;        // +0x564
    unsigned char  m_564_1  : 1;
    unsigned char  m_paused : 1;
    unsigned char  m_564_3  : 1;
    unsigned char  m_564_4  : 1;
    unsigned char  m_564_5  : 3;
    char           m_565;
    bool           m_566;               // +0x566
    char           m_567[0x5f4 - 0x567];
    int            m_state;             // +0x5F4
    MATCH_VOLATILE int m_mode;          // +0x5F8 (re-read after every store in the original; plain int loses MATCH 0x154110 / 0x153F80, esc173)
};

#define g_musicPlayer IN_OBJECT(g_soundMgr, 0x62d8, CMusicPlayer *)  // 0x004115E8

#endif
