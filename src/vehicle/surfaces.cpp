// Entity-table queries and crashed-car slots (config/tu_split.csv tu 375, 0x10F8D0-0x115FC0).
#include "core/defs.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "game/racers.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "fx/fxtypes.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "app/racetask.h"
#include "vehicle/vehiclesim.h"
#include "gamemodes/modes007.h"
#include "vehicle/vtcar.h"
#include "vehicle/playercar.h"
#include "render/water.h"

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
inline bool CEntitySlot::CanCollide(const CEntitySlot *other) const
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

// An object of one of the table's six pools: only the vtable's slot 1 (Release) is called here.
struct CPoolObject
{
    virtual void V0();
    virtual void Release();             // slot 1 (+0x04)
};
// The six pools of the entity table, as seen by 0x111140 (the pool 3 and pool 4 ranges overlap, so they are
// addressed by byte offset): base offset, object stride, and the counts at +0xE6C80..+0xE6C88.
struct CPoolTableView
{
    char pad00[0xE6C80];
    int  count0;                        // +0xE6C80
    int  count1;                        // +0xE6C84
    int  count2;                        // +0xE6C88

    CPoolObject *Obj(int base, int stride, int i) { return (CPoolObject *)((char *)this + base + i * stride); }
};

// FUNCTION: 0x00111140
// Releases every object of the table's pools (the first three are filled up to their counts).
void ReleasePools(CPoolTableView *t)
{
    for (int i = 0; i < t->count0; i++)
        t->Obj(0x1CB80, 0x4AD0, i)->Release();
    for (int i = 0; i < t->count1; i++)
        t->Obj(0x26120, 0x1580, i)->Release();
    for (int i = 0; i < t->count2; i++)
        t->Obj(0x2CCA0, 0x1560, i)->Release();
    for (int i = 0; i < 0x40; i++)
        t->Obj(0x33780, 0x2430, i)->Release();
    for (int i = 0; i < 0x20; i++)
        t->Obj(0xC4380, 0x780, i)->Release();
    for (int i = 0; i < 0x40; i++)
        t->Obj(0xD3380, 0x4E0, i)->Release();
}

// One link entry of the entity table: 8 bytes, two per slot; 'id' names the slot it belongs to.
struct SLinkEntry
{
    int   a;                            // +0
    short id;                           // +4
    short b;                            // +6
};
// The table as UnlinkSlot sees it: three groups of 0x990 link entries from +0xE5F0, the slot count and the
// per-group link count.
struct CLinkTableView
{
    char       pad00[0xE5F0];
    SLinkEntry link[3 * 0x990];        // +0xE5F0
    int        slotCount;               // +0x1CB70
    int        linkCount;               // +0x1CB74
};

// One end of a slot's extent on an axis: the sorted-axis lists (three of 0x990 entries) keep a min and a max
// entry per slot ('id' names the slot, 'isMin' tells the ends apart).
struct SAxisEnd
{
    float          value;               // +0
    unsigned short id;                  // +4
    char           isMin;               // +6
    char           pad07;
};
struct CAxisTableView
{
    char           pad00[0xE5F0];
    SAxisEnd       axis[3][0x990];      // +0xE5F0
    int            slotCount;           // +0x1CB70
    int            linkCount;           // +0x1CB74 entries per axis
};

// FUNCTION: 0x00111ac0
void LinkSlot(CEntityTable *table, int index)
{
    CAxisTableView *t = (CAxisTableView *)table;
    float xLo = table->slots[index].x0, xHi = table->slots[index].x1;
    SAxisEnd *e = &t->axis[0][t->linkCount];
    e->id = (unsigned short)index;
    e->value = xLo;
    e->isMin = 1;
    e = &t->axis[0][t->linkCount + 1];
    e->id = (unsigned short)index;
    e->value = xHi;
    e->isMin = 0;
    float yLo = table->slots[index].f14, yHi = table->slots[index].f24;
    e = &t->axis[1][t->linkCount];
    e->id = (unsigned short)index;
    e->value = yLo;
    e->isMin = 1;
    e = &t->axis[1][t->linkCount + 1];
    e->id = (unsigned short)index;
    e->value = yHi;
    e->isMin = 0;
    float zLo = table->slots[index].z0, zHi = table->slots[index].z1;
    e = &t->axis[2][t->linkCount];
    e->id = (unsigned short)index;
    e->value = zLo;
    e->isMin = 1;
    e = &t->axis[2][t->linkCount + 1];
    e->id = (unsigned short)index;
    e->value = zHi;
    e->isMin = 0;
    t->linkCount += 2;
}

// FUNCTION: 0x00111bd0 (NONMATCHING index lands in ESI and the scan counter in EDI, the game has them swapped and keeps a second spilled strided pointer [esp+0xc]; the rest of the body is identical; tried: nested g[3][0x990], flat base index, flat second phase, pointer walk, separate walk pointer, short index copy). Disabled with #if 0 so RestartDriver's harness stand-in (EDX=table, EDI=index) keeps matching.
#if 0
// Removes the two link entries of slot 'index' from each group, then renames the last slot's entries to 'index'.
void UnlinkSlot(CEntityTable *table, int index)
{
    CLinkTableView *t = (CLinkTableView *)table;
    for (int base = 0; base < 3 * 0x990; base += 0x990) {
        int k = 0;
        while (t->link[base + k].id != index)
            k++;
        if (t->link[base + k + 1].id != index) {
            do {
                t->link[base + k] = t->link[base + k + 1];
                k++;
            } while (t->link[base + k + 1].id != index);
        }
        for (; k < t->linkCount - 2; k++)
            t->link[base + k] = t->link[base + k + 2];
    }
    t->linkCount -= 2;
    for (int base = 0; base < 3 * 0x990; base += 0x990) {
        for (int k = 0; k < t->linkCount; k++) {
            if (t->link[base + k].id == t->slotCount)
                t->link[base + k].id = (short)index;
        }
    }
}
#endif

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

// What 0x111230 reads of a racer: the pose it copies (+0x1798), its kind (+0x1920) and slot (+0x19BC).
struct CRacerPoseView
{
    char            pad0000[0x1798];
    CMatrix       **m_pose;             // +0x1798
    char            pad179C[0x1920 - 0x179C];
    int             m_kind;             // +0x1920 0, 1, 2: which of the three object pools the car lives in
    char            pad1924[0x19BC - 0x1924];
    signed char     m_slot;             // +0x19BC
};

// FUNCTION: 0x00111230 (NONMATCHING only scheduling: the game pushes the NormaliseLook arg after the third movaps store of m_70, ours before the first; everything else identical; tried: CONV_STACK on both args (needed), local CMatrix assignment, s->obj reload after the call, store orders of model/hull/dirty/index, named look pointer)
// Binds the racer's pool object (kind 0: pool at +0x1CB80, 1: +0x26120, 2: +0x2CCA0) to its entity slot.
void CEntityTable::InitRacerSlot(CRacer *racer, int index)
{
    CONV_STACK(racer);
    CONV_STACK(index);
    CRacerPoseView *r = (CRacerPoseView *)racer;
    CVtCar *obj;
    switch (r->m_kind) {
    case 0:
        obj = (CVtCar *)((char *)this + 0x1CB80 + index * 0x4AD0);
        break;
    case 1:
        obj = (CVtCar *)((char *)this + 0x26120 + index * 0x1580);
        break;
    case 2:
        obj = (CVtCar *)((char *)this + 0x2CCA0 + index * 0x1560);
        break;
    }
    ((CPlayerCar *)obj)->SetInput((CPlayerInput *)racer);
    CEntitySlot *s = &slots[r->m_slot];
    switch (r->m_kind) {
    case 0:
        s->type = 2;
        break;
    case 1:
        s->type = 0;
        break;
    case 2:
        s->type = 1;
        break;
    }
    s->obj = (CCarObject *)obj;
    CMatrix pose;
    pose = **r->m_pose;
    *obj->m_matrix = pose;
    obj->m_70 = pose;
    NormaliseLook(&obj->m_70);
    ((CPlayerCar *)obj)->Func_11F890(0, 0);
    s->model = ((CVtCar *)s->obj)->m_matrix;
    *(char **)((char *)s + 8) = (char *)s->obj + 0x1D0;
    s->dirty = 0;
    ((char *)s)[2] = (char)index;
    InitCrashSlot(s);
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

// FUNCTION: 0x00111680
// Frees the entity slot of a traffic car: the last slot is moved into the hole and its owner re-pointed.
void RestartDriver(void *mgr, CTrafficDriver *car)
{
    CEntityTable *table = (CEntityTable *)mgr;
    int index = ((char *)car->m_16c - (char *)table - 0x70) / (int)sizeof(CEntitySlot);
    *(int *)((char *)table + 0x1CB70) -= 1;
    UnlinkSlot(table, index);
    car->m_16c = 0;
    int last = table->Count();
    if (index != last) {
        CEntitySlot *src = &table->slots[last];
        CEntitySlot *dst = &table->slots[index];
        dst->type = src->type;
        dst->dirty = src->dirty;
        ((char *)dst)[2] = ((char *)src)[2];
        dst->model = src->model;
        *(int *)((char *)dst + 8) = *(int *)((char *)src + 8);
        *(int *)((char *)dst + 0xC) = *(int *)((char *)src + 0xC);
        *(CVec4 *)&dst->x0 = *(CVec4 *)&src->x0;
        *(CVec4 *)&dst->x1 = *(CVec4 *)&src->x1;
        if (dst->type == 3) {
            ((CCrashCar *)table->slots[index].obj)->m_slot = dst;
        } else if (g_fe_5A3759 && dst->type == 4) {
            g_trafficDrivers[*((unsigned char *)table->slots[index].obj + 0x2429)].m_16c = (int)dst;
        }
    }
}

// FUNCTION: 0x00111750 (NONMATCHING body shape and the 114910 call identical but LTCG passes mgr on the stack here (ret 0xc, mgr reloaded into EBP) while the game has mgr=ESI direct (ret 8); the loop count/row land in ESI instead of EDI; tried: CanCollide call (convention right, but not inlined), CanCollide marked inline, explicit g_collideTable[Category][Category], row/col locals, non-constant mgr in the driver)
CSlotCar *__stdcall Func_111750(CRacer *racer, CCarMgr *mgr, CRacer *other, int zero)
{
    CEntityTable *table = (CEntityTable *)mgr;
    CSlotRacer *r = (CSlotRacer *)racer;
    CEntitySlot *found = 0;
    if (r->m_218 == -1)
        r->m_218 = 0;
    CEntitySlot *otherSlot = ((CSlotRacer *)other)->m_slot;
    for (int i = 0; i < table->Count(); i++) {
        if (table->slots[i].IsPlainCar() && (void *)table->slots[i].obj == (void *)racer) {
            found = &table->slots[i];
            break;
        }
    }
    if (!otherSlot->CanCollide(found))
        return 0;
    table->Func_114910(otherSlot, g_raceState.racerPool[0].progress.slot, r->m_218, 0, 1, 1);
    char *obj = (char *)otherSlot->obj;
    if ((char)zero) {
        int n = *(int *)((char *)table + 0xE6C8C);
        int idx = *(int *)(obj + 0x2424) ? n - 2 : n - 1;
        g_slotPairs[idx].m_6 = 0;
        CPairFlowCar *c = (CPairFlowCar *)g_flowCars[idx];
        if (!c->m_2428) {
            c->m_116B = 1;
            g_slotPairs[idx].m_5 = 0;
            g_slotPairs[idx].m_racer = racer;
        }
    }
    return (CSlotCar *)obj;
}

// operator* is called out of line in the game.
#pragma inline_depth(0)
// FUNCTION: 0x00113890 (NONMATCHING the game loads the two hull pointers (+8) after objA+0x70 is formed and keeps objA in a stack slot, we load them first; tried: hull locals before/after, pair slot locals, direct call args, CMatrix copy via assignment (calls operator=) vs __m128 row copies)
void __stdcall HandleCrashedPair(void *world, CCollisionPair *pair)
{
    CCarObject *objA = pair->a->obj;
    int hullA = *(int *)((char *)pair->a + 8);
    void *hullB = *(void **)((char *)pair->b + 8);
    CMatrix tmp = pair->b->model->operator*(*(const CMatrix *)((char *)objA + 0x70));
    CMatrix prod;
    for (int i = 0; i < 4; i++)
        *(__m128 *)&prod.row[i] = *(__m128 *)&tmp.row[i];
    if (Func_1084E0(&prod, hullA, hullB, 0, 0, 0)) {
        char type = pair->a->type;
        if (type == 2 || type == 0 || type == 1)
            ScoreTakedownEvent(&objA->racer->progress);
        if (Func_114730(world, pair->b)) {
            if (pair->a->type < 8)
                Func_113960(world, pair);
        }
    }
}
#pragma inline_depth()

// What 0x114610 reads of an entity slot's car object: the flag at +0x20E, the section at +0x216 and the
// flag byte at +0x1353 (bit 2 set while the car is wrecked or being towed; placeholder meaning).
struct CSlotCarFlags
{
    char        pad000[0x20E];
    char        m_20E;                  // +0x20E
    char        pad20F[0x216 - 0x20F];
    signed char m_216;                  // +0x216 -1 = none
    char        pad217[0x1353 - 0x217];
    char        m_1353;                 // +0x1353
};

// FUNCTION: 0x00114610
// Whether two entity slots may interact: false for two crashed cars or two kind-5 slots, for two cars with
// +0x20E set, when either plain car has bit 2 of +0x1353, for a 5/3 pair, or when a car has no section.
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b)
{
    if (a->type == 3 && b->type == a->type)
        return false;
    if (a->type == 5 && b->type == a->type)
        return false;
    if (a->IsCar() && ((CSlotCarFlags *)a->obj)->m_20E == 1 && b->IsCar() && ((CSlotCarFlags *)b->obj)->m_20E == 1)
        return false;
    if (a->IsPlainCar() && (((CSlotCarFlags *)a->obj)->m_1353 & 4))
        return false;
    if (b->IsPlainCar() && (((CSlotCarFlags *)b->obj)->m_1353 & 4))
        return false;
    if (a->type == 5 && b->type == 3)
        return false;
    if (b->type == 5 && a->type == 3)
        return false;
    if (a->IsCar() && ((CSlotCarFlags *)a->obj)->m_216 == -1)
        return false;
    if (b->IsCar() && ((CSlotCarFlags *)b->obj)->m_216 == -1)
        return false;
    return true;
}

// FUNCTION: 0x00114e60
void BuildNearLists(CProximityTable *table)
{
    int racers = g_raceState.numRacers;
    for (int i = 0; i < racers; i++) {
        table->count[i] = 0;
        for (int j = 0; j < table->objectCount; j++) {
            CVec4 diff = Vec4Sub(table->slots[i].model->row[3], table->objects[j]->model->row[3]);
            float d = LengthSq(diff);
            if (d < 256.0f && table->count[i] < 16) {
                ((unsigned char *)table->list)[i * 16 + table->count[i]] = (unsigned char)j;
                table->count[i]++;
            }
        }
    }
}
