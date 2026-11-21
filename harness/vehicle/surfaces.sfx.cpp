// esc350: callees of 0x1121F0 that were unresolved in surfaces' link (tools/unresaudit.py MISSING): g_sfx and
// CSfxPlayer::Func_141700 (src/audio/C_vt_003AD188.cpp). Stand-in as score.p131.cpp's.
#include "common/conv.h"
#include "audio/sfxplayer.h"

static void (*volatile g_fpSfx350)();
static volatile int g_sSfx350a, g_sSfx350b;

CSfxPlayer g_sfx;                       // 0x00411560

// 0x141700: this and other on the stack, car=EDX, ret 8.
static void __fastcall FSinkSfx350(int a, int b) { g_sSfx350a = a; g_sSfx350b = b; }
static void (__fastcall *volatile g_fsinkSfx350)(int, int) = FSinkSfx350;
// t10: PIN_FUNC(FSinkSfx350) + a direct call gives car=EDX (conv SAME) but 0x1121F0 825 stays 825: not kept.
void CSfxPlayer::Func_141700(CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS(); CONV_STACK(other);
    g_fsinkSfx350(0, (int)car);
    g_fpSfx350();
    g_sSfx350a = (int)other;
}
