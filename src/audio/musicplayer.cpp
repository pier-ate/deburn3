// The music player (CMusicPlayer at 0x004115E8): the EA Trax songs, the player's own soundtracks, and the DJ and
// cue streams played around them. The layout is include/audio/musicplayerdata.h.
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
#include "game/raceobj.h"
#include "frontend/widgetmgr.h"
#include "core/conv.h"
#include "app/feloadtask.h"
#include "input/options.h"
#include "cg1/unicode.h"
#include "audio/musicpreset.h"
#include "vehicle/netsnapshot.h"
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
    m_streamState = 6;
    Utf8ToUnicode("EATrax", (UTF16 *)g_musicPreset.name, 0x20);
    m_playMode = 2;
    m_soundtrack = g_musicPreset;
    m_playMode = 2;
    ((CMusicPlayer *)this)->Stop();
    m_isIdle = true;
    m_stream.Init();
    m_numSoundtracks = m_stream.m_numSoundtracks + 1;
    m_songTextState = 1;
    m_songFlags = 0;
    m_bankHigh = 0;
    m_noSongForMode[0] = 0;
    m_hideSongText = 0;
    m_songOrderPos = 0;
    m_songOrderCount = 0;
}

// FUNCTION: 0x00152ed0
// The stream pointer and the bool local must stay.
bool CMusicPlayerImpl::ResetSongFlags()
{
    if (m_streamState != 6)
        ((CMusicPlayer *)this)->Stop();
    for (unsigned i = 0; i < 44; i++)
        g_musicEntries[i].flags = ((unsigned char *)&g_options)[i];
    CMusicStream *stream = &m_stream;
    if (stream->m_state != 6)
        stream->Stop();
    bool stopped = stream->m_state == 6;
    return stopped;
}

// FUNCTION: 0x00152f30
// Per-frame step of the EATrax stream (m_streamState: 0/5 allocate a stream, 1 start playing the
// song, 2 apply the volumes and resume, 3 wait for the song to end and pick the next one).
void CMusicPlayerImpl::UpdateStream()
{
    switch (m_streamState) {
    case 0:
    case 5:
        // The game loads g_numLocalRacers in an event and does not use it: two arms with the same statement, merged
        // after code generation. What the arms tested or did differently is not known.
        if (*(const __int64 *)&g_raceState.trackIdLo && g_numLocalRacers > 1)
            m_streamObj = g_audioStreamPool.Allocate();
        else
            m_streamObj = g_audioStreamPool.Allocate();
        if (m_streamObj == 0)
            return;
        m_songFlags &= ~SONGF_NO_STREAM;
        m_streamState = 1;
    case 1:
        if (!m_streamObj->Play(m_songBankPath, m_song - m_bankHigh * 0x16, m_songPosition))
            return;
        m_songFlags &= ~SONGF_NOT_BEGUN;
        m_streamState = 2;
    case 2:
        if (m_564_0) {
            m_streamObj->SetMixVolumes(1.0f, 0.83f, 0.0f, 0.14f);
            m_streamObj->Resume();
            m_streamObj->m_volume = m_fade * m_volume;
            m_streamObj->m_group = 13;
            m_streamState = 3;
            UpdateSongText();
            m_stream.Update();
            return;
        }
        break;
    case 3:
        if (m_streamObj->m_state == STREAM_PLAYING || m_streamObj->m_state == STREAM_PAUSED) {
            m_streamObj->m_volume = m_fade * m_volume;
            break;
        }
        m_currentSong->flags &= ~8u;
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
// Advances the stream state machine (m_songTextState: 1 waiting for the stream to play, 2 show the song
// text, 4 waiting for the song to run its time, 3/5 reset).
void CMusicPlayerImpl::UpdateSongText()
{
    switch (m_songTextState) {
    case 1:
        if (m_currentSong == 0) {
            return;
        } else if (0 != m_hideSongText) {
            return;
        } else if (m_streamObj == 0 || m_streamObj->m_state != STREAM_PLAYING) {
            return;
        }
        m_songTextState = 2;
    case 2:
        if (!(m_songFlags & SONGF_TEXT_KEPT)) {
            m_songTextEnd = m_streamObj->m_rate * m_streamObj->m_packetsDone + 5000;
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
        m_songTextState = 4;
    case 4:
        if (m_streamObj->m_packetsDone * m_streamObj->m_rate < m_songTextEnd) {
            return;
        }
        m_songTextState = 5;
    case 3:
    case 5:
        g_eaTraxDisplay.m_title = 0;
        g_eaTraxDisplay.m_artist = 0;
        g_eaTraxDisplay.m_album = 0;
        if (m_songTextState == 3) {
            m_songFlags |= SONGF_TEXT_KEPT;
            m_hideSongText = 0;
        } else {
            m_songFlags &= ~SONGF_TEXT_KEPT;
            m_hideSongText = 1;
        }
        m_songTextState = 1;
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
        if (P->m_streamState == 4) {
            unsigned char bits = P->m_songFlags;
            if (bits & SONGF_NOT_BEGUN)
                P->m_streamState = 1;
            else if (bits & SONGF_NO_STREAM)
                P->m_streamState = 0;
            else
                P->m_streamState = 2;
        } else if (P->m_streamState == 6)
            P->m_streamState = 0;
    } else {
        CMusicStream *s = &P->m_stream;
        if (!(s->m_flags & 2))
            s->CreateDecoder();
        s->m_flags |= 4;
        IDirectSoundStream_Pause(s->m_stream, DSSTREAMPAUSE_PAUSE);
        s->m_flags |= 0x12;
    }
#undef P
}

// FUNCTION: 0x001532d0
void CMusicPlayerImpl::Play()
{
    if (m_song != -1) {
        m_isIdle = true;
        m_564_0 = 1;
        if (m_useStream) {
            if (m_streamState == 6)
                ((CMusicPlayer *)this)->PrepareSong();
        } else
            m_stream.Resume();
    }
}

// FUNCTION: 0x00153310
void CMusicPlayer::Stop()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    m_564_0 = 0;
    if (m_isBuiltIn) {
        if (p->m_streamObj) {
            p->m_streamObj->Stop();
            p->m_streamObj->Close();
            g_audioStreamPool.Free(p->m_streamObj);
            p->m_streamObj = 0;
        }
        if (p->m_songTextState == 4) {
            p->m_songTextState = 5;
            p->UpdateSongText();
        }
        p->m_streamState = 6;
    } else
        p->m_stream.Stop();
}

// FUNCTION: 0x00153390 ?Pause@CMusicPlayerImpl@@QAEXXZ
// Pauses the current song and rebuilds its bank file name.
void CMusicPlayerImpl::Pause()
{
    if (m_song == -1)
        return;
    m_564_0 = 0;
    if (m_useStream) {
        if (m_streamObj) {
            if (m_streamState == 3) {
                m_songPosition = m_streamObj->m_playPos;
            } else {
                if (m_streamState == 1)
                    m_songFlags |= SONGF_NOT_BEGUN;
                m_songPosition = 0;
            }
            if (m_songTextState == 4) {
                m_songTextState = 5;
                UpdateSongText();
            }
            CAudioStream *obj = m_streamObj;
            if (obj->m_state == STREAM_PLAYING || obj->m_state == STREAM_PAUSED || obj->m_state == STREAM_STARTING || obj->m_state == STREAM_PRIMING) {
                if (!(obj->m_flags & 0x10)) {
                    if (!(obj->m_flags & STREAMF_FLUSHED)) {
                        IDirectSoundStream_Pause(obj->m_stream, DSSTREAMPAUSE_PAUSE);
                        obj->m_state = STREAM_PAUSED;
                    }
                    obj->m_flags &= ~STREAMF_PAUSE;
                }
            }
            obj->m_flags |= 0x10;
        } else {
            m_songPosition = 0;
            m_songFlags |= SONGF_NO_STREAM;
        }
        m_streamState = 4;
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
        m_stream.m_flags |= 0x12;
    }
}

// FUNCTION: 0x00153500
// Resumes the song that Pause paused.
void CMusicPlayerImpl::Resume()
{
    if (m_song == -1)
        return;
    m_564_0 = 1;
    if (m_useStream) {
        if (m_streamState == 4) {
            unsigned char bits = m_songFlags;
            if (bits & SONGF_NOT_BEGUN) {
                m_streamState = 1;
                m_564_0 = 1;
            } else {
                if (bits & SONGF_NO_STREAM)
                    m_streamState = 0;
                else
                    m_streamState = 2;
                m_564_0 = 1;
            }
        } else
            m_564_0 = 1;
    } else {
        m_stream.m_flags &= ~0x16u;
        IDirectSoundStream_Pause(m_stream.m_stream, DSSTREAMPAUSE_RESUME);
    }
}

// FUNCTION: 0x00153580
int CMusicPlayerImpl::GetPlayTime()
{
    if (m_useStream) {
        if (m_streamObj)
            return m_streamObj->m_rate * m_streamObj->m_packetsDone;
        return 0;
    }
    return (int)((float)m_stream.m_packetsDone * krStreamBlockTime);
}

// FUNCTION: 0x001535c0
// Takes over a soundtrack and starts one of its songs in the given play mode; song -1 stops the music.
bool CMusicPlayerImpl::SetSoundtrack(const CMusicPreset *preset, int song, int mode)
{
    CMusicPreset *dest = &m_soundtrack;
    *dest = *preset;
    m_playMode = mode;
    if (song == -1) {
        ((CMusicPlayer *)this)->Stop();
        m_isIdle = true;
        return false;
    }
    m_isIdle = false;
    if (*(unsigned char *)&preset->isBuiltIn) {
        OpenSong(song);
        return true;
    }
    m_song = song;
    if (m_songTextState == 4) {
        m_songTextState = 5;
        UpdateSongText();
    }
    return m_stream.Play((const CMusicSongId *)dest, song, mode);
}

// FUNCTION: 0x00153660 ?NextSong@CMusicPlayer@@QAEHXZ
// Next song index to play for the current mode (m_playMode: 1/5 = next entry, 2 = shuffled order, 3/4 =
// the current one); -1 (and m_noSongForMode set) when no entry of the soundtrack suits the race state.
int CMusicPlayer::NextSong()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    int song = -1;
    unsigned char mask;
    if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
        mask = 4;
    else
        mask = (g_game.IsCrashMode() ? 2 : 1);
    m_noSongForMode = false;
    switch (p->m_playMode) {
    case 1:
    case 5: {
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
    case 3:
    case 4:
        song = m_song;
        break;
    case 2: {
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
// Makes `song` the current one and opens it: an EA Trax song lies in one of two banks (0-0x15, 0x16 and up), a song
// of a player's soundtrack is opened by the stream.
void CMusicPlayerImpl::OpenSong(int song)
{
    if (song == -1) {
        ((CMusicPlayer *)this)->Stop();
        return;
    }
    m_isIdle = false;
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
        if (m_songTextState == 4) {
            m_songTextState = 5;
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
        return m_564_0;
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
        return m_streamState == 2 ? true : false;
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
    out->titleId = 0xF90;
    out->albumNameId = 0xF90;
    out->artistNameId = 0xF90;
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
    if (m_playMode == 1) {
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
// noinline: the game calls it out of line (SetModeOol and others in other TUs).
__declspec(noinline) bool CMusicPlayer::IsIdle()
{
    if (!m_isBuiltIn)
        return true;
    return m_isIdle;
}

// FUNCTION: 0x00153a40
// True if the current song is switched on for what is on screen (its flags: 4 menus, 1 race, 2 replay).
bool CMusicPlayer::IsReady()
{
    if (m_song == -1)
        return false;
    if (!m_isBuiltIn)
        return true;
    if ((unsigned)m_song >= m_numSongs)
        return false;
    unsigned char mask;
    if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
        mask = 4;
    else
        mask = (g_game.IsCrashMode() ? 2 : 1);
    return (*(unsigned char *)&((CMusicEntry *)m_songs)[m_song].flags & mask) ? true : false;
}

// FUNCTION: 0x00153aa0
void ShuffleShorts(unsigned count, unsigned short *items)
{
    for (unsigned i = 0; i < count; i++) {
        unsigned j = g_soundRandom.Int() % (count - i) + i;
        unsigned short t = items[i];
        unsigned short u = items[j];
        items[j] = t;
        items[i] = u;
    }
}

// FUNCTION: 0x00153b00
void CMusicPlayer::Init()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    p->m_handle = 0;
    p->m_identSound = 0;
    p->m_identBank = 0;
    p->m_streamObj2 = 0;
    p->m_flags618 = 0;
    p->m_djSong = 0;
    p->m_djNumSongs = -1;
    m_mode = 0;
    p->m_prepareState = 1;
    p->m_identIndex = 0;
    p->m_djOff = false;
    p->m_musicEnabled = true;
    p->m_soundtrackIndex = 0;
    p->m_canSkip = true;
    p->ResetState();
    for (int i = 0; i < 0x26; i++)
        p->m_order[i] = (unsigned char)i;
    g_djVolumeScale = g_sfxScaleDefaults[0];
    g_identVolumeScale = g_sfxScaleDefaults[2];
    g_menuMusicFadeScale = g_sfxScaleDefaults[4];
    g_sfxScaleD = g_sfxScaleDefaults[6];
    p->m_djVolume = 0.0f;
    p->m_identVolume = 0.0f;
}

// FUNCTION: 0x00153be0 ?PrepareStep@CMusicPlayer@@QAE_NH@Z (this=EAX, a on the stack, ret 4)
// Gets the music ready for mode `a`: 1 when the menus start (CB3FrontEnd::Start), 5 for an event (CAudioGame::PrepareStep 0x13EA20);
// called until it returns true. m_prepareState: 1, 0x18, 0x19 begin; 2 loads the next ident (not in the menus); 4 stops the
// old song and takes over which songs are switched on; 6, 0x17 wait a random time for the DJ and choose a song; 7 waits until
// the song can play; at the end sets the mode and the volumes. The body is further down.
#define g_currentTask IN_OBJECT(g_game, 0x2e1d0, void **)  // 0x004D5370 (g_game's current mode)

// FUNCTION: 0x00153e50
// CMusicPlayer::Update (this=EAX), every frame: the Black button goes on to the next song in an event (StartPressed is a wrong
// name; not while the DJ speaks), then the mode's step.
void CMusicPlayer::Update()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    g_soundRandom.Int();
    int mode = m_mode;
    p->m_skipped = false;
    bool allowStart;
    if (mode != 3 && p->m_canSkip && (g_raceState.trackIdHi | g_raceState.trackIdLo) && m_state == 2)
        allowStart = true;
    else
        allowStart = false;
    if (((mode != 4 && mode != 5 && mode != 6) || !p->m_streamObj2) && allowStart &&
        g_game.input.StartPressed()) {
        Restart();
        p->m_skipped = true;
    }
    switch (m_mode) {
    case 1:
    case 2:
        p->UpdateMenuMusic();
        break;
    case 4:
        p->UpdatePreRaceMusic();
        break;
    case 5:
        p->UpdateRaceMusic();
        break;
    case 6:
        if (p->m_flags618 & 0x10)
            p->LoadIdentBank();
        if (p->m_flags618 & 0x20)
            p->UnloadIdentBank();
        return;
    }
    if (p->m_flags618 & 0x10)
        p->LoadIdentBank();
    if (p->m_flags618 & 0x20)
        p->UnloadIdentBank();
    if (g_game.IsCrashMode())
        return;
    p->UpdateStream();
}

// FUNCTION: 0x00153f80
// Stops the player when the game's audio is released. Returns false while the cue bank is still busy.
bool CMusicPlayer::Release()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    int phase = p->m_prepareState;
    if (phase >= 2 && (phase <= 7 || phase == 0x17)) {
        StopDjStream();
        if (p->m_handle) {          // ReleaseHandle 0x154370's body (that one stays out of line)
            if (p->m_handle->IsActive())
                p->m_handle->Stop();
        }
        p->m_handle = 0;
        p->m_flags618 &= ~4u;
        if (!p->UnloadIdentBank()) {
            p->LoadIdentBank();
            return false;
        }
        Stop();
        p->m_musicEnabled = true;
        p->m_prepareState = 0x18;
    }
    // SetMode(0) open-coded: the original reads m_mode twice (the switch value, then the compare).
    const int mode = 0;
    int old = m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    m_paused = 0;
    m_fade = g_menuMusicFadeScale;
    *(MATCH_VOLATILE bool *)&g_musicOn = false;   // ONLY-MATCHING form: m_mode must be read again after this store
    if (mode == m_mode)
        return true;
    m_mode = mode;
    switch (old) {
    case 4:     // the general SetMode's `mode == 5` arm, folded away for mode 0 (keeps the 5-entry table)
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
    return true;
}

// The old mode's stop sequence of SetModeOol (the game's switch repeats it per case).
static __forceinline void StopTrackOol(CMusicPlayer *self, int mode, bool stopA, bool stopB, bool &restarted)
{
    if (self->m_state == 1 && mode != 4)
        return;
    if (stopA)
        self->StopAll();
    if (self->m_mode != 3 && stopB) {
        if (self->IsIdle() || !self->IsReady()) {
            self->Restart();
            restarted = true;
        }
        if (self->m_noSongForMode)
            self->m_state = 11;
        else {
            self->PrepareSong();
            self->m_state = 0;
        }
    }
}

// FUNCTION: 0x00154110
// The out-of-line SetMode for a run-time mode: the modes 5 (pause) and 6 set
// the flag at 0x40FBAE, the modes 4 and 6 use the fast fade.
void CMusicPlayer::SetModeOol(int mode)
{
    int old = m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    float fade;
    if (mode == 5) {
        m_paused = 1;
        fade = g_sfxScaleD;         // 0x3EC934 in .data, not a literal
    } else {
        m_paused = 0;
        if (mode == 4 || mode == 6)
            fade = g_sfxScaleD;
        else
            fade = g_menuMusicFadeScale;     // 0x3EC930
    }
    m_fade = fade;
    g_musicOn = (mode == 5 || mode == 6);
    if (mode == m_mode)
        return;

    m_mode = mode;
    switch (old) {
    case 4:
        if (mode == 5 && m_state != 13) {
            stopB = false;
            stopA = false;
        }
    case 1:
    case 2:
    case 3:
    case 5:
        StopTrackOol(this, mode, stopA, stopB, restarted);
        break;
    }
    if (m_mode == 4) {
        StopDjStream();
        if (!restarted && (!m_isBuiltIn || m_isIdle || !IsReady()))
            Restart();
        m_state = 0;
    }
}

// FUNCTION: 0x00154270
// Starts the looped cue voice once the cue's bank is loaded and no handle is held yet.
void CMusicPlayerImpl::PlayIdent()
{
    if (m_identBank && !m_handle) {
        CSoundParams params;
        params.m_sound = (CSound *)m_identSound;
        params.m_volume = m_identVolume;
        params.m_looped = false;
        params.m_priority = 0xD;
        params.m_ignoreVolumeOption = true;
        CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
        m_handle = (CSoundHandle *)voice;
        if (voice) {
            m_flags618 |= 4;
            voice->flags31 |= 0x10;
        }
    }
}

// FUNCTION: 0x00154350
bool CMusicPlayerImpl::HandleActive()
{
    if (m_handle)
        return m_handle->IsActive();
    return false;
}

// FUNCTION: 0x00154370
void CMusicPlayerImpl::ReleaseHandle()
{
    if (m_handle) {
        if (m_handle->IsActive())
            m_handle->Stop();
    }
    m_handle = 0;
    m_flags618 &= ~4u;
}

// FUNCTION: 0x001543b0
// Loads the cue sound bank (the .awd file) and picks the next cue sound.
bool CMusicPlayerImpl::LoadIdentBank()
{
    if (!(m_flags618 & 0x10)) {
        sprintf(m_identBankPath, "%s%s%d.awd", g_awdDir, g_awdName, (int)m_identIndex);
        m_flags618 |= 0x10;
    }
    m_identBank = g_soundMgr.m_banks.Load(m_identBankPath, 0, 0x800);
    if (!m_identBank)
        return false;
    m_identSound = (int)FindBankSound(m_identBank, &kIdentSound, 0);
    m_flags618 &= ~0x10u;
    m_identIndex++;
    if (m_identIndex == 10)
        m_identIndex = 0;
    return true;
}

// FUNCTION: 0x00154460
bool CMusicPlayerImpl::UnloadIdentBank()
{
    if (m_flags618 & 0x10) {
        m_flags618 |= 0x20;
        return false;
    }
    if (m_identBank) {
        g_soundMgr.m_banks.Unload(m_identBank);
        unsigned flags = m_flags618 & ~0x20u;
        m_identBank = 0;
        m_identSound = 0;
        m_flags618 = flags;
    }
    return true;
}

// Must be plain floats, not elements of g_sfxScaleDefaults in front of them.
extern float g_musicCueVolume;              // 0x003EC95C, defined at the end of the file
extern float g_musicCueVolumeSurround;      // 0x003EC960

// FUNCTION: 0x001544c0 ?UpdateMenuMusic@CMusicPlayerImpl@@QAEXXZ
// The menus' part of CMusicPlayer::Update (modes 1 and 2). First the DJ: when the world map shows an event (m_djMenuMode 3) or
// the cars are up (4) one piece about the chosen track plays on m_streamObj2, elsewhere the DJ is silent. Then the song, by
// m_state: 0 wait until it can play, 1 start it or go on with the one that was held, 2 play the next when it is over.
void CMusicPlayerImpl::UpdateMenuMusic()
{
    CONV_STACK_THIS();
    if (g_movieNumber < 0x1A)           // not the movie behind the menus
        return;
    switch (m_djMenuMode) {
    case 0:
    case 1:
    case 2:
        ((CMusicPlayer *)this)->StopDjStream();
        m_flags618 &= ~2u;
        m_djDone = false;
        break;
    case 3:
    case 4:
        if (!m_djBankPath[0]) {
            CgsID track = g_widgetMgr.m_satNav.CurrentTrack();
            PickTrackBank(m_djBankPath, &m_djFirst, &m_djEnd);
            m_djTrack = track;
        }
        if (g_gameMode != 0)
            break;
        bool idle = m_djOff == 0;
        if (idle) {
            if (!m_djDone) {
                if (!m_streamObj2)
                    m_streamObj2 = g_audioStreamPool.Allocate();
                if (m_streamObj2) {
                    if (!(m_flags618 & 2)) {
                        if (m_streamObj2->LoadBank(m_djBankPath)) {
                            m_djNumSongs = m_streamObj2->m_format->m_numEntries;
                            if (m_djEnd == 0)
                                m_djEnd = m_djNumSongs;
                            int range = m_djEnd - m_djFirst;
                            int idx = ((char)m_djOrderPos + 1) % 0x26;
                            m_djOrderPos = (char)idx;
                            int old = m_djSong;
                            m_djSong = m_djFirst + m_order[(char)idx] % range;
                            if (old == m_djSong) {
                                idx = ((char)idx + 1) % 0x26;
                                m_djOrderPos = (char)idx;
                                m_djSong = m_djFirst + m_order[(char)idx] % range;
                            }
                        }
                        if (m_djNumSongs > 0 &&
                            m_streamObj2->Play(m_djBankPath, m_djSong, 0)) {
                            m_flags618 |= 2;
                            m_streamObj2->SetMixVolumes(krMusicMixFront, krMusicMixRear, krMusicMixCentre, krMusicMixSub);
                            m_streamObj2->Resume();
                            m_streamObj2->m_volume = g_musicCueVolume * m_djVolume;
                            m_streamObj2->m_group = 14;
                            m_djDone = true;
                        }
                    } else {
                        if (m_streamObj2->IsNotPlaying()) {
                            m_flags618 &= ~2u;
                            ((CMusicPlayer *)this)->StopDjStream();
                            m_djNumSongs = -1;
                        }
                    }
                }
            }
        }
        if (idle)
            goto step;
        break;
    }
    if (!m_djDone) {
        m_flags618 &= ~2u;
        ((CMusicPlayer *)this)->StopDjStream();
        m_djNumSongs = -1;
    }
step:
    switch (m_state) {
    case 0:
        if (m_useStream && m_streamState != 2)
            return;
        m_state = 1;
    case 1:
        if (m_flags618 & 0x80) {
            Resume();
            m_flags618 &= ~0x80u;
        } else {
            Play();
            m_flags618 &= ~0x40u;
        }
        m_flags618 |= 1;
        m_state = 2;
    case 2:
        if (m_useStream) {
            if (m_564_0)
                return;
        } else {
            int s = m_stream.m_state;
            if (s == MUSIC_PLAYING || s == MUSIC_DECODER)
                return;
            if (s == MUSIC_OPENING && (m_stream.m_flags & MUSICF_DECODER))
                return;
        }
        Play();
    }
}

// FUNCTION: 0x00154800 ?UpdatePreRaceMusic@CMusicPlayerImpl@@QAEXXZ
// The `stream` locals of the cases 5 and 8 must stay as they are.
// The part of CMusicPlayer::Update for mode 4, before a race: an ident, then the DJ says something about the event. m_state:
// 0, 0xB stop the music; 4 the ident, a stream and the bank of pieces; 5 load the bank and choose a piece; 6 open it; 7 wait
// for the ident to end and let the DJ speak; 8 wait for the end; 0xD nothing more. With the DJ switched off, in split screen
// and online there is nothing at all.
void CMusicPlayerImpl::UpdatePreRaceMusic()
{
    if (m_djOff || g_numLocalRacers > 1 || g_onlineStage || g_gameMode != 0) {
        m_state = 0xD;
    }
    switch (m_state) {
    case 0 :
        ((CMusicPlayer *) this)->Stop();
    case 0xB :
        m_state = 4;
    case 4 :
        PlayIdent();
        m_streamObj2 = g_audioStreamPool.Allocate();
        if (!m_streamObj2) {
            return;
        }
        PickIntroDjBank(m_djBankPath, &m_djFirst, &m_djEnd);
        m_state = 5;
    case 5 :
        if ((unsigned)((CVoiceList *) & g_soundMgr.m_voicePool)->CountKind1() > 0) {
            CAudioStream *stream = m_streamObj2;
            if (stream->m_state > 9 || stream->m_state == 0) {
                return;
            }
        }
        if (!m_streamObj2->LoadBank(m_djBankPath)) {
            return;
        }
        m_djNumSongs = m_streamObj2->m_format->m_numEntries;
        if (m_djEnd == 0) {
            m_djEnd = m_djNumSongs;
        }
        {
            unsigned range = m_djEnd - m_djFirst;
            m_djSong = m_djFirst + (g_soundRandom.Int() % range);
            m_state = 6;
        }
    case 6 :
        if (!m_streamObj2->Play(m_djBankPath, m_djSong, 0)) {
            return;
        }
        m_state = 7;
    case 7 :
        if (m_handle && m_handle->IsActive()) {
            return;
        }
        ReleaseHandle();
        UnloadIdentBank();
        LoadIdentBank();
        m_streamObj2->SetMixVolumes(krMusicMixFront, krMusicMixRear, krMusicMixCentre, krMusicMixSub);
        m_streamObj2->Resume();
        m_streamObj2->m_group = 14;
        m_streamObj2->m_volume = m_djVolume * g_musicCueVolumeSurround;
        m_flags618 |= 2;
        m_state = 8;
    case 8 :
        {
            CAudioStream *stream = m_streamObj2;
            if (stream->m_state == 0xB) {
                return;
            } else if (0xA == stream->m_state) {
                return;
            }
        }
        m_flags618 &= ~2u;
        ((CMusicPlayer *) this)->StopDjStream();
        m_state = 0xD;
    }
}

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C
#define g_hudHidden IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA (first racer's byte; records are 0x27E0 apart)

// The two states of the first player's flow (g_playerFlows[0].m_current, 0x004CFB24) during which the race
// soundtrack stays quiet, stopped like a replay: "S_PCREPLAY__" and "S_PCOUTRO___" (their ids are the names packed in base 40).
// The ternary decides nothing and leaves no code, but must stay: other registers otherwise.
static __forceinline unsigned __int64 CurrentFlowStateId(const CState *s)
{
    return s ? g_playerFlows[0].m_current->m_id : g_playerFlows[0].m_current->m_id;
}
static __forceinline bool IsQuietFlowState(const CState *s)
{
    return CurrentFlowStateId(s) == 0xBA38E82B9CC11F7Fui64 || CurrentFlowStateId(s) == 0xBA38E7C8878337FFui64;
}

// FUNCTION: 0x00154a70 ?UpdateRaceMusic@CMusicPlayerImpl@@QAEXXZ
// The part of CMusicPlayer::Update for mode 5, the music of a race: songs, and between them the DJ, whose pieces come from a bank
// of their own and play on a second stream (m_streamObj2). A short "ident" sound (m_handle) covers each change. Nothing plays
// in split screen and in crash events. Online, in a replay or with the DJ switched off (m_djOff) the song goes on without a
// break. m_state steps through the cases below, from 2 round to 1.
void CMusicPlayerImpl::UpdateRaceMusic()
{
    CONV_STACK_THIS();
    bool all = true;
    bool stopped = false;
    if (g_numLocalRacers > 1 || g_game.IsCrashMode()) {
        ((CMusicPlayer *)this)->Stop();
        return;
    }
    if (g_game.IsCrashMode() || g_onlineStage || m_djOff || g_gameMode != 0) {
        if (m_useStream)
            m_songFlags |= SONGF_LOOP;
        else
            m_stream.m_flags |= MUSICF_LOOP;
        stopped = true;
    }
    CState *t = g_playerFlows[0].m_current;
    bool quiet = false;
    if (t && IsQuietFlowState(t))
        quiet = true;
    if (!quiet) {
        for (int i = 0; i < g_numLocalRacers; i++)
            all = all && *((const char *)&g_hudHidden + i * 0x27E0);
        bool shutdown = all;
        if (shutdown) {                 // no local player sees the HUD: silence, begin again at 9 later
            ReleaseHandle();
            if (!(m_flags618 & 0x80)) {
                Pause();
                m_flags618 |= 0x80;
            }
            ((CMusicPlayer *)this)->StopDjStream();
            m_state = 9;
            m_flags618 &= ~3u;
            m_djNumSongs = -1;
            return;
        }
    } else {
        if (m_useStream)
            m_songFlags |= SONGF_LOOP;
        else
            m_stream.m_flags |= MUSICF_LOOP;
        stopped = true;
    }
    switch (m_state) {
    case 2:                             // a song plays, until its end or the DJ's next turn (m_djWait)
        if (IsPlaying() || m_skipped) {
            if (m_skipped && !IsPlaying())
                Play();
        } else {
            goto tail;
        }
    case 0xB:
        if (stopped)
            return;
        {
            float left = m_djWait - g_frameTime;
            m_djWait = left;
            if (left > 0.0f)
                return;
        }
        if (m_state != 0xB) {
            if (GetPlayTime() < 20000) {
                m_djWait = g_soundRandom.Float() * kTen + krMusicWaitSeconds;
                return;
            }
            Pause();
            m_flags618 |= 0x80;
        }
    tail:
        m_flags618 &= ~1u;
        if (stopped == true) {
            m_state = 9;
            return;
        }
        m_state = 3;
    case 3:
        PlayIdent();
        m_state = 4;
    case 4:                             // a stream for the DJ, and the bank to take a piece from
        m_streamObj2 = g_audioStreamPool.Allocate();
        if (!m_streamObj2)
            return;
        PickRaceDjBank(m_djBankPath, &m_djFirst, &m_djEnd);
        m_state = 5;
    case 5:                             // load the bank, then choose the piece: the next in m_order, not the last one again
        {
            CAudioStream *s = m_streamObj2;
            if (!s->IsLoading() && (unsigned)((CVoiceList *)&g_soundMgr.m_voicePool)->CountKind1() > 0)
                return;
            if (!s->LoadBank(m_djBankPath))
                return;
        }
        m_djNumSongs = m_streamObj2->m_format->m_numEntries;
        if (m_djEnd == 0)
            m_djEnd = m_djNumSongs;
        {
            int range = m_djEnd - m_djFirst;
            int idx = ((signed char)m_djOrderPos + 1) % 0x26;
            int old = m_djSong;
            m_djOrderPos = (unsigned char)idx;
            m_djSong = m_djFirst + m_order[(signed char)idx] % range;
            if (old == m_djSong) {
                idx = ((signed char)idx + 1) % 0x26;
                m_djOrderPos = (unsigned char)idx;
                m_djSong = m_djFirst + m_order[(signed char)idx] % range;
            }
        }
        m_state = 6;
    case 6:
        if (!m_streamObj2->Play(m_djBankPath, m_djSong, 0))
            return;
        m_state = 7;
    case 7:                             // the ident is over: load the next one, and let the DJ speak
        if (HandleActive())
            return;
        ReleaseHandle();
        UnloadIdentBank();
        LoadIdentBank();
        m_streamObj2->SetMixVolumes(krMusicMixFront, krMusicMixRear, krMusicMixCentre, krMusicMixSub);
        m_streamObj2->Resume();
        if (g_soundMgr.m_surround)
            m_streamObj2->m_volume = m_djVolume * g_musicCueVolumeSurround;     // 0x3EC960
        else
            m_streamObj2->m_volume = m_djVolume * g_sfxScaleDefaults[8];
        m_streamObj2->m_group = 14;
        m_state = 8;
    case 8:                             // the DJ speaks
        if (!m_streamObj2->IsNotPlaying())
            return;
        m_streamObj2->Close();
        m_djNumSongs = -1;
        g_audioStreamPool.Free(m_streamObj2);
        m_streamObj2 = 0;
        m_state = 9;
    case 9:                             // another ident, and get the next song ready
        PlayIdent();
        m_djWait = g_soundRandom.Float() * kTen + krMusicWaitSeconds;
        if (!IsStreamReady()) {
            if (!(m_flags618 & 0x80) && (((CMusicPlayer *)this)->IsIdle() || !((CMusicPlayer *)this)->IsReady()))
                ((CMusicPlayer *)this)->Restart();
            if (m_noSongForMode[0]) {
                m_state = 0xC;
                return;
            }
            ((CMusicPlayer *)this)->PrepareSong();
        }
        m_state = 0;
    case 0:
        if (!IsStreamReady())
            return;
        m_state = 1;
    case 1:                             // the ident is over: start the song, or go on with the one that was held
        if (HandleActive())
            return;
        ReleaseHandle();
        UnloadIdentBank();
        LoadIdentBank();
        if (m_flags618 & 0x80) {
            Resume();
            m_flags618 &= ~0x80u;
        } else {
            Play();
            m_flags618 &= ~0x40u;
        }
        m_flags618 |= 1;
        m_state = 2;
        return;
    case 0xC:                           // no song is chosen for this mode: idents and the DJ only
        if (HandleActive())
            return;
        ReleaseHandle();
        UnloadIdentBank();
        LoadIdentBank();
        m_state = 0xB;
        return;
    }
}

// FUNCTION: 0x00155060
void __stdcall BuildTrackBankPath(CgsID track, char *path)
{
    sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language],
            g_bankRegion[GetTrackRegion(FindTrackIndex(track))], g_bankExt);
}

// Network session objects as read by 0x1551E0 (placeholders; the real layout is in the session code).
struct CSessionModeObj
{
    char pad00[0x38];
    int  m_numRaces;                          // +0x38
};
struct CSessionRec
{
    char             pad00[4];
    int              m_state;              // +0x04
    CSessionModeObj *m_series;              // +0x08
};
struct CSessionInfo                     // g_session as seen by the music code
{
    virtual void s00(); virtual void s01(); virtual void s02(); virtual void s03();
    virtual void s04(); virtual void s05(); virtual void s06(); virtual void s07();
    virtual void s08(); virtual void s09(); virtual void s10(); virtual void s11();
    virtual void s12(); virtual void s13(); virtual void s14(); virtual void s15();
    virtual void s16(); virtual void s17(); virtual void s18(); virtual void s19();
    virtual void s20(); virtual void s21(); virtual void s22(); virtual void s23();
    virtual void s24(); virtual void s25(); virtual void s26(); virtual void s27();
    virtual void s28(); virtual void s29(); virtual void s30(); virtual void s31();
    virtual void s32(); virtual void s33(); virtual void s34(); virtual void s35();
    virtual int  GetKind();             // slot 36 (+0x90)
    virtual int  GetSubKind();          // slot 37 (+0x94)
};
struct CSessionView { char pad00[0x1B8]; CSessionInfo *m_info; CSessionRec *m_rec; };   // g_session +0x1B8 / +0x1BC

// FUNCTION: 0x001550b0
// Builds the bank path "tracks\<id[0..1]>\<id[3..4]>_<id[6]>1\<lang><djrace>.xwb" of a track and returns the
// two slot ranges (b, a) its banks occupy: kind 0 / flag 0 = {0, 0x16}, kind 0 / flag 1 = {0x1e, 0x26},
// kind 1 / flag 1 = {0x16, 0x1e}.
void __stdcall LoadTrackBank(int *b, int *a, CgsID track, char *path, bool kind, bool flag)
{
    char idstr[CGSID_MAX_CHARS + 1];
    char buf[0x20];
    strcpy(buf, "tracks\\");
    CgsIDToString(track, idstr);
    strncat(buf, idstr, 2);
    strcat(buf, "\\");
    strncat(buf, idstr + 3, 2);
    strcat(buf, "_");
    idstr[7] = '1';
    strncat(buf, idstr + 6, 2);
    strcat(buf, "\\");
    sprintf(path, "%s%s%s%s", buf, g_bankLanguage[g_language], g_bankDjRace, g_bankExt);
    if (kind) {
        if (flag) {
            *b = 0x16;
            *a = 0x1e;
        } else {
            *b = 0x1e;
            *a = 0x26;
        }
    } else {
        *b = 0;
        *a = 0x16;
    }
}

// FUNCTION: 0x001551e0
// Builds the bank path of the DJ cue for the current kind of event ("djmfo", "djmgp", "djmra", "djmel",
// "djmrr", "djmbl", "djmcr"; none for the kinds that have no cue).
void __stdcall BuildEventDjBankPath(char *path)
{
    CONV_STACK(path);
    CSessionView *session = (CSessionView *)g_session;
    CSessionInfo *info = session->m_info;
    int kind = info->GetKind();
    if (kind == 7) {
        switch (info->GetSubKind()) {
        case 0: kind = 0; break;
        case 1: kind = 2; break;
        case 2: kind = 3; break;
        default: kind = 6; break;
        }
    }
    const char *name = 0;
    switch (kind) {
    case 0:
        if (g_raceState.numRemote == 1) {
            name = "djmfo";
        } else {
            CSessionRec *rec = ((CSessionView *)g_session)->m_rec;
            bool multi = false;
            if (rec->m_state == 1)
                multi = rec->m_series->m_numRaces > 1;
            if (multi)
                name = "djmgp";
            else
                name = "djmra";
        }
        break;
    case 1: name = "djmel"; break;
    case 3: name = "djmrr"; break;
    case 4: name = "djmbl"; break;
    case 6: name = "djmcr"; break;
    }
    sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language], name, g_bankExt);
}

// FUNCTION: 0x001552e0
void CMusicPlayer::StopDjStream()
{
    CMusicPlayerImpl *self = (CMusicPlayerImpl *)this;
    if (self->m_streamObj2) {
        self->m_streamObj2->Stop();
        self->m_streamObj2->Close();
        g_audioStreamPool.Free(self->m_streamObj2);
        self->m_streamObj2 = 0;
    }
    self->m_djBankPath[0] = 0;
}

// FUNCTION: 0x00155330
void CMusicPlayer::StopAll()
{
    CMusicPlayerImpl *p = (CMusicPlayerImpl *)this;
    p->m_djMenuMode = 0;
    p->m_djSong = -1;
    p->m_djNumSongs = -1;
    p->m_djFirst = 0;
    p->m_djEnd = 0;
    p->m_flags618 &= 0x30;
    p->m_djDone = false;
    m_state = 13;
    Stop();
    if (p->m_handle) {
        if (p->m_handle->IsActive())
            p->m_handle->Stop();
    }
    p->m_handle = 0;
    p->m_flags618 &= ~4u;
    StopDjStream();
    ShuffleDjOrder();
}

// FUNCTION: 0x001553d0
void CMusicPlayer::ShuffleDjOrder()
{
    CMusicPlayerImpl *self = (CMusicPlayerImpl *)this;
    self->m_djOrderPos = (unsigned char)(g_soundRandom.Int() % sizeof(self->m_order));
    ShuffleBytes(sizeof(self->m_order), self->m_order);
}

// FUNCTION: 0x00155420
void CMusicPlayer::Restart()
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
    int mode = (shuffle != 0) + 1;
    ((CMusicPlayerImpl *)this)->m_playMode = mode;
    int song = NextSong();
    ((CMusicPlayerImpl *)this)->SetSoundtrack(&preset, song, mode);
    ((unsigned char *)&g_options)[0x37] = (unsigned char)song;
}

// FUNCTION: 0x001554a0
// Picks the bank of the next track: one time in 16 each of the "djwww" and "djgen" banks, one in 16
// the 0x1551E0 path, otherwise the current track's bank.
void CMusicPlayerImpl::PickRaceDjBank(char *path, int *b, int *a)
{
    CONV_STACK_THIS();
    int pick = g_soundRandom.Int() & 0xF;
    if (pick == 0) {
        *b = 0;
        *a = 0;
        sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language], g_bankDjWww, g_bankExt);
        return;
    }
    if (pick == 7) {
        *b = 0;
        *a = 0;
        sprintf(path, "%s%s%s%s", g_bankDir, g_bankLanguage[g_language], g_bankDjGen, g_bankExt);
        return;
    }
    if (pick == 0xF) {
        BuildEventDjBankPath(path);
        *b = 0;
        *a = 0;
        return;
    }
    LoadTrackBank(b, a, *(CgsID *)&g_raceState.trackIdLo, path, 0, 0);
}

// FUNCTION: 0x00155590
void CMusicPlayerImpl::PickIntroDjBank(char *MATCH_VOLATILE path, int *b, int *a)  // MATCH_VOLATILE: path reloaded from its slot at every use; plain pointer differs
{
    CONV_STACK_THIS();
    CgsID track = *(CgsID *)&g_raceState.trackIdLo;
    if (g_game.IsCrashMode()) {
        LoadTrackBank(b, a, track, path, 1, 0);
        return;
    }
    if (g_soundRandom.Int() & 1) {
        BuildEventDjBankPath(path);
        *b = 0;
        *a = 0;
        return;
    }
    LoadTrackBank(b, a, track, path, 0, 0);
}

// FUNCTION: 0x00155630
void CMusicPlayerImpl::PickTrackBank(char *path, int *b, int *a)
{
    CONV_STACK_THIS();
    CgsID track = g_widgetMgr.m_satNav.CurrentTrack();
    if (!g_widgetMgr.m_satNav.m_isCrashJunction) {
        if ((g_soundRandom.Int() & 7) == 0) {
            BuildTrackBankPath(track, path);
            *b = 0;
            *a = 0;
            return;
        }
        LoadTrackBank(b, a, track, path, 0, 1);
        return;
    }
    LoadTrackBank(b, a, track, path, 1, 1);
}
void ShuffleBytes(unsigned count, unsigned char *bytes);
extern float g_breakerRandScale;                // 0x0054F46C

bool CMusicPlayer::PrepareStep(int a)
{
    CMusicPlayer *mp = this;
    void *mode = g_currentTask;
#define IMPL ((CMusicPlayerImpl *)mp)
    int &state = IMPL->m_prepareState;
    switch (state) {
    case 1: case 0x18: case 0x19:
        mp->m_state = 0xD;
        state = 2;
    case 2:
        if (mode != (void *)&g_frontEnd &&!((CMusicPlayerImpl *)mp)->LoadIdentBank())
            return false;
        state = 3;
    case 3:
        state = 4;
    case 4:
        if (mode != (void *)&g_special &&!((CMusicPlayerImpl *)mp)->ResetSongFlags())
            return false;
        state = 5;
    case 5:
        state = 6;
    case 6: case 0x17: {
        mp->StopAll();
        unsigned r = g_soundRandom.Int();
        IMPL->m_djWait = (float)r * g_breakerRandScale * kTen + krMusicWaitSeconds;
        if (IMPL->m_musicEnabled && mp->m_state) {
            if (a == 5)
                IMPL->m_songFlags |= SONGF_PAUSED;
            else
                IMPL->m_songFlags &= ~SONGF_PAUSED;
            if (!mp->m_isBuiltIn || mp->m_isIdle || !mp->IsReady())
                mp->Restart();
            if (mp->m_noSongForMode) {
                mp->m_state = 0xB;
                state = 0x17;
                goto apply;
            }
            mp->PrepareSong();
            mp->m_state = 0;
            if (mp->m_mode == 2) {
                state = 0x17;
                return true;
            }
        }
        state = 7;
    }
    case 7:
        if (IMPL->m_musicEnabled) {
            IMPL->UpdateStream();
            if (mp->m_isBuiltIn && IMPL->m_streamState != 2)
                return false;
            mp->m_state = 1;
        } else {
            mp->m_state = 0xD;
        }
        state = 0x17;
    default:
        break;
    }
apply:
    mp->SetModeOol(a);
    float v = (float)g_optionMusicVolume * kHundredth;
    IMPL->m_djVolume = g_djVolumeScale * v;
    float v2 = g_identVolumeScale * v;
    IMPL->m_volume = v;
    IMPL->m_stream.m_volume = v;
    IMPL->m_identVolume = v2;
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
float g_sfxScaleD = 0.6f;                                // 0x003EC934
float g_sfxScaleDefaults[9] = { 1.0f, 1.0f, 0.65f, 0.65f, 0.4f, 0.5f, 0.7f, 0.8f, 1.0f }; // 0x003EC938
float g_musicCueVolume = 0.75f;                          // 0x003EC95C
float g_musicCueVolumeSurround = 0.75f;                  // 0x003EC960
const char *g_musicRadioCfg = "../export/ValueDB/Sound/Radio.cfg"; // 0x003EC964 (nothing reads these three)
const char *g_musicRadioGroup = "Sound/Radio";           // 0x003EC968
float g_audio3EC96C = 2.0f;                              // 0x003EC96C
int g_musicMonitorId = -1;                                  // 0x003EC970 (read only in audiogame.cpp)
// ==== end of data ====
