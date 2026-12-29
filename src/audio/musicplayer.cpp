// The music player (CMusicPlayer at 0x004115E8): the EA Trax songs, the player's own soundtracks, and the DJ's
// talk and the idents (jingles) between them. The layout is include/audio/musicplayerdata.h.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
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

// The file's own constants, in the game's order.
const float krMusicSilence     = 0.0f;
const CgsID kIdentSound = 0x7CA0F10136000000ui64;  // 0x0039D468
const float krMusicFadeStep    = 0.01f;
const float krMusicWaitSeconds = 60.0f;
const float krMusicWaitRandom  = 10.0f;
const float krMusicMixFront    = 1.0f;
const float krMusicMixRear     = 0.0f;
const float krMusicMixCentre   = 0.125f;
const float krMusicMixSub      = 0.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants410(float r) { return r * krMusicSilence + r * krMusicFadeStep + r * krMusicWaitRandom + r * krPopupWidth; }

extern const float krStreamBlockTime;       // 0x5A8A08 (shuffle.cpp): milliseconds of a block of 2048 samples

#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (frontend/screens/backgroundopen.h)

#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759 (frontend/femode.h; app/racetask.h)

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
            m_streamObj->SetMixVolumes(1.0f, 0.83f, 0.0f, 0.14f);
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

// FUNCTION: 0x00153b00
void CMusicPlayer::Init()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    p->m_identVoice = 0;
    p->m_identSound = 0;
    p->m_identBank = 0;
    p->m_djStream = 0;
    p->m_jobs = 0;
    p->m_djSong = 0;
    p->m_djNumSongs = -1;
    m_mode = MUSICMODE_NONE;
    p->m_prepareState = LOADSTEP_BEGIN;
    p->m_identIndex = 0;
    p->m_djOff = false;
    p->m_musicEnabled = true;
    p->m_soundtrackIndex = 0;
    p->m_canSkip = true;
    p->ResetState();
    for (int i = 0; i < 0x26; i++)
        p->m_djOrder[i] = (unsigned char)i;
    g_djVolumeScale = g_sfxScaleDefaults[0];
    g_identVolumeScale = g_sfxScaleDefaults[2];
    g_menuMusicFadeScale = g_sfxScaleDefaults[4];
    g_eventMusicFadeScale = g_sfxScaleDefaults[6];
    p->m_djVolume = 0.0f;
    p->m_identVolume = 0.0f;
}

// FUNCTION: 0x00153e50
// CMusicPlayer::Update (this=EAX), every frame: the Black button goes on to the next song in an event
// (not while the DJ speaks), then the mode's step.
void CMusicPlayer::Update()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    g_soundRandom.Int();
    int mode = m_mode;
    p->m_skipped = false;
    bool allowStart;
    if (mode != MUSICMODE_SILENT && p->m_canSkip && (g_raceState.trackIdHi | g_raceState.trackIdLo) && m_state == MUSICSTATE_SONG)
        allowStart = true;
    else
        allowStart = false;
    if (((mode != MUSICMODE_PRE_RACE && mode != MUSICMODE_RACE && mode != MUSICMODE_CRASH) || !p->m_djStream) && allowStart &&
        g_game.input.BlackButtonPressed()) {
        ChooseNextSong();
        p->m_skipped = true;
    }
    switch (m_mode) {
    case MUSICMODE_MENU:
    case MUSICMODE_MENU_2:
        p->UpdateMenuMusic();
        break;
    case MUSICMODE_PRE_RACE:
        p->UpdatePreRaceMusic();
        break;
    case MUSICMODE_RACE:
        p->UpdateRaceMusic();
        break;
    case MUSICMODE_CRASH:
        if (p->m_jobs & MUSICJOB_IDENT_LOADING)
            p->LoadIdentBank();
        if (p->m_jobs & MUSICJOB_IDENT_UNLOAD)
            p->UnloadIdentBank();
        return;
    }
    if (p->m_jobs & MUSICJOB_IDENT_LOADING)
        p->LoadIdentBank();
    if (p->m_jobs & MUSICJOB_IDENT_UNLOAD)
        p->UnloadIdentBank();
    if (g_game.IsCrashMode())
        return;
    p->UpdateStream();
}

// FUNCTION: 0x00153f80
// Stops the player when the game's audio is released. Returns false while the ident's bank is still loading.
bool CMusicPlayer::Release()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    int phase = p->m_prepareState;
    if (phase >= MUSICPREP_IDENT && (phase <= MUSICPREP_WAIT_SONG || phase == LOADSTEP_READY)) {
        StopDjStream();
        if (p->m_identVoice) {          // StopIdent 0x154370's body (that one stays out of line)
            if (p->m_identVoice->IsActive())
                p->m_identVoice->Stop();
        }
        p->m_identVoice = 0;
        p->m_jobs &= ~MUSICJOB_IDENT_ON;
        if (!p->UnloadIdentBank()) {
            p->LoadIdentBank();
            return false;
        }
        Stop();
        p->m_musicEnabled = true;
        p->m_prepareState = LOADSTEP_RELEASED;
    }
    // SetMode(MUSICMODE_NONE) written out: the game reads m_mode twice (the switch value, then the compare).
    const int mode = MUSICMODE_NONE;
    int old = m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    m_inRace = 0;
    m_fade = g_menuMusicFadeScale;
    *(MATCH_VOLATILE bool *)&g_musicOn = false;   // ONLY-MATCHING form: m_mode must be read again after this store
    if (mode == m_mode)
        return true;
    m_mode = mode;
    switch (old) {
    case MUSICMODE_PRE_RACE:    // must stay: SetMode's arm for a race, which never runs here, keeps the switch's table of five
        if (mode == MUSICMODE_RACE && m_state != MUSICSTATE_OFF) {
            stopB = false;
            stopA = false;
        }
        // fall through
    case MUSICMODE_MENU:
    case MUSICMODE_MENU_2:
    case MUSICMODE_SILENT:
    case MUSICMODE_RACE:
        if (m_state != MUSICSTATE_START_SONG || mode == MUSICMODE_PRE_RACE) {
            if (stopA)
                StopAll();
            if (m_mode != MUSICMODE_SILENT && stopB) {
                if (NeedsNewSong() || !IsSongAllowed()) {
                    ChooseNextSong();
                    restarted = true;
                }
                if (m_noSongForMode)
                    m_state = MUSICSTATE_NO_SONG;
                else {
                    PrepareSong();
                    m_state = MUSICSTATE_WAIT_SONG;
                }
            }
        }
        break;
    }
    if (m_mode == MUSICMODE_PRE_RACE) {
        StopDjStream();
        if (!restarted && (!m_isBuiltIn || m_needsNewSong || !IsSongAllowed()))
            ChooseNextSong();
        m_state = MUSICSTATE_WAIT_SONG;
    }
    return true;
}

// The old mode's stop sequence of SetModeOol (the game's switch repeats it per case).
static __forceinline void StopTrackOol(CMusicPlayer *self, int mode, bool stopA, bool stopB, bool &restarted)
{
    if (self->m_state == MUSICSTATE_START_SONG && mode != MUSICMODE_PRE_RACE)
        return;
    if (stopA)
        self->StopAll();
    if (self->m_mode != MUSICMODE_SILENT && stopB) {
        if (self->NeedsNewSong() || !self->IsSongAllowed()) {
            self->ChooseNextSong();
            restarted = true;
        }
        if (self->m_noSongForMode)
            self->m_state = MUSICSTATE_NO_SONG;
        else {
            self->PrepareSong();
            self->m_state = MUSICSTATE_WAIT_SONG;
        }
    }
}

// FUNCTION: 0x00154110
// The out-of-line SetMode for a run-time mode. Before and in an event the music plays at 0.7 of its volume, in the menus
// at 0.4 (Init copies both from g_sfxScaleDefaults).
void CMusicPlayer::SetModeOol(int mode)
{
    int old = m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    float fade;
    if (mode == MUSICMODE_RACE) {
        m_inRace = 1;
        fade = g_eventMusicFadeScale;         // 0x3EC934 in .data, not a literal
    } else {
        m_inRace = 0;
        if (mode == MUSICMODE_PRE_RACE || mode == MUSICMODE_CRASH)
            fade = g_eventMusicFadeScale;
        else
            fade = g_menuMusicFadeScale;     // 0x3EC930
    }
    m_fade = fade;
    g_musicOn = (mode == MUSICMODE_RACE || mode == MUSICMODE_CRASH);
    if (mode == m_mode)
        return;

    m_mode = mode;
    switch (old) {
    case MUSICMODE_PRE_RACE:
        if (mode == MUSICMODE_RACE && m_state != MUSICSTATE_OFF) {
            stopB = false;              // the DJ may finish his talk while the race begins
            stopA = false;
        }
    case MUSICMODE_MENU:
    case MUSICMODE_MENU_2:
    case MUSICMODE_SILENT:
    case MUSICMODE_RACE:
        StopTrackOol(this, mode, stopA, stopB, restarted);
        break;
    }
    if (m_mode == MUSICMODE_PRE_RACE) {
        StopDjStream();
        if (!restarted && (!m_isBuiltIn || m_needsNewSong || !IsSongAllowed()))
            ChooseNextSong();
        m_state = MUSICSTATE_WAIT_SONG;
    }
}

// FUNCTION: 0x00154270
// Plays the ident, the radio station's short jingle, once, if its bank is loaded and none is playing yet.
void CMusicPlayerImpl::PlayIdent()
{
    if (m_identBank && !m_identVoice) {
        CSoundParams params;
        params.m_sound = (CSound *)m_identSound;
        params.m_volume = m_identVolume;
        params.m_looped = false;
        params.m_group = 0xD;
        params.m_ignoreVolumeOption = true;
        CVoice *voice = g_soundMgr.m_player.PlayOnStream(&params);
        m_identVoice = (CSoundHandle *)voice;
        if (voice) {
            m_jobs |= MUSICJOB_IDENT_ON;
            voice->flags31 |= VOICEF_NO_SLOWDOWN;
        }
    }
}

// FUNCTION: 0x00154350
bool CMusicPlayerImpl::IsIdentPlaying()
{
    if (m_identVoice)
        return m_identVoice->IsActive();
    return false;
}

// FUNCTION: 0x00154370
void CMusicPlayerImpl::StopIdent()
{
    if (m_identVoice) {
        if (m_identVoice->IsActive())
            m_identVoice->Stop();
    }
    m_identVoice = 0;
    m_jobs &= ~MUSICJOB_IDENT_ON;
}

// FUNCTION: 0x001543b0
// Loads the bank of the next ident ("sound\ident0.awd" to "ident9.awd", in turn); true once it is there.
bool CMusicPlayerImpl::LoadIdentBank()
{
    if (!(m_jobs & MUSICJOB_IDENT_LOADING)) {
        sprintf(m_identBankPath, "%s%s%d.awd", g_awdDir, g_awdName, (int)m_identIndex);
        m_jobs |= MUSICJOB_IDENT_LOADING;
    }
    m_identBank = g_soundMgr.m_banks.Load(m_identBankPath, 0, 0x800);
    if (!m_identBank)
        return false;
    m_identSound = (int)FindBankSound(m_identBank, &kIdentSound, 0);
    m_jobs &= ~MUSICJOB_IDENT_LOADING;
    m_identIndex++;
    if (m_identIndex == 10)
        m_identIndex = 0;
    return true;
}

// FUNCTION: 0x00154460
bool CMusicPlayerImpl::UnloadIdentBank()
{
    if (m_jobs & MUSICJOB_IDENT_LOADING) {
        m_jobs |= MUSICJOB_IDENT_UNLOAD;
        return false;
    }
    if (m_identBank) {
        g_soundMgr.m_banks.Unload(m_identBank);
        unsigned flags = m_jobs & ~MUSICJOB_IDENT_UNLOAD;
        m_identBank = 0;
        m_identSound = 0;
        m_jobs = flags;
    }
    return true;
}

// Must be plain floats, not elements of g_sfxScaleDefaults in front of them.
extern float g_djStreamVolume;              // 0x003EC95C, defined at the end of the file
extern float g_djStreamVolumeSurround;      // 0x003EC960

// FUNCTION: 0x001544c0 ?UpdateMenuMusic@CMusicPlayerImpl@@QAEXXZ
// The menus' part of CMusicPlayer::Update. When the world map shows an event or, in the World Tour, the cars are up, one piece
// of the DJ about the chosen track plays on m_djStream; elsewhere he is silent. The song goes on by itself, by m_state.
void CMusicPlayerImpl::UpdateMenuMusic()
{
    CONV_STACK_THIS();
    if (g_movieNumber < 0x1A)           // FEMOVIE_MENU_BACKGROUND; the numbers below are the logos and the training films
        return;
    // The DJ: choose the bank about the track, then a piece of it (not the last one again), and let him speak once.
    switch (m_djMenuMode) {
    case DJMENU_OFF:
    case DJMENU_MAP_1:
    case DJMENU_MAP_2:
        ((CMusicPlayer *)this)->StopDjStream();
        m_jobs &= ~MUSICJOB_DJ_ON;
        m_djDone = false;
        break;
    case DJMENU_EVENT:
    case DJMENU_CARS:
        if (!m_djBankPath[0]) {
            CgsID track = g_widgetMgr.m_satNav.CurrentTrack();
            PickTrackBank(m_djBankPath, &m_djFirst, &m_djEnd);
            m_djTrack = track;
        }
        if (g_gameMode != GAMEMODE_WORLD_TOUR)
            break;
        bool djOn = m_djOff == 0;
        if (djOn) {
            if (!m_djDone) {
                if (!m_djStream)
                    m_djStream = g_audioStreamPool.Allocate();
                if (m_djStream) {
                    if (!(m_jobs & MUSICJOB_DJ_ON)) {
                        if (m_djStream->LoadBank(m_djBankPath)) {
                            m_djNumSongs = m_djStream->m_format->m_numEntries;
                            if (m_djEnd == 0)
                                m_djEnd = m_djNumSongs;
                            int range = m_djEnd - m_djFirst;
                            int idx = ((char)m_djOrderPos + 1) % 0x26;
                            m_djOrderPos = (char)idx;
                            int old = m_djSong;
                            m_djSong = m_djFirst + m_djOrder[(char)idx] % range;
                            if (old == m_djSong) {
                                idx = ((char)idx + 1) % 0x26;
                                m_djOrderPos = (char)idx;
                                m_djSong = m_djFirst + m_djOrder[(char)idx] % range;
                            }
                        }
                        if (m_djNumSongs > 0 &&
                            m_djStream->Play(m_djBankPath, m_djSong, 0)) {
                            m_jobs |= MUSICJOB_DJ_ON;
                            m_djStream->SetMixVolumes(krMusicMixFront, krMusicMixRear, krMusicMixCentre, krMusicMixSub);
                            m_djStream->Resume();
                            m_djStream->m_volume = g_djStreamVolume * m_djVolume;
                            m_djStream->m_group = 14;
                            m_djDone = true;
                        }
                    } else {
                        if (m_djStream->IsNotPlaying()) {
                            m_jobs &= ~MUSICJOB_DJ_ON;
                            ((CMusicPlayer *)this)->StopDjStream();
                            m_djNumSongs = -1;
                        }
                    }
                }
            }
        }
        if (djOn)
            goto step;                  // past the end of the DJ's talk below; the switch's `break` leads there
        break;
    }
    if (!m_djDone) {
        m_jobs &= ~MUSICJOB_DJ_ON;
        ((CMusicPlayer *)this)->StopDjStream();
        m_djNumSongs = -1;
    }
step:
    // The song: start it, or go on with the one that was held; play it (or the next) again when it is over.
    switch (m_state) {
    case MUSICSTATE_WAIT_SONG:
        if (m_useStream && m_streamState != TRAXSTREAM_READY)
            return;
        m_state = MUSICSTATE_START_SONG;
    case MUSICSTATE_START_SONG:
        if (m_jobs & MUSICJOB_SONG_HELD) {
            Resume();
            m_jobs &= ~MUSICJOB_SONG_HELD;
        } else {
            Play();
            m_jobs &= ~0x40u;
        }
        m_jobs |= MUSICJOB_SONG_ON;
        m_state = MUSICSTATE_SONG;
    case MUSICSTATE_SONG:
        if (m_useStream) {
            if (m_mayPlay)
                return;
        } else {
            int state = m_stream.m_state;
            if (state == MUSIC_PLAYING || state == MUSIC_DECODER)
                return;
            if (state == MUSIC_OPENING && (m_stream.m_flags & MUSICF_DECODER))
                return;
        }
        Play();
    }
}

// FUNCTION: 0x00154800 ?UpdatePreRaceMusic@CMusicPlayerImpl@@QAEXXZ
// The part of CMusicPlayer::Update before a race: an ident, then the DJ says something about the event. With the DJ
// switched off, in split screen, online and outside the World Tour there is nothing at all.
// The `stream` locals of MUSICSTATE_DJ_BANK and MUSICSTATE_DJ_TALKS must stay as they are.
void CMusicPlayerImpl::UpdatePreRaceMusic()
{
    if (m_djOff || g_numLocalRacers > 1 || g_onlineStage || g_gameMode != GAMEMODE_WORLD_TOUR) {
        m_state = MUSICSTATE_OFF;
    }
    switch (m_state) {
    case MUSICSTATE_WAIT_SONG :             // the first frame: end the music of the menus
        ((CMusicPlayer *) this)->Stop();
    case MUSICSTATE_NO_SONG :
        m_state = MUSICSTATE_DJ_STREAM;
    case MUSICSTATE_DJ_STREAM :             // the ident, a stream for the DJ, and the bank to take a piece from
        PlayIdent();
        m_djStream = g_audioStreamPool.Allocate();
        if (!m_djStream) {
            return;
        }
        PickIntroDjBank(m_djBankPath, &m_djFirst, &m_djEnd);
        m_state = MUSICSTATE_DJ_BANK;
    case MUSICSTATE_DJ_BANK :               // load the bank and choose any piece of it
        if ((unsigned)((CVoiceList *) & g_soundMgr.m_voicePool)->CountOpening() > 0) {
            CAudioStream *stream = m_djStream;
            if (stream->m_state > STREAM_PRIMING || stream->m_state == STREAM_IDLE) {
                return;
            }
        }
        if (!m_djStream->LoadBank(m_djBankPath)) {
            return;
        }
        m_djNumSongs = m_djStream->m_format->m_numEntries;
        if (m_djEnd == 0) {
            m_djEnd = m_djNumSongs;
        }
        {
            unsigned range = m_djEnd - m_djFirst;
            m_djSong = m_djFirst + (g_soundRandom.Int() % range);
            m_state = MUSICSTATE_DJ_OPEN;
        }
    case MUSICSTATE_DJ_OPEN :
        if (!m_djStream->Play(m_djBankPath, m_djSong, 0)) {
            return;
        }
        m_state = MUSICSTATE_DJ_START;
    case MUSICSTATE_DJ_START :              // the ident is over: load the next one, and let the DJ speak
        if (m_identVoice && m_identVoice->IsActive()) {
            return;
        }
        StopIdent();
        UnloadIdentBank();
        LoadIdentBank();
        m_djStream->SetMixVolumes(krMusicMixFront, krMusicMixRear, krMusicMixCentre, krMusicMixSub);
        m_djStream->Resume();
        m_djStream->m_group = 14;
        m_djStream->m_volume = m_djVolume * g_djStreamVolumeSurround;
        m_jobs |= MUSICJOB_DJ_ON;
        m_state = MUSICSTATE_DJ_TALKS;
    case MUSICSTATE_DJ_TALKS :
        {
            CAudioStream *stream = m_djStream;
            if (stream->m_state == STREAM_PLAYING) {
                return;
            } else if (STREAM_PAUSED == stream->m_state) {
                return;
            }
        }
        m_jobs &= ~MUSICJOB_DJ_ON;
        ((CMusicPlayer *) this)->StopDjStream();
        m_state = MUSICSTATE_OFF;
    }
}

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (first racer's byte; records are 0x27E0 apart)

// The two states of the first player's flow (g_playerFlows[0].m_current, 0x004CFB24) during which the DJ stays quiet and
// the song goes on: "S_PCREPLAY__" and "S_PCOUTRO___" (their ids are the names packed in base 40).
// The ternary decides nothing and leaves no code, but must stay: other registers otherwise.
static __forceinline unsigned __int64 CurrentFlowStateId(const CState *s)
{
    return s ? g_playerFlows[0].m_current->m_id : g_playerFlows[0].m_current->m_id;
}
static __forceinline bool IsQuietFlowState(const CState *s)
{
    return CurrentFlowStateId(s) == CAMSTATE_REPLAY || CurrentFlowStateId(s) == CAMSTATE_OUTRO;
}

// FUNCTION: 0x00154a70 ?UpdateRaceMusic@CMusicPlayerImpl@@QAEXXZ
// The part of CMusicPlayer::Update for the music of a race: songs, and between them the DJ, whose pieces come from a bank
// of their own and play on a second stream (m_djStream). A short "ident" sound (m_identVoice) covers each change. Nothing plays
// in split screen and in crash events. Online, outside the World Tour, in a replay or with the DJ switched off (m_djOff) the
// DJ does not interrupt the songs, and at most an ident comes between two. m_state goes from MUSICSTATE_SONG through the cases below round to MUSICSTATE_START_SONG.
void CMusicPlayerImpl::UpdateRaceMusic()
{
    CONV_STACK_THIS();
    bool allCrashing = true;            // every local player
    bool goesOn = false;                // the songs follow each other without the DJ
    if (g_numLocalRacers > 1 || g_game.IsCrashMode()) {
        ((CMusicPlayer *)this)->Stop();
        return;
    }
    if (g_game.IsCrashMode() || g_onlineStage || m_djOff || g_gameMode != GAMEMODE_WORLD_TOUR) {
        if (m_useStream)
            m_songFlags |= SONGF_GO_ON;
        else
            m_stream.m_flags |= MUSICF_GO_ON;
        goesOn = true;
    }
    CState *flowState = g_playerFlows[0].m_current;
    bool quiet = false;
    if (flowState && IsQuietFlowState(flowState))
        quiet = true;
    if (!quiet) {
        for (int i = 0; i < g_numLocalRacers; i++)
            allCrashing = allCrashing && *((const char *)&g_player1Crashing + i * 0x27E0);
        bool shutdown = allCrashing;
        if (shutdown) {                 // silence, begin again with an ident later
            StopIdent();
            if (!(m_jobs & MUSICJOB_SONG_HELD)) {
                Pause();
                m_jobs |= MUSICJOB_SONG_HELD;
            }
            ((CMusicPlayer *)this)->StopDjStream();
            m_state = MUSICSTATE_NEXT_SONG;
            m_jobs &= ~(MUSICJOB_SONG_ON | MUSICJOB_DJ_ON);
            m_djNumSongs = -1;
            return;
        }
    } else {
        if (m_useStream)
            m_songFlags |= SONGF_GO_ON;
        else
            m_stream.m_flags |= MUSICF_GO_ON;
        goesOn = true;
    }
    switch (m_state) {
    case MUSICSTATE_SONG:               // a song plays, until its end or the DJ's next turn (m_djWait)
        if (IsPlaying() || m_skipped) {
            if (m_skipped && !IsPlaying())
                Play();
        } else {
            goto tail;
        }
    case MUSICSTATE_NO_SONG:
        if (goesOn)
            return;
        {
            float left = m_djWait - g_frameTime;
            m_djWait = left;
            if (left > 0.0f)
                return;
        }
        if (m_state != MUSICSTATE_NO_SONG) {
            if (GetPlayTime() < 20000) {
                m_djWait = g_soundRandom.Float() * kTen + krMusicWaitSeconds;
                return;
            }
            Pause();
            m_jobs |= MUSICJOB_SONG_HELD;
        }
    tail:                               // the song is over or paused; `goto` in the case above skips the wait
        m_jobs &= ~MUSICJOB_SONG_ON;
        if (goesOn == true) {
            m_state = MUSICSTATE_NEXT_SONG;
            return;
        }
        m_state = MUSICSTATE_IDENT;
    case MUSICSTATE_IDENT:
        PlayIdent();
        m_state = MUSICSTATE_DJ_STREAM;
    case MUSICSTATE_DJ_STREAM:          // a stream for the DJ, and the bank to take a piece from
        m_djStream = g_audioStreamPool.Allocate();
        if (!m_djStream)
            return;
        PickRaceDjBank(m_djBankPath, &m_djFirst, &m_djEnd);
        m_state = MUSICSTATE_DJ_BANK;
    case MUSICSTATE_DJ_BANK:            // load the bank, then choose the piece: the next in m_djOrder, not the last one again
        {
            CAudioStream *stream = m_djStream;
            if (!stream->IsLoading() && (unsigned)((CVoiceList *)&g_soundMgr.m_voicePool)->CountOpening() > 0)
                return;
            if (!stream->LoadBank(m_djBankPath))
                return;
        }
        m_djNumSongs = m_djStream->m_format->m_numEntries;
        if (m_djEnd == 0)
            m_djEnd = m_djNumSongs;
        {
            int range = m_djEnd - m_djFirst;
            int idx = ((signed char)m_djOrderPos + 1) % 0x26;
            int old = m_djSong;
            m_djOrderPos = (unsigned char)idx;
            m_djSong = m_djFirst + m_djOrder[(signed char)idx] % range;
            if (old == m_djSong) {
                idx = ((signed char)idx + 1) % 0x26;
                m_djOrderPos = (unsigned char)idx;
                m_djSong = m_djFirst + m_djOrder[(signed char)idx] % range;
            }
        }
        m_state = MUSICSTATE_DJ_OPEN;
    case MUSICSTATE_DJ_OPEN:
        if (!m_djStream->Play(m_djBankPath, m_djSong, 0))
            return;
        m_state = MUSICSTATE_DJ_START;
    case MUSICSTATE_DJ_START:           // the ident is over: load the next one, and let the DJ speak
        if (IsIdentPlaying())
            return;
        StopIdent();
        UnloadIdentBank();
        LoadIdentBank();
        m_djStream->SetMixVolumes(krMusicMixFront, krMusicMixRear, krMusicMixCentre, krMusicMixSub);
        m_djStream->Resume();
        if (g_soundMgr.m_surround)
            m_djStream->m_volume = m_djVolume * g_djStreamVolumeSurround;     // 0x3EC960
        else
            m_djStream->m_volume = m_djVolume * g_sfxScaleDefaults[8];
        m_djStream->m_group = 14;
        m_state = MUSICSTATE_DJ_TALKS;
    case MUSICSTATE_DJ_TALKS:
        if (!m_djStream->IsNotPlaying())
            return;
        m_djStream->Close();
        m_djNumSongs = -1;
        g_audioStreamPool.Free(m_djStream);
        m_djStream = 0;
        m_state = MUSICSTATE_NEXT_SONG;
    case MUSICSTATE_NEXT_SONG:          // another ident, and get the next song ready
        PlayIdent();
        m_djWait = g_soundRandom.Float() * kTen + krMusicWaitSeconds;
        if (!IsStreamReady()) {
            if (!(m_jobs & MUSICJOB_SONG_HELD) && (((CMusicPlayer *)this)->NeedsNewSong() || !((CMusicPlayer *)this)->IsSongAllowed()))
                ((CMusicPlayer *)this)->ChooseNextSong();
            if (m_noSongForMode[0]) {
                m_state = MUSICSTATE_NO_SONG_WAIT;
                return;
            }
            ((CMusicPlayer *)this)->PrepareSong();
        }
        m_state = MUSICSTATE_WAIT_SONG;
    case MUSICSTATE_WAIT_SONG:
        if (!IsStreamReady())
            return;
        m_state = MUSICSTATE_START_SONG;
    case MUSICSTATE_START_SONG:         // the ident is over: start the song, or go on with the one that was held
        if (IsIdentPlaying())
            return;
        StopIdent();
        UnloadIdentBank();
        LoadIdentBank();
        if (m_jobs & MUSICJOB_SONG_HELD) {
            Resume();
            m_jobs &= ~MUSICJOB_SONG_HELD;
        } else {
            Play();
            m_jobs &= ~0x40u;
        }
        m_jobs |= MUSICJOB_SONG_ON;
        m_state = MUSICSTATE_SONG;
        return;
    case MUSICSTATE_NO_SONG_WAIT:       // no song is chosen for this mode: idents and the DJ only
        if (IsIdentPlaying())
            return;
        StopIdent();
        UnloadIdentBank();
        LoadIdentBank();
        m_state = MUSICSTATE_NO_SONG;
        return;
    }
}

// FUNCTION: 0x00155060
// The path of the DJ's bank about the region a track is in, "tracks\E_DJUS.xwb" for example.
void __stdcall BuildRegionDjBankPath(CgsID track, char *path)
{
    sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language],
            g_bankRegion[GetTrackRegion(FindTrackIndex(track))], g_bankExt);
}

// FUNCTION: 0x001550b0
// Builds the path of the DJ's bank about a track, "tracks\<id[0..1]>\<id[3..4]>_<id[6]>1\<lang><djrace>.xwb", and returns
// which of its pieces to choose from (from first to end - 1): 0 to 0x15 about the track; for a crash event 0x16 to 0x1D in
// the menus and 0x1E to 0x25 before the event.
void __stdcall GetDjTrackBankPath(int *first, int *end, CgsID track, char *path, bool isCrash, bool inMenus)
{
    char idstr[CGSID_MAX_CHARS + 1];
    char dir[0x20];
    strcpy(dir, "tracks\\");
    CgsIDToString(track, idstr);
    strncat(dir, idstr, 2);
    strcat(dir, "\\");
    strncat(dir, idstr + 3, 2);
    strcat(dir, "_");
    idstr[7] = '1';
    strncat(dir, idstr + 6, 2);
    strcat(dir, "\\");
    sprintf(path, "%s%s%s%s", dir, g_bankLanguage[g_language], g_bankDjRace, g_bankExt);
    if (isCrash) {
        if (inMenus) {
            *first = 0x16;
            *end = 0x1e;
        } else {
            *first = 0x1e;
            *end = 0x26;
        }
    } else {
        *first = 0;
        *end = 0x16;
    }
}

// FUNCTION: 0x001551e0
// Builds the path of the DJ's bank about the current kind of event: "djmfo" Face Off, "djmgp" Grand Prix, "djmra" race,
// "djmel" Eliminator, "djmrr" Road Rage, "djmbl" Burning Lap, "djmcr" crash. The other kinds get no name.
void __stdcall BuildEventDjBankPath(char *path)
{
    CONV_STACK(path);
    CStageBase *session = g_session;
    CB3StageLogic *mode = session->mode;
    int kind = mode->GetOfflineGameModeType();
    if (kind == OFFLINETYPE_ONLINE) {
        switch (mode->GetOnlineGameModeType()) {
        case ONLINETYPE_RACE: kind = OFFLINETYPE_RACE; break;
        case 1: kind = 2; break;        // no mode answers 1, and 2 has no bank
        case ONLINETYPE_ROAD_RAGE: kind = OFFLINETYPE_ROAD_RAGE; break;
        default: kind = OFFLINETYPE_CRASH; break;
        }
    }
    const char *name = 0;
    switch (kind) {
    case OFFLINETYPE_RACE:
        if (g_raceState.numAIDrivers == 1) {
            name = "djmfo";
        } else {
            CB3ChampionshipChallenge *series = (CB3ChampionshipChallenge *)g_session->owner;
            bool multi = false;
            if (series->m_type == 1)
                multi = series->m_info->numStages > 1;
            if (multi)
                name = "djmgp";
            else
                name = "djmra";
        }
        break;
    case OFFLINETYPE_ELIMINATOR: name = "djmel"; break;
    case OFFLINETYPE_ROAD_RAGE: name = "djmrr"; break;
    case OFFLINETYPE_BURNING_LAP: name = "djmbl"; break;
    case OFFLINETYPE_CRASH: name = "djmcr"; break;
    }
    sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language], name, g_bankExt);
}

// FUNCTION: 0x001552e0
void CMusicPlayer::StopDjStream()
{
    CMusicPlayerImpl *self = (CMusicPlayerImpl *)this;
    if (self->m_djStream) {
        self->m_djStream->Stop();
        self->m_djStream->Close();
        g_audioStreamPool.Free(self->m_djStream);
        self->m_djStream = 0;
    }
    self->m_djBankPath[0] = 0;
}

// FUNCTION: 0x00155330
void CMusicPlayer::StopAll()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    p->m_djMenuMode = DJMENU_OFF;
    p->m_djSong = -1;
    p->m_djNumSongs = -1;
    p->m_djFirst = 0;
    p->m_djEnd = 0;
    p->m_jobs &= MUSICJOB_IDENT_LOADING | MUSICJOB_IDENT_UNLOAD;
    p->m_djDone = false;
    m_state = MUSICSTATE_OFF;
    Stop();
    if (p->m_identVoice) {
        if (p->m_identVoice->IsActive())
            p->m_identVoice->Stop();
    }
    p->m_identVoice = 0;
    p->m_jobs &= ~MUSICJOB_IDENT_ON;
    StopDjStream();
    ShuffleDjOrder();
}

// FUNCTION: 0x001553d0
void CMusicPlayer::ShuffleDjOrder()
{
    CMusicPlayerImpl *self = (CMusicPlayerImpl *)this;
    self->m_djOrderPos = (unsigned char)(g_soundRandom.Int() % sizeof(self->m_djOrder));
    ShuffleBytes(sizeof(self->m_djOrder), self->m_djOrder);
}

// FUNCTION: 0x00155420
// Stops the song and makes the next one current: from the soundtrack chosen (m_soundtrackIndex), in order or at random as the
// options say (their byte 0x3A, playAtRandom). Its number goes into byte 0x37 of the options; no reader of that was found.
void CMusicPlayer::ChooseNextSong()
{
    Stop();
    int soundtrack = ((CMusicPlayerImpl *)this)->m_soundtrackIndex;
    CMusicPreset preset;
    if (soundtrack < 1)
        preset = g_musicPreset;
    else {
        LoadSoundtrack(soundtrack - 1, &preset);
        preset.index = soundtrack;
    }
    unsigned char shuffle = ((unsigned char *)&g_options)[0x3A];
    int mode = (shuffle != 0) + 1;      // PLAYMODE_IN_ORDER or PLAYMODE_SHUFFLED (the enumerator in the sum gives other code)
    ((CMusicPlayerImpl *)this)->m_playMode = mode;
    int song = NextSong();
    ((CMusicPlayerImpl *)this)->SetSoundtrack(&preset, song, mode);
    ((unsigned char *)&g_options)[0x37] = (unsigned char)song;
}

// FUNCTION: 0x001554a0
// Picks the bank for the DJ's next talk during a race: one time in 16 each "djwww", "djgen" (general talk) and the bank
// about the kind of event (0x1551E0), otherwise the bank about the track.
void CMusicPlayerImpl::PickRaceDjBank(char *path, int *first, int *end)
{
    CONV_STACK_THIS();
    int pick = g_soundRandom.Int() & 0xF;
    if (pick == 0) {
        *first = 0;
        *end = 0;
        sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language], g_bankDjWww, g_bankExt);
        return;
    }
    if (pick == 7) {
        *first = 0;
        *end = 0;
        sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language], g_bankDjGen, g_bankExt);
        return;
    }
    if (pick == 0xF) {
        BuildEventDjBankPath(path);
        *first = 0;
        *end = 0;
        return;
    }
    GetDjTrackBankPath(first, end, *(CgsID *)&g_raceState.trackIdLo, path, 0, 0);
}

// FUNCTION: 0x00155590
void CMusicPlayerImpl::PickIntroDjBank(char *MATCH_VOLATILE path, int *first, int *end)  // MATCH_VOLATILE: path reloaded from its slot at every use; plain pointer differs
{
    CONV_STACK_THIS();
    CgsID track = *(CgsID *)&g_raceState.trackIdLo;
    if (g_game.IsCrashMode()) {
        GetDjTrackBankPath(first, end, track, path, 1, 0);
        return;
    }
    if (g_soundRandom.Int() & 1) {
        BuildEventDjBankPath(path);
        *first = 0;
        *end = 0;
        return;
    }
    GetDjTrackBankPath(first, end, track, path, 0, 0);
}

// FUNCTION: 0x00155630
void CMusicPlayerImpl::PickTrackBank(char *path, int *first, int *end)
{
    CONV_STACK_THIS();
    CgsID track = g_widgetMgr.m_satNav.CurrentTrack();
    if (!g_widgetMgr.m_satNav.m_isCrashJunction) {
        if ((g_soundRandom.Int() & 7) == 0) {
            BuildRegionDjBankPath(track, path);
            *first = 0;
            *end = 0;
            return;
        }
        GetDjTrackBankPath(first, end, track, path, 0, 1);
        return;
    }
    GetDjTrackBankPath(first, end, track, path, 1, 1);
}
void ShuffleBytes(unsigned count, unsigned char *bytes);
extern float g_breakerRandScale;                // 0x0054F46C

// FUNCTION: 0x00153be0 ?PrepareStep@CMusicPlayer@@QAE_NH@Z (this=EAX, mode on the stack, ret 4)
// Gets the music ready for a mode: MUSICMODE_MENU when the menus start (CB3FrontEnd::Prepare), MUSICMODE_RACE for an event
// (CAudioGame::PrepareStep 0x13EA20). Called until it returns true.
bool CMusicPlayer::PrepareStep(int mode)
{
    CMusicPlayer *mp = this;
    CStageBase *stage = g_session;
#define IMPL ((CMusicPlayerImpl *)mp)
    int &state = IMPL->m_prepareState;
    switch (state) {
    case LOADSTEP_BEGIN: case LOADSTEP_RELEASED: case LOADSTEP_DESTROYED:
        mp->m_state = MUSICSTATE_OFF;
        state = MUSICPREP_IDENT;
    case MUSICPREP_IDENT:               // the menus have no idents
        if (stage != &g_frontEnd && !((CMusicPlayerImpl *)mp)->LoadIdentBank())
            return false;
        state = MUSICPREP_3;
    case MUSICPREP_3:
        state = MUSICPREP_FLAGS;
    case MUSICPREP_FLAGS:               // stop the old song, and see which songs are switched on (split screen has no music)
        if (stage != &g_splitScreenStage && !((CMusicPlayerImpl *)mp)->ResetSongFlags())
            return false;
        state = MUSICPREP_5;
    case MUSICPREP_5:
        state = MUSICPREP_SONG;
    case MUSICPREP_SONG: case LOADSTEP_READY: {     // a random time until the DJ's first turn, and a song
        mp->StopAll();
        unsigned random = g_soundRandom.Int();
        IMPL->m_djWait = (float)random * g_breakerRandScale * kTen + krMusicWaitSeconds;
        if (IMPL->m_musicEnabled && mp->m_state) {
            if (mode == MUSICMODE_RACE)
                IMPL->m_songFlags |= SONGF_IN_RACE;
            else
                IMPL->m_songFlags &= ~SONGF_IN_RACE;
            if (!mp->m_isBuiltIn || mp->m_needsNewSong || !mp->IsSongAllowed())
                mp->ChooseNextSong();
            if (mp->m_noSongForMode) {
                mp->m_state = MUSICSTATE_NO_SONG;
                state = LOADSTEP_READY;
                goto apply;
            }
            mp->PrepareSong();
            mp->m_state = MUSICSTATE_WAIT_SONG;
            if (mp->m_mode == MUSICMODE_MENU_2) {
                state = LOADSTEP_READY;
                return true;
            }
        }
        state = MUSICPREP_WAIT_SONG;
    }
    case MUSICPREP_WAIT_SONG:
        if (IMPL->m_musicEnabled) {
            IMPL->UpdateStream();
            if (mp->m_isBuiltIn && IMPL->m_streamState != TRAXSTREAM_READY)
                return false;
            mp->m_state = MUSICSTATE_START_SONG;
        } else {
            mp->m_state = MUSICSTATE_OFF;
        }
        state = LOADSTEP_READY;
    default:
        break;
    }
apply:
    // Set the mode, and the volumes from the music option.
    mp->SetModeOol(mode);
    float volume = (float)g_optionMusicVolume * kHundredth;
    IMPL->m_djVolume = g_djVolumeScale * volume;
    float identVolume = g_identVolumeScale * volume;
    IMPL->m_volume = volume;
    IMPL->m_stream.m_volume = volume;
    IMPL->m_identVolume = identVolume;
#undef IMPL
    mp->ShuffleDjOrder();
    return true;
}

// ==== data this file owns (values and order from the XBE) ====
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
const char *g_awdDir = "sound\\";                        // 0x003EC8D0
const char *g_awdName = "ident";                         // 0x003EC8D4
const char *g_bankDir = "tracks\\";                      // 0x003EC8D8
const char *g_bankDjWww = "djwww";                       // 0x003EC8DC
const char *g_bankDjGen = "djgen";                       // 0x003EC8E0
const char *g_bankDjRace = "djrace";                     // 0x003EC8E4
const char *g_bankExt = ".xwb";                          // 0x003EC8E8
const char *g_bankRegion[3] = { "DJUS", "DJEU", "DJAS" }; // 0x003EC8EC
const char *g_bankLanguage[12] = { "E_", "E_", "J_", "G_", "F_", "S_", "I_", "E_", "E_", "E_", "E_", "E_" }; // 0x003EC8F8 by language
float g_djVolumeScale = 1.0f;                                // 0x003EC928
float g_identVolumeScale = 0.85f;                               // 0x003EC92C
float g_menuMusicFadeScale = 0.455f;                              // 0x003EC930
float g_eventMusicFadeScale = 0.6f;                                // 0x003EC934
float g_sfxScaleDefaults[9] = { 1.0f, 1.0f, 0.65f, 0.65f, 0.4f, 0.5f, 0.7f, 0.8f, 1.0f }; // 0x003EC938
float g_djStreamVolume = 0.75f;                          // 0x003EC95C
float g_djStreamVolumeSurround = 0.75f;                  // 0x003EC960
const char *g_musicRadioCfg = "../export/ValueDB/Sound/Radio.cfg"; // 0x003EC964 (nothing reads these three)
const char *g_musicRadioGroup = "Sound/Radio";           // 0x003EC968
float g_audio3EC96C = 2.0f;                              // 0x003EC96C
int g_musicMonitorId = -1;                                  // 0x003EC970 (read only in audiogame.cpp)
// ==== end of data ====
