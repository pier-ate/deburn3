// p131_score stand-ins for src/score/score.cpp: callees of 0x197040-0x198250 that live elsewhere.
#include "common/conv.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "score/combo.h"
#include "audio/sound3d.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modes007.h"
#include "fx/fxtypes.h"
#include "common/pin.h"

static void (*volatile g_fp131)();
static volatile int g_s131, g_s131b;

float g_takedownWindow = 1.0f;          // 0x3F7400
int g_comboValues[8] = { 5, 10, 15, 20, 25, 30, 35, 40 };   // 0x3F74D8
float g_parallelAngle = 25.0f;          // 0x41A798
char g_64ACE8[8];
CSfxPlayer g_sfx;
void *volatile harness_escape_p131[] = { &g_takedownWindow, g_comboValues, &g_parallelAngle, g_64ACE8 };

// 0x19A050: five stack arguments, ret 0x14.
void __stdcall ScoreComboStep(CScoreCombo *combo, int a, CRacer *victim, int value, int event)
{
    CONV_STACK(combo); CONV_STACK(a); CONV_STACK(victim); CONV_STACK(value); CONV_STACK(event);
    g_fp131();
    g_s131 = (int)combo + a + (int)victim + value + event;
}
// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fp131();
    g_s131 = zeroA;
    g_s131b = zeroB;
    g_fp131();
    g_s131b += zeroA;
    g_s131 += zeroB;
}
// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::Func_125100(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_fp131();
    g_s131 = (int)this;
    g_fp131();
    g_s131b = (int)this;
}
// 0xFF160: a=EAX, b=ECX, result in XMM0.
static volatile float g_fret131;
float AngleBetween(const CVec4 *a, const CVec4 *b)
{
    g_s131 = (int)a;
    g_s131 <<= (int)b;
    g_fp131();
    return g_fret131;
}
// 0x141700: this and other on the stack, car=EDX, ret 8.
static void __fastcall FSink131(int a, int b) { g_s131 = a; g_s131b = b; }
static void (__fastcall *volatile g_fsink131)(int, int) = FSink131;
void CSfxPlayer::Func_141700(CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS(); CONV_STACK(other);
    g_fsink131(0, (int)car);
    g_fp131();
    g_s131 = (int)other;
}
