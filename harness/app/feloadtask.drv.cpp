// Harness driver for src/app/feloadtask.cpp. Callee stand-ins are here; the state machine ones are
// in feloadtask.statemachine.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include <xtl.h>
#include "common/conv.h"
#include "common/pin.h"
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

static void (*volatile g_fp)();
volatile int g_sink;
static volatile int g_sinkPath, g_sinkPlay;     // esc362: distinct sinks (CFeStreamVoice::Open, CAudioStream::Play)

extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")

void *g_feCurrentScreen;                // 0x00557A70
CB3World g_world;                 // 0x0060EA00
bool g_feClearedFlag;                   // 0x004D6B30
CB3FrontEnd g_frontEnd;                   // 0x004D4008
void *volatile harness_escape[] = { &g_feCurrentScreen, &g_world, &g_screenMgrStorage, &g_frontEnd };

// 0x34C2E0 D3DDevice_Clear: plain __stdcall (non-LTCG library), ret 0x18.
void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_sink = (int)rects + count + flags + color + stencil + (int)z;
    g_fp();
}
PIN_FUNC(D3DDevice_Clear);

// 0x1AE6F0: this and cursor on the stack, ret 8.
void __stdcall EntityMgrSetLobbyCursor(CB3World *mgr, int cursor)
{
    g_sink = (int)mgr + cursor;
    g_fp();
}
PIN_FUNC(EntityMgrSetLobbyCursor);

// 0x1BEEF0: this=EAX.
void CPackedTable::Fixup()
{
    g_sink = (int)this;
    g_fp();
}
// 0x1C8E20: this=ECX (pinned).
void CPackedTexture::Fixup()
{
    g_sink = *(int *)this;
    g_fp();
}
typedef void (CPackedTexture::*PFN_CPackedTexture_Fixup)();
PIN_METHOD(CPackedTexture, Fixup, PFN_CPackedTexture_Fixup);

// 0x2CC951 XMVDecoder_TerminateImmediately (non-LTCG library, __stdcall).
static void (*volatile g_xmvHook)(XMVDecoder *);
void __stdcall XMVDecoder_TerminateImmediately(XMVDecoder *dec) { g_xmvHook(dec); }
PIN_FUNC(XMVDecoder_TerminateImmediately);

// 0x1C93D0 CXmvMovie::Update: this=ESI.
void CXmvMovie::Update()
{
    g_fp();
    g_sink = (int)this;
    g_fp();
    g_sink = m_state;
}
// 0x1C9480 CXmvMovie::Close: this on the stack, ret 4.
void CXmvMovie::Close()
{
    CONV_STACK_THIS();
    g_sink = (int)this;
    g_fp();
}
// 0x1C9600: this=ESI.
void CFeStreamBuffer::Release()
{
    g_fp();
    g_sink = (int)this;
    g_fp();
    m_pad[0] = 0;
}

// Tables and strings owned by the data segments: dynamic initialisers so they don't fold.
static int seed() { return g_sink; }
extern const int g_feMovieIds[2] = { seed(), seed() };      // 0x383808
extern const int g_feMovieFlags[2] = { seed(), seed() };    // 0x383A10
extern const int g_feMovieSizes[2] = { seed(), seed() };    // 0x383C18
extern const char *const g_feMovieNames[2] = { "a%d", "b%d" };   // 0x383600
char g_feMovieName[64];                                     // 0x420C64
unsigned g_feStreamBytes = 0x1000;                          // 0x3FA62C
bool g_pal50Hz;                                             // 0x45B9C0
const char *g_feVoiceFile = "tracks\_femain.rws";           // 0x3C837C
const char *g_feMovieBank = "ovid\movie.xwb";               // 0x3C8378
float g_feMovieGain = 1.0f;                                 // 0x3C8380
signed char g_audioVolumeA, g_audioVolumeB;                 // 0x4AE1D5, 0x4AE1D4
CMusicPlayer g_musicPlayer;                                 // 0x4115E8
extern "C" char g_soundMgrStorage[0x6B68];                  // 0x40B310 (has virtuals: raw storage)
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
void *volatile harness_escape2[] = { &g_musicPlayer, &g_soundMgrStorage };

// 0x1CBF30: this=ECX, index on the stack, ret 4 (member: pinned).
CStreamVoice *CFeVoicePool::Acquire(bool all)
{
    g_sink = (int)this + all;
    g_fp();
    return (CStreamVoice *)g_sink;
}
typedef CStreamVoice *(CFeVoicePool::*PFN_Acquire)(bool);
PIN_METHOD(CFeVoicePool, Acquire, PFN_Acquire);
// 0x1CE140: this=ESI.
CAudioStream *CAudioStreamPool::Allocate()
{
    g_fp();
    g_sink = (int)this;
    g_fp();
    return (CAudioStream *)m_count;
}
// 0x1CE6A0: this=EAX, path/id/offset on the stack, ret 0xC.
bool CAudioStream::Play(const char *path, int song, int offset)
{
    // esc362: this stored on its own first (the one-sum form put this on the stack, ret 0x10).
    CONV_STACK(path); CONV_STACK(song); CONV_STACK(offset);
    g_sinkPlay = (int)this;
    g_sink = (int)path + song + offset;
    g_fp();
    return g_sink != 0;
}
// 0x1CB6C0: this=EAX, path=ECX, c=EDI, a and b on the stack, ret 8.
bool CFeStreamVoice::Open(const char *path, int a, int b, int c)
{
    // esc362: plain stores to distinct sinks (esc358): the volatile `g_sink += path + a + b` moved path to EDX.
    CONV_STACK(a); CONV_STACK(b);
    g_sink = (int)this;
    g_sinkPath = (int)path;
    int t = a + b;
    g_fp();
    g_sink = c;
    g_fp();
    g_sink = c;
    g_sink = t;
    g_fp();
    g_sink = t;
    return g_sink != 0;
}

CB3Game g_game;                        // 0x004A71A0 (flag at +0x2E21C)
CAppState g_app;                        // 0x004A4B90
void *volatile harness_escape3[] = { &g_game, &g_app };

// 0x1CE9F0 CAudioStream::Resume: this=ESI.
void CAudioStream::Resume()
{
    g_sink = m_state;
    g_fp();
    g_sink = m_flags;
}
volatile int g_shift;
static void __fastcall FadeSink(int a, int b) { g_sink = a + b; }
static void (__fastcall *volatile g_fadeSink)(int, int) = FadeSink;
// 0x1CBA10 FadeOutStream: voice=EAX, flag=DL.
void FadeOutStream(CStreamVoice *voice, int unused, bool flag)
{
    g_sink = *(int *)voice;
    g_fadeSink(g_shift, flag);
    g_fp();
}
typedef void (CB3FrontEnd::*PFN_Reset)();
PIN_METHOD(CB3FrontEnd, Reset, PFN_Reset);
typedef void (CB3FrontEnd::*PFN_Slot2)();
PIN_METHOD(CB3FrontEnd, Slot2, PFN_Slot2);
typedef void (CB3FrontEnd::*PFN_Slot7)();
PIN_METHOD(CB3FrontEnd, Slot7, PFN_Slot7);
// 0x14860 CB3FrontEnd::Start: reached only through the loader's vtable (this=ECX, plain ret; ddc, esc245).
typedef bool (CB3FrontEnd::*PFN_Start)();
PIN_METHOD(CB3FrontEnd, Start, PFN_Start);


// CB3FrontEnd::Reset (0x14760) callees and globals.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
CEventRequest g_eventRequest;           // 0x00463AF0
CFrontEndRequest g_frontEndRequest;     // 0x00463C78
const char *g_feMovieGroup = "Sound/Front End";                     // 0x3C8388
const char *g_feMovieCfg = "../export/ValueDB/Sound/Movie.cfg";     // 0x3C8384
bool g_fe_464015;                       // 0x00464015
void *volatile harness_escape4[] = { &g_menuFlowStorage, &g_eventRequest, &g_frontEndRequest, &g_feMovieGain, &g_feStreamBytes, &g_fe_464015 };
// 0x61B20 (request=EAX, a leaf).
void ResetFrontEndRequest(CFrontEndRequest *request)
{
    request->m_dirty = false;
    g_fp();
}
// 0x5E6C0: this=ECX (pinned); returns true (esc374: the game leaves 1 in EAX).
bool CEventRequest::Reset()
{
    m_state = 0;
    g_fp();
    m_mode = 0;
    return true;
}
typedef bool (CEventRequest::*PFN_EReset)();
PIN_METHOD(CEventRequest, Reset, PFN_EReset);


// 0x1C92C0: this=EDI, heap=EAX, flags=ECX, frame time and file on the stack, ret 8.
bool CXmvMovie::Open(SMovieHeap *heap, DWORD flags, const char *file, float frameTime)
{
    CONV_STACK(file); CONV_STACK(frameTime);
    g_sink = (int)heap;
    int t = g_shift << flags;
    g_fp();
    g_sink = (int)this;
    g_sink = t;
    g_fp();
    g_sink = t;
    g_sink = t + 1;
    g_sink = (int)this;
    return g_sink != 0;
}

void *volatile g_feLoader_voice;
CStateMachine g_menuFlowSM;             // stand-in owner (0x567170 g_menuFlow)

extern "C" __declspec(dllexport) void HarnessEntry(CPackedTable *table, int i)
{
    FixupTextureTable(table);           // 0x14959: mov esi,[ebp+0x1c8]; call
    FeLoaderSlot3();                    // through the loader's vtable
    g_frontEnd.Reset();
    g_sink = g_frontEnd.StreamReady();
    g_frontEnd.Slot2();
    {
        CTaskLink *task = (CTaskLink *)&g_frontEnd;
        g_sink = task->Start();         // virtual slot 1 (called through the base: this in ecx)
    }
    g_frontEnd.Func_154A0();
    ((CFeStreamVoice *)(void *)g_feLoader_voice)->Open(g_feVoiceFile, i, i + 1, i + 2);   // other callers (0x14B600 range)
    g_sink = g_frontEnd.LoadMovie();    // 0x7891b: push &g_frontEnd; call; mov [ebx+0xd],al            // 0x14d89
    // 0x14bb6: push arg2; push arg1; push &g_menuFlow; xor edi,edi; call
    g_menuFlowSM.SetState(0x1234567812345678ui64, 0);
    g_frontEnd.StopMovie();             // 0x64c7c: push edi; call (also 0x14d8f in Stop)
    ((CB3FrontEnd *)g_feLoader_voice)->StopMovie();
}

// 0x14D80 CB3FrontEnd::Stop: virtual slot 4 of 0x3A9E7C (this=ECX).
typedef void (CB3FrontEnd::*PFN_Stop)();
PIN_METHOD(CB3FrontEnd, Stop, PFN_Stop);
