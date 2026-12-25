// Full layout of the music player at 0x004115E8 (CMusicPlayer, audio/musicplayer.h), as far as
// src/audio/audio_020.cpp uses it, plus the methods of that TU that audio/musicplayer.h does not
// declare. Placeholder names. TODO(merge): fold the fields and methods into CMusicPlayer; this
// header exists because include/audio/musicplayer.h is not owned by the audio_020 pass.
#ifndef AUDIO_MUSICPLAYERDATA_H
#define AUDIO_MUSICPLAYERDATA_H

#include "core/inobject.h"
#include "audio/musicplayer.h"
#include "core/conv.h"                  // MATCH_VOLATILE
#include "audio/musicstream.h"
#include "cg1/audiostream.h"
#include "core/random.h"
#include "core/defs.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"

// A handle the player keeps while a cue plays (+0x5EC); the engine-core object at 0x1CB1C0 /
// 0x1CB210 (not identified).
struct CSoundHandle
{
    bool IsActive();                    // 0x001CB210 (this=ECX, returns AL)
    void Stop();                        // 0x001CB1C0 (this=ESI)
};

// 0x0040B318 = g_soundMgr + 8: the audio engine's stream pool (CSoundStreams, audio/soundmgr.h).
#define g_audioStreamPool IN_OBJECT(g_soundMgr, 0x8, CAudioStreamPool *)  // 0x0040B318

extern CRandom g_rand4A1BE0;           // 0x004A1BE0 (the Int() step is inlined everywhere)

// Shuffles `count` bytes in place (0x001556C0, this-like pointer in ESI and count in EDI).
void ShuffleBytes(unsigned count, unsigned char *bytes);
// Same for 16-bit entries (0x00153AA0, ptr in ESI, count in EDI).
void ShuffleShorts(unsigned count, unsigned short *items);
// The 44 music entries (0x003EC450; the count is g_musicPreset.count).
extern CMusicEntry g_musicEntries[44];

// 0x00155060 (stdcall, ret 0xC): "tracks\<language><region>.xwb" of a track's sound bank.
void __stdcall BuildTrackBankPath(CgsID track, char *path);

class CMusicPlayerImpl;

// 0x001550B0 (not decompiled; ret 0x14): loads the track's bank; `b` arrives in EBX and `a` in ESI.
void __stdcall LoadTrackBank(int *b, int *a, CgsID track, char *path, bool kind, bool flag);

// 0x001551E0 (ret 4, not decompiled): builds the path of the track bank of the current event into `path`.
void __stdcall Func_1551E0(char *path);

// 0x00155630 (ret 8; `a` in EAX, `b` in EDI; `player` is unused): picks the bank for the current
// track of the event/vehicle picker (g_widgetMgr+0x70).

// Path pieces (pointer tables in .data, 0x003EC8D8-0x003EC908; placeholder names).
extern const char *g_awdDir;                // 0x003EC8D0 (first %s of "%s%s%d.awd")
extern const char *g_awdName;               // 0x003EC8D4
extern const CgsID kMusicCueSoundId;        // 0x0039D468 (rdata)
// Music volume scales (0x003EC928.., with g_sfxScaleA/B in input/options.h) and their defaults
// (0x003EC938: pairs, CMusicPlayer::Init copies entries 0, 2, 4, 6).
extern float g_sfxScaleC;                   // 0x003EC930 (0.455)
extern float g_sfxScaleD;                   // 0x003EC934 (0.6)
extern float g_sfxScaleDefaults[];          // 0x003EC938
// Path pieces of the EATrax soundtrack files (0x1537C0: "%s%s%s%s" into CMusicPlayerImpl+0x4C4).
extern const char *g_eaTraxDir;             // 0x003EC438 "tracks\"
extern const char *g_eaTraxSuffix;          // 0x003EC43C "_EATrax"
extern const char *g_eaTraxLow;             // 0x003EC444 "0" (songs 0..0x15)
extern const char *g_eaTraxHigh;            // 0x003EC448 "1"
extern const char *g_eaTraxExt;             // 0x003EC44C ".xwb"
extern const char *g_eaTraxMatch;           // 0x003EC440 "EATraxD" (needle looked for in the song path at +0x4C4)
extern const char *g_bankDir;               // 0x003EC8D8 "tracks\"
extern const char *g_bankExt;               // 0x003EC8E8 ".xwb"
extern const char *g_bankDjWww;             // 0x003EC8DC "djwww" (p96_aud)
extern const char *g_bankDjGen;             // 0x003EC8E0 "djgen" (p96_aud)
extern const char *g_bankDjRace;            // 0x003EC8E4 "djrace" (p109_aud)
extern const char *g_bankRegion[3];         // 0x003EC8EC "DJUS" "DJEU" "DJAS"
extern const char *g_bankLanguage[12];      // 0x003EC8F8 "E_" "E_" "J_" "G_" "F_" ...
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
    // 0x00155630 (this on the stack, unused; `a` in EAX, `b` in EDI, path on the stack; ret 8): picks
    // the bank for the current track of the event/vehicle picker (g_widgetMgr+0x70). Declared
    // (path, b, a) (esc125): the caller sets a (EAX) up before b (EDI) = b declared before a, and the
    // stack param declared first keeps the a=EAX/b=EDI split; (a, path, b) had the reverse set-up order.
    void PickTrackBank(char *path, int *b, int *a);
    // 0x00153500 (this=EAX): resumes playback (sets the resume request, un-pauses the stream).
    void Func_153500();
    // 0x00154270 (this=ESI): starts the looped cue voice once the cue bank is loaded (p96_aud).
    void Func_154270();
    // 0x001554A0 (this on the stack, unused; a=EAX, path=ECX, b=EDX; ret 4): picks a random bank path (p96_aud).
    // Declared (b, path, a): that order gives the game's a=EAX/b=EDX (esc129).
    void Func_1554A0(char *path, int *b, int *a);
    // 0x00154370 (this=EDI): drops the cue handle.
    void ReleaseHandle();
    // 0x00154460 (this=ESI): drops the cue's sound bank; false while the cue is still busy.
    bool Func_154460();
    // 0x001543B0 (this=ESI): the cue bank load tail (p60_hot: added, not decompiled).
    bool Func_1543B0();
    // 0x001544C0 / 0x00154A70 (this on the stack, ret 4), 0x00154800 / 0x00152F30 (this=EAX): per-mode
    // steps of CMusicPlayer::Update (p112_aud, not decompiled).
    bool HandleActive();                // 0x154350 (this=EAX): the cue handle (+0x5EC) exists and is active
    void Func_1544C0();
    void Func_154A70();
    void Func_154800();
    void Func_152F30();
    // 0x00152ED0 (this=EAX): stops both players, resets the entry flags from g_options.
    bool Func_152ED0();
    // 0x00153950 (this=EBX, count=EAX): rebuilds the shuffled song order.
    void BuildOrder(int count);
    // 0x001539B0 (this=EAX, song=ESI): selects a song in the order.
    void Func_1539B0(int song);
    // 0x001530D0 (this=EAX): advances the stream state machine (not decompiled).
    void Func_1530D0();
    // 0x00152E00 (this on the stack, ret 4): resets the player to its start-up state (CMusicPlayer::Init).
    void Func_152E00();
    // 0x001537C0 (this=EDI, song=EAX): starts a song through the DirectSound stream (not decompiled).
    void Func_1537C0(int song);
    // 0x00153390 (this=ESI): pauses the current song (stream object or DirectSound stream) and rebuilds its bank path.
    void Func_153390();
    // 0x00155590 (a=EAX, b=ECX, this unused on the stack, path on the stack, ret 8): replay/random bank picker.
    // esc585: path declared FIRST (b=ECX, a=EAX to its right): the caller 0x154800 builds path's push in EDX,
    // skipping both register args (esc561); (b, a, path) left it in EAX (0x154800 18 -> 7, 0x155590 MATCH kept).
    void Func_155590(char *MATCH_VOLATILE path, int *b, int *a);   // MATCH_VOLATILE: path reloaded from its slot at each use (esc173: plain pointer loses MATCH 0x155590)
    // 0x001535C0 (this=EAX, preset=EDX, song and mode on the stack, ret 8): starts `song` of the
    // soundtrack described by `preset` (not decompiled).
    bool Func_1535C0(const CMusicPreset *preset, int song, int mode);

    char           m_00[4];             // +0x000
    float          m_fade;              // +0x004
    CMusicStream   m_stream;            // +0x008 (also g_musicPlayer + 8)
    char           m_d0[2];             // +0x0D0
    unsigned short m_d2[(0x4BC - 0xD2) / 2];  // +0x0D2 song order (0x3EA bytes: only the first m_4c0 entries are used)
    int            m_4bc;               // +0x4BC position in m_d2
    int            m_4c0;               // +0x4C0 number of entries in m_d2
    char           m_4c4[0x4E8 - 0x4C4];
    unsigned       m_4e8;               // +0x4E8 number of songs
    char           m_4ec[0x538 - 0x4EC];
    bool           m_useStream;         // +0x538 0 = the DirectSound stream (m_stream), 1 = m_streamObj
    char           m_539[3];
    CAudioStream  *m_streamObj;         // +0x53C
    char           m_540[4];
    int            m_streamState;       // +0x544 (2 = playing, 6 = stopped)
    int            m_548;               // +0x548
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
    void          *m_5e4;               // +0x5E4 cue sound bank
    int            m_5e8;               // +0x5E8
    CSoundHandle  *m_handle;            // +0x5EC
    char           m_5f0[0x614 - 0x5F0];
    char           m_614;               // +0x614
    unsigned char  m_615;               // +0x615 first song of the shuffled order
    char           m_616[2];
    unsigned       m_flags618;          // +0x618 bit 2 = handle owned
    char           m_61c[0x630 - 0x61C];
};

#endif
