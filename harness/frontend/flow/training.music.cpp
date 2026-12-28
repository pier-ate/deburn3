// Stand-ins for the music-player methods (src/audio, 0x153000-0x155720), shaped like the
// originals so that LTCG picks the same conventions.
#include <stddef.h>                     // wchar_t, for musicpreset.h
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "common/conv.h"
#include "common/pin.h"

float        g_menuMusicFadeScale = 0.455f, g_eventMusicFadeScale = 0.6f;     // 0x3EC930/4 (.data; SetMode's fades)
// (no escape: in the game the address is never taken, so LTCG knows no pointer store aliases them)
unsigned __int64 g_music_73A190;
CMusicPreset g_musicPreset;
bool         g_music_4AE1DA;
bool         g_music_4AE1D7;
int          g_raceCheckFlag;
static void (*volatile g_raceCheckFp)();
// 0x17310 stand-in. esc189: the game's IsCrashMode makes virtual calls, so it ends in an opaque call.
bool         RaceCheck() { if (g_raceCheckFlag) g_raceCheckFp(); return g_raceCheckFlag == 3; }

// 0x153A20 (this in EAX)
bool CMusicPlayer::NeedsNewSong()
{
    if (!m_isBuiltIn)
        return true;
    return m_needsNewSong;
}

// 0x153A40 (this in ESI)
bool CMusicPlayer::IsSongAllowed()
{
    if (m_song == -1)
        return false;
    if (!m_isBuiltIn)
        return true;
    if ((unsigned)m_song >= m_numSongs)
        return false;
    char mask;
    if (g_music_73A190 == 0)
        mask = 4;
    else
        mask = (RaceCheck() != 0) + 1;
    return (m_songs[m_song * 24 + 0x14] & mask) != 0;
}

static void Helper_153310(CMusicPlayer *p) { p->m_state = 0xd; }

static void (*volatile g_clob155330)();
static volatile int g_music1553D0;

// 0x1553D0 (thiscall; reached by 0x155330's tail jump with this in ECX)
void CMusicPlayer::ShuffleDjOrder()
{
    g_music1553D0 = m_state;
    g_clob155330();
}
typedef void (CMusicPlayer::*PFN_CMusicPlayer_V)();
PIN_METHOD(CMusicPlayer, ShuffleDjOrder, PFN_CMusicPlayer_V);

// 0x155330 (this in EAX, copied to EBX; the original ends in a tail jump that restores EBX
// first, so this arrives in a scratch register. The loop below forces the same.)
void CMusicPlayer::StopAll()
{
    m_song = -1;
    m_state = 0xd;
    g_clob155330();
    m_numSongs = 0;
    StopDjStream();
    m_songs = 0;
    ShuffleDjOrder();
    for (int i = 0, n = g_music1553D0; i < n; i++)  // reuses the callee-saved home of this
        g_clob155330();
}

// 0x155420 (this on the stack, ret 4)
void CMusicPlayer::ChooseNextSong()
{
    CONV_STACK_THIS();
    CMusicPreset preset;
    Helper_153310(this);
    if (m_song < 1)
        preset = g_musicPreset;
    else
        preset.id = m_song - 1;
    bool b = g_music_4AE1DA;
    int n = (b != 0) + 1;
    m_numSongs = n;
    PrepareSong();
    g_music_4AE1D7 = b;
    m_songs = (char *)((int *)&preset)[n];
}

// 0x153230 (this in EAX)
void CMusicPlayer::PrepareSong()
{
    if (m_song != -1) {
        if (m_isBuiltIn) {
            if (m_564_4)
                m_state = 1;
        } else {
            g_clob155330();             // esc189: the game's !m_useStream arm calls out (CreateDecoder 0x155DB0, ...)
        }
    }
}

// 0x1552E0 (this on the stack, ret 4)
void CMusicPlayer::StopDjStream()
{
    CONV_STACK_THIS();
    if (m_songs) {
        PrepareSong();
        m_songs = 0;
    }
    m_needsNewSong = false;
}
