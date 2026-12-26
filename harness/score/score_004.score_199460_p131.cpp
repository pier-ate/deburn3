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

extern float g_takedownWindow;          // 0x3F7400
extern int g_comboValues[];   // 0x3F74D8
extern float g_parallelAngle;          // 0x41A798
void *volatile harness_escape_p131[] = { &g_takedownWindow, g_comboValues, g_64ACE8 };

// 0x19A050: five stack arguments, ret 0x14.
// (p553: now the real draft body in src/score/score.cpp; the stand-in is gone.) Its tables:
// (b6x: g_comboRepeatMsg.. are defined there too)
extern const unsigned char g_comboEventMsg[]; // 0x3A4B04
extern const unsigned char g_slamMsgOwn[];                    // 0x3A4B18
extern const unsigned char g_slamMsgVictim[];                 // 0x3A4B28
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
// 0x141700 CSfxPlayer::Func_141700 (this and other on the stack, car=EDX, ret 8): the real body, linked from
// src/audio/C_vt_003AD188.cpp through score.sfx.cpp (w49aj; the old stand-in is gone).
