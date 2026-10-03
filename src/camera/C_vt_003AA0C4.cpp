// The player-flow timer at CPlayerFlow+0x920 and its neighbours (config/tu_split.csv tu 445,
// 0x15CDF0-0x15DA10, vtable 0x3AA0C4).
#include "race/playerflow.h"
#include "core/conv.h"

// The timer's owner is its CPlayerFlow (SFlowView names the fields used here).
static inline CPlayerFlow *OwnerOf(CFlowTimer *t) { return (CPlayerFlow *)t->owner; }

// +0xC28 / +0xC2C of the owner: the two clocks the modes 0 and 1 count from.
static inline float OwnerClock(const CFlowTimer *t, int which)
{
    return *(float *)(t->owner + 0xC28 + which * 4);
}

// FUNCTION: 0x0015d090 ?Start@CFlowTimer@@
void CFlowTimer::Start(int mode, int i170, float f168, int i174, int i180)
{
    CONV_STACK_THIS();
    CONV_STACK(i174); CONV_STACK(i180);
    this->i174 = i174;
    this->mode = mode;
    this->i170 = i170;
    *(int *)((char *)this + 0x180) = i180;
    this->f168 = f168;
    switch (mode) {
    case 0:
        f164 = OwnerClock(this, 0);
        break;
    case 1:
        f164 = OwnerClock(this, 1);
        break;
    case 2:
        f164 = 0.0f;
        f16C = 0.0f;
        break;
    }
    CPlayerFlow *o = OwnerOf(this);
    o->m_flags &= ~(1ui64 << i170);
    o = OwnerOf(this);
    if (o->m_c44)
        o->m_states[10]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_FLAG_400;
}

// FUNCTION: 0x0015d6c0 ?Elapsed@CFlowTimer@@
float CFlowTimer::Elapsed()
{
    float t;    // mode outside 0..2 reads the stack slot (the game's uninitialised local)
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = f16C; break;
    }
    return t - f164;
}

// FUNCTION: 0x0015d730 ?Progress@CFlowTimer@@
float CFlowTimer::Progress()
{
    float t;
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = f16C; break;
    }
    return (t - f164) / f168;
}
