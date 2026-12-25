// Harness driver for src/camera/C_vt_003AA118.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
extern const float g_k39BF24 = 3.1415927f;  // 0x0039BF24 (rdataconst.h)
#include "camera/flowblend.h"
#include "race/playerflow.h"
#include "audio/soundmgr.h"

static void (*volatile g_fp)();
volatile int g_sink;
extern float g_blendFrom0;  // g_blendFrom1: defined in src/camera/C_vt_003AA118.cpp (tools/datadefs.py)  // g_blendFrom3: defined in src/camera/C_vt_003AA118.cpp (tools/datadefs.py)

void CFlowBlend::Reset() {}
void CFlowBlend::V01() {}
bool CFlowBlend::Begin(float t) { return t > 0; }
void CFlowBlend::V03(float t) { g_sink = (int)t; }
void CFlowBlend::Update(CFlowPoseObj *obj, float dt) { g_sink = (int)dt + (int)obj; }
void CFlowSink::V00() {}
void CFlowSink::V01() {}
void CFlowSink::Notify(void *what) { g_sink = (int)what; g_fp(); }

C_vt_003AA118 g_blends[2];

// CRT x87 pow intrinsic (st1 ^ st0); the harness links no CRT. It clobbers EAX/ECX/EDX like
// the real one, and the XMM registers (LTCG keeps values in them across a call it can see
// doesn't touch them).
extern "C" __declspec(naked) void _CIpow()
{
    __asm xor eax, eax
    __asm xor ecx, ecx
    __asm xor edx, edx
    __asm xorps xmm0, xmm0
    __asm xorps xmm1, xmm1
    __asm xorps xmm2, xmm2
    __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5
    __asm xorps xmm6, xmm6
    __asm xorps xmm7, xmm7
    __asm fstp st(1)
    __asm ret
}
CBlendWave g_waves[3];
extern CBlendWave g_blendWaves[];
extern CBlendWave g_blendWavesB[];
int g_audio4D53AC;
float g_timeStep;
const CVec4 g_vecX, g_vecY, g_vecZ;
CVec4 g_vecOrigin;
// 0x167C90: this=ESI, index=EDI (callee-saved, arriving directly), caller-pop.
volatile int g_sinkB, g_sinkC;
void CPlayerFlow::LeaveSubState(int index)
{
    g_sinkB = *(volatile int *)this;
    g_sinkC = index;
    g_fp();
    g_sink = *(volatile int *)this;
    g_sinkB = index;
    g_fp();
    g_sinkC = *(volatile int *)this + index;
    g_sink = *(volatile int *)this;
}
volatile float g_waveOut;

CFlowPoseObj *volatile g_obj;

extern "C" __declspec(dllexport) void HarnessEntry(int i, CFlowBlend *b, float t)
{
    g_blends[i].Start(0, 1);            // 0x1680db: add eax,0x500; mov edx,1; xor ecx,ecx
    g_blends[i].Start(1, 1);
    // 0x15B7F7: push [ebx+0xC]; mov esi, 0x3F7140; call; the results are summed.
    g_waveOut = BlendWaveValue(&g_waves[0], b->m_0C) + BlendWaveValue(&g_waves[1], b->m_0C) * 2.0f;
    b->Update(g_obj, t);
    b->Reset();
    if (b->Begin(t))
        g_sink = 1;
}
