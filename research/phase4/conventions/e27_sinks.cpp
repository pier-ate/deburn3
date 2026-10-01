// E27: single-parameter "register sink" idioms. Each function: one param, then an opaque call (clobber).
#include <conio.h>
#include <string.h>
#pragma intrinsic(_outp, _outpd, _inp, memset, memcpy)
volatile int g0, g1;
void (*volatile g_fp)();
char g_buf[256], g_src[256];
struct CT { int x; void Sink(); };
void CT::Sink() { g_fp(); }
typedef void (CT::*PFN_Sink)();
PFN_Sink volatile pin_Sink = &CT::Sink;
void __fastcall FSink(int c, int d) { g_fp(); }
void *volatile pin_FSink = (void *)&FSink;
void __stdcall SSink(int s) { g_fp(); }
void *volatile pin_SSink = (void *)&SSink;
__declspec(noinline) void S_store(int a)   { g0 = a; g_fp(); }                 // plain
__declspec(noinline) void S_shift(int a)   { g0 = 1 << a; g_fp(); }            // ECX?
__declspec(noinline) void S_outp(int a)    { _outp((unsigned short)a, 1); g_fp(); }   // EDX?
__declspec(noinline) void S_outd(int a)    { _outpd(0x20, a); g_fp(); }        // EAX?
__declspec(noinline) void S_memsetd(char *a) { memset(a, 0, g1); g_fp(); }     // EDI?
__declspec(noinline) void S_memcpys(char *a) { memcpy(g_buf, a, g1); g_fp(); } // ESI?
__declspec(noinline) void S_memsetv(int a) { memset(g_buf, a, g1); g_fp(); }   // EAX? (fill value)
__declspec(noinline) void S_memsetn(int a) { memset(g_buf, 0, a); g_fp(); }    // ECX? (count)
__declspec(noinline) void S_this(CT *a)    { a->Sink(); }                      // ECX (pinned thiscall)
__declspec(noinline) void S_fast2(int a)   { FSink(0, a); }                    // EDX (pinned fastcall)
__declspec(noinline) void S_fast1(int a)   { FSink(a, 0); }                    // ECX
__declspec(noinline) void S_std(int a)     { SSink(a); }                       // push
__declspec(noinline) int  S_ret(int a)     { g_fp(); return a; }               // live across call
__declspec(noinline) void S_byte(int a)    { *(char *)g_buf = (char)a; g_fp(); }
CT g_ct;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    S_store(0x11); S_shift(0x12); S_outp(0x13); S_outd(0x14); S_memsetd(g_src); S_memcpys(g_src); S_memsetv(0x17);
    S_memsetn(0x18); S_this(&g_ct); S_fast2(0x1a); S_fast1(0x1b); S_std(0x1c); g0 = S_ret(0x1d); S_byte(0x1e);
}
