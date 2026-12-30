// The full layout of the music player at 0x004115E8 and the methods only src/audio/musicplayer.cpp uses: CMusicPlayerImpl is
// the same class as audio/musicplayer.h's CMusicPlayer.
#ifndef AUDIO_MUSICPLAYERDATA_H
#define AUDIO_MUSICPLAYERDATA_H

#include <stddef.h>
#include "core/inobject.h"
#include "audio/musicplayer.h"
#include "core/conv.h"                  // MATCH_VOLATILE
#include "audio/musicstream.h"
#include "cg1/audiostream.h"
#include "core/random.h"
#include "core/defs.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"
#include "core/loadsteps.h"

// The voice of the ident while it plays (+0x5EC).
struct CSoundHandle
{
    bool IsActive();                    // 0x001CB210 (this=ECX, returns AL)
    void Stop();                        // 0x001CB1C0 (this=ESI)
};

// 0x0040B318 = g_soundMgr + 8: the audio engine's stream pool (CSoundStreams, audio/soundmgr.h).
#define g_audioStreamPool IN_OBJECT(g_soundMgr, 0x8, CAudioStreamPool *)  // 0x0040B318

extern CRandom g_soundRandom;           // 0x004A1BE0 (the Int() step is inlined everywhere)

// Shuffles `count` bytes in place (0x001556C0, this-like pointer in ESI and count in EDI).
void ShuffleBytes(unsigned count, unsigned char *bytes);
// Same for 16-bit entries (0x00153AA0, ptr in ESI, count in EDI).
void ShuffleShorts(unsigned count, unsigned short *items);
// The 44 music entries (0x003EC450; the count is g_musicPreset.count).
extern CMusicEntry g_musicEntries[44];

// 0x00155060 (stdcall, ret 0xC): "tracks\<language><region>.xwb", the DJ's bank about the part of the world a track is in.
void __stdcall BuildRegionDjBankPath(CgsID track, char *path);

class CMusicPlayerImpl;

// 0x001550B0 (ret 0x14): the path of the DJ's bank about a track, and which pieces of it to use (first .. end - 1); loads nothing.
// `first` arrives in EBX and `end` in ESI.
void __stdcall GetDjTrackBankPath(int *first, int *end, CgsID track, char *path, bool isCrash, bool inMenus);

// 0x001551E0 (ret 4): the path of the DJ's bank about the current kind of event.
void __stdcall BuildEventDjBankPath(char *path);


// Path pieces (pointer tables in .data, 0x003EC8D8-0x003EC908).
extern const char *g_awdDir;                // 0x003EC8D0 (first %s of "%s%s%d.awd")
extern const char *g_awdName;               // 0x003EC8D4
extern const CgsID kIdentSound;        // 0x0039D468 (rdata)
// Music volume scales (0x003EC928.., with g_djVolumeScale and g_identVolumeScale in input/options.h) and their defaults
// (0x003EC938: pairs, CMusicPlayer::Init copies entries 0, 2, 4, 6).
extern float g_menuMusicFadeScale;                   // 0x003EC930 (0.455, after Init 0.4)
extern float g_eventMusicFadeScale;                   // 0x003EC934 (0.6, after Init 0.7)
extern float g_sfxScaleDefaults[];          // 0x003EC938
// Path pieces of the EATrax soundtrack files (0x1537C0: "%s%s%s%s" into CMusicPlayerImpl+0x4C4).
extern const char *g_eaTraxDir;             // 0x003EC438 "tracks\"
extern const char *g_eaTraxSuffix;          // 0x003EC43C "_EATrax"
extern const char *g_eaTraxLow;             // 0x003EC444 "0" (songs 0..0x15)
extern const char *g_eaTraxHigh;            // 0x003EC448 "1"
extern const char *g_eaTraxExt;             // 0x003EC44C ".xwb"
extern const char *g_eaTraxMatch;           // 0x003EC440 "EATraxD" (Pause looks for it in the song path at +0x4C4, where it never is)
extern const char *g_bankDir;               // 0x003EC8D8 "tracks\"
extern const char *g_bankExt;               // 0x003EC8E8 ".xwb"
extern const char *g_bankDjWww;             // 0x003EC8DC "djwww"
extern const char *g_bankDjGen;             // 0x003EC8E0 "djgen"
extern const char *g_bankDjRace;            // 0x003EC8E4 "djrace"
extern const char *g_bankRegion[3];         // 0x003EC8EC "DJUS" "DJEU" "DJAS"
extern const char *g_bankLanguage[12];      // 0x003EC8F8 "E_" "E_" "J_" "G_" "F_" ...
extern int g_language;                      // 0x0045B9BC

// CMusicPlayerImpl::m_streamState, what the stream of an EA Trax song does.
enum ETraxStreamState
{
    TRAXSTREAM_GET_STREAM   = 0,        // take a stream from the pool
    TRAXSTREAM_OPEN_SONG    = 1,
    TRAXSTREAM_READY        = 2,        // the song is open: it begins as soon as it may be heard
    TRAXSTREAM_PLAYING      = 3,        // until the song ends; then the next one
    TRAXSTREAM_PAUSED       = 4,
    TRAXSTREAM_GET_STREAM_5 = 5,        // the same as 0; nobody sets it
    TRAXSTREAM_STOPPED      = 6
};

// CMusicPlayerImpl::m_songTextState, the panel with title, artist and album.
enum ESongTextState
{
    SONGTEXT_WAIT      = 1,             // until the song is heard
    SONGTEXT_SHOW      = 2,
    SONGTEXT_TAKE_BACK = 3,             // take it off, to show it again for the rest of its time; nobody sets it
    SONGTEXT_SHOWN     = 4,             // for five seconds of the song
    SONGTEXT_HIDE      = 5              // take it off for good
};

// CMusicPlayerImpl::m_playMode, which song comes next.
enum EMusicPlayMode
{
    PLAYMODE_IN_ORDER   = 1,
    PLAYMODE_SHUFFLED   = 2,
    PLAYMODE_REPEAT     = 3,            // the same song again
    PLAYMODE_REPEAT_4   = 4,            // the same as 3
    PLAYMODE_IN_ORDER_5 = 5             // the same as 1
};

// CMusicPlayerImpl::m_prepareState, the steps of PrepareStep between LOADSTEP_BEGIN and LOADSTEP_READY.
enum EMusicPrepareStep
{
    MUSICPREP_IDENT     = 2,            // load the next ident's bank
    MUSICPREP_3         = 3,            // nothing left in it
    MUSICPREP_FLAGS     = 4,            // stop the old song, read from the options which songs are switched on
    MUSICPREP_5         = 5,            // nothing left in it
    MUSICPREP_SONG      = 6,            // choose a song
    MUSICPREP_WAIT_SONG = 7             // until it can play
};

// CMusicPlayerImpl::m_djMenuMode, what the menus show. The DJ is silent below 3.
enum EDjMenuMode
{
    DJMENU_OFF   = 0,
    DJMENU_GLOBE = 1,                   // the three pages of the world map: the globe,
    DJMENU_MAP   = 2,                   // the map of a region
    DJMENU_EVENT = 3,                   // and the events of a place
    DJMENU_CARS  = 4                    // the cars are up
};

// The bits of CMusicEntry::flags: where the player lets the song play (EA Trax screen).
enum
{
    SONGFOR_RACE  = 1,
    SONGFOR_CRASH = 2,
    SONGFOR_MENUS = 4,
    SONG_UNPLAYED = 8                   // cleared once the song has played
};

// CMusicPlayerImpl::m_jobs. Bit 0x40 is cleared when a song begins; nobody sets it.
enum
{
    MUSICJOB_SONG_ON       = 0x01,      // the song has been started
    MUSICJOB_DJ_ON         = 0x02,      // the DJ's piece has been started
    MUSICJOB_IDENT_ON      = 0x04,      // m_identVoice plays the ident
    MUSICJOB_IDENT_LOADING = 0x10,
    MUSICJOB_IDENT_UNLOAD  = 0x20,      // unload the ident's bank as soon as it is loaded
    MUSICJOB_SONG_HELD     = 0x80       // the song was paused for the DJ or a crash and goes on afterwards
};

// The music player: a shuffled list of songs, the stream that plays one, the DJ's talk between them and the idents (jingles).
class CMusicPlayerImpl
{
public:
    // 0x001538D0 (this=EAX): the EA Trax song can start at once; always true for the player's own soundtracks.
    bool IsStreamReady();
    // 0x00153580 (this=EAX): how long the current song has played, in milliseconds.
    int  GetPlayTime();
    // 0x00153890 (this=ECX): the stream is running.
    bool IsPlaying();
    // 0x001532D0 (this=EAX): starts the current song.
    void Play();
    // 0x00155630 (this on the stack, unused; `end` in EAX, `first` in EDI, path on the stack; ret 8): picks
    // the DJ's bank about the track or junction that the world map shows (g_widgetMgr+0x70). Must
    // keep the order (path, first, end): the caller sets up end before first.
    void PickTrackBank(char *path, int *first, int *end);
    // 0x00153500 (this=EAX): resumes playback (sets the resume request, un-pauses the stream).
    void Resume();
    // 0x00154270 (this=ESI): plays the ident.
    void PlayIdent();
    // 0x001554A0 (this on the stack, unused; end=EAX, path=ECX, first=EDX; ret 4): picks the DJ's bank during a race.
    // Must keep the order of the parameters, which decides their registers.
    void PickRaceDjBank(char *path, int *first, int *end);
    // 0x00154370 (this=EDI): stops the ident.
    void StopIdent();
    // 0x00154460 (this=ESI): unloads the ident's bank; false while it is still being loaded.
    bool UnloadIdentBank();
    // 0x001543B0 (this=ESI): loads the next ident's bank; false while it is still being loaded.
    bool LoadIdentBank();
    // 0x001544C0 / 0x00154A70 (this on the stack, ret 4), 0x00154800 / 0x00152F30 (this=EAX): per-mode
    // steps of CMusicPlayer::Update.
    bool IsIdentPlaying();                // 0x154350 (this=EAX): the ident (+0x5EC) is playing
    void UpdateMenuMusic();
    void UpdateRaceMusic();
    void UpdatePreRaceMusic();
    void UpdateStream();
    // 0x00152ED0 (this=EAX): stops both players, resets the entry flags from g_options.
    bool ResetSongFlags();
    // 0x00153950 (this=EBX, count=EAX): rebuilds the shuffled song order.
    void BuildOrder(int count);
    // 0x001539B0 (this=EAX, song=ESI): makes `song` the one that NextSong gives.
    void SetNextSong(int song);
    // 0x001530D0 (this=EAX): shows title, artist and album when an EA Trax song begins.
    void UpdateSongText();
    // 0x00152E00 (this on the stack, ret 4): resets the player to its start-up state (CMusicPlayer::Init).
    void ResetState();
    // 0x001537C0 (this=EDI, song=EAX): makes `song` the current one; UpdateStream opens it if it is one of EA Trax.
    void OpenSong(int song);
    // 0x00153390 (this=ESI): pauses the current song (stream object or DirectSound stream) and remembers where it was.
    void Pause();
    // 0x00155590 (end=EAX, first=ECX, this unused on the stack, path on the stack, ret 8): picks the DJ's bank before an event.
    // Must keep path as the first parameter, for its caller 0x154800.
    void PickIntroDjBank(char *MATCH_VOLATILE path, int *first, int *end);   // MATCH_VOLATILE: must stay, path is read from the stack at each use
    // 0x001535C0 (this=EAX, preset=EDX, song and mode on the stack, ret 8): makes `song` of the
    // soundtrack described by `preset` the current one.
    bool SetSoundtrack(const CMusicPreset *preset, int song, int mode);

    float          m_volume;            // +0x000 the music option, 0 to 1
    float          m_fade;              // +0x004 the mode's factor on the volume
    CMusicStream   m_stream;            // +0x008 (also g_musicPlayer + 8)
    char           m_noSongForMode[2];             // +0x0D0
    unsigned short m_songOrder[(0x4BC - 0xD2) / 2];  // +0x0D2 song order (0x3EA bytes: only the first m_songOrderCount entries are used)
    int            m_songOrderPos;               // +0x4BC position in m_songOrder
    int            m_songOrderCount;               // +0x4C0 number of entries in m_songOrder
    char           m_songBankPath[0x4E4 - 0x4C4];
    union
    {
        CMusicPreset   m_soundtrack;    // +0x4E4 the soundtrack played
        struct
        {
            char       pad4E4[4];       // the other members only by m_soundtrack
            unsigned   m_numSongs;      // +0x4E8 number of songs
            char       pad4EC[0x538 - 0x4EC];
            bool       m_useStream;     // +0x538 0 = the DirectSound stream (m_stream), 1 = m_streamObj
            char       pad539[3];
        };
    };
    CAudioStream  *m_streamObj;         // +0x53C
    CMusicEntry   *m_currentSong;       // +0x540 entry of the current EA Trax song
    int            m_streamState;       // +0x544 ETraxStreamState
    int            m_playMode;          // +0x548 EMusicPlayMode
    int            m_songTextState;     // +0x54C ESongTextState
    int            m_songPosition;      // +0x550 where in the song it starts (after a pause)
    int            m_song;               // +0x554
    int            m_numSoundtracks;    // +0x558 EA Trax and those of the dashboard
    int            m_bankHigh;          // +0x55C 1 when the song is past 0x15, in the second EA Trax bank
    int            m_songTextEnd;       // +0x560 play time (ms) at which the song's text goes
    union
    {
        unsigned char  m_songFlags;     // +0x564 SONGF_*
        unsigned char  m_mayPlay : 1;     // SONGF_PLAY
    };
    char           m_hideSongText;               // +0x565
    bool           m_needsNewSong;               // +0x566 not idle: the chosen song has been begun (or there is none), so choose another next time
    char           m_pad567;
    int            m_soundtrackIndex;   // +0x568 0 = EA Trax, else 1 + the index of a soundtrack of the dashboard
    char           m_djBankPath[0x20];  // +0x56C empty: none picked
    char           m_identBankPath[0x20];   // +0x58C
    unsigned char  m_djOrder[0x26];       // +0x5AC shuffled order of the DJ's pieces
    char           m_pad5D2[0x5D8 - 0x5D2];
    CgsID          m_djTrack;           // +0x5D8 the track m_djBankPath was picked for (menus)
    CAudioStream  *m_djStream;        // +0x5E0 the DJ's stream
    void          *m_identBank;               // +0x5E4 the bank of the next ident
    int            m_identSound;               // +0x5E8
    CSoundHandle  *m_identVoice;            // +0x5EC the voice of the ident
    int            m_prepareState;      // +0x5F0 step of PrepareStep: ELoadStep, EMusicPrepareStep
    int            m_state;             // +0x5F4 step of the mode's update: EMusicState
    int            m_mode;              // +0x5F8 EMusicMode; volatile in CMusicPlayer
    int            m_djMenuMode;        // +0x5FC EDjMenuMode
    int            m_djSong;            // +0x600 the talk picked in the DJ bank
    int            m_djNumSongs;        // +0x604 how many the bank has; -1 no bank open
    int            m_djFirst;           // +0x608 the talks to pick from: m_djFirst ..
    int            m_djEnd;             // +0x60C .. m_djEnd - 1 (0 = to the end of the bank)
    float          m_djWait;            // +0x610 seconds until the DJ talks in a race
    char           m_identIndex;               // +0x614
    unsigned char  m_djOrderPos;               // +0x615 position in m_djOrder
    char           m_pad616[2];
    unsigned       m_jobs;          // +0x618 MUSICJOB_*
    char           m_pad61C[4];
    float          m_djVolume;          // +0x620
    char           m_pad624[4];
    float          m_identVolume;       // +0x628
    bool           m_djOff;               // +0x62C the DJ option is off: he does not talk (set by CSoundMgr::ApplyOptions, CGameOptions::ApplySound)
    bool           m_djDone;            // +0x62D the DJ has talked for this track in the menus
    bool           m_musicEnabled;               // +0x62E
    bool           m_skipped;           // +0x62F the Black button skipped the song this frame
    bool           m_canSkip;           // +0x630 the Black button may skip a song
};
typedef char CheckOffset_CMusicPlayerImpl[offsetof(CMusicPlayerImpl, m_canSkip) == 0x630 && offsetof(CMusicPlayerImpl, m_streamObj) == 0x53C
                                          && offsetof(CMusicPlayerImpl, m_djTrack) == 0x5D8 ? 1 : -1];

// CMusicPlayerImpl::m_songFlags.
enum
{
    SONGF_PLAY      = 0x01,             // the song may be heard
    SONGF_GO_ON     = 0x02,             // songs follow each other without the DJ; nothing reads it (MUSICF_GO_ON is read)
    SONGF_IN_RACE   = 0x04,             // the mode is MUSICMODE_RACE; nothing reads it
    SONGF_TEXT_KEPT = 0x08,             // m_songTextEnd is not set anew
    SONGF_NOT_BEGUN = 0x10,             // paused before the stream had begun the song
    SONGF_NO_STREAM = 0x20              // paused before there was a stream
};

#endif
