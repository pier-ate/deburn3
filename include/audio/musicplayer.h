// The music player at 0x004115E8 = CSoundMgr+0x62D8 (src/audio/musicplayer.cpp): picks and plays the songs of EA Trax and of
// the user's own soundtracks, and Stryker's (the DJ's) talk. It owns the CMusicStream at +8 (audio/musicstream.h).
// audio/musicplayerdata.h has the full layout.
#ifndef AUDIO_MUSICPLAYER_H
#define AUDIO_MUSICPLAYER_H
#include "core/inobject.h"
#include "core/conv.h"                  // MATCH_VOLATILE

// m_mode must stay MATCH_VOLATILE in every file; where the game does not read the mode again after storing it, use
// SetModeForwarded.

#define g_musicOn IN_OBJECT(g_soundMgr, 0x489e, bool *)  // 0x0040FBAE
extern float g_menuMusicFadeScale;               // 0x003EC930 (0.455, .data: how loud the music of the menus is)
extern float g_sfxScaleD;               // 0x003EC934 (0.6, .data: how loud it is in modes 4/5/6)

struct CMusicPreset;                    // audio/musicpreset.h

// The player as the other modules see it.
class CMusicPlayer
{
public:
    // 0x155CB0 (out in EAX, index on the stack, ret 4; `this` is unused): reads the user soundtrack `index` of the
    // dashboard into `out`. Must stay a member: its callers keep `this` (0x84B10, 0x84BA0).
    void LoadSoundtrack(int index, CMusicPreset *out);
    void Init();                        // 0x153B00 (this in ESI; CAudioGame::Init)
    bool Release();                 // 0x153F80 (this in EDI; CAudioGame::Release)
    void StopAll();                 // 0x155330 (this in EAX)
    bool IsIdle();                      // 0x153A20 (this in EAX)
    bool IsReady();                     // 0x153A40 (this in ESI)
    void Update();                      // 0x153E50 (this in EAX)
    void Restart();                     // 0x155420 (this on the stack, ret 4)
    void PrepareSong();                 // 0x153230 (this in EAX)
    void StopDjStream();                 // 0x1552E0 (this on the stack, ret 4)
    bool PrepareStep(int a);            // 0x153BE0 (this=EAX, a on the stack, ret 4)
    void ShuffleDjOrder();                 // 0x1553D0 (this in ECX; 0x155330's tail call)
    void Stop();                        // 0x153310 (this in EBX; CSoundMgr::StopAll)
    int  NextSong();                    // 0x153660 (this in EAX; returns the song index)
    void SetModeOol(int mode);          // 0x154110 (this=ECX, mode=EAX; SetMode as a function that is called, by some of the game modes)

    // Changes what the music is for (m_mode): stops or restarts the song when the old and the new mode need it. Expanded at
    // its calls with a constant mode (0x152E0, 0x14D80, 0x67880, 0x69B90 twice, 0x848A0, ...); the same body as 0x154110.
    // Must stay as it is written: one stop body for all old modes, behind a `case 4:` of its own.
    __forceinline void SetMode(int mode) { SetModeAs<MATCH_VOLATILE int>(mode); }

    // The same without volatile: must stay for the callers where the game skips the `m_mode == 4` test on the paths
    // with no call after `m_mode = mode` (0x74940, 0x8D790).
    __forceinline void SetModeForwarded(int mode) { SetModeAs<int>(mode); }

    // The same with the mode read a second time for the "no change" test: must stay for 0x871D0 (SetMode(0)) and
    // 0x787C0 (SetMode(3)).
    __forceinline void SetModeReread(int mode) { SetModeAs2<MATCH_VOLATILE int, 1>(mode); }

    // TMode = how the body reads and writes m_mode (MATCH_VOLATILE int, or int).
    template <typename TMode> __forceinline void SetModeAs(int mode) { SetModeAs2<TMode, 0>(mode); }

    // The body of all three. kReread = 1: SetModeReread's two reads.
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
                fade = g_menuMusicFadeScale;
        }
        m_fade = fade;
        g_musicOn = (mode == 5 || mode == 6);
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
                    StopAll();
                if (m_mode != 3 && stopB) {
                    if (IsIdle() || !IsReady()) {
                        Restart();
                        restarted = true;
                    }
                    if (m_noSongForMode)
                        m_state = 11;
                    else {
                        PrepareSong();
                        m_state = 0;
                    }
                }
            }
            break;
        }
        if (m_mode == 4) {
            StopDjStream();
            if (!restarted && (!m_isBuiltIn || m_isIdle || !IsReady()))
                Restart();
            m_state = 0;
        }
    }

    __forceinline void StopTrack(bool &restarted)
    {
        if (m_state != 1) {
            StopAll();
            if (m_mode != 3) {
                if (IsIdle() || !IsReady()) {
                    Restart();
                    restarted = true;
                }
                if (m_noSongForMode)
                    m_state = 11;
                else {
                    PrepareSong();
                    m_state = 0;
                }
            }
        }
    }

    float          m_volume;            // +0x000 the music option, 0 to 1
    float          m_fade;              // +0x004 the mode's factor on the volume
    char           m_pad08[0xd0 - 0x08];
    bool           m_noSongForMode;                // +0x0D0
    char           m_padD1[0x4e8 - 0xd1];
    unsigned       m_numSongs;               // +0x4E8
    char           m_soundtrackData[0x530 - 0x4ec];
    char          *m_songs;               // +0x530
    char           m_soundtrackIndex[4];
    bool           m_isBuiltIn;               // +0x538
    char           m_pad539[0x554 - 0x539];
    int            m_song;               // +0x554
    char           m_pad558[0x564 - 0x558];
    unsigned char  m_564_0  : 1;        // +0x564
    unsigned char  m_564_1  : 1;
    unsigned char  m_paused : 1;
    unsigned char  m_564_3  : 1;
    unsigned char  m_564_4  : 1;
    unsigned char  m_564_5  : 3;
    char           m_hideSongText;
    bool           m_isIdle;               // +0x566
    char           m_pad567[0x5f4 - 0x567];
    int            m_state;             // +0x5F4
    MATCH_VOLATILE int m_mode;          // +0x5F8 0 none, 1 and 2 menus, 3 silent, 4 before a race, 5 race (must stay volatile: 0x154110 and 0x153F80 read it again after every store)
    int            m_djMenuMode;               // +0x5FC 3 and 4 let the DJ talk in the menus
    char           m_pad600[0x62D - 0x600];
    bool           m_djDone;            // +0x62D the DJ has talked for this track in the menus
};

#define g_musicPlayer IN_OBJECT(g_soundMgr, 0x62d8, CMusicPlayer *)  // 0x004115E8

#endif
