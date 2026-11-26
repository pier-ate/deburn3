// PC port: the remaining XBE leaves the data points at, in C (port/xbeleaves/xbeleaves.h): ICF-folded constant
// returns that serve game, RenderWare and XDK tables alike, two RenderWare OS hooks, the voice codec's two SSE
// helpers and the XDK voice (XHV) and online interface stubs.
#include "xbeleaves.h"

#include <intrin.h>

using namespace xbeleaf;

#define E_NOTIMPL_ ((long)0x80004001)
#define E_FAIL_ ((long)0x80004005)

// ---- constant returns (`mov eax, k; ret`): no stack arguments, ECX ignored, so one cdecl body serves the cdecl,
// thiscall and one-argument fastcall slots alike ---------------------------------------------------------------------

// `mov eax, 1; ret`: the RenderWare ICF body behind many tables, the race mode's HudLayout slot 10 among them
// PORT 0x1E8760 XbeReturn1
extern "C" int __cdecl XbeReturn1() { return 1; }
// `mov eax, 4; ret` (RenderWare, game vtables 0x3A90D8..)
// PORT 0x1F30D0 XbeReturn4
extern "C" int __cdecl XbeReturn4() { return 4; }
// `xor eax, eax; ret` (XHV mode vtables 0x374E2C / 0x374E60 / 0x374EA4)
// PORT 0x24B2C3 XhvReturn0
extern "C" int __cdecl XhvReturn0() { return 0; }
// `xor eax, eax; inc eax; ret` (XHV: CVoiceChatMode 0x374E00, the mode base 0x374CD4)
// PORT 0x24D545 XhvReturn1
// PORT 0x24EC61 XhvReturn1
extern "C" int __cdecl XhvReturn1() { return 1; }
// `push 2; pop eax; ret` (CVoiceChatMode 0x374DE8: the mode's id)
// PORT 0x24EC5D XhvReturn2
extern "C" int __cdecl XhvReturn2() { return 2; }
// `ret`: an empty XHV mode member (0x374E98) and two CRT .data hooks (0x3C611C / 0x3C6120)
// PORT 0x24FC8C XbeNop
extern "C" void __cdecl XbeNop() {}

// ---- RenderWare ---------------------------------------------------------------------------------------------------

// a RenderWare registry callback (.data 0x3C0D2C): stores the word the second argument points at into 0x41B210
// PORT 0x1EBE60 RwSetGlobal41B210
extern "C" int __cdecl RwSetGlobal41B210(void *, const unsigned *value)
{
    XbeGlobal<unsigned>(0x41B210) = *value;
    return 1;
}
// RenderWare's Xbox OS timer hooks (.data 0x3C10F0 / 0x3C10F4): start = the time-stamp counter into 0x41B960, and
// read it (EDX:EAX). Time-stamp counter on x86; another CPU needs a cycle-rate counter of its own.
// PORT 0x1FC960 RwOsTimerStart
extern "C" int __cdecl RwOsTimerStart()
{
    XbeGlobal<unsigned __int64>(0x41B960) = __rdtsc();
    return 1;
}
// PORT 0x1FC980 RwOsTimerRead
extern "C" unsigned __int64 __cdecl RwOsTimerRead() { return __rdtsc(); }

// ---- the voice codec (XVOICE, .data 0x3C5F1C.. / 0x3C5F9C..): float pairs, SSE single precision ------------------

// out = {in0 + in2, in1 + in3, in0 - in2, in1 - in3}, in the original's load / store order
// PORT 0x22DB88 XVoiceSumDiff4
extern "C" void *__cdecl XVoiceSumDiff4(float *in, float *out)
{
    float c = in[2], d = in[3];
    out[2] = in[0] - c;
    out[0] = in[0] + c;
    out[3] = in[1] - d;
    out[1] = in[1] + d;
    return in;
}
// out = {in0 + in1, in0 - in1}
// PORT 0x22FBB8 XVoiceSumDiff2
extern "C" void *__cdecl XVoiceSumDiff2(float *in, float *out)
{
    float a = in[0], b = in[1];
    out[0] = a + b;
    out[1] = a - b;
    return in;
}

// ---- XDK online (vtable 0x373FF8..) -------------------------------------------------------------------------------

// a notification sink (__stdcall, 3 arguments): message 0 sets bit 0x40 of the task's +0x60 when the id matches and
// +0x2E bit 0 is clear, message 1 clears it when the id matches
// PORT 0x241FE0 XOnlineTaskNotify
extern "C" long __stdcall XOnlineTaskNotify(void *self, unsigned id, int message)
{
    if (message == 0) {
        void *task = PTR(self, 4);
        if (id == U32(task, 0x68) && !(U8(task, 0x2E) & 1))
            U32(task, 0x60) |= 0x40;
        return 0;
    }
    if (message == 1) {
        void *task = PTR(self, 4);
        if (id == U32(task, 0x68))
            U32(task, 0x60) &= ~0x40u;
    }
    return 0;
}
// E_NOTIMPL members with 4, 5 and 2 stack arguments (`ret 0x10` / `ret 0x14` / `ret 8`)
// PORT 0x2427C0 XOnlineNotImpl4
extern "C" long __stdcall XOnlineNotImpl4(int, int, int, int) { return E_NOTIMPL_; }
// PORT 0x2427D0 XOnlineNotImpl5
extern "C" long __stdcall XOnlineNotImpl5(int, int, int, int, int) { return E_NOTIMPL_; }
// PORT 0x2427E0 XOnlineNotImpl2
extern "C" long __stdcall XOnlineNotImpl2(int, int) { return E_NOTIMPL_; }

// ---- XDK voice (XHV) mode classes: CBaseMode / CVoiceChatMode / CSRMode / CInactiveMode (vtables 0x374CD4,
// 0x374DE8.., 0x374E60..). __thiscall members; those that do not read ECX are written __stdcall (the same stack
// clean-up), those that do as __fastcall with an unused EDX. ---------------------------------------------------------

// E_FAIL with 1..5 stack arguments (`mov eax, 0x80004005; ret 4*n`): CBaseMode's unsupported members
// PORT 0x24E3B6 XhvFail1
extern "C" long __stdcall XhvFail1(int) { return E_FAIL_; }
// PORT 0x24E3C6 XhvFail2
extern "C" long __stdcall XhvFail2(int, int) { return E_FAIL_; }
// PORT 0x24E39E XhvFail3
extern "C" long __stdcall XhvFail3(int, int, int) { return E_FAIL_; }
// PORT 0x24E3BE XhvFail4
extern "C" long __stdcall XhvFail4(int, int, int, int) { return E_FAIL_; }
// PORT 0x24E3AE XhvFail5
extern "C" long __stdcall XhvFail5(int, int, int, int, int) { return E_FAIL_; }
// `ret 4`: an empty one-argument member
// PORT 0x24E3A6 XhvNop1
extern "C" void __stdcall XhvNop1(int) {}
// `xor eax, eax; ret 0xC`: S_OK with 3 stack arguments
// PORT 0x24E3A9 XhvOk3
extern "C" long __stdcall XhvOk3(int, int, int) { return 0; }
// CVoiceChatMode::GetRemoteTalkers(DWORD *count, XUID *talkers): the count, then each remote talker's first 12
// bytes (the talker list +0x20, count +0x14, both re-read every pass as the original does)
// PORT 0x24E61D XhvVoiceChatGetRemoteTalkers
extern "C" long __fastcall XhvVoiceChatGetRemoteTalkers(void *self, int, unsigned *count, unsigned *talkers)
{
    *count = U32(self, 0x14);
    for (unsigned i = 0; i < U32(self, 0x14); i++) {
        const unsigned *t = ((const unsigned *const *)PTR(self, 0x20))[i];
        unsigned *d = talkers + i * 3;
        d[0] = t[0];
        d[1] = t[1];
        d[2] = t[2];
    }
    return 0;
}
// CVoiceChatMode::SetMaxPlaybackStreamsCount(DWORD)
// PORT 0x24E716 XhvVoiceChatSetMaxPlaybackStreams
extern "C" long __fastcall XhvVoiceChatSetMaxPlaybackStreams(void *self, int, unsigned count)
{
    U32(self, 0x1C) = count;
    return 0;
}
// a CBaseMode member returning the XHV engine's +0x24 (the engine object pointer at .data 0x420674; ECX unused)
// PORT 0x24FB2D XhvModeGetEngine24
extern "C" unsigned __cdecl XhvModeGetEngine24() { return U32(XbeGlobal<void *>(0x420674), 0x24); }
