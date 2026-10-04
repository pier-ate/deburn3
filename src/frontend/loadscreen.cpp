// Front-end load screen / menu-selection TU (config/tu_split.csv tu 119, 0x60570-0x63B80).
// Placeholder names.
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include <string.h>

// FUNCTION: 0x00061e00 (NONMATCHING instruction scheduling only: orig stores m_dirty between the arg pushes and loads g_profile after it; tried: local profile before/after the store, direct g_profile reads, stdcall + CONV_STACK)
// Applies a pending profile change (this = the request block in EBX).
void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int a, int b)
{
    CONV_STACK(a);
    if (req->m_dirty) {
        SProfileRecord *profile = g_profile;
        req->m_dirty = false;
        ProfileAdd(delta, profile, a, b);
        ApplyProfile(profile);
        RefreshMenuLists(req);
    }
}

// FUNCTION: 0x00062b00
// Expands `fmt` with the text behind *text (an empty string when null) into dst.
void FormatWithText(const UTF16 *const *text, const UTF16 *fmt, UTF16 *dst)
{
    CONV_STACK(dst);
    struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
    t.empty[0] = 0;
    t.str = *text;
    WStrFormat(dst, fmt, t.str ? t.str : t.empty, 0, 0, 0);
}

// FUNCTION: 0x00062d60
void LoadFeSlotTextures(SCarSlotTextures *slots)
{
    for (int i = 0; i < kNumFeSlotTextures; i++)
        slots->m_fe[i] = g_feTextures->Find(g_feSlotTexNames[i]);
}

// FUNCTION: 0x00062da0
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots)
{
    for (int i = 0; i < kNumHudSlotTextures; i++)
        slots->m_hud[i] = g_hudTextures->Find(g_hudSlotTexNames[i]);
}

// FUNCTION: 0x00062830
// Menu list 0: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 4 instead of the list.
int NextList0(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 4)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list0[0];
        for (int i = 0; i < req->m_n0; i++)
            if (req->m_list0[i] > cur)
                return req->m_list0[i];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062880
// Menu list 1: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 20 instead of the list.
int NextList1(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 20)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list1[0];
        for (int i = 0; i < req->m_n1; i++)
            if (req->m_list1[i] == cur)
                return req->m_list1[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x000628d0
// Menu list 2: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList2(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list2[0];
        for (int i = 0; i < req->m_n2; i++)
            if (req->m_list2[i] == cur)
                return req->m_list2[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062920
// Menu list 3: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList3(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list3[0];
        for (int i = 0; i < req->m_n2; i++)
            if (req->m_list3[i] == cur)
                return req->m_list3[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062970
// Menu list 6: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 3 instead of the list.
int NextList6(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 3)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list6[0];
        for (int i = 0; i < req->m_n5; i++)
            if (req->m_list6[i] == cur)
                return req->m_list6[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x000629c0
// Menu list 4: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList4(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list4[0];
        for (int i = 0; i < req->m_n3; i++)
            if (req->m_list4[i] == cur)
                return req->m_list4[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062a10
// Menu list 5: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 5 instead of the list.
int NextList5(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain) {
        if (cur + 1 < 5)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list5[0];
        for (int i = 0; i < req->m_n4; i++)
            if (req->m_list5[i] == cur)
                return req->m_list5[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00063670 ?Reset@CFeFade@@
// Resets the front-end object at 0x557880 (this=EAX): releases the current screen and every
// active widget, then clears the transient string pool at +0x1F8 (CFeStringPool, m_next at +0x1800).
void CFeFade::Reset()
{
    char *self = (char *)this;
    CFeWidget *screen = *(CFeWidget **)(self + 0x1F0);
    *(int *)(self + 0x1E4) = 6;
    screen->Release();
    CFeWidget *w = *(CFeWidget **)(self + 0x1D8);
    *(CFeWidget **)(self + 0x1F0) = 0;
    for (; w; w = w->m_next) {
        if (w->m_active)
            w->Release();
    }
    CFeStringPool *pool = (CFeStringPool *)(self + 0x1F8);
    pool->m_next = pool->m_buf;
    memset(pool->m_buf, 0, sizeof(pool->m_buf));
}

// FUNCTION: 0x00061570
// The racer-info block (racer+0x1984) of the racer with the smallest timer (racer+0x16DC) among
// those with a non-null +0x16D8 and the flag at +0x1772; racer 0's when none qualifies.
void *FindLoadScreenRacerInfo()
{
    char *found = (char *)g_raceState.racers[0];
    float best = 3.4028235e+38f;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *r = (char *)g_raceState.racers[i];
        if (*(int *)(r + 0x16D8) != 0 && *(bool *)(r + 0x1772) && best > *(float *)(r + 0x16DC)) {
            best = *(float *)(r + 0x16DC);
            found = r;
        }
    }
    return found + 0x1984;
}

// FUNCTION: 0x00060ee0
// Fixed layout values, and (when flagged) the mode pair chosen by the mode at g_raceState+0x1794.
void Func_60EE0(CLoadScreenBlock *block)
{
    block->m_D4 = true;
    block->m_1C = 0x10;
    block->m_20 = 0x200;
    block->m_14 = 0x9B4;
    if (block->m_D0) {
        switch (*(int *)((char *)&g_raceState + 0x1794)) {
        case 0:
            block->m_0C = 3;
            block->m_C4 = 2;
            break;
        case 1:
            block->m_0C = 2;
            block->m_C4 = 1;
            break;
        case 2:
            block->m_0C = 1;
            block->m_C4 = 0;
            break;
        default:
            block->m_0C = 4;
            break;
        }
    }
}
