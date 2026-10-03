// The front-end loader task (vtable 0x3A9E7C, g_feLoader; config/tu_split.csv tu 5,
// 0x146E0-0x15510): the state machine's SetState, the texture-table fix-up, the lobby clear and the
// movie shutdown. include/app/feloadtask.h describes the loader's fields.
#include "core/defs.h"
#include "core/conv.h"
#include <xtl.h>
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "audio/musicplayer.h"

// FUNCTION: 0x000146e0 ?SetState@CStateMachine@@
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    CState *next = FindState(id);
    if (m_current == next)
        return;
    OnLeave(next, arg);
    CState *prev = m_current;
    m_current = next;
    if (m_clock) {
        m_enterTime = m_clock->m_time;
        if (next)
            next->m_enterTime = m_clock->m_time;
    }
    OnEnter(prev, arg);
}

// FUNCTION: 0x00014730
void FixupTextureTable(CPackedTable *table)
{
    table->Fixup();
    for (int i = 0; i < table->m_count; i++) {
        SPackedEntry *e = table->m_entries;
        ((CPackedTexture *)e[i].m_data)->Fixup();
    }
}

// FUNCTION: 0x00014d20
void FeLoaderSlot3()
{
    D3DDevice_Clear(0, NULL, 0xF3, 0, 1.0f, 0);
    g_feClearedFlag = true;
    if (g_feCurrentScreen == &g_screenMgr.m_s02B8 || g_feCurrentScreen == &g_screenMgr.m_s1078 ||
        g_feCurrentScreen == &g_screenMgr.m_s37D0 ||
        (g_feCurrentScreen == &g_screenMgr.m_s0D88 && g_screenMgr.m_s0D88.m_flag))
        EntityMgrSetLobbyCursor(&g_entityMgr, g_feLobbyCursor);
}

// FUNCTION: 0x000154a0
void CFeLoader::Func_154A0()
{
    SFeLoaderData *d = (SFeLoaderData *)this;
    if (d->m_state != MOVIESTATE_CLOSED) {
        CXmvMovie *movie = &d->m_movie;
        XMVDecoder_TerminateImmediately(movie->m_decoder);
        movie->m_paused = true;
        while (!d->m_movieDone)
            movie->Update();
        movie->Close();
        d->m_buffer.Release();
    }
    d->m_state = MOVIESTATE_CLOSED;
}

// The voice's volume (CStreamVoice +0x15C; the owner's header doesn't name it).
static __forceinline float *VoiceVolume(CStreamVoice *v)
{
    return (float *)((char *)v + 0x15C);
}

// FUNCTION: 0x00014fb0 ?LoadMovie@CFeLoader@@ (NONMATCHING: the game pushes EDI (the 0x1CB6C0 Open call's 4th arg) at the dominating block before the id==0x24 test so every later return shares a pop-edi epilogue and the first early-out return stays inline; here EDI is saved only around the call so all return-true blocks merge; tried: single-return restructure, flag-test duplicated branches, if(id != 0x24) else-layout, stand-in conv shaping (this EBX, EDI arg))
// Opens the soundtrack of the current movie (voice or stream) and sets its volume from the music
// and sfx percentages. Returns false only when the engine refuses to open it.
bool CFeLoader::LoadMovie()
{
    CONV_STACK_THIS();
    SFeLoaderData *d = (SFeLoaderData *)this;
    int mode = g_musicPlayer.m_mode;
    if ((mode != 0 && mode != 3) || (d->m_voice && d->m_voice->state == 6))
        return true;
    int id = g_feMovieIds[d->m_240];
    if (id != 0x24) {
        if (id == 0x22) {
            if (!d->m_voice)
                d->m_voice = ((CFeVoicePool *)&g_soundMgr.m_voicePool)->Acquire(0);
        } else if (!d->m_stream) {
            d->m_stream = ((CAudioStreamPool *)&g_soundMgr.m_streams)->Allocate();
        }
        bool ok;
        if (g_feMovieFlags[d->m_240] & 2) {
            id = g_feMovieIds[d->m_240];
            if (id == 0x22)
                ok = ((CFeStreamVoice *)d->m_voice)->Open(g_feVoiceFile, 0, 4, 0);
            else
                ok = d->m_stream->Play(g_feMovieBank, id, 0);
        } else {
            id = g_feMovieIds[d->m_240];
            if (id == 0x22)
                ok = ((CFeStreamVoice *)d->m_voice)->Open(g_feVoiceFile, 0, 4, 0);
            else
                ok = d->m_stream->Play(g_feMovieBank, id, 0);
        }
        if (!ok)
            return false;
        float a = (float)g_audioVolumeA * 0.01f;
        float b = (float)g_audioVolumeB * 0.01f;
        if (a > b) {
            if (d->m_stream) {
                float vol = g_feMovieGain * a;
                if (d->m_240 != 0)
                    vol *= 0.7f;
                d->m_stream->m_volume = vol;
            } else if (d->m_voice) {
                *VoiceVolume(d->m_voice) = g_feMovieGain * a;
            }
        } else {
            if (d->m_stream) {
                int m = d->m_240;
                if (m != 0 && m != 1 && m != 2 && m != 3 && m != 4 && m != 5 && m != 6 && m != 7 &&
                    m != 8 && m != 9)
                    d->m_stream->m_volume = g_feMovieGain * b * 0.7f;
                else
                    d->m_stream->m_volume = g_feMovieGain * b;
            } else if (d->m_voice) {
                *VoiceVolume(d->m_voice) = g_feMovieGain * b;
            }
        }
    } else {
        d->m_voice = 0;
    }
    return true;
}
