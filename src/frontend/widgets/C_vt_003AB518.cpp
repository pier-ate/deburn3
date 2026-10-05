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
    float         m_9C;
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
extern float g_fe_570410;               // 0x00570410
extern float g_fe_570414;               // 0x00570414
extern float g_fe_406EC0;               // 0x00406EC0
extern float g_fe_406EC4;               // 0x00406EC4

// 0x3EB150: {id, style} per entry; 0x396384 / 0x3963B4: per-kind height and bank, indexed by style & 0xFF.
struct SC518Entry { unsigned short id, style; };
extern SC518Entry g_c518Table[];        // 0x003EB150
extern float g_c518Heights[];           // 0x00396384

void FeCentreNodes(CFeNode *a, CFeNode *b);

// 0x1C1530 CFeNode::AddChild inlined into the widget.
static __forceinline CFeNode *FeAddChildInline(CFeNode *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CFeNode *n = (CFeNode *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// FUNCTION: 0x000c3370 (NONMATCHING harness: the game keeps this=ECX, flag=AL in an entry-aligned EBP frame; ours re-homes this on the stack and realigns (`and esp`) because no driver caller reaches it aligned; body not compared; tried: ALIGN_PROVIDER in HarnessEntry, in a noinline helper)
// Resets the widget (state 3 when `flag`), clears its sprite cache and builds the root node: the
// viewport rectangle (0x406EC0 .. 0x570410), registered as the widget layer's root.
bool C_vt_003AB518::Func_C3370(bool flag)
{
    C518Data &d = *(C518Data *)m_data;
    m_active = true;
    m_0B = false;
    CFeNode *root = (CFeNode *)g_feTextureId;
    d.m_A0 = -1.0f;
    d.m_9C = 0.0f;
    d.m_94 = 0;
    d.counter = 0;
    d.current = 0;
    d.state = 0;
    d.value = 70.0f;
    d.target = 70.0f;
    if (flag)
        d.m_94 = 3;
    for (int i = 0; i < 32; i++)
        d.sprites[i] = 0;
    d.root = FeAddChildInline(root);
    d.root->pos = CVec2(0.0f, 0.0f);
    d.root->size = CVec2(1.0f, 1.0f);
    d.root->pos = CVec2(g_fe_406EC0, g_fe_406EC4);
    d.root->size = CVec2(g_fe_570410 - g_fe_406EC0, g_fe_570414 - g_fe_406EC4);
    g_feHeapLayers[m_layer].m_0C = (int)d.root;
    return true;
}

// FUNCTION: 0x000c3550
void C_vt_003AB518::Slot0(int arg)
{
    float dt = *(float *)& arg;
    Func_C36F0(arg);
    if ((*(C518Data *)m_data).value != (*(C518Data *)m_data).target) {
        union { float f; unsigned int u; } s;
        s.f = (*(C518Data *)m_data).target - (*(C518Data *)m_data).value;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        dt = s.f * dt;
        if (Abs(dt) > Abs((*(C518Data *)m_data).target - (*(C518Data *)m_data).value))
            (*(C518Data *)m_data).value = (*(C518Data *)m_data).target;
        else
            (*(C518Data *)m_data).value = dt + (*(C518Data *)m_data).value;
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

// FUNCTION: 0x000c3d00 (NONMATCHING the game loads the table words with `xor esi,esi; mov si,[..]` and takes the callee 0xC3E90 with this=EBX; ours movzx and this in ESI (stand-in convention for 0xC3E90 not reproduced); tried: unsigned int/unsigned short style, two-use stand-in this)
// Works out the animated value's target from the current entry of the text table: moves its nodes,
// the pixel height it needs (per kind, plus extras for some styles) and the rate to get there.
void __stdcall Func_C3D00(C_vt_003AB518 *w)
{
    C518Data &d = *(C518Data *)((char *)w + 0xC);
    int i = d.m_94;
    if (i == -1)
        return;
    unsigned short style = g_c518Table[i].style;
    CFeNode *a = w->Func_C3E90(style, g_c518Table[i].id);
    float h = g_c518Heights[style & 0xFF] * 0.9f;
    i = d.m_94;
    if (i != -1) {
        if (style & 0x8000)
            d.target = 90.0f;
        else if (style & 0x1000)
            d.target = 70.0f;
        if (style & 0x400) {
            unsigned int s2 = g_c518Table[i].style;
            CFeNode *b = w->Func_C3E90(s2, g_c518Table[i].id);
            FeCentreNodes(a, b);
        }
        i = d.m_94;
        if (i != -1) {
            unsigned int s3 = g_c518Table[i].style;
            int kind = s3 & 0xFF;
            if (kind == 2)
                h += 60.0f;
            else if (kind == 1)
                h += 20.0f;
            else if (kind == 3)
                h += 120.0f;
            else if (kind == 7)
                h += 10.0f;
            else if (kind == 5)
                h += 16.0f;
            if (s3 & 0x100)
                h += 320.0f;
        }
    }
    if (style & 0x200)
        h += 320.0f;
    if (style & 0x2000)
        h = g_c518Heights[style & 0xFF] * 0.9f + h;
    d.m_9C = h / d.value;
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
