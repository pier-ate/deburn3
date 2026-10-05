// Front-end widgets / presentation (config/tu_split.csv tu 310, 0xD0860-0xD2C40: headers
// H1 H2 H3 H5 H4 H6 H7). A text-box / list widget (g_widgetMgr+0x68F0, C_vt_003AB538) and the
// string formatters its screen uses.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include <stdio.h>
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "core/textbank.h"
#include "game/savegame.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "game/raceobj.h"                // g_race.input
#include "core/conv.h"

// Per-TU constants (their own .bss copies with dynamic initialisers; 0x571098, 0x571118).
static float kBarEdge  = 640.0f;
static float kBarSlide = 6.0f * 40.0f + 4.0f;

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

extern bool  g_fe_55490A;               // 0x0055490A
extern float g_fe_407C58;               // 0x00407C58 (513.0)
extern float g_fe_571074;               // 0x00571074 (g_fe_407C58 - 32.0, XCU init 0x2AC250)
extern int   g_fe_5710B0;               // 0x005710B0
extern float g_fe_5710B8;               // 0x005710B8 (XCU init 0x2AC270)

// A UTF-16 argument for WStrFormat: either a caller's string or a decimal number (0xD2B90, 0xD2A90).
struct SWStrArg
{
    UTF16        buf[30];
    const UTF16 *text;

    explicit SWStrArg(unsigned value)
    {
        char tmp[0x20];
        text = 0;
        sprintf(tmp, "%u", value);
        Utf8ToUnicode(tmp, buf, 30);
    }
    const UTF16 *Get() { return text ? text : buf; }
};

// One entry of the widget's item table (+0x10, 8 bytes each).
struct SMenuItem
{
    const unsigned short *text;
    bool                  highlighted;
};

// FUNCTION: 0x000d0860 ?Func_D0860@C_vt_003AB538@@ (NONMATCHING the game takes only the text id in EDX with all four other arguments on the stack (and a dead push ecx); we put two of them in EAX/ECX; tried: text id first/second/third/fourth/last, CONV_STACK on a/b/c, two leading dummy params, aligned frame in the driver)
void C_vt_003AB538::Func_D0860(int textId, int a, int b, bool flag, int c)
{
    Func_D0890(flag, a, g_textBank->strings[textId], b, c);
}

// FUNCTION: 0x000d1830
void C_vt_003AB538::Func_D1830(bool flag, int index, float x)
{
    float y = Raw<CVec2 *>(0x88)->y + Raw<float>(0xF4) + 15.0f;
    y += (float)index * 32.0f;
    int style = (flag != 0);
    if (Raw<bool>(0x6C) && Raw<SMenuItem>(0x10 + index * 8).highlighted)
        style = 2;
    float height;
    if (flag) {
        Raw<float>(0x64) = 0.0f;
        height = 40.0f;
    } else {
        height = 30.0f;
    }
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(g_font, &anchor, &pivot, &(&g_feFade.colour)[style],
                       Raw<SMenuItem>(0x10 + index * 8).text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000d1930
void C_vt_003AB538::Func_D1930(float t)
{
    CFeSpriteDef *sel = Raw<CFeSpriteDef *>(0x38 + Raw<unsigned short>(0x0C) * 4);
    float x = ((sel->size.x + kBarSlide) - kBarEdge) * t + kBarEdge;
    CVec2 pivot(0.0f, 0.5f);
    float y = Raw<CVec2 *>(0x88)->y + Raw<float>(0xF4) + 15.0f;
    y += (float)Raw<unsigned short>(0x0C) * 32.0f;
    CVec2 anchor(0.0f, y);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x4C))->SetupBar(&anchor, &pivot,
        ((kBarEdge - x) + kBarSlide * 0.5f) * 0.5f, x, (const CVec4 *)g_feCameraTarget, kBarEdge);
}

// FUNCTION: 0x000d1e10 (NONMATCHING convention, frame and every call match; only instruction order differs in the float tails: game loads 2.0 before the sprite pointer and keeps f in XMM1 across the shared rows tail of cases 6/default (cvtsi2ss after the mulss in case 6), ours loads ecx first and orders cvtsi2ss first; tried: operand swap in case 6, goto-shared tail (worse), sprite-first locals)
CVec2 C_vt_003AB538::Func_D1E10(const unsigned short *text, int n)
{
    CONV_STACK(n);
    CVec2 result;
    result.x = g_fe_407C58;
    float y;
    switch (Raw<char>(0x90)) {
    case 0: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x8C);
        spr->SetupTextBox(g_fe_571074, &pos, &pivot, (const CFeFade *)&colour, text, &Raw<char>(0x70), 3, 0);
        y = g_fe_5710B8 * 2.0f + Raw<CFeSpriteDef *>(0x8C)->size.y;
        Raw<float>(0xF4) = y;
        break;
    }
    case 5: {
        y = g_fe_5710B8;
        Raw<float>(0xF4) = y;
        float k = (float)(n - 1);
        y += 40.0f;
        y += k * 30.0f;
        y += k * 2.0f;
        break;
    }
    case 6: {
        float f = g_fe_5710B8 * 2.0f + (float)(g_fe_5710B0 * 5);
        float k = (float)(n - 1);
        y = g_fe_5710B8 + 40.0f;
        y += k * 30.0f;
        y += k * 2.0f;
        y += f;
        Raw<float>(0xF4) = f;
        break;
    }
    default: {
        CVec4 colour;
        colour.x = 0.0f; colour.y = 0.0f; colour.z = 0.0f; colour.w = 0.0f;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x8C);
        spr->SetupTextBox(g_fe_571074, &pos, &pivot, (const CFeFade *)&colour, text, &Raw<char>(0x70), 3, 0);
        float f = g_fe_5710B8 * 2.0f + Raw<CFeSpriteDef *>(0x8C)->size.y;
        float k = (float)(n - 1);
        y = g_fe_5710B8 + 40.0f;
        y += k * 30.0f;
        y += k * 2.0f;
        y += f;
        Raw<float>(0xF4) = f;
        break;
    }
    }
    result.y = y + 1.0f;
    return result;
}

// FUNCTION: 0x000d29c0 ?NewestSaveSlot@@ (NONMATCHING the game spills the slot 1/2 empty flags and slot 2 timestamp to the stack and tests slot 0 first; ours reads all three first and orders blocks differently; tried: bool locals, arrays, struct array, Ghidra shape, three find-newest loops)
// Which of the three save slots holds the newest profile (0 when none is in use): flags are
// "slot empty", the timestamps break ties towards the lower slot.
int NewestSaveSlot()
{
    bool     empty[kNumSaveSlots];
    unsigned stamp[kNumSaveSlots];
    for (int i = 0; i < kNumSaveSlots; i++) {
        empty[i] = g_saveGame.m_slots[i].profile.empty != 0;
        stamp[i] = g_saveGame.m_slots[i].profile.timestamp;
    }
    if (!empty[0]) {
        if (empty[1]) {
            if (empty[2])
                return 0;
        } else if (empty[2] || stamp[2] <= stamp[1]) {
            return stamp[0] < stamp[1];
        }
        return stamp[0] < stamp[2] ? 2 : 0;
    }
    if (empty[1])
        return empty[2] ? 0 : 2;
    if (empty[2])
        return 1;
    return stamp[2] > stamp[1] ? 2 : 1;
}

// FUNCTION: 0x000d2a90 ?FormatThreeNumbers@@
void FormatThreeNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b,
                        const unsigned *c)
{
    SWStrArg sa(*a);
    SWStrArg sb(*b);
    SWStrArg sc(*c);
    WStrFormat(dst, fmt, sa.Get(), sb.Get(), sc.Get(), 0);
}

// FUNCTION: 0x000d2b90 ?FormatTwoNumbers@@
void FormatTwoNumbers(const unsigned *a, UTF16 *dst, const UTF16 *fmt, const unsigned *b)
{
    SWStrArg sa(*a);
    SWStrArg sb(*b);
    WStrFormat(dst, fmt, sa.Get(), sb.Get(), 0, 0);
}

// FUNCTION: 0x000d1440 ?Release@C_vt_003AB538@@UAEXXZ (NONMATCHING only the push edi placement: the game pushes edi at entry, ours shrink-wraps it into the first inlined free block; every instruction otherwise matches; tried: unrolled blocks with layer+1, loop (rolled, worse))
// Slot 1: gives the box's sprites back to the layer heaps. The three pointer fields at +0x88/+0x8C/+0x4C
// go through the out-of-line FeFree; the item sprites (+0x38..+0x48) are freed by its inlined copy.
void C_vt_003AB538::Release()
{
    m_active = false;
    g_feTexDict.Free(Raw<void *>(0x88), m_layer);
    if (Raw<char>(0x90) != 5)
        g_feTexDict.Free(Raw<void *>(0x8C), m_layer + 1);
    if (Raw<void *>(0x4C)) {
        g_feTexDict.Free(Raw<void *>(0x4C), m_layer + 1);
        Raw<void *>(0x4C) = 0;
    }
    if (Raw<void *>(0x38)) {
        g_feTexDict.FreeInline(Raw<void *>(0x38), m_layer + 1);
        Raw<void *>(0x38) = 0;
    }
    if (Raw<void *>(0x3C)) {
        g_feTexDict.FreeInline(Raw<void *>(0x3C), m_layer + 1);
        Raw<void *>(0x3C) = 0;
    }
    if (Raw<void *>(0x40)) {
        g_feTexDict.FreeInline(Raw<void *>(0x40), m_layer + 1);
        Raw<void *>(0x40) = 0;
    }
    if (Raw<void *>(0x44)) {
        g_feTexDict.FreeInline(Raw<void *>(0x44), m_layer + 1);
        Raw<void *>(0x44) = 0;
    }
    if (Raw<void *>(0x48)) {
        g_feTexDict.FreeInline(Raw<void *>(0x48), m_layer + 1);
        Raw<void *>(0x48) = 0;
    }
    if (g_fe_55490A)
        g_widgetMgr.m_w49D0.Func_ED140();
    Raw<void *>(0x88) = 0;
    Raw<void *>(0x8C) = 0;
}

// FUNCTION: 0x000d1660
// The list widget's input step (this=EDI; player and accept on the stack, ret 8): up/down move the
// cursor, back returns 12, accept/select returns the action code of the highlighted entry for the
// widget's mode (0..11), 13 = nothing happened.
int C_vt_003AB538::Func_D1660(int a, bool b)
{
    char player = (char)a;
    if (!m_active || !Raw<char>(0x90))
        return 13;
    unsigned short &cur = Raw<unsigned short>(0xC);
    if (g_race.input.MenuUp(player) && cur != 0) {
        cur = cur - 1;
    } else if (g_race.input.MenuDown(player) && cur + 1 < Raw<unsigned short>(0xE)) {
        cur = cur + 1;
    } else {
        if (g_race.input.MenuBack(player))
            return 12;
        bool ok;
        if (!b)
            ok = g_race.input.MenuSelect(player);
        else
            ok = g_race.input.MenuAccept(player);
        if (!ok)
            return 13;
        int idx = cur;
        switch (Raw<signed char>(0x90)) {
        case 1:
            switch (idx) {
            case 0: return 0;
            case 1: return 1;
            }
            break;
        case 2:
            if (idx == 0)
                return 2;
            break;
        case 3:
            switch (idx) {
            case 0: return 2;
            case 1: return 3;
            }
            break;
        case 4:
            switch (idx) {
            case 0: return 4;
            case 1: return 5;
            }
            break;
        case 5:
            switch (idx) {
            case 0: return 4;
            case 1: return 6;
            case 2: return 7;
            case 3: return 8;
            }
            break;
        case 6:
            if (Raw<bool>(0x14 + idx * 8))
                break;
            switch (idx) {
            case 0: return 9;
            case 1: return 10;
            case 2: return 11;
            }
            break;
        }
        return 13;
    }
    if (Raw<signed char>(0x90) == 6)
        Func_D2020(cur);
    return 13;
}
