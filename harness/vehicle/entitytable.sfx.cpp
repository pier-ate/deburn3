// esc350: callees of 0x1121F0 that were unresolved in surfaces' link (tools/unresaudit.py MISSING): g_sfx and
// CSfxPlayer::PlayShuntAtCar (src/audio/sfxplayer.cpp). Stand-in as score.p131.cpp's.
#include "common/conv.h"
#include "audio/sfxplayer.h"

static void (*volatile g_fpSfx350)();
static volatile int g_sSfx350a, g_sSfx350b;


// 0x141700: this and other on the stack, car=EDX, ret 8.
static void __fastcall FSinkSfx350(int a, int b) { g_sSfx350a = a; g_sSfx350b = b; }
#include "common/pin.h"
PIN_FUNC(FSinkSfx350);
// t10: PIN_FUNC(FSinkSfx350) + a direct call gives car=EDX (conv SAME); w48a: re-measured
void CSfxPlayer::PlayShuntAtCar(CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS(); CONV_STACK(other);
    FSinkSfx350(0, (int)car);
    g_fpSfx350();
    g_sSfx350a = (int)other;
}
