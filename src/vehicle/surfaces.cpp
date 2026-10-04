// Entity-table queries and crashed-car slots (config/tu_split.csv tu 375, 0x10F8D0-0x115FC0).
#include "core/defs.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "game/racers.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "fx/fxtypes.h"

// FUNCTION: 0x0010fb20 ?IsCar@CEntitySlot@@QBE_NXZ
HEADER_INLINE(bool CEntitySlot::IsCar() const)

// FUNCTION: 0x0010fb50 ?IsPlainCar@CEntitySlot@@QBE_NXZ
HEADER_INLINE(bool CEntitySlot::IsPlainCar() const)

// FUNCTION: 0x0010fb70 ?GetShape@CEntitySlot@@QBEPAUCDebugShape@@XZ
CDebugShape *CEntitySlot::GetShape() const
{
    CDebugShape *shape = 0;
    if (type == 3) {
        if (obj->body)
            return &obj->body->shape;
    } else if (IsCar()) {
        shape = obj->shape;
    }
    return shape;
}

// FUNCTION: 0x0010fc30 ?CanCollide@CEntitySlot@@QBE_NPBU1@@Z
bool CEntitySlot::CanCollide(const CEntitySlot *other) const
{
    return g_collideTable[Category()][other->Category()];
}

// FUNCTION: 0x00110ad0
int __cdecl CompareFloatsDescending(const float *a, const float *b)
{
    if (*b > *a)
        return -1;
    return 1;
}

// FUNCTION: 0x00111620 ?AddCrashedCar@CEntityTable@@QAEXPAUCCrashCar@@@Z
void CEntityTable::AddCrashedCar(CCrashCar *car)
{
    CEntitySlot *s = &slots[Count()];
    s->model = &car->m_world;
    s->obj = (CCarObject *)car;
    s->type = 3;
    *(char **)((char *)s + 8) = car->m_body + 0xE80;
    s->dirty = 0;
    ((char *)s)[2] = 0;
    car->m_slot = s;
    InitCrashSlot(s);
    LinkSlot(this, Count());
    *(int *)((char *)this + 0x1CB70) += 1;
}

// FUNCTION: 0x0010fbc0 ?Category@CEntitySlot@@QBEHXZ
int CEntitySlot::Category() const
{
    int mine = g_raceState.racerPool[0].progress.slot;
    switch (type) {
    case 0:
    case 2:
        return 0;
    case 1:
        return 1;
    case 3:
        return 2;
    case 4:
        return (((int)*((char *)obj + 0x242B) != mine) ? 2 : 0) + 3;
    case 5:
    case 6:
    case 7:
        return 6;
    }
    return 6;
}

// FUNCTION: 0x0010fc50 ?CollideKind@@YGHPBUCEntitySlot@@0@Z
int __stdcall CollideKind(const CEntitySlot *other, const CEntitySlot *self)
{
    CONV_STACK(other);
    int a = other->Category();
    int b = self->Category();
    if (a == 1 && b == 5) {
        if (*((char *)self->obj + 0x242B) == *((char *)*(char **)((char *)other->obj + 0x13F4) + 0x19BC))
            b = 4;
    } else if (b == 1 && a == 5) {
        if (*((char *)other->obj + 0x242B) == *((char *)*(char **)((char *)self->obj + 0x13F4) + 0x19BC))
            a = 4;
    }
    return g_collideKind[a][b];
}

// FUNCTION: 0x00112170 ?Func_112170@CCarView@@QAEX_NPAUCCarDamageView@@PAD@Z
void CCarView::Func_112170(bool hit, CCarDamageView *damage, char *player)
{
    CONV_STACK(player);
    if (hit)
        BreakerHit(player, (char *)this, &g_breakerState);
    *((char *)this + 0x13B8) = 0;
    if (m_242C && !damage->m_1023 && damage->m_1024)
        Func_125AC0();
    CCarView *towed = m_towed;
    if (towed) {
        *((char *)towed + 0x13B8) = 0;
        if (towed->m_242C && !towed->m_damage->m_1023 && towed->m_damage->m_1024)
            towed->Func_125AC0();
    }
}
