// esc52_frame16 lab 3: 0x1270D0's shape (pos = TransformPoint(..); d = TransformDirection(..); Spawn(&pos, &d)).
// Game: both hidden return slots are d's slot (3 slots: local, pos, d). Ours: a 4th slot for the returns.
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc52_frame16/retslot3.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump "?L"
#include "core/vec4.h"
#include "core/matrix.h"
#include "core/conv.h"

static void (*volatile g_fp)();
static volatile int g_sink;
static const CVec4 *volatile g_keep;
// consumer that only reads
__declspec(noinline) void __stdcall SpawnRead(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ g_sink = (int)(pos->x + dir->y + dist) + c; }
// consumer shaped like the physics_001 stand-in: pins, then an opaque call
__declspec(noinline) void __stdcall SpawnOpaque(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ CONV_STACK(pos); CONV_STACK(dir); CONV_STACK(dist); g_sink <<= c; g_fp(); }
// consumer that keeps both pointers
__declspec(noinline) void __stdcall SpawnKeep(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ g_keep = pos; g_keep = dir; g_sink = c + (int)dist; }
// non-asm transform
__declspec(noinline) CVec4 TP2(const CMatrix &m, const CVec4 &p)
{ CVec4 r; r.v = _mm_add_ps(_mm_mul_ps(m.row[0].v, p.v), m.row[3].v); return r; }

struct View { char pad[0x1D0]; CVec4 hi, lo; char pad2[0x204 - 0x1F0]; CMatrix *m; };
#define L(n, XF, XD, SPAWN) __declspec(noinline) void L##n(View *v, const CVec4 &a, const CVec4 *dir, float dist) { \
    CVec4 local; local.v = _mm_add_ps(v->lo.v, _mm_mul_ps(a.v, _mm_sub_ps(v->hi.v, v->lo.v))); \
    CVec4 d; CVec4 pos; pos = XF(*v->m, local); d = XD(*v->m, *dir); \
    if (g_sink) SPAWN(n, &pos, &d, dist); }
L(1, TransformPoint, TransformDirection, SpawnRead)
L(2, TransformPoint, TransformDirection, SpawnOpaque)
L(3, TransformPoint, TransformDirection, SpawnKeep)
L(4, TP2, TP2, SpawnRead)
L(5, TP2, TP2, SpawnOpaque)
L(6, TP2, TP2, SpawnKeep)

// 7: opaque call, no pins; 8: pins, no opaque call; 9: pin only the float, opaque call
__declspec(noinline) void __stdcall SpawnFpOnly(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ g_sink <<= c; g_fp(); g_sink += (int)dist; }
__declspec(noinline) void __stdcall SpawnPinOnly(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ CONV_STACK(pos); CONV_STACK(dir); CONV_STACK(dist); g_sink <<= c; }
__declspec(noinline) void __stdcall SpawnPinDist(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ CONV_STACK(dist); g_sink <<= c; g_fp(); }
// 10: pins replaced by volatile pointer params (declared without volatile); 11: CONV_STACK pins + a read
static CVec4 g_got[2];
__declspec(noinline) void __stdcall SpawnVol(int c, const CVec4 *pos, const CVec4 *dir, float dist);
void __stdcall SpawnVol(int c, const CVec4 *volatile pos, const CVec4 *volatile dir, float dist)
{ CONV_STACK(dist); g_sink <<= c; g_fp(); g_got[0] = *pos; g_got[1] = *dir; }
__declspec(noinline) void __stdcall SpawnPinRead(int c, const CVec4 *pos, const CVec4 *dir, float dist)
{ CONV_STACK(pos); CONV_STACK(dir); CONV_STACK(dist); g_sink <<= c; g_fp(); g_got[0] = *pos; g_got[1] = *dir; }
L(10, TP2, TP2, SpawnVol)
L(11, TP2, TP2, SpawnPinRead)
L(7, TP2, TP2, SpawnFpOnly)
L(8, TP2, TP2, SpawnPinOnly)
L(9, TP2, TP2, SpawnPinDist)

View g_v; CVec4 g_a, g_d;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    L1(&g_v, g_a, &g_d, 1.0f); L2(&g_v, g_a, &g_d, 2.0f); L3(&g_v, g_a, &g_d, 3.0f);
    L4(&g_v, g_a, &g_d, 4.0f); L5(&g_v, g_a, &g_d, 5.0f); L6(&g_v, g_a, &g_d, 6.0f);
    L7(&g_v, g_a, &g_d, 7.0f); L8(&g_v, g_a, &g_d, 8.0f); L9(&g_v, g_a, &g_d, 9.0f);
    L10(&g_v, g_a, &g_d, 10.0f); L11(&g_v, g_a, &g_d, 11.0f);
}
