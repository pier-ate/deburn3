// Sound-effect cues of the CSfxPlayer (0x00411560) and its Play entry point (config/tu_split.csv
// tu 397, 0x13E980-0x1418A0, .CRT$XCU segment 378; header blocks H1 H2 H3 H5 H4). vtable 0x3AD188.
// Only the cue tail 0x140FE0-0x1418A0 is decompiled; 0x13E980-0x140FE0 (the vtable 0x3AD188
// class) is not attempted yet. Sound ids are base-40 names (build/agent_w3d/cgs.py).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"            // g_worldTime

// Engine-sound ducking: the vehicle sounds stay quiet until this world time (0x0040E12C).
// TODO: a field (+0xC) of g_vehicleAudioMgr (audio/vehicleaudiomgr.h).
extern float g_engineDuckTime;

// FUNCTION: 0x00140fe0
void CSfxPlayer::PlayCount()
{
    if (!m_countBusy) {
        Play(0, 0x5B5CED8476000000ui64, 0.25f, 1.0f, false, 0.0f);   // COUNT
        m_countBusy = 2;
    }
}

// FUNCTION: 0x00141010
// Plays a sound by id from a bank (channel), or from any loaded bank when the channel is 0.
// `loop` picks the engine's player (0x1CD8D0) over the streamed one (0x1CD9F0); both mark the voice
// as a cue's (bit 4 of +0x37 / +0x31). `this` is unused (ret 0x18).
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CSoundParams params;
    if (channel)
        params.m_sound = FindBankSound(&id, (void *)channel, 0);
    else
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = volume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitch;
        params.m_34 = fade;
        params.m_priority = 1;
        if (loop) {
            CVoice *voice = g_soundMgr.m_player.Play(&params);
            if (voice)
                voice->flags37 |= 0x10;
        } else {
            CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
            if (voice)
                voice->flags31 |= 0x10;
        }
    }
}

// FUNCTION: 0x00141150
// The takedown sting, pitched up a semitone per takedown level (2^(n/12)); 99 adds a third hit.
void CSfxPlayer::PlayTakedown(int level)
{
    float pitch = 1.0f;
    switch (level) {
    case 0:
        pitch = 1.0f;
        break;
    case 1:
        pitch = 1.12246f;
        break;
    case 2:
        pitch = 1.18921f;
        break;
    case 3:
        pitch = 1.25992f;
        break;
    case 4:
        pitch = 1.41421f;
        break;
    case 99:
        pitch = 1.0f;
        Play(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);   // TDOWNSP
        break;
    }
    Play(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    Play(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x001412b0
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    if (ding) {
        Play(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        return;
    }
    g_engineDuckTime = g_worldTime + 0.25f;
    if (medal == 2)
        Play(m_channelA, 0x940D6B9284900000ui64, 1.0f, 0.94387f, false, 0.0f);   // MEDAL1
    else if (medal == 1)
        Play(m_channelA, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
    else if (medal == 0)
        Play(m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);     // MEDAL2
    else
        return;
    Play(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);         // SWOOSH
}

// FUNCTION: 0x00141370
void CSfxPlayer::PlayKbDelete()
{
    Play(m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);   // KBDEL
}

// FUNCTION: 0x001413a0
void CSfxPlayer::PlayKbMove()
{
    Play(m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);   // KBMOVE
}

// FUNCTION: 0x001413d0
void CSfxPlayer::PlayKbSelect()
{
    Play(m_channelB, 0x88077E0F66D38000ui64, 0.3f, 1.0f, false, 0.0f);   // KBSELECT
}

// FUNCTION: 0x00141400
void CSfxPlayer::Func_141400()
{
    if (!m_verticalStarted) {
        m_verticalStarted = true;
        if (m_enabled)
            Play(m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);    // VERTICAL
        else
            Play(m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141440
void CSfxPlayer::Func_141440()
{
    if (!m_started) {
        m_started = true;
        if (m_enabled)
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);    // SELECT
        else
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141480
void CSfxPlayer::Func_141480()
{
    if (!m_backStarted) {
        m_backStarted = true;
        if (m_enabled)
            Play(m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);    // BACK
        else
            Play(m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x001414c0
void CSfxPlayer::PlayGTurn()
{
    Play(m_channelB, 0x735FBF1658400000ui64, 0.06f, 1.0f, false, 0.0f);   // GTURN
}

// FUNCTION: 0x001414f0
void CSfxPlayer::PlayRoadshow()
{
    Play(m_channelB, 0xB299CF5E2352B000ui64, 0.6f, 1.0f, false, 0.0f);   // ROADSHOW
}

// FUNCTION: 0x00141520
void CSfxPlayer::PlayGlobeHigh()
{
    Play(m_channelB, 0x722FC1FF9B963800ui64, 0.02f, 1.0f, false, 0.0f);   // GLOBEHIGH
}

// FUNCTION: 0x00141550
void CSfxPlayer::PlayResolve()
{
    Play(m_channelB, 0xB1364C0B2E8A8000ui64, 0.4f, 1.0f, false, 0.0f);   // RESOLVE
}

// FUNCTION: 0x00141580
void CSfxPlayer::PlayIconHilite()
{
    if (!m_busy) {
        m_busy = 5;
        Play(m_channelB, 0x7C84FEBD5F43FA40ui64, 0.4f, 1.0f, false, 0.0f);   // ICONHILITE
    }
}

// FUNCTION: 0x001415b0
void CSfxPlayer::PlayGSweep()
{
    Play(m_channelB, 0x733C0C755C900000ui64, 0.24f, 1.0f, false, 0.0f);   // GSWEEP
}

// FUNCTION: 0x001415e0
void CSfxPlayer::PlayGameMade()
{
    Play(m_channelB, 0x709430088FB41000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMEMADE
}

// FUNCTION: 0x00141610
void CSfxPlayer::PlayGameShut()
{
    Play(m_channelB, 0x709430F4887C8000ui64, 0.35f, 1.0f, false, 0.0f);   // GAMESHUT
}

// FUNCTION: 0x00141640
void CSfxPlayer::PlayJoinedGame()
{
    Play(m_channelB, 0x84108E6819EC2440ui64, 0.5f, 1.0f, false, 0.0f);   // JOINEDGAME
}

// FUNCTION: 0x00141670
void CSfxPlayer::PlayPlayerJoin()
{
    Play(m_channelB, 0xA6864CCE3352D480ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERJOIN
}

// FUNCTION: 0x001416a0
void CSfxPlayer::PlayPlayerLeft()
{
    Play(m_channelB, 0xA6864CCE3DFE6C00ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERLEFT
}

// FUNCTION: 0x001416d0
void CSfxPlayer::PlayGameStart()
{
    Play(m_channelB, 0x709430FF7FEBA000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMESTART
}

// FUNCTION: 0x00141750
void CSfxPlayer::PlayMulti()
{
    Play(m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);   // MULTI
}

// FUNCTION: 0x00141780
void CSfxPlayer::PlayNMulti()
{
    Play(m_channelA, 0x9B19A72E3AF40000ui64, 1.0f, 1.0f, false, 0.0f);   // NMULTI
}

// FUNCTION: 0x001417b0
void CSfxPlayer::PlaySteal()
{
    Play(m_channelA, 0xB929D77B9C000000ui64, 1.0f, 1.0f, false, 0.0f);   // STEAL
}

// FUNCTION: 0x001417e0
void CSfxPlayer::PlayCashBonus()
{
    if (!m_busy) {
        Play(m_channelA, 0x59515DBEAC000000ui64, 1.0f, 1.0f, false, 0.0f);   // CASH
        m_busy = 1;
    }
}

// FUNCTION: 0x00141810
void CSfxPlayer::PlayHBreak()
{
    if (!m_busy) {
        Play(m_channelA, 0x769034D7F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // HBREAK
        m_busy = 1;
    }
}

// FUNCTION: 0x00141840
void CSfxPlayer::PlayCBreak()
{
    Play(m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // CBREAK
}

// FUNCTION: 0x00141870
void CSfxPlayer::PlaySpeedUp()
{
    Play(m_channelA, 0xB894EB49168A0000ui64, 1.0f, 1.0f, false, 0.0f);   // SPEEDUP
}
