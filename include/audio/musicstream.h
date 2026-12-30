// Music stream: the DirectSound stream and WMA decoder that play the songs of the user's own soundtracks (the songs of EA Trax go
// through a CAudioStream, CMusicPlayerImpl::m_streamObj). One instance, CMusicPlayer+8 (0x004115F0; audio/musicplayer.h).
// Code: musicstream.cpp.
#ifndef AUDIO_MUSICSTREAM_H
#define AUDIO_MUSICSTREAM_H

#include "core/inobject.h"
#include <xtl.h>
#include "cg1/filedevice.h"
#include "core/random.h"
#include "audio/musicplayer.h"

enum EMusicStreamState
{
    MUSIC_OPENING  = 1,                 // waiting for the song file (m_file)
    MUSIC_DECODER  = 2,                 // the file is open, the decoder ordered: plays as soon as it is there
    MUSIC_PLAYING  = 4,
    MUSIC_CLOSING  = 5,
    MUSIC_IDLE     = 6,
};

enum
{
    MUSICF_STOPPED   = 0x01,            // stop requested while the decoder was being created
    MUSICF_PAUSED    = 0x02,            // the sound chip's stream is paused
    MUSICF_PREPARED  = 0x04,            // opened by PrepareSong and paused until it may be heard
    MUSICF_GO_ON     = 0x08,            // when the song ends the next one begins at once, without the DJ
    MUSICF_HELD      = 0x10,            // set with MUSICF_PAUSED: a pause of the game leaves such a stream alone (soundmgrpause.cpp)
    MUSICF_DECODER   = 0x20,            // create the decoder once the file is open
    MUSICF_CLOSE     = 0x40,            // close the file once it settles
    MUSICF_REOPEN    = 0x80,            // reopen (m_song) once the file settles
};

enum { MUSIC_PACKETS = 16, MUSIC_PACKET_SIZE = 0x2000 };

// A soundtrack picked by index (filled by CMusicPlayer::LoadSoundtrack 0x155CB0; front end 0x84B10).
// The same 0x58 bytes as audio/musicpreset.h's CMusicPreset.
struct CSoundtrackInfo
{
    UINT    m_id;                       // +0x00
    UINT    m_songCount;                // +0x04
    UINT    m_length;                   // +0x08
    WCHAR   m_name[MAX_SOUNDTRACK_NAME];// +0x0C
    int     m_entries;                       // +0x4C
    char    pad50[4];
    bool    m_isBuiltIn;                       // +0x54

    // 0x001538F0 (this=EAX, index=ECX, out=ESI, ret 8): song `index`'s entry (m_entries = the entries
    // of a built-in soundtrack), or the user soundtrack's info (title/artist/album = TEXT_NONE).
    void GetSong(int index, struct CMusicEntry *out, WCHAR *name, UINT nameChars);
};

// Which soundtrack a song is from: the first two fields of a CMusicPreset.
struct CMusicSongId
{
    DWORD   m_soundtrack;               // +0x00 -> m_soundtrack
    DWORD   m_songCount;                       // +0x04 -> m_songCount
};

// The stream: reads a WMA file, decodes it into 16 packets and hands them to DirectSound.
class CMusicStream
{
public:
    void   Init();                                      // 0x00155720 (this=EAX)
    void   Update();                                    // 0x00155900 (this=ECX; recursive)
    void   Resume();                                    // 0x00155BB0 (this=EAX)
    void   Stop();                                      // 0x00155C00 (this=ESI)
    bool   Play(const CMusicSongId *id, int song, int mode);    // 0x00155D20 (id=EAX, this=ECX, ret 8)
    void   OpenSong(int song);                          // 0x00155D60 (this=ESI, song=EAX)
    void   CreateDecoder();                             // 0x00155DB0 (this=ESI)
    void   SetMixLevels(float front, float rear, float centre, float sub); // 0x00155E10 (this=ESI, ret 0x10)
    void   SetVolume(float gain);                       // 0x00155F70 (this on the stack, ret 4)

    static void __stdcall PacketDone(LPVOID context, LPVOID packetContext, DWORD status); // 0x00155CA0

    int                 m_packetsDone;                       // +0x00
    float               m_volume;                   // +0x04
    DSMIXBINVOLUMEPAIR  m_mixPairs[6];              // +0x08
    char                pad38[0x48 - 0x38];
    DSMIXBINS           m_mixBins;                  // +0x48 (6 pairs, m_mixPairs)
    DWORD               m_packetStatus[MUSIC_PACKETS]; // +0x50
    LPDIRECTSOUNDSTREAM m_stream;                   // +0x90
    XWmaFileMediaObject *m_decoder;                 // +0x94
    HANDLE              m_fileHandle;               // +0x98 the song file's handle for the decoder
    CFile              *m_file;                     // +0x9C
    BYTE               *m_buffer;                   // +0xA0 MUSIC_PACKETS x MUSIC_PACKET_SIZE
    DWORD               m_decoded;                  // +0xA4
    enum { ONCE = 1, REPEAT = 3 };                  // m_mode: PLAYMODE_IN_ORDER and PLAYMODE_REPEAT of EMusicPlayMode
    int                 m_mode;                     // +0xA8 EMusicPlayMode, from Play; only REPEAT matters: go on as with MUSICF_GO_ON
    DWORD               m_songCount;                       // +0xAC
    DWORD               m_soundtrack;               // +0xB0
    int                 m_song;                     // +0xB4
    int                 m_numSoundtracks;           // +0xB8
    int                 m_bufferSize;                       // +0xBC
    int                 m_state;                    // +0xC0 EMusicStreamState
    DWORD               m_flags;                    // +0xC4 MUSICF_*
};

// The owner is audio/musicplayer.h's CMusicPlayer (g_musicPlayer; CMusicPlayer::NextSong).

// Music buffer hand-off from the start-up code (0x003FA68C-0x003FA698).
extern CRandom g_musicRandom;           // 0x0047A080 seeded by Init; nothing draws from it (g_soundRandom shuffles the songs)
extern struct SStreamGroupLevel g_streamGroupLevels[];  // 0x004A1BE8 (cg1/audioengine.h)
#define g_musicVolumeScale IN_OBJECT(g_streamGroupLevels, 0x6C, float *)    // 0x004A1C54 g_streamGroupLevels[13].volume, the music's group
// The file device (0x004AED9C), also declared by core/loadqueue.h (the same cg1/hddfile.h class).
#define g_fileDevice IN_OBJECT(g_game, 0x7bfc, CFileDevice **)  // 0x004AED9C

#endif
