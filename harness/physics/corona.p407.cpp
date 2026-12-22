// p407_phys stand-ins: 0x44EF0 CScrapeMgr::AddPoint (emitter in EDI, this in EDX, four stack dwords, ret 0x10) and the
// CTrackAudio cue callees of 0x183BD0 (0x150480, 0x14DDF0, 0x14E780, 0x14E960).
#include "physics/corona.h"
#include "audio/trackaudio.h"
#include "render/sparks.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp407)();
static volatile int g_s407;
static volatile float g_f407;
static void *volatile g_esc407[2];
static __declspec(noinline) void __fastcall FSink407(int a, int b) { g_s407 = a + b; }
void (__fastcall *volatile g_pinFSink407)(int, int) = &FSink407;
const unsigned char *g_cueTable;                // 0x0073767C
void *volatile g_esc407t[] = {&g_cueTable};

void CScrapeMgr::AddPoint(CScrapeEmitter *emitter, const CVec4 &pos, const CVec4 &normal, int type, const CMatrix *mat)
{
    CONV_STACK_ASM(pos); CONV_STACK_ASM(normal); CONV_STACK(type); CONV_STACK(mat);
    FSink407(g_s407, (int)this);
    g_esc407[0] = (void *)this;                 // the game reads the manager (EDX) in its own body (ddc)
    g_esc407[0] = (void *)&pos;
    g_esc407[1] = (void *)&normal;
    int n = g_s407 + type + (int)mat;
    g_fp407();
    emitter->scrape = (CScrape *)n;
    emitter->time = (float)n;
    g_s407 = n;
}
// 0x150480: this=EAX, pos=EDX, t=XMM0, flag on the stack, ret 4.
// f4c: the real body (audio_015.cpp) pasted here with two more callers (a plain frame with a variable flag, a
// variable this) takes this in ESI in this harness, not EAX (0x183BD0 12 -> 146): the stand-in stays.
// f6a: that was the missing Play stand-in: the game's body writes ESI for Play 0x1CD8D0 (player=ESI, params=EDI),
// so `this` arrives in EAX and is copied (R3f). The real body with a Play stand-in of that convention does take
// this=EAX here (entry SAME, 0x1A1 bytes against the game's 0x19F), and FxHitContact still scores 12 with the
// same two `push 0` / `add edx,0x30` rows: the callee is not the cause. The stand-in stays (same code, less to
// keep in step).
void CTrackAudio::Func_150480(bool flag, const CVec4 *pos, float t)
{
    CONV_STACK(flag);
    g_f407 = t;
    g_s407 = m_randA;
    FSink407(m_randB, (int)pos);
    g_fp407();
    g_s407 = flag;
}
// 0x14DDF0: this=EAX, car on the stack, t=XMM0, ret 4.
void CTrackAudio::Func_14DDF0(CCarEntity *car, float t)
{
    CONV_STACK(car);
    g_f407 = t;
    g_s407 = m_randA;
    g_fp407();
    g_s407 = (int)car;
}
// 0x14E780: flag=ECX, type=EDX, this/pos/t on the stack, ret 0xC.
void CTrackAudio::Func_14E780(char flag, int type, const CVec4 *pos, float t)
{
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(t);
    FSink407(flag, type);
    g_s407 = type;                      // the game reads type (EDX) in its own body (ddc)
    g_fp407();
    g_s407 = (int)pos + (int)t + m_randA;
}
// 0x14E960: this=EAX, cue=ECX, caller-pop.
void CTrackAudio::Func_14E960(const CTrackCue *cue)
{
    g_s407 = m_randA << (int)cue;          // esc219: cue as a shift count = ECX (was EDX)
    g_s407 += (int)cue->m_t;
    g_fp407();
}
