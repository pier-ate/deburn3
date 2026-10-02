// Stand-in for CSfxPlayer::Func_140480 (0x140480, not decompiled yet): this and `other` on the
// stack, pos=EAX, car=EDX, ret 8.
#include "common/conv.h"
#include "audio/sfxplayer.h"
#include "vehicle/carentity.h"

static void (*volatile g_fp140480)();
volatile int g_sink140480;
volatile float g_fsink140480;
static void __fastcall Edx140480(int a, CCarEntity *car) { g_sink140480 = a + (int)car->m_racer; g_fp140480(); }
void *volatile harness_pin_Edx140480 = (void *)&Edx140480;

void CSfxPlayer::Func_140480(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    g_fsink140480 = pos.x;
    Edx140480(0, car);
    g_sink140480 = (int)other->m_racer + m_cooldown;
    g_fp140480();
}
