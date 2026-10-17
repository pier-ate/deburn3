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
void *volatile harness_escape_p131[] = { &g_takedownWindow, g_comboValues, g_64ACE8 };

// 0x19A050: five stack arguments, ret 0x14.
// (p553: now the real draft body in src/score/score.cpp; the stand-in is gone.) Its tables:
extern const unsigned char g_comboRepeatMsg[16] = { 0, 0, 0x65, 0x66, 0x67, 0x68 };          // 0x3A4AEB
extern const unsigned char g_comboRepeatMsgSlam[16] = { 0, 0, 0x69, 0x6A, 0x6B, 0x6C };      // 0x3A4AF7
int g_comboRepeatPoints[16] = { 0, 0, 20, 30, 20, 30 };                                      // 0x3F75D8
int g_comboRepeatPointsSlam[16] = { 0, 0, 40, 50, 30, 40 };                                  // 0x3F7600
extern const unsigned char g_comboEventMsg[16] = { 0, 1, 2, 0x40, 4, 5, 6, 7, 8, 9, 10, 11 }; // 0x3A4B04
extern const unsigned char g_slamMsgOwn[16] = { 1, 2, 3, 4, 5, 6, 7, 8 };                    // 0x3A4B18
extern const unsigned char g_slamMsgVictim[16] = { 1, 2, 3, 4, 5, 6, 7, 8 };                 // 0x3A4B28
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
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }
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
