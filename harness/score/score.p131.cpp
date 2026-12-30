// p131_score stand-ins for src/score/score.cpp: callees of 0x197040-0x198250 that live elsewhere.
#include "common/conv.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "score/combo.h"
#include "audio/sound3d.h"
#include "audio/sfxplayer.h"
#include "gamemodes/offlinemodes.h"
#include "fx/fxtypes.h"
#include "common/pin.h"

static void (*volatile g_fp131)();
static volatile int g_s131, g_s131b;

extern float g_carClearWaitTime;          // 0x3F7400
extern int g_grindPoints[];   // 0x3F74D8
void *volatile harness_escape_p131[] = { &g_carClearWaitTime, g_grindPoints, &g_crashActionDirector };

// 0x19A050: five stack arguments, ret 0x14.
// (p553: now the real draft body in src/score/score.cpp; the stand-in is gone.) Its tables:
// (b6x: g_comboRepeatMsg.. are defined there too)
extern const unsigned char g_comboEventMsg[]; // 0x3A4B04
extern const unsigned char g_slamMsgOwn[];                    // 0x3A4B14
extern const unsigned char g_slamMsgVictim[];                 // 0x3A4B28
// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *pair, const CRaceResult *info)
{
    int contactPair = (int)pair, crashInfo = (int)info;
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fp131();
    g_s131 = crashInfo;
    g_s131b = contactPair;
    g_fp131();
    g_s131b += crashInfo;
    g_s131 += contactPair;
}
// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::FireAirRamWithDirection(int a, float b, void *c)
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
// 0x141700 CSfxPlayer::PlayShuntAtCar (this and other on the stack, car=EDX, ret 8): the real body, linked from
// src/audio/sfxplayer.cpp through score.sfx.cpp (w49aj; the old stand-in is gone).
