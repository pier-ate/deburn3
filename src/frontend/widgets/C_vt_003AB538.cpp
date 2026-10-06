// Front-end widgets / presentation (config/tu_split.csv tu 310, 0xD0860-0xD2C40: headers
// H1 H2 H3 H5 H4 H6 H7). A text-box / list widget (g_widgetMgr+0x68F0, C_vt_003AB538) and the
// string formatters its screen uses.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include <stdio.h>
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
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
#include "gamemodes/savestate.h"      // g_saveDevice
#include "score/scoremessage.h"          // FormatInt

// Per-TU constants (their own .bss copies with dynamic initialisers; 0x571098, 0x571118).
static float kBarEdge  = 640.0f;
static float kBarSlide = 0.6f * 40.0f + 4.0f;     // 28.0 at runtime (the original's .data at _main; mvploop8: was 6.0f * 40.0f + 4.0f = 244, the selection bar sat at the panel edges)

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0
int  NewestSaveSlot();                  // 0x000D29C0

extern bool  g_fe_55490A;               // 0x0055490A
extern float g_fe_407C58;               // 0x00407C58 (513.0)
extern float g_fe_571074;               // 0x00571074 (g_fe_407C58 - 32.0, XCU init 0x2AC250)
extern int   g_saveSpaceNeeded;         // 0x0044CB14 (profile block)
extern int   g_fe_5710B0;               // 0x005710B0
extern float g_fe_5710B8;               // 0x005710B8 (XCU init 0x2AC270)
extern CVec2 g_feScreenCentre;          // 0x00407C68 (320, 240)
extern unsigned short *g_feTextHeap;    // 0x00559278 screen text bump allocator (64 bytes per text)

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
    bool                  m_05;
};

// FUNCTION: 0x000d0860 ?Func_D0860@C_vt_003AB538@@ (NONMATCHING the game takes only the text id in EDX with all four other arguments on the stack (and a dead push ecx); we put two of them in EAX/ECX; tried: text id first/second/third/fourth/last, CONV_STACK on a/b/c, two leading dummy params, aligned frame in the driver)
void C_vt_003AB538::Func_D0860(int textId, int a, int b, bool flag, int c)
{
    Func_D0890(flag, a, g_textBank->strings[textId], b, c);
}

#ifdef B3_MVP   // MVP draft: the harness has no stand-ins for its callees
// FUNCTION: 0x000d0890 (NONMATCHING MVP draft from the disassembly (mvploop8): the item-sprite set-up of the loop is
// the game's inlined copy of Func_D1830(false, i, 320) and the selection bar its inlined Func_D1930(0); called out of
// line here)
// Lays out the message box: mode (+0x90) 0 = text only, 1-4 = text and choices, 5 = choices only, 6 = save
// slots. The panel goes to +0x88, the text sprite to +0x8C, one label per item to +0x38.., the bar to +0x4C.
void C_vt_003AB538::Func_D0890(bool flag, int mode, const unsigned short *text, int sel, int wide)
{
    m_active = true;
    m_0B = false;
    int parent = g_feTextureId;
    Raw<char>(0x90) = (char)mode;
    Raw<bool>(0x6C) = flag;
    Raw<float>(0xF4) = 0.0f;
    Raw<CFeSpriteDef *>(0x88) = g_feTexDict.Alloc(m_layer, parent);
    if (Raw<char>(0x90) != 5)
        Raw<CFeSpriteDef *>(0x8C) = g_feTexDict.Alloc(m_layer + 1, parent);
    if (Raw<char>(0x90) == 6) {
        Raw<unsigned short *>(0x5DC) = g_feTextHeap;
        g_feTextHeap += 0x20;
    }
    Raw<float>(0x70) = 0.0f;
    Raw<float>(0x74) = 0.0f;
    Raw<float>(0x7C) = 1.0f;
    Raw<CFont *>(0x80) = g_font;
    Raw<float>(0x78) = 30.0f;
    Raw<short>(0x84) = -1;
    Raw<short>(0x86) = -1;
    for (int i = 0; i < 5; i++)
        Raw<CFeSpriteDef *>(0x38 + i * 4) = 0;
    int count = Func_D19F0((unsigned)sel);
    Raw<int>(0x50) = -1;
    Raw<float>(0x64) = -1.0f;
    CVec2 size = Func_D1E10(text, count);
    int panelFlags = wide ? 0x11B : 0x1B;
    CVec2 pivot(0.5f, 0.5f);
    ((CFeSpriteSetup *)Raw<CFeSpriteDef *>(0x88))->SetupPanelEx(&g_feScreenCentre, &pivot, &size, panelFlags, 0);
    for (int i = 0; i < count; i++) {
        Raw<CFeSpriteDef *>(0x38 + i * 4) = g_feTexDict.Alloc(m_layer + 1, parent);
        Func_D1830(false, i, 320.0f);
    }
    if (Raw<char>(0x90) != 5 && Raw<char>(0x90) != 6) {
        CVec2 tpivot(0.5f, 0.0f);
        CVec2 tpos(320.0f, Raw<CFeSpriteDef *>(0x88)->pos.y + g_fe_5710B8);
        Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(g_fe_571074, &tpos, &tpivot, &g_feFade, text, &Raw<char>(0x70), 3, 0);
    }
    if (Raw<char>(0x90) == 6)
        Func_D2020(Raw<int>(0x68));
    Raw<CFeSpriteDef *>(0x4C) = 0;
    if (count > 0) {
        Raw<CFeSpriteDef *>(0x4C) = g_feTexDict.Alloc(m_layer + 1, parent);
        Func_D1930(0.0f);
    }
}
#endif // B3_MVP

#ifdef B3_MVP   // MVP draft: the harness has no stand-ins for its callees
extern float g_fe_571124;               // 0x00571124 (0.4: item slide-in duration)
extern float g_fe_5710F0;               // 0x005710F0 (2.5 = 1 / 0.4)
extern float g_fe_57109C;               // 0x0057109C (2.5: selection pulse rate)

// FUNCTION: 0x000d0d80 ?Slot0@C_vt_003AB538@@UAEXH@Z (NONMATCHING MVP draft from the disassembly (mvploop8))
// Per frame (dt on the stack). Phase 2: the items slide in from the left one after another, the bar
// follows. Phases 3/4: (once) every label is laid out again with the selected one highlighted; the
// items fade with the transition and the selected one pulses. Phase 5: a cursor move re-lays the old and
// new labels (and plays the move sound), and the selected label pulses for 0.4 s.
void C_vt_003AB538::Slot0(int arg)
{
    float dt = *(float *)&arg;
    float slide = g_fe_571124;
    float rate = g_fe_5710F0;
    float t = g_fe_557A60;
    if (!Raw<char>(0x90))
        return;
    unsigned n = Raw<unsigned short>(0x0E);
    if (!n)
        return;
    switch (g_feScreenPhase) {
    case 2: {
        for (int i = 0; i < (int)n; i++) {
            float start = (float)i * (0.6f / (float)n);
            float v = t;
            if (v <= start)
                v = start;
            if (slide + start <= v)
                v = slide + start;
            CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + i * 4);
            spr->pos.x = (320.0f - (1.0f - (v - start) * rate) * 400.0f) - spr->size.x * 0.5f;
            spr->pos.y = spr->pos.y;
        }
        Func_D1930(t);
        return;
    }
    case 3:
    case 4: {
        unsigned sel = g_feScreenPhase == 3 ? Raw<unsigned short>(0x0C) : 0xFFFFFFFFu;
        if (Raw<int>(0x50) > -1) {
            Raw<int>(0x50) = -1;
            for (unsigned i = 0; (int)i < (int)n; i++) {
                if (i == sel) {
                    Func_D1830(true, i, 320.0f);
                    Raw<CFeSpriteDef *>(0x38 + i * 4)->m_2C = -1.0f;
                } else {
                    Func_D1830(false, i, 320.0f);
                }
            }
        }
        float a, pulse;
        if (t >= 0.5f) {
            a = 1.0f;
            pulse = -1.0f;
        } else {
            a = t * 2.0f;
            pulse = 1.0f - a;
        }
        for (unsigned i = 0; (int)i < (int)n; i++) {
            CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + i * 4);
            if (i == sel) {
                spr->m_2C = pulse >= 0.0f ? pulse + 2.0f : -1.0f;
            } else {
                float r = spr->colour.x, g = spr->colour.y, b = spr->colour.z;
                if (Raw<bool>(0x6C) && Raw<bool>(0x14 + i * 8)) {
                    r = g_feColourHighlight.x;
                    g = g_feColourHighlight.y;
                    b = g_feColourHighlight.z;
                }
                spr->colour.x = r;
                spr->colour.y = g;
                spr->colour.z = b;
                spr->colour.w = a;
            }
        }
        break;
    }
    case 5: {
        unsigned cur = Raw<unsigned short>(0x0C);
        if (cur != (unsigned)Raw<int>(0x50)) {
            if (Raw<int>(0x50) < 0) {
                for (int i = 0; i < (int)n; i++) {
                    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x38 + i * 4);
                    spr->pos.x = 320.0f - spr->size.x * 0.5f;
                    spr->pos.y = spr->pos.y;
                }
            } else {
                Func_D1830(false, Raw<int>(0x50), 320.0f);
            }
            g_sfx.Func_141400();
            Raw<int>(0x50) = Raw<unsigned short>(0x0C);
            Func_D1830(true, Raw<int>(0x50), 320.0f);
            Func_D1930(1.0f);
        }
        float &pt = Raw<float>(0x64);
        if (pt >= 0.0f) {
            pt += dt;
            float v = pt * g_fe_57109C;
            if (pt >= 0.4f)
                v = -1.0f;
            Raw<CFeSpriteDef *>(0x38 + Raw<int>(0x50) * 4)->m_2C = v;
        }
        return;
    }
    default:
        return;
    }
    Func_D1930(t);
}
#endif // B3_MVP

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

// FUNCTION: 0x000d19f0 ?Func_D19F0@C_vt_003AB538@@QAEGI@Z (NONMATCHING structure and per-case stores match the game but register homes differ: the game keeps constants 0/1 in EBX/EDI and `this` in ESI (clobbered as the item pointer in the slot loops, reloaded from the stack slot after), ours keeps this in EBP, 1 in ESI, no zero register and spills the slot index; tried: int vs ushort count/cur, sel<=1 compare, CONV_STACK_THIS, goto-shared FormatInt tails)
// Fills the item table (+0x10, 8 bytes per item) for the box's mode (+0x90): the button labels,
// or, for the save-slot lists (mode 6), one entry per slot. Returns the item count (0 when the
// widget has no mode); the initial selection `sel` is clamped to the item count and stored at +0x0C.
unsigned short C_vt_003AB538::Func_D19F0(unsigned sel)
{
    CONV_STACK_THIS();
    int count = 1;
    int cur = 0;
    switch (Raw<char>(0x90)) {
    case 1:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x680 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x684 / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 2:
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x6a0 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        break;
    case 3:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x6a0 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x6b4 / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 4:
        count = 2;
        cur = 1;
        if (sel <= 1)
            cur = sel;
        if (g_feCurrentScreen == &g_screenMgr.m_s3184) {
            int saves = g_saveDevice.CountSaves(0);
            Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
            Raw<SMenuItem>(0x10).highlighted = (saves == 0);
            Raw<SMenuItem>(0x10).m_05 = false;
            if (saves == 0)
                cur = 1;
        } else {
            Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
            Raw<SMenuItem>(0x10).highlighted = false;
            Raw<SMenuItem>(0x10).m_05 = false;
        }
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x65c / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        break;
    case 5:
        count = 4;
        cur = 3;
        if (sel <= 3)
            cur = sel;
        Raw<SMenuItem>(0x10).text = g_textBank->strings[0x648 / 4];
        Raw<SMenuItem>(0x10).highlighted = false;
        Raw<SMenuItem>(0x10).m_05 = false;
        Raw<SMenuItem>(0x18).text = g_textBank->strings[0x64c / 4];
        Raw<SMenuItem>(0x18).highlighted = false;
        Raw<SMenuItem>(0x18).m_05 = false;
        Raw<SMenuItem>(0x20).text = ((const bool *)&g_options)[0x3F] ? g_textBank->strings[0x654 / 4]
                                                     : g_textBank->strings[0x658 / 4];
        Raw<SMenuItem>(0x20).highlighted = false;
        Raw<SMenuItem>(0x20).m_05 = false;
        Raw<SMenuItem>(0x28).text = g_textBank->strings[0x65c / 4];
        Raw<SMenuItem>(0x28).highlighted = false;
        Raw<SMenuItem>(0x28).m_05 = false;
        break;
    case 6: {
        count = 3;
        cur = NewestSaveSlot();
        Raw<int>(0x68) = cur;
        const SProfileRecord *profiles[kNumSaveSlots];
        if (g_feCurrentScreen == &g_screenMgr.m_s17D8) {
            for (int i = 0; i < kNumSaveSlots; i++) {
                SSaveSlot &slot = g_saveGame.m_slots[i];
                UTF16 *label = (UTF16 *)&Raw<char>(0x92 + i * 0x20);
                bool ok;
                profiles[i] = &slot.profile;
                if (slot.profile.empty) {
                    ok = true;
                    goto format1;
                }
                if (g_saveGame.Validate(i) == 2) {
                    WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                    ok = true;
                } else {
                    ok = slot.profile.empty != 0;
                format1:
                    int n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                }
                Raw<SMenuItem>(0x10 + i * 8).text = label;
                Raw<SMenuItem>(0x10 + i * 8).highlighted = ok;
                Raw<SMenuItem>(0x10 + i * 8).m_05 = false;
            }
        } else if (g_feCurrentScreen == &g_screenMgr.m_s17E4 || g_feCurrentScreen == &g_screenMgr.m_s1810) {
            for (int i = 0; i < kNumSaveSlots; i++) {
                SSaveSlot &slot = g_saveGame.m_slots[i];
                UTF16 *label = (UTF16 *)&Raw<char>(0x92 + i * 0x20);
                bool ok = false;
                profiles[i] = &slot.profile;
                if (!slot.profile.empty) {
                    if (g_saveGame.Validate(i) == 2) {
                        WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                        ok = true;
                    } else {
                        ok = slot.profile.empty != 0;
                        goto format2;
                    }
                } else if (g_saveDevice.m_freeClusters < g_saveSpaceNeeded) {
                    WStrCopy(label, g_textBank->strings[0x22bc / 4]);
                    ok = true;
                } else {
                format2:
                    int n = i + 1;
                    FormatInt(&n, label, g_textBank->strings[0x2690 / 4]);
                }
                Raw<SMenuItem>(0x10 + i * 8).text = label;
                Raw<SMenuItem>(0x10 + i * 8).highlighted = ok;
                Raw<SMenuItem>(0x10 + i * 8).m_05 = false;
            }
        }
        break;
    }
    }
    Raw<unsigned short>(0x0E) = (unsigned short)count;
    Raw<unsigned short>(0x0C) = (unsigned short)cur;
    return (unsigned short)(count & -(Raw<char>(0x90) != 0));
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
