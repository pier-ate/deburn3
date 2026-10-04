// Front-end widget C_vt_003AB518 (config/tu_split.csv, 0xC3370-0xC4170, g_widgetMgr+0x7580): a
// pool of 32 cached sprites (+0x0C), the current one (+0x8C), the root node (+0x90) and an
// animated value (+0xA4 moving towards +0xA8). (p7_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/maths.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"

// The layout of m_data (the object starts at +0x0C).
struct C518Data
{
    CFeSpriteDef *sprites[32];          // +0x0C
    CFeSpriteDef *current;              // +0x8C
    CFeNode      *root;                 // +0x90
    int           m_94;
    unsigned int  counter;              // +0x98
    int           m_9C;
    float         m_A0;                 // +0xA0
    float         value;                // +0xA4
    float         target;               // +0xA8
    int           state;                // +0xAC
};

static __forceinline void FeListFree(CFeBlockList *list, CFeBlock *block)
{
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

extern float g_fe_570418;               // 0x00570418

// FUNCTION: 0x000c3550 (NONMATCHING the final `value += step` is addss xmm0,[mem] in the game, mine reloads into xmm1 then adds; tried: operand order, local step, += form, early return; esc11: also tried step local + +=, value + step, Abs into a local, dt as float&)
void C_vt_003AB518::Slot0(int arg)
{
    C518Data &d = *(C518Data *)m_data;
    float dt = *(float *)&arg;
    Func_C36F0(arg);
    if (d.value != d.target) {
        union { float f; unsigned int u; } s;
        s.f = d.target - d.value;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        dt = s.f * dt;
        if (Abs(dt) > Abs(d.target - d.value))
            d.value = d.target;
        else
            d.value = dt + d.value;
    }
}

// FUNCTION: 0x000c3620 (NONMATCHING two register choices in the inlined root-block unlink (ecx reused for heap->freeList, mine edx then ecx); tried: loop forms, helper inline, heap local, reordered block/list)
void C_vt_003AB518::Release()
{
    C518Data &d = *(C518Data *)m_data;
    m_active = false;
    CFeSpriteDef **p = d.sprites;
    int n = 32;
    do {
        if (*p) {
            g_feTexDict.FreeInline(*p, m_layer);
            *p = 0;
        }
        p++;
    } while (--n);
    CFeNode *&rootRef = *(CFeNode **)((char *)this + 0x90);
    CFeNode *root = rootRef;
    root->FreeChildren();
    FeListFree(&root->parent->kids, (CFeBlock *)root - 1);
    rootRef = 0;
}

// FUNCTION: 0x000c3c70
bool C_vt_003AB518::IsDone()
{
    C518Data &d = *(C518Data *)m_data;
    return d.state == 3 && d.m_A0 == 0.0f;
}

// FUNCTION: 0x000c3ca0
void C_vt_003AB518::NextSprite()
{
    C518Data &d = *(C518Data *)m_data;
    int tex = g_feTextureId;
    int slot = (int)d.counter % 32;
    d.counter++;
    if (!d.sprites[slot])
        d.sprites[slot] = g_feTexDict.Alloc(m_layer, tex);
    d.current = d.sprites[slot];
}

// FUNCTION: 0x000c40c0
// Centres two nodes' x around half the screen width (a static computed on first use): a is placed
// to end 16 before it, b 16 after.
void FeCentreNodes(CFeNode *a, CFeNode *b)
{
    static float half = g_fe_570418 * 0.5f;
    CVec2 pa(half - 16.0f - a->size.x, a->pos.y);
    a->pos = pa;
    CVec2 pb(half + 16.0f, b->pos.y);
    b->pos = pb;
}
