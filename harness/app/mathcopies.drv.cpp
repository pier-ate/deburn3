// Harness driver for src/app/mathcopies.cpp: the out-of-line copies of maths header inlines at
// 0x13B80-0x13EB0, forced with `#pragma inline_depth(0)` (as harness/core/vec4.drv.cpp). Call
// sites are shaped like the originals (cited per line).
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"

void ResetCpuMonitors(int *p);
int      g_ids[32];
CVec4    g_v[8];
CMatrix  g_m[4];
CQuatPos g_qp[2];
CQuat    g_q[4];
float    g_f[8];
int      g_i[8];

#pragma inline_depth(0)

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    ResetCpuMonitors(g_ids);              // 0x15BDF: mov eax,block; call
    // push hi; push lo; push x; call; add esp,0xC (0x14661)
    g_i[0] = Clamp(g_i[i], 0, g_i[1]);
    g_i[2] = Clamp(1 - g_i[3], 0, 5);

    // lea ecx,[a]; push b; lea eax,[tmp]; call (0x1561DC); result copied
    CVec4 a = g_v[i], b = g_v[i + 1];
    g_v[2] = (a += b);
    g_v[3] = (b += g_v[4]);

    // lea eax,[v]; call; mulss xmm0,[k] (0x3B638)
    g_f[0] = a.Length() * g_f[1];
    g_f[2] = g_v[i].Length();

    // lea ecx,[a]; lea eax,[b]; call; mulss (0x34D3C)
    g_f[3] = a.Dot(b) * g_f[4];
    g_f[5] = g_v[5].Dot(g_v[i]);

    // TransformPoint: matrix and point pushed, ret slot in EAX (0x2C25C)
    g_v[6] = TransformPoint(g_m[i], a);
    g_v[7] = TransformPoint(g_m[1], g_v[i]);

    // CQuat::ToMatrix: q in EDX, ret slot in EAX (0x13E6A and 8 others)
    g_m[2] = g_q[i].ToMatrix();
    CQuat qb = g_q[i + 1];
    g_m[3] = qb.ToMatrix();

    // CQuatPos::ToMatrix: this in EAX, ret slot pushed (ret 4)
    g_m[0] = g_qp[i].ToMatrix();
    g_m[1] = g_qp[1].ToMatrix();
}

#pragma inline_depth()
