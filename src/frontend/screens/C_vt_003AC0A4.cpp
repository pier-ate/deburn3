// Front-end screen C_vt_003AC0A4 (g_screenMgr+0xD90) (config/tu_split.csv tu 185, 0x72CC0-0x73AE0,
// .CRT$XCU segment 178: headers H1 H2 H3 H5 H4 H6). Not yet decompiled: 0x72CC0, 0x73060, 0x732E0,
// 0x73490 and the rest. A results screen that queues rows (kind/argument/value triples) and plays
// them out through the tally widget g_widgetMgr+0x6468.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "gamemodes/modec.h"

// Where the private m_data of C_vt_003AC0A4 keeps its fields.
// MERGE ITEM: replace C_vt_003AC0A4::m_data[0x178] with these members.
// The queue length and the playout index sit at +0x174/+0x175, and the split-screen flag at +0x178.
struct CRowQueue
{
    char pad000[0x160];
    int  pos[2];                        // +0x160
    int  limit[2];                      // +0x168 (the pair is indexed 0/1 with pos)
    char pad170[4];
    unsigned char count;                // +0x174 rows queued
    unsigned char next;                 // +0x175 next row to start
    char pad176[2];
    bool splitScreen;                   // +0x178
};

static inline int *Kind(void *s)  { return (int *)((char *)s + 0x04); }
static inline int *Arg(void *s)   { return (int *)((char *)s + 0x78); }
static inline int *Value(void *s) { return (int *)((char *)s + 0xEC); }
static inline CRowQueue *Q(void *s) { return (CRowQueue *)s; }

// 0xB5D80 (not decompiled): starts a tally row; type=EAX, arg=ECX, tally=EDX, extra on the stack (ret 4).
void __stdcall TallyStartRow(int type, int arg, C_vt_003AB488 *tally, int extra);

// FUNCTION: 0x00072f50
void C_vt_003AC0A4::Slot2()
{
    CRowQueue *q = Q(this);
    float rate = g_audio4AE1FC;
    int rows = (q->splitScreen != 0) + 1;
    for (int i = 0; i < rows; i++) {
        int cur = q->pos[i];
        int limit = q->limit[i];
        int n = (int)((float)(limit - cur) / (0.25f / rate));
        if (n > 0) {
            q->pos[i] = cur + n;
            if (q->pos[i] > limit)
                q->pos[i] = limit;
            g_widgetMgr.m_w0D08.Func_CA700(q->pos[i], i == 1);
        }
    }
}

// FUNCTION: 0x00072fe0
bool C_vt_003AC0A4::Func_72FE0()
{
    CRowQueue *q = Q(this);
    if (q->count) {
        float t = *(float *)((char *)&g_widgetMgr.m_w6468 + 0xD8) + *(float *)((char *)&g_widgetMgr.m_w6468 + 0xD4);
        if (g_audioTime > t) {
            unsigned char i = q->next;
            if (i >= q->count) {
                g_widgetMgr.m_w6468.ResetTally();
                g_widgetMgr.m_w6468.Release();
                return true;
            }
            TallyStartRow(Kind(this)[i], Arg(this)[i], &g_widgetMgr.m_w6468, Value(this)[i]);
            q->next++;
        }
        return false;
    }
    return true;
}

// FUNCTION: 0x00073950
void C_vt_003AC0A4::Func_73950()
{
    CRowQueue *q = Q(this);
    switch (*(int *)((char *)&g_raceState + 0x1794)) {
    case 0:
        Kind(this)[q->count] = 0x11;
        Arg(this)[q->count] = 0xB;
        break;
    case 1:
        Kind(this)[q->count] = 0x11;
        Arg(this)[q->count] = 0xC;
        break;
    case 2:
        Kind(this)[q->count] = 0x11;
        Arg(this)[q->count] = 0xD;
        break;
    case 4:
        return;
    }
    Value(this)[q->count] = 0;
    q->count++;
}

// FUNCTION: 0x000739f0 (NONMATCHING the 8/9/0xA choice keeps V in ESI instead of reusing ECX after the cmp; tried: if/else chains, nested ternary, default-first, !(a>b), a<b, a<=b orderings)
void C_vt_003AC0A4::Func_739F0(bool flag)
{
    CRowQueue *q = Q(this);
    if (flag) {
        Kind(this)[q->count] = 0xE;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Kind(this)[q->count] = 0xF;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
        Kind(this)[q->count] = 0x10;
        Arg(this)[q->count] = 0;
        Value(this)[q->count] = 0;
        q->count++;
    }
    int mine = g_73B938;
    int other = *(int *)((char *)&g_raceState + 0x3F94);
    Kind(this)[q->count] = 0x12;
    int v = 8;
    if (mine == other)
        v = 0xA;
    else if (!(mine > other))
        v = 9;
    Arg(this)[q->count] = v;
    Value(this)[q->count] = v;
    q->count++;
}