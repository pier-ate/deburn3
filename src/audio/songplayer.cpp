// The songs of the music player: the EA Trax songs from their banks and the player's own soundtracks, starting, pausing, the next one, the
// shuffled order, and the panel with the title. What is played when, and the DJ, is in musicplayer.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include <stdio.h>
#include <string.h>
#include "cg1/cgsid.h"
#include "audio/musicplayerdata.h"
#include "camera/tracktables.h"
#include "audio/soundmgr.h"
#include "cg1/audioengine.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "frontend/widgetmgr.h"
#include "core/conv.h"
#include "app/feloadtask.h"
#include "input/options.h"
#include "cg1/unicode.h"
#include "audio/musicpreset.h"
#include "track/series.h"               // CB3ChampionshipChallenge
#include "vehicle/snapshotbuffer.h"
#include "render/eatrax.h"
#include "core/textbank.h"
#include "race/playerflow.h"            // g_playerFlows (0x154A70)

// The file's own constants, in the game's order: the four levels of an EA Trax song.
const float krStreamFront  = 1.0f;
const float krStreamRear   = 0.83f;
const float krStreamCentre = 0.0f;
const float krStreamSub    = 0.14f;

extern const float krStreamBlockTime;       // 0x5A8A08 (shuffle.cpp): milliseconds of a block of 2048 samples

const char *g_eaTraxDir = "tracks\\";                    // 0x003EC438
const char *g_eaTraxSuffix = "_EATrax";                  // 0x003EC43C
const char *g_eaTraxMatch = "EATraxD";                   // 0x003EC440
const char *g_eaTraxLow = "0";                           // 0x003EC444
const char *g_eaTraxHigh = "1";                          // 0x003EC448
const char *g_eaTraxExt = ".xwb";                        // 0x003EC44C
CMusicEntry g_musicEntries[44] = {                       // 0x003EC450
    { 0, 0, 456, 457, 458, 0x0000000F }, { 1, 0, 459, 460, 461, 0x0000000F }, { 2, 0, 462, 463, 464, 0x0000000F },
    { 3, 0, 465, 466, 467, 0x0000000F }, { 4, 0, 468, 469, 470, 0x0000000F }, { 5, 0, 471, 472, 473, 0x0000000F },
    { 6, 0, 474, 475, 476, 0x0000000F }, { 7, 0, 477, 478, 479, 0x0000000F }, { 8, 0, 480, 481, 482, 0x0000000F },
    { 9, 0, 483, 484, 485, 0x0000000F }, { 10, 0, 486, 487, 488, 0x0000000F }, { 11, 0, 489, 490, 491, 0x0000000F },
    { 12, 0, 492, 493, 494, 0x0000000F }, { 13, 0, 495, 496, 497, 0x0000000F }, { 14, 0, 498, 499, 500, 0x0000000F },
    { 15, 0, 501, 502, 503, 0x0000000F }, { 16, 0, 504, 505, 506, 0x0000000F }, { 17, 0, 507, 508, 509, 0x0000000F },
    { 18, 0, 510, 511, 512, 0x0000000F }, { 19, 0, 513, 514, 515, 0x0000000F }, { 20, 0, 516, 517, 518, 0x0000000F },
    { 21, 0, 519, 520, 521, 0x0000000F }, { 22, 0, 522, 523, 524, 0x0000000F }, { 23, 0, 525, 526, 527, 0x0000000F },
    { 24, 0, 528, 529, 530, 0x0000000F }, { 25, 0, 531, 532, 533, 0x0000000F }, { 26, 0, 534, 535, 536, 0x0000000F },
    { 27, 0, 537, 538, 539, 0x0000000F }, { 28, 0, 540, 541, 542, 0x0000000F }, { 29, 0, 543, 544, 545, 0x0000000F },
    { 30, 0, 546, 547, 548, 0x0000000F }, { 31, 0, 549, 550, 551, 0x0000000F }, { 32, 0, 552, 553, 554, 0x0000000F },
    { 33, 0, 555, 556, 557, 0x0000000F }, { 34, 0, 558, 559, 560, 0x0000000F }, { 35, 0, 561, 562, 563, 0x0000000F },
    { 36, 0, 564, 565, 566, 0x0000000F }, { 37, 0, 567, 568, 569, 0x0000000F }, { 38, 0, 570, 571, 572, 0x0000000F },
    { 39, 0, 573, 574, 575, 0x0000000F }, { 40, 0, 3255, 3256, 3257, 0x0000000F },
    { 41, 0, 3258, 3259, 3260, 0x0000000F }, { 42, 0, 3261, 3262, 3263, 0x0000000F },
    { 43, 0, 3264, 3265, 3266, 0x0000000F },
};
CMusicPreset g_musicPreset = { 0, 44, { 0 }, { 0 }, g_musicEntries, 0, 1 }; // 0x003EC870
const char *g_soundRadioCfg = "../export/ValueDB/Sound/Radio.cfg"; // 0x003EC8C8 (nothing reads these two)
const char *g_soundRadioGroup = "Sound/Radio";           // 0x003EC8CC

#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

// FUNCTION: 0x00152e00
// Sets the music state up: the built-in "EATrax" soundtrack, shuffled play and nothing playing.
void CMusicPlayerImpl::ResetState()
{
    CONV_STACK_THIS();
    m_song = 0;
    m_currentSong = 0;
    m_songPosition = 0;
    m_streamObj = 0;
    m_volume = 1.0f;
    m_fade = 1.0f;
    m_streamState = TRAXSTREAM_STOPPED;
    Utf8ToUnicode("EATrax", (UTF16 *)g_musicPreset.name, 0x20);
    m_playMode = PLAYMODE_SHUFFLED;
    m_soundtrack = g_musicPreset;
    m_playMode = PLAYMODE_SHUFFLED;
    ((CMusicPlayer *)this)->Stop();
    m_needsNewSong = true;
    m_stream.Init();
    m_numSoundtracks = m_stream.m_numSoundtracks + 1;
    m_songTextState = SONGTEXT_WAIT;
    m_songFlags = 0;
    m_bankHigh = 0;
    m_noSongForMode[0] = 0;
    m_hideSongText = 0;
    m_songOrderPos = 0;
    m_songOrderCount = 0;
}

// FUNCTION: 0x00152ed0
// Stops the music and takes over from the options which songs may play where. True once the stream is idle.
// The stream pointer and the bool local must stay.
bool CMusicPlayerImpl::ResetSongFlags()
{
    if (m_streamState != TRAXSTREAM_STOPPED)
        ((CMusicPlayer *)this)->Stop();
    for (unsigned i = 0; i < 44; i++)
        g_musicEntries[i].flags = ((unsigned char *)&g_options)[i];
    CMusicStream *stream = &m_stream;
    if (stream->m_state != MUSIC_IDLE)
        stream->Stop();
    bool stopped = stream->m_state == MUSIC_IDLE;
    return stopped;
}

// FUNCTION: 0x00152f30
// Every frame: the EA Trax song by m_streamState, from getting a stream to its end and the next song; then the panel with
// its title, and the stream of the player's own soundtracks.
void CMusicPlayerImpl::UpdateStream()
{
    switch (m_streamState) {
    case TRAXSTREAM_GET_STREAM:
    case TRAXSTREAM_GET_STREAM_5:
        // The game loads g_numLocalRacers in an event and does not use it: two arms with the same statement, merged
        // after code generation. What the arms tested or did differently is not known.
        if (*(const __int64 *)&g_raceState.trackIdLo && g_numLocalRacers > 1)
            m_streamObj = g_audioStreamPool.Allocate();
        else
            m_streamObj = g_audioStreamPool.Allocate();
        if (m_streamObj == 0)
            return;
        m_songFlags &= ~SONGF_NO_STREAM;
        m_streamState = TRAXSTREAM_OPEN_SONG;
    case TRAXSTREAM_OPEN_SONG:
        if (!m_streamObj->Play(m_songBankPath, m_song - m_bankHigh * 0x16, m_songPosition))
            return;
        m_songFlags &= ~SONGF_NOT_BEGUN;
        m_streamState = TRAXSTREAM_READY;
    case TRAXSTREAM_READY:
        if (m_mayPlay) {
            m_streamObj->SetMixVolumes(krStreamFront, krStreamRear, krStreamCentre, krStreamSub);
            m_streamObj->Resume();
            m_streamObj->m_volume = m_fade * m_volume;
            m_streamObj->m_group = 13;
            m_streamState = TRAXSTREAM_PLAYING;
            UpdateSongText();
            m_stream.Update();
            return;
        }
        break;
    case TRAXSTREAM_PLAYING:
        if (m_streamObj->m_state == STREAM_PLAYING || m_streamObj->m_state == STREAM_PAUSED) {
            m_streamObj->m_volume = m_fade * m_volume;
            break;
        }
        // The song is over: mark it as played and open the next one.
        m_currentSong->flags &= ~SONG_UNPLAYED;
        ((unsigned char *)&g_options)[m_song] &= 0xF7;
        ((CMusicPlayer *)this)->Stop();
        {
            int next = ((CMusicPlayer *)this)->NextSong();
            if (next == -1) {
                ((CMusicPlayer *)this)->Stop();
                return;
            }
            OpenSong(next);
        }
        return;
    }
    UpdateSongText();
    m_stream.Update();
}

// FUNCTION: 0x001530d0 ?UpdateSongText@CMusicPlayerImpl@@QAEXXZ
// Shows title, artist and album for the first five seconds of an EA Trax song.
void CMusicPlayerImpl::UpdateSongText()
{
    switch (m_songTextState) {
    case SONGTEXT_WAIT:
        if (m_currentSong == 0) {
            return;
        } else if (0 != m_hideSongText) {
            return;
        } else if (m_streamObj == 0 || m_streamObj->m_state != STREAM_PLAYING) {
            return;
        }
        m_songTextState = SONGTEXT_SHOW;
    case SONGTEXT_SHOW:
        if (!(m_songFlags & SONGF_TEXT_KEPT)) {
            m_songTextEnd = m_streamObj->m_packetTime * m_streamObj->m_packetsDone + 5000;
        }
        {
            CMusicEntry *currentTrack = m_currentSong;
            const wchar_t *albumText = (const wchar_t *)g_textBank->strings[currentTrack->albumNameId];
            const wchar_t *artistText = (const wchar_t *)g_textBank->strings[currentTrack->artistNameId];
            const wchar_t *titleText = (const wchar_t *)g_textBank->strings[currentTrack->titleId];
            g_eaTraxDisplay.m_title = titleText;
            g_eaTraxDisplay.m_artist = artistText;
            g_eaTraxDisplay.m_album = albumText;
            g_eaTraxDisplay.m_timer = 5.0f;
        }
        m_songTextState = SONGTEXT_SHOWN;
    case SONGTEXT_SHOWN:
        if (m_streamObj->m_packetsDone * m_streamObj->m_packetTime < m_songTextEnd) {
            return;
        }
        m_songTextState = SONGTEXT_HIDE;
    case SONGTEXT_TAKE_BACK:
    case SONGTEXT_HIDE:
        g_eaTraxDisplay.m_title = 0;
        g_eaTraxDisplay.m_artist = 0;
        g_eaTraxDisplay.m_album = 0;
        if (m_songTextState == SONGTEXT_TAKE_BACK) {
            m_songFlags |= SONGF_TEXT_KEPT;
            m_hideSongText = 0;
        } else {
            m_songFlags &= ~SONGF_TEXT_KEPT;
            m_hideSongText = 1;
        }
        m_songTextState = SONGTEXT_WAIT;
    }
}

// FUNCTION: 0x00153230
// Gets the current song ready without starting it: sets the next state of the EA Trax stream, or opens the
// soundtrack's stream and pauses it. The pointer local `s` must stay.
void CMusicPlayer::PrepareSong()
{
#define P ((CMusicPlayerImpl *)this)
    if (P->m_song == -1)
        return;
    if (P->m_useStream) {
        if (P->m_streamState == TRAXSTREAM_PAUSED) {
            unsigned char bits = P->m_songFlags;
            if (bits & SONGF_NOT_BEGUN)
                P->m_streamState = TRAXSTREAM_OPEN_SONG;
            else if (bits & SONGF_NO_STREAM)
                P->m_streamState = TRAXSTREAM_GET_STREAM;
            else
                P->m_streamState = TRAXSTREAM_READY;
        } else if (P->m_streamState == TRAXSTREAM_STOPPED)
            P->m_streamState = TRAXSTREAM_GET_STREAM;
    } else {
        CMusicStream *s = &P->m_stream;
        if (!(s->m_flags & MUSICF_PAUSED))
            s->CreateDecoder();
        s->m_flags |= MUSICF_PREPARED;
        IDirectSoundStream_Pause(s->m_stream, DSSTREAMPAUSE_PAUSE);
        s->m_flags |= MUSICF_PAUSED | MUSICF_HELD;
    }
#undef P
}

// FUNCTION: 0x001532d0
void CMusicPlayerImpl::Play()
{
    if (m_song != -1) {
        m_needsNewSong = true;
        m_mayPlay = 1;
        if (m_useStream) {
            if (m_streamState == TRAXSTREAM_STOPPED)
                ((CMusicPlayer *)this)->PrepareSong();
        } else
            m_stream.Resume();
    }
}

// FUNCTION: 0x00153310
void CMusicPlayer::Stop()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    m_mayPlay = 0;
    if (m_isBuiltIn) {
        if (p->m_streamObj) {
            p->m_streamObj->Stop();
            p->m_streamObj->Close();
            g_audioStreamPool.Free(p->m_streamObj);
            p->m_streamObj = 0;
        }
        if (p->m_songTextState == SONGTEXT_SHOWN) {
            p->m_songTextState = SONGTEXT_HIDE;
            p->UpdateSongText();
        }
        p->m_streamState = TRAXSTREAM_STOPPED;
    } else
        p->m_stream.Stop();
}

// FUNCTION: 0x00153390 ?Pause@CMusicPlayerImpl@@QAEXXZ
// Pauses the current song and remembers where it was (m_songPosition). The last part, which would build the name of the song's
// bank again, never runs: the names begin with "tracks\_EATrax0" or "..1", so none contains "EATraxD".
void CMusicPlayerImpl::Pause()
{
    if (m_song == -1)
        return;
    m_mayPlay = 0;
    if (m_useStream) {
        if (m_streamObj) {
            if (m_streamState == TRAXSTREAM_PLAYING) {
                m_songPosition = m_streamObj->m_bytesRead;
            } else {
                if (m_streamState == TRAXSTREAM_OPEN_SONG)
                    m_songFlags |= SONGF_NOT_BEGUN;
                m_songPosition = 0;
            }
            if (m_songTextState == SONGTEXT_SHOWN) {
                m_songTextState = SONGTEXT_HIDE;
                UpdateSongText();
            }
            CAudioStream *obj = m_streamObj;
            if (obj->m_state == STREAM_PLAYING || obj->m_state == STREAM_PAUSED || obj->m_state == STREAM_STARTING || obj->m_state == STREAM_PRIMING) {
                if (!(obj->m_flags & STREAMF_HELD)) {
                    if (!(obj->m_flags & STREAMF_FLUSHED)) {
                        IDirectSoundStream_Pause(obj->m_stream, DSSTREAMPAUSE_PAUSE);
                        obj->m_state = STREAM_PAUSED;
                    }
                    obj->m_flags &= ~STREAMF_RESUME;
                }
            }
            obj->m_flags |= STREAMF_HELD;
        } else {
            m_songPosition = 0;
            m_songFlags |= SONGF_NO_STREAM;
        }
        m_streamState = TRAXSTREAM_PAUSED;
        if (strstr(m_songBankPath, g_eaTraxMatch)) {
            const char *part;
            if (m_song <= 0x15) {
                part = g_eaTraxLow;
                m_bankHigh = 0;
            } else {
                part = g_eaTraxHigh;
                m_bankHigh = 1;
            }
            sprintf(m_songBankPath, "%s%s%s%s", g_eaTraxDir, g_eaTraxSuffix, part, g_eaTraxExt);
        }
    } else {
        IDirectSoundStream_Pause(m_stream.m_stream, DSSTREAMPAUSE_PAUSE);
        m_stream.m_flags |= MUSICF_PAUSED | MUSICF_HELD;
    }
}

// FUNCTION: 0x00153500
// Resumes the song that Pause paused.
void CMusicPlayerImpl::Resume()
{
    if (m_song == -1)
        return;
    m_mayPlay = 1;
    if (m_useStream) {
        if (m_streamState == TRAXSTREAM_PAUSED) {
            unsigned char bits = m_songFlags;
            if (bits & SONGF_NOT_BEGUN) {
                m_streamState = TRAXSTREAM_OPEN_SONG;
                m_mayPlay = 1;
            } else {
                if (bits & SONGF_NO_STREAM)
                    m_streamState = TRAXSTREAM_GET_STREAM;
                else
                    m_streamState = TRAXSTREAM_READY;
                m_mayPlay = 1;
            }
        } else
            m_mayPlay = 1;
    } else {
        m_stream.m_flags &= ~(MUSICF_PAUSED | MUSICF_PREPARED | MUSICF_HELD);
        IDirectSoundStream_Pause(m_stream.m_stream, DSSTREAMPAUSE_RESUME);
    }
}

// FUNCTION: 0x00153580
int CMusicPlayerImpl::GetPlayTime()
{
    if (m_useStream) {
        if (m_streamObj)
            return m_streamObj->m_packetTime * m_streamObj->m_packetsDone;
        return 0;
    }
    return (int)((float)m_stream.m_packetsDone * krStreamBlockTime);
}

// FUNCTION: 0x001535c0
// Takes over a soundtrack and a play mode and makes `song` the current one, without starting it (Play or PrepareSong does);
// song -1 stops the music.
bool CMusicPlayerImpl::SetSoundtrack(const CMusicPreset *preset, int song, int mode)
{
    CMusicPreset *dest = &m_soundtrack;
    *dest = *preset;
    m_playMode = mode;
    if (song == -1) {
        ((CMusicPlayer *)this)->Stop();
        m_needsNewSong = true;
        return false;
    }
    m_needsNewSong = false;
    if (*(unsigned char *)&preset->isBuiltIn) {
        OpenSong(song);
        return true;
    }
    m_song = song;
    if (m_songTextState == SONGTEXT_SHOWN) {
        m_songTextState = SONGTEXT_HIDE;
        UpdateSongText();
    }
    return m_stream.Play((const CMusicSongId *)dest, song, mode);
}

// FUNCTION: 0x00153660 ?NextSong@CMusicPlayer@@QAEHXZ
// The index of the song to play next, by m_playMode; -1 (and m_noSongForMode set) when the player has switched off every
// song for what is on screen: the menus, a race or a crash event.
int CMusicPlayer::NextSong()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    int song = -1;
    unsigned char mask;
    if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
        mask = SONGFOR_MENUS;
    else
        mask = (g_game.IsCrashMode() ? SONGFOR_CRASH : SONGFOR_RACE);
    m_noSongForMode = false;
    switch (p->m_playMode) {
    case PLAYMODE_IN_ORDER:
    case PLAYMODE_IN_ORDER_5: {
        unsigned count = m_numSongs;
        unsigned tries;
        for (tries = 0; tries < m_numSongs; tries++) {
            song = (m_song + 1 + tries) % count;
            if (!m_isBuiltIn)
                break;
            if (*(unsigned char *)&((CMusicEntry *)m_songs)[song].flags & mask)
                break;
        }
        if (tries == count) {
            m_noSongForMode = true;
            song = -1;
        }
        break;
    }
    case PLAYMODE_REPEAT:
    case PLAYMODE_REPEAT_4:
        song = m_song;
        break;
    case PLAYMODE_SHUFFLED: {
        unsigned tries;
        for (tries = 0; tries < m_numSongs; tries++) {
            if (p->m_songOrderCount != (int)m_numSongs)
                p->BuildOrder(m_numSongs);
            song = p->m_songOrder[p->m_songOrderPos];
            p->m_songOrderPos = (p->m_songOrderPos + 1) % p->m_songOrderCount;
            if (!m_isBuiltIn)
                break;
            if (*(unsigned char *)&((CMusicEntry *)m_songs)[song].flags & mask)
                break;
        }
        if (tries == m_numSongs) {
            m_noSongForMode = true;
            song = -1;
        }
        break;
    }
    }
    return song;
}

// FUNCTION: 0x001537c0
// Makes `song` the current one. For an EA Trax song that is only the name of its bank, one of two (songs 0-0x15, 0x16 and
// up), which UpdateStream opens later; the file of a player's own song is opened at once.
void CMusicPlayerImpl::OpenSong(int song)
{
    if (song == -1) {
        ((CMusicPlayer *)this)->Stop();
        return;
    }
    m_needsNewSong = false;
    if (m_useStream) {
        m_song = song;
        m_currentSong = &m_soundtrack.entries[song];
        m_songPosition = 0;
        const char *part;
        if (song <= 0x15) {
            part = g_eaTraxLow;
            m_bankHigh = 0;
        } else {
            part = g_eaTraxHigh;
            m_bankHigh = 1;
        }
        sprintf(m_songBankPath, "%s%s%s%s", g_eaTraxDir, g_eaTraxSuffix, part, g_eaTraxExt);
        if (m_songTextState == SONGTEXT_SHOWN) {
            m_songTextState = SONGTEXT_HIDE;
            UpdateSongText();
        }
        m_hideSongText = g_optionMusicVolume <= 0;
    } else {
        m_stream.OpenSong(song);
        m_hideSongText = 1;
    }
}

// FUNCTION: 0x00153890
bool CMusicPlayerImpl::IsPlaying()
{
    if (m_useStream)
        return m_mayPlay;
    int state = m_stream.m_state;
    if (state == MUSIC_PLAYING || state == MUSIC_DECODER)
        return true;
    if (state == MUSIC_OPENING && (m_stream.m_flags & MUSICF_DECODER))
        return true;
    return false;
}

// FUNCTION: 0x001538d0
bool CMusicPlayerImpl::IsStreamReady()
{
    if (m_useStream)
        return m_streamState == TRAXSTREAM_READY ? true : false;
    return true;
}

// FUNCTION: 0x001538f0
void CSoundtrackInfo::GetSong(int index, CMusicEntry *out, WCHAR *name, UINT nameChars)
{
    if (m_isBuiltIn) {
        *out = ((CMusicEntry *)m_entries)[index];
        return;
    }
    XGetSoundtrackSongInfo(m_id, index, (PDWORD)&out->songId, (PDWORD)&out->length, name, nameChars);
    out->titleId = TEXT_NONE;
    out->albumNameId = TEXT_NONE;
    out->artistNameId = TEXT_NONE;
}
void ShuffleShorts(unsigned count, unsigned short *items);

// FUNCTION: 0x00153950
void CMusicPlayerImpl::BuildOrder(int count)
{
    m_songOrderCount = count;
    for (int i = 0; i < count; i++)
        m_songOrder[i] = (unsigned short)i;
    ShuffleShorts(count, m_songOrder);
    m_songOrderPos = g_soundRandom.Int() % count;
}

// FUNCTION: 0x001539b0
// Sets the play position so that NextSong gives `song`.
void CMusicPlayerImpl::SetNextSong(int song)
{
    if (m_songOrderCount != (int)m_numSongs)
        BuildOrder(m_numSongs);
    if (m_playMode == PLAYMODE_IN_ORDER) {
        int prev = song - 1;
        if (prev < 0)
            prev = m_numSongs - 1;
        m_song = prev;
        return;
    }
    for (int i = 0; i < m_songOrderCount; i++) {
        if (m_songOrder[i] == song)
            m_songOrderPos = i;
    }
}

// FUNCTION: 0x00153a20
// True if another song must be chosen before the music starts again: the chosen one has been begun already, there is none, or
// the player's own soundtrack is on. noinline: the game calls it out of line (SetModeOol and others in other TUs).
__declspec(noinline) bool CMusicPlayer::NeedsNewSong()
{
    if (!m_isBuiltIn)
        return true;
    return m_needsNewSong;
}

// FUNCTION: 0x00153a40
// True if the current song is switched on for what is on screen (SONGFOR_*).
bool CMusicPlayer::IsSongAllowed()
{
    if (m_song == -1)
        return false;
    if (!m_isBuiltIn)
        return true;
    if ((unsigned)m_song >= m_numSongs)
        return false;
    unsigned char mask;
    if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
        mask = SONGFOR_MENUS;
    else
        mask = (g_game.IsCrashMode() ? SONGFOR_CRASH : SONGFOR_RACE);
    return (*(unsigned char *)&((CMusicEntry *)m_songs)[m_song].flags & mask) ? true : false;
}

// FUNCTION: 0x00153aa0
void ShuffleShorts(unsigned count, unsigned short *items)
{
    for (unsigned i = 0; i < count; i++) {
        unsigned j = g_soundRandom.Int() % (count - i) + i;
        unsigned short here = items[i];
        unsigned short there = items[j];
        items[j] = here;
        items[i] = there;
    }
}
