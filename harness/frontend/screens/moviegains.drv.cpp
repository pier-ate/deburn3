// Harness driver for src/frontend/screens/moviegains.cpp (C_vt_003ABFF4 Slot0 0x714A0, Slot1 0x715F0).
#define SS_R7B
#define SS_GLOBALS
#define SS_PLAY
#define SS_D4700
#define SS_D5AD0
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#include "screen_standins.h"
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"
#include "cg1/audiostream.h"
#include "audio/soundmgr.h"
#include "audio/musicplayerdata.h"

CAudioStreamPool g_audioStreamPool;
void *volatile g_mgEscape[] = { &g_audioStreamPool, &g_feScreenPhase, &g_feFlag_55927F, &g_feScreenTimer,
                                &g_fe_557A68, &g_fe_557A6C };

// 0x1CE9F0 CAudioStream::Resume: this=ESI.
void CAudioStream::Resume() { g_ssSink[20] = m_state; g_ssClob(); g_ssSink[21] = m_flags; }
// 0x1CEA80 CAudioStream::Stop: this=ESI.
void CAudioStream::Stop() { g_ssClob(); g_ssSink[22] = m_state; g_ssClob(); g_ssSink[23] = m_flags; }
// 0x1CE920 CAudioStream::Close: this=EAX.
bool CAudioStream::Close() { bool r = m_inUse; g_ssClob(); return r; }

// ---- 0x71000 CCarUnlockScreen::Show callees ----
#include "core/valuedb.h"
#include "camera/cartables.h"
#include "frontend/C_vt_003AB4E8.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/C_vt_003AB4C0.h"
CValueDB *g_valueDB;                    // 0x004A1E94
CFeHelpText g_fe_46889C;                // 0x0046889C
char g_feCameraTarget[16];              // 0x00557990
char g_fe_559F8C[16];                   // 0x00559F8C
const int g_carNameIds[NUM_CARS] = { 11, 12, 13 };      // 0x003A03F8
extern const int g_carDescIds[NUM_CARS];
const int g_carDescIds[NUM_CARS] ={ 21, 22, 23 };      // 0x003A0508
float g_sfxVolumeScale = 1.0f;          // 0x3EBFCC
float g_audio3EBFD0 = 1.0f;             // 0x3EBFD0
float g_audioTime;                      // 0x4AE200
int   g_audio4D53AC;                    // 0x4D53AC
float g_audio4AE1FC;                    // 0x4AE1FC
unsigned char g_sfxMixFlagsB;           // 0x411B4C
extern "C" char g_soundMgrStorage[0x6B68];                  // 0x40B310 (has virtuals: raw storage)
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
void *volatile g_unlockEscape[] = { &g_soundMgrStorage, &g_fe_46889C };
struct CCarUnlockScreen { bool Show(CgsID car, int colour, int kind); };      // src/frontend/screens/moviegains.cpp

// 0x1AEE20: flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_ssSink[10] = flags;
    g_ssPtr = (float *)group;
    g_ssPtr = (float *)name;
    g_ssClob();
}
// 0x153310: this=EBX.
void CMusicPlayer::Stop()
{
    int a = g_ssSink[11], b = g_ssSink[12];
    g_ssClob();
    g_ssSink[13] = ((int *)this)[0] + a + b;
    g_ssClob();
    g_ssSink[14] = ((int *)this)[1] + a + b;
}
// 0x1CE140: this=ESI.
CAudioStream *CAudioStreamPool::Allocate() { g_ssClob(); g_ssSink[15] = (int)this; g_ssClob(); return (CAudioStream *)m_count; }
// 0x1CE6A0: this=EAX, three stack args, ret 0xC.
bool CAudioStream::Play(const char *path, int song, int offset)
{
    CONV_STACK(path); CONV_STACK(song); CONV_STACK(offset);
    g_ssSink[16] = (int)this;
    g_ssClob();
    g_ssSink[17] = (int)path + song + offset;
    return g_ssSink[18] != 0;
}
// 0x1CA530: this=EAX, four stack args, ret 0x10.
void CSoundMgr::UpdateEngine(float sfxVolume, float b, float time, float d)
{
    CONV_STACK(sfxVolume); CONV_STACK(b); CONV_STACK(time); CONV_STACK(d);
    g_ssSink[19] = (int)this;
    g_ssClob();
    g_ssF[0] = sfxVolume + b + time + d;
}
extern "C" void AudioBeginFrame() { g_ssClob(); }
extern "C" void AudioEndFrame() { g_ssClob(); g_ssSink[31] = 1; }   // esc328: distinct body (identical ones folded)
PIN_FUNC(AudioBeginFrame);
PIN_FUNC(AudioEndFrame);
// 0x158A60 FindCarIndex: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { g_ssSink[20] = (int)id; g_ssClob(); return g_ssSink[21]; }
// 0xBFCB0: this=EBX, flash=AL, m90=CL.
bool CB3CarViewComponent::Func_BFCB0(bool flash, char m90)
{
    g_ssSink[22] = flash;
    g_ssSink[23] = m90;
    g_ssClob();
    // esc328: two locals live across calls take ESI/EDI, so `this` (used after every call, never written)
    // arrives directly in EBX as in the game (R3).
    int a = g_ssSink[40];
    int b = g_ssSink[41];
    g_ssClob();
    g_ssSink[24] = (int)this + a;
    g_ssClob();
    g_ssSink[25] = a * b;
    g_ssClob();
    g_ssSink[42] = a - b + (int)this;
    g_ssSink[43] = a ^ b;
    g_ssClob();
    g_ssSink[44] = a | b;
    return true;
}
// 0xB8850: this=EAX, mode=ECX (shift count), arg=EDX.
bool C_vt_003AB478::Setup(int mode, int arg)
{
    // esc328: the esc127 form (flow_003.stepb.cpp): stores like the game's body, then calls out; the old leaf
    // `arg << mode` came out arg on the stack, ret 4.
    *(int *)((char *)this + 0x7C) = mode;
    *((char *)this + 0xA) = 1;
    *((char *)this + 0xB) = 0;
    *(int *)((char *)this + 0x78) = arg;
    g_ssSink[26] = (int)this;
    g_ssClob();
    return true;
}
// 0xB9D10 FadeTo and 0xBA1C0: this=ESI, t on the stack, ret 4; aligned (and esp,-16) frames.
void CB3BackgroundComponent::FadeTo(float target)
{
    CONV_STACK(target);
    ALIGN_NEED();
    g_ssClob();
    m_fade = target;
    m_fadeTime = target;
}
void CB3BackgroundComponent::Func_BA1C0(float t)
{
    // esc328: `this` used once after the call went to the stack (R2: `push esi`, ret 8); used through a member
    // store as FadeTo it arrives in ESI as in the game.
    CONV_STACK(t);
    ALIGN_NEED();
    g_ssClob();
    m_fadeTime = t;
    g_ssSink[26] = (int)this;
}

C_vt_003ABFF4 g_screen;
// Called like FlowStepA does: this = the screen object, car id / colour / kind on the stack.
static __declspec(noinline) void CallShow(CCarUnlockScreen *s)
{
    s->Show(g_ssSink[27], g_ssSink[28], g_ssSink[29]);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    CallShow((CCarUnlockScreen *)&g_screen);
}
