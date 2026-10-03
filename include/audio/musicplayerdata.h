// Full layout of the music player at 0x004115E8 (CMusicPlayer, audio/musicplayer.h), as far as
// src/audio/audio_020.cpp uses it, plus the methods of that TU that audio/musicplayer.h does not
// declare. Placeholder names. TODO(merge): fold the fields and methods into CMusicPlayer; this
// header exists because include/audio/musicplayer.h is not owned by the audio_020 pass.
#ifndef AUDIO_MUSICPLAYERDATA_H
#define AUDIO_MUSICPLAYERDATA_H

#include "audio/musicplayer.h"
#include "audio/musicstream.h"
#include "cg1/audiostream.h"
#include "core/random.h"
#include "core/defs.h"

// A handle the player keeps while a cue plays (+0x5EC); the engine-core object at 0x1CB1C0 /
// 0x1CB210 (not identified).
struct CSoundHandle
{
    bool IsActive();                    // 0x001CB210 (this=ECX, returns AL)
    void Stop();                        // 0x001CB1C0 (this=ESI)
};

// 0x0040B318 = g_soundMgr + 8: the audio engine's stream pool (CSoundStreams, audio/soundmgr.h).
extern CAudioStreamPool g_audioStreamPool;

extern CRandom g_rand4A1BE0;           // 0x004A1BE0 (the Int() step is inlined everywhere)

// Shuffles `count` bytes in place (0x001556C0, this-like pointer in ESI and count in EDI).
void ShuffleBytes(unsigned count, unsigned char *bytes);

// 0x00155060 (stdcall, ret 0xC): "tracks\<language><region>.xwb" of a track's sound bank.
void __stdcall BuildTrackBankPath(CgsID track, char *path);

// Path pieces (pointer tables in .data, 0x003EC8D8-0x003EC908; placeholder names).
extern const char *g_bankDir;               // 0x003EC8D8 "tracks\"
extern const char *g_bankExt;               // 0x003EC8E8 ".xwb"
extern const char *g_bankRegion[3];         // 0x003EC8EC "DJUS" "DJEU" "DJAS"
extern const char *g_bankLanguage[9];       // 0x003EC8F8 "E_" "E_" "J_" "G_" "F_" ...
extern int g_language;                      // 0x0045B9BC

class CMusicPlayerImpl
{
public:
    // 0x001538D0 (this=EAX): the stream is playing or there is no stream at all.
    bool Func_1538D0();
    // 0x00153580 (this=EAX): size of the current song.
    int  Func_153580();
    // 0x00153890 (this=ECX): the stream is running.
    bool Func_153890();
    // 0x001532D0 (this=EAX): requests a resume.
    void Func_1532D0();
    // 0x00154370 (this=EDI): drops the cue handle.
    void ReleaseHandle();

    char           m_00[4];             // +0x000
    float          m_fade;              // +0x004
    CMusicStream   m_stream;            // +0x008 (also g_musicPlayer + 8)
    char           m_d0[0x538 - 0xD0];  // +0x0D0
    bool           m_useStream;         // +0x538 0 = the DirectSound stream (m_stream), 1 = m_streamObj
    char           m_539[3];
    CAudioStream  *m_streamObj;         // +0x53C
    char           m_540[4];
    int            m_streamState;       // +0x544 (2 = playing, 6 = stopped)
    char           m_548[4];
    int            m_54c;               // +0x54C
    char           m_550[4];
    int            m_554;               // +0x554
    char           m_558[0x564 - 0x558];
    unsigned char  m_564_0 : 1;         // +0x564 bit 0 = resume requested
    unsigned char  m_564_1 : 7;
    char           m_565;               // +0x565
    bool           m_566;               // +0x566
    char           m_567[0x56C - 0x567];
    bool           m_56c;               // +0x56C
    char           m_56d[0x5AC - 0x56D];
    unsigned char  m_order[0x26];       // +0x5AC shuffled song order
    char           m_5d2[0x5E0 - 0x5D2];
    CAudioStream  *m_streamObj2;        // +0x5E0
    char           m_5e4[0x5EC - 0x5E4];
    CSoundHandle  *m_handle;            // +0x5EC
    char           m_5f0[0x614 - 0x5F0];
    char           m_614;               // +0x614
    unsigned char  m_615;               // +0x615 first song of the shuffled order
    char           m_616[2];
    unsigned       m_flags618;          // +0x618 bit 2 = handle owned
    char           m_61c[0x630 - 0x61C];
};

#endif
