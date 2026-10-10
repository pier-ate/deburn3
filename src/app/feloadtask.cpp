// The front-end loader task (vtable 0x3A9E7C, g_feLoader; config/tu_split.csv tu 5,
// 0x146E0-0x15510): the state machine's SetState, the texture-table fix-up, the lobby clear and the
// movie shutdown. include/app/feloadtask.h describes the loader's fields.
#include "core/defs.h"
#include "core/conv.h"
#include <xtl.h>
#include <stdio.h>
#include <string.h>
#include "input/options.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "audio/musicplayer.h"
#include "game/raceobj.h"
#include "app/appstate.h"
#include "cg1/audioengine.h"
#include "core/valuedb.h"
#include "game/eventrequest.h"
#include "frontend/loadscreen.h"
#include "frontend/menuflow.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"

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

// The two sub-objects at CFeLoader+0x1B8 / +0x1BC (placeholder views; only these slots are called).
struct CFeSubObject
{
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
};

// Fields CFeLoader::Reset writes (this TU's view of the loader; placeholder names).
struct SFeLoaderReset
{
    char  m_pad000[0x1B8];
    int   m_1b8, m_1bc;
    bool  m_1c0;
    char  m_pad1c1[0x1CC - 0x1C1];
    int   m_1cc;
    char  m_pad1d0[0x1E4 - 0x1D0];
    int   m_1e4;
    char  m_pad1e8[0x204 - 0x1E8];
    int   m_204;
    char  m_pad208[0x210 - 0x208];
    int   m_210;
    char  m_pad214[0x21C - 0x214];
    int   m_21c, m_220;
    char  m_pad224[0x234 - 0x224];
    bool  m_234;
    char  m_pad235[0x238 - 0x235];
    int   m_238, m_23c, m_240;
    char  m_pad244[0x248 - 0x244];
    int   m_248, m_24c, m_250, m_254, m_258;
    char  m_pad25c[0x261 - 0x25C];
    bool  m_261, m_262, m_263;
};

// FUNCTION: 0x00014760
void CFeLoader::Reset()
{
    SFeLoaderReset *d = (SFeLoaderReset *)this;
    static bool s_gainRegistered;       // 0x004A1C7B
    d->m_1e4 = 0;
    d->m_204 = 0;
    d->m_220 = 0;
    d->m_210 = 0;
    d->m_21c = 1;
    if (!s_gainRegistered) {
        g_valueDB->m_registry.RegisterFloat("Gain", g_feMovieGroup, &g_feMovieGain, g_feMovieCfg, 0.0f, 0.0f, 0, 0);
        s_gainRegistered = true;
    }
    g_eventRequest.Reset();
    d->m_261 = false;
    d->m_238 = 1;
    d->m_23c = 0x18;
    *(int *)((char *)&g_menuFlow + 0x968) = 0;   // CMenuFlow::m_968 (private)
    d->m_248 = 0x5E03E9D1;
    d->m_24c = 0x94413FA7;
    d->m_240 = 0;
    d->m_250 = 1;
    d->m_258 = 0;
    d->m_254 = 0;
    d->m_1cc = 0;
    d->m_262 = false;
    d->m_263 = false;
    d->m_234 = true;
    ResetFrontEndRequest(&g_frontEndRequest);
    g_frontEndRequest.m_dirty = true;
    d->m_1b8 = 0;
    d->m_1bc = 0;
    d->m_1c0 = true;
}

// FUNCTION: 0x00014c80 ?Slot2@CFeLoader@@ (NONMATCHING: body shape plausible but the FadeOutStream stand-in comes out flag=CL/stack instead of voice=EAX, flag=DL, so the call tail differs; tried: 7 stand-in shapes (flag first/after shift/real-body, unused read))
void CFeLoader::Slot2()
{
    SFeLoaderData *d = (SFeLoaderData *)this;
    CFeSubObject *subA, *subB;
    if (g_race.flag && g_app.paused) {
        if (d->m_state == MOVIESTATE_DONE) {
            d->m_movie.Update();
            if (d->m_stream && d->m_stream->m_state != 0xB)
                d->m_stream->Resume();
            if (d->m_voice && d->m_voice->state != 6)
                FadeOutStream(d->m_voice, 0, g_feMovieIds[d->m_240] == 0x22);
        }
        subA = *(CFeSubObject **)((char *)this + 0x1B8);
        if (subA)
            subA->V2();
        subB = *(CFeSubObject **)((char *)this + 0x1BC);
        if (subB)
            subB->V4();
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

// Fields CFeLoader::StreamReady uses (this TU's view of the loader; placeholder names).
struct SFeLoaderStream
{
    char  m_pad000[0x1D0];
    CXmvMovie m_movie;                  // +0x1D0
    char  m_pad234[0x23C - 0x234];
    int   m_state;                      // +0x23C
    int   m_240;                        // +0x240 movie index
    char  m_pad244[0x25C - 0x244];
    char *m_25c;                        // +0x25C the packet buffer
    char  m_pad260[0x264 - 0x260];
    bool  m_264;                        // +0x264 first byte of the stream buffer (CFeStreamBuffer)
    char  m_pad265[0x26C - 0x265];
    char *m_26c, *m_270, *m_274;        // +0x26C read, end and write pointers
};

// The packet buffer's own fields (CFeStreamBuffer, 0x14 bytes at +0x264).
struct SFeBuf
{
    bool  m_active;                     // +0x00
    char  m_pad01[7];
    char *m_read, *m_end, *m_write;     // +0x08, +0x0C, +0x10
};

// FUNCTION: 0x000151d0 ?StreamReady@CFeLoader@@ (NONMATCHING only the buffer-pointer stores differ: the game loads the size first, stores read=base, end=base+size, then reloads read for write; here write is hoisted before the end store; tried: m_270 from m_26c/m_25c, SFeBuf struct view, variants with write=d->m_26c)
// Once the loader is closed (0x18) sets up its packet buffer, then opens the current movie's file
// (one step per call); true when the open succeeded or has nothing to do.
bool CFeLoader::StreamReady()
{
    SFeLoaderStream *d = (SFeLoaderStream *)this;
    switch (d->m_state) {
    case 0x18: {
        memset(d->m_25c, 0, g_feStreamBytes);
        SFeBuf *b = (SFeBuf *)&d->m_264;
        b->m_read = d->m_25c;
        b->m_end = b->m_read + g_feStreamBytes;
        b->m_write = b->m_read;
        b->m_active = true;
        d->m_state = 2;
    }
        // fall through
    case 2:
        break;
    default:
        return true;
    }
    int idx = d->m_240;
    volatile int h;
    if (idx < 0x52) {
        h = 0x280;
        if (g_pal50Hz)
            h = g_feMovieSizes[idx];
        else
            h = g_feMovieSizes[idx];
    } else {
        h = 0xC0;
        h = 0x90;
    }
    sprintf(g_feMovieName, g_feMovieNames[idx], 30);
    if (!d->m_movie.Open((SMovieHeap *)&d->m_264, g_feMovieFlags[d->m_240], g_feMovieName, 1.0f / 29.97f))
        return false;
    d->m_state = 0x17;
    return true;
}

// Fades a stream voice out (state 5, RenderWare stream state 1) unless it is already stopping, releases it
// to the voice pool and forgets it (the same idiom as audio_015's ReleaseStream).
static inline void FeReleaseVoice(CStreamVoice *&slot)
{
    CStreamVoice *v = slot;
    if (v) {
        if (v->state != 5 && v->state != 4) {
            v->state = 5;
            RwStreamSetState(v->handle, 1);
        }
        v->m_196 = 0;
        slot->Func_1CB900();
        g_soundMgr.m_voicePool.Release(slot);
        slot = NULL;
    }
}

// FUNCTION: 0x000152e0 (NONMATCHING only the constant 1: the build keeps it in EDI (mov edi,1 for SetMode's compare/store and the five StopTrack `cmp [m_state],1`, reused by `push edi` for RwStreamSetState), so EBX/EDI are pushed at entry; the game has `mov ecx,1` in the stream branch, `push 1` and shrink-wrapped pushes. Same cause as 0x153F80/0x67880 (esc17: the five inline StopTrack copies are counted before merging). m16 tried: voice part as a ReleaseStream-style inline, a byte-typed state argument, SetMode with `case 2: case 3: case 4: case 5:` shared (ECX=1 as in the game, 53 -> 32, but a range check instead of the 5-entry table) and with 3 bodies (table + EDI again))
// Stops the movie's soundtrack: the stream (+0x254) is closed and handed back to the engine's stream pool, the
// music player goes back to mode 1 (SetMode inlined, 0x1530B-0x15418); the voice (+0x258) is faded out (state 5,
// RenderWare stream state 1) unless already stopping, then released to the voice pool. This on the stack, ret 4.
void CFeLoader::StopMovie()
{
    CONV_STACK_THIS();
    SFeLoaderData *d = (SFeLoaderData *)this;
    if (d->m_stream) {
        d->m_stream->Close();
        g_soundMgr.m_streams.Free(d->m_stream);
        d->m_stream = NULL;
        g_musicPlayer.SetMode(1);
    }
    FeReleaseVoice(d->m_voice);
}

#include "game/locks.h"
#include "world/environment.h"
#include "world/trackbloom.h"
#include "net/netsession_min.h"

extern CLock g_lockFeTex3FA604;             // 0x003FA604 (Data/Frontend.txd buffer; +8 its size)
extern CLock g_lockFeA3FA624;               // 0x003FA624 (+0x25C)
extern CLock g_lockStage3FA634;             // 0x003FA634 (Data/stagehed.bin buffer; +8 its size)
extern int g_rsCount;                       // 0x0075DB60
extern int g_rsList[];                      // 0x0075DE20
extern int g_rsQueuedTab[];                 // 0x0075DB80 + id * 4
extern int g_rsValueTab[];                  // 0x0075D4A0 + id * 4
extern CTrackBloom g_trackBloom7397B0;      // 0x007397B0

// FUNCTION: 0x00014d80 (NONMATCHING only the constant 1: the build hoists it into ESI (mov esi,1 before the g_rsQueuedTab test, used for that store and the inlined SetMode(0)'s five StopTrack `cmp [m_state],1`), the game uses immediates; every call, store and the jump table otherwise line up. Same esc17 SetMode constant-count cause as 0x152E0)
// Leaving the front end (virtual slot 4): stops the movie and its soundtrack, gives back the three buffers
// (+0x25C, Frontend.txd +0x1C8, stagehed.bin +0x1CC), releases the stream buffer and the lobby, resets the
// lighting and the bloom, stops the owner and the mode, puts the music player back to mode 0 (SetMode
// inlined) and clears the menu-selection block (tail jump to 0x61BF0).
void CFeLoader::Stop()
{
    char *c = (char *)this;
    SFeLoaderData *d = (SFeLoaderData *)this;
    Func_154A0();
    StopMovie();
    g_lockFeA3FA624.busy = 2;
    *(int *)(c + 0x25C) = 0;
    d->m_buffer.Release();
    if (((char *)&g_netSession)[0x92E8])
        g_netSession.m_lobby.Vfn05();
    g_lockFeTex3FA604.busy = 2;
    *(int *)(c + 0x1C8) = 0;
    c[0x261] = 0;
    g_lockStage3FA634.busy = 2;
    *(int *)(c + 0x1CC) = 0;
    c[0x262] = 0;
    g_environment.ResetLighting();
    ResetTrackBloom(&g_trackBloom7397B0);
    if (!g_rsQueuedTab[0x7F]) {
        g_rsList[g_rsCount] = 0x7F;
        g_rsCount++;
        g_rsQueuedTab[0x7F] = 1;
    }
    g_rsValueTab[0x7F] = 0x80000001;
    CTaskLink *task = (CTaskLink *)this;
    task->reset = true;
    if (task->owner)
        task->owner->Slot2();
    if (task->mode)
        task->mode->Stop();
    g_raceStartDelay = 2;
    char *mp = (char *)&g_musicPlayer;
    if (*(int *)(mp + 0x5FC)) {
        mp[0x62D] = 0;
        *(int *)(mp + 0x5FC) = 0;
    }
    g_musicPlayer.SetMode(0);
    c[0x263] = 0;
    *(int *)(c + 0x238) = 0x18;
    *(int *)((char *)&g_race + 0x2E0C0) = 0;     // 0x4D5260
    *(int *)((char *)&g_race + 0x2E0C4) = 0;     // 0x4D5264
    Func_61BF0(&g_frontEndRequest);
}

#ifdef B3_MVP
#include "game/statustable.h"
#include "audio/sfxplayer.h"
#include "core/loadqueue.h"
#include "render/graphicsmgr.h"

extern CStatusTable g_statusTable;          // 0x003F9CC0
extern CLoadQueue g_loadQueue;              // 0x004AEDDC (g_race+0x7C3C)
extern unsigned short g_raceW4AED89;        // 0x004AED89 (g_race+0x7BE9, two bytes set to 1)
extern bool g_feFlag_55927C;                // 0x0055927C
extern bool g_raceViewReset;                // 0x004CFAF0
extern bool g_raceViewFlag;                 // 0x004CFB14
extern bool g_musicFlag_40FBAE;             // 0x0040FBAE
extern float g_sfxScaleC;                   // 0x003EC930
extern bool g_sfxAltMixer;                  // 0x00411B20
extern int g_language;                      // 0x0045B9BC
extern int g_race2E1F0;                     // 0x004D5390
extern bool g_race2E1ED;                    // 0x004D538D
bool Func_FD710(void *unused, CNetSession *session);   // 0x000FD710 (cdecl lobby callback)
bool NotifyLobbyEvent(int value, CNetSession *session); // 0x000FD720

// FUNCTION: 0x00014860 (NONMATCHING MVP draft from the disassembly; not tried for a match)
// Front-end loader start (virtual slot 1): status table mode 0, stop the sounds, then the steps
// (+0x238) 1..0xC: the buffers for Data/Frontend.txd and Data/stagehed.bin, the environment,
// the bloom, the music player and the SFX banks; then the online lobby hookup, the menu flow's first
// state, the race task start and the view. Returns true when the front end can run.
bool CFeLoader::Start()
{
    char *c = (char *)this;
    char *mp = (char *)&g_musicPlayer;
    if (g_feFlag_55927C)
        return false;
    int &state = *(int *)(c + 0x238);
    switch (state) {
    case 0x18:                          // left by Stop (0x14D80): the jump table maps 0x18 to step 1 (mvp_loop55)
    case 1:
        if (!g_statusTable.SetMode(0))
            return false;
        g_raceViewReset = false;
        g_raceViewFlag = false;
        g_raceW4AED89 = 0x101;
        g_soundMgr.StopAll();
        memset(c + 8, 0, 0x6C * 4);
        state = 2;
    case 2:
        *(int *)(c + 0x25C) = g_lockFeA3FA624.TryAcquire(g_localOwnerId);
        if (!*(int *)(c + 0x25C))
            return false;
        state = 3;
    case 3: {
        int buf = g_lockFeTex3FA604.TryAcquire(g_localOwnerId);
        *(int *)(c + 0x1C8) = buf;
        if (!buf)
            return false;
        g_loadQueue.Load("Data/Frontend.txd", (bool *)(c + 0x261), (void *)buf, g_lockFeTex3FA604.pad);
        state = 4;
    }
    case 4:
        if (!c[0x261])
            return false;
        FixupTextureTable(*(CPackedTable **)(c + 0x1C8));
        LoadFeSlotTextures((SCarSlotTextures *)&g_carSlots);
        state = 5;
    case 5: {
        int buf = g_lockStage3FA634.TryAcquire(g_localOwnerId);
        *(int *)(c + 0x1CC) = buf;
        if (!buf)
            return false;
        c[0x262] = 0;
        g_loadQueue.Load("Data/stagehed.bin", (bool *)(c + 0x262), (void *)buf, g_lockStage3FA634.pad);
        state = 6;
    }
    case 6:
        if (!c[0x262])
            return false;
        state = 7;
    case 7:
        if (!g_environment.LoadStep())
            return false;
        state = 8;
    case 8:
        if (!UpdateTrackBloom(&g_trackBloom7397B0))
            return false;
        state = 9;
    case 9: {
        CMusicPlayer *music = &g_musicPlayer;
        mp[0x564] &= ~4;
        int mstate = *(int *)(mp + 0x5F8);
        *(float *)(mp + 4) = g_sfxScaleC;
        bool restarted = false;
        g_musicFlag_40FBAE = false;
        if (mstate != 1) {
            *(int *)(mp + 0x5F8) = 1;
            if (mstate >= 2 && mstate <= 5 && *(int *)(mp + 0x5F4) != 1) {
                music->Func_155330();
                if (*(int *)(mp + 0x5F8) != 3) {
                    if (music->IsIdle() || !music->IsReady()) {
                        music->Restart();
                        restarted = true;
                    }
                    if (mp[0xD0]) {
                        *(int *)(mp + 0x5F4) = 0xB;
                    } else {
                        music->Func_153230();
                        *(int *)(mp + 0x5F4) = 0;
                    }
                }
                if (*(int *)(mp + 0x5F8) == 4) {
                    music->Func_1552E0();
                    if (!restarted && (!g_sfxAltMixer || mp[0x566] || !music->IsReady()))
                        music->Restart();
                    *(int *)(mp + 0x5F4) = 0;
                }
            }
        }
        state = 0xA;
    }
    case 0xA:
        if (!g_musicPlayer.Func_153BE0(1))
            return false;
        state = 0xB;
    case 0xB:
        if (!g_sfx.LoadBanks(false))
            return false;
        state = 0xC;
    default:
        break;
    }
    if (((char *)&g_netSession)[0x92E8])
        g_netSession.m_lobby.Func_1B9480(0x4D2, (void (*)(void *))Func_FD710, &g_netSession,
                                         (void (*)(void *))NotifyLobbyEvent, &g_netSession, g_language);
    if (*(int *)&g_netSession == 0x17)
        g_netSession.Func_1B7CC0();
    ((CStateMachine *)&g_menuFlow)->SetState(*(CgsID *)(c + 0x248), 0);
    ((CTaskLink *)this)->StartRace();
    g_race2E1F0 = 1;
    g_race2E1ED = false;
    if (!g_rsQueuedTab[0x7F]) {
        g_rsQueuedTab[0x7F] = 1;
        g_rsList[g_rsCount] = 0x7F;
        g_rsCount++;
    }
    g_rsValueTab[0x7F] = 0x80000001;
    state = 0x17;
    g_graphicsManager.SetView(0);
    return true;
}

#endif
