// Front-end load screen / menu-selection TU (config/tu_split.csv tu 119, 0x60570-0x63B80).
// Placeholder names.
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"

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

// FUNCTION: 0x00062830 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 0: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 4 instead of the list.
int NextList0(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 4 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list0[0];
    int n = req->m_n0;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list0[i] > cur)
                return req->m_list0[i];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}

// FUNCTION: 0x00062880 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 1: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 20 instead of the list.
int NextList1(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 20 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list1[0];
    int n = req->m_n1;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list1[i] == cur)
                return req->m_list1[i+1];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}

// FUNCTION: 0x000628d0 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 2: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList2(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 10 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list2[0];
    int n = req->m_n2;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list2[i] == cur)
                return req->m_list2[i+1];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}

// FUNCTION: 0x00062920 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 3: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList3(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 10 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list3[0];
    int n = req->m_n2;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list3[i] == cur)
                return req->m_list3[i+1];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}

// FUNCTION: 0x00062970 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 6: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 3 instead of the list.
int NextList6(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 3 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list6[0];
    int n = req->m_n5;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list6[i] == cur)
                return req->m_list6[i+1];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}

// FUNCTION: 0x000629c0 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 4: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList4(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 10 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list4[0];
    int n = req->m_n3;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list4[i] == cur)
                return req->m_list4[i+1];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}

// FUNCTION: 0x00062a10 (NONMATCHING only the plain-case jl targets the final ret instead of the ret right after its `or eax,-1`; tried: for/do-while loops, Ghidra shape, early return n<=0, ternary, forceinline step helper)
// Menu list 5: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 5 instead of the list.
int NextList5(CFrontEndRequest *req, bool plain, int cur)
{
    if (plain)
        return cur + 1 < 5 ? cur + 1 : -1;
    if (cur == -1)
        return req->m_list5[0];
    int n = req->m_n4;
    int i = 0;
    if (n > 0) {
        do {
            if (req->m_list5[i] == cur)
                return req->m_list5[i+1];
            i++;
        } while (i < n);
        return -1;
    }
    return -1;
}
