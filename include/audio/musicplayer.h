// The music player at 0x004115E8 = CSoundMgr+0x62D8 (methods around 0x153000-0x155720,
// src/audio/audio_020.cpp, not decompiled yet). It owns the CMusicStream at +8
// (audio/musicstream.h). Only what the front end and the audio TUs touch; names are placeholders.
// Was include/frontend/musicplayer.h.
#ifndef AUDIO_MUSICPLAYER_H
#define AUDIO_MUSICPLAYER_H

extern bool g_musicFlag_40FBAE;         // 0x0040FBAE

class CMusicPlayer
{
public:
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

    // Inlined everywhere (0x152E0, 0x69B90 twice, ...). The original switch lists each old mode
    // separately: the jump table has five entries that all reach the same code.
    __forceinline void SetMode(int mode)
    {
        int old = m_mode;
        bool restarted = false;
        m_paused = 0;
        m_fade = 0.455f;
        g_musicFlag_40FBAE = false;
        if (old == mode)
            return;

        m_mode = mode;
        switch (old) {
        case 1: StopTrack(restarted); break;
        case 2: StopTrack(restarted); break;
        case 3: StopTrack(restarted); break;
        case 4: StopTrack(restarted); break;
        case 5: StopTrack(restarted); break;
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
    volatile int   m_mode;              // +0x5F8 (re-read after every store in the original)
};

extern CMusicPlayer g_musicPlayer;      // 0x004115E8

#endif
