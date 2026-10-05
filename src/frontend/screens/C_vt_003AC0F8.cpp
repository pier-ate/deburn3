// Front-end screen C_vt_003AC0F8 (g_screenMgr+0x2A08) and the option-entry initialisers its menus
// share (config/tu_split.csv tu 203, 0x78D50-0x7A02F; no .CRT$XCU segment). The screen's Slot0
// is at 0x79320. Not yet decompiled here: 0x78DD0 (1360 bytes), 0x79360, 0x79590, 0x79720,
// 0x79880, 0x79A00, 0x79B20, 0x79BF0, 0x79DB0, 0x79FF0.
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"

// FUNCTION: 0x00078d50
void COption::InitChoice(int textId, const void *choices, char count, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = choices;
    this->count = count;
    kind = OPTION_CHOICE;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

// FUNCTION: 0x00078d90
void COption::InitRange(const COptionRange *range, int textId, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = range;
    count = range->max - range->min;
    kind = OPTION_RANGE;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

// FUNCTION: 0x00079320
// Slot 0: while the screen is idle, run the mode's update (0 and 1 are the two modes).
void C_vt_003AC0F8::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feScreenPhase == 5) {
        switch (m_mode) {
        case 0:
            Func_79360();
            break;
        case 1:
            Func_79590();
            break;
        }
    }
}

// FUNCTION: 0x00079ff0
// Empties a menu screen's item list (every id set to the placeholder text 0x128).
void CMenuScreen::Reset()
{
    m_cursor = 0;
    m_count = 0;
    m_titleId = 0x128;
    for (int i = 0; i < 10; i++) {
        m_textIds[i] = 0x128;
        m_alwaysEnabled[i] = true;
        m_multiOnly[i] = false;
    }
    m_singlePad = false;
}

extern float g_fe_572104[];             // 0x00572104 the scale per item type
extern bool  g_trackOpen[];             // 0x0044D0CC per track

// COption::InitChoice / InitRange as the game inlines them into the menu builders below.
static __forceinline void InitChoiceInl(COption *o, const unsigned short *label, const void *choices, char count, char b, int c)
{
    o->label = label;
    o->m_08 = choices;
    o->count = count;
    o->kind = OPTION_CHOICE;
    o->m_0e = b;
    o->m_10 = c;
    o->m_04 = 0;
}

static __forceinline void InitRangeInl(COption *o, const COptionRange *range, const unsigned short *label, char b, int c)
{
    o->label = label;
    o->m_08 = range;
    o->count = range->max - range->min;
    o->kind = OPTION_RANGE;
    o->m_0e = b;
    o->m_10 = c;
    o->m_04 = 0;
}

// FUNCTION: 0x00079880 (NONMATCHING the game keeps `m_0e = style2 > 1 ? 0 : 1` as a jle diamond (movss 240.0f after the join, ebp saved, dl=4 shared) where ours if-converts to setle and hoists the movss; tried: COption inline helpers, if/else, narrow bool, count store after the diamond)
// Sets the three-column options menu up (header, three options) and applies the three items' values.
void C_vt_003AC0F8::ShowMenuThreeCols(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14A]);
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 3;
    InitChoiceInl((COption *)(p + 0x28), g_textBank->strings[685], p + 0xdc, (char)p[0xec], 0, 0);
    COption *o2 = (COption *)(p + 0x3c);
    o2->label = g_textBank->strings[698];
    int style2 = *(int *)(p + 0x1e0);
    o2->m_04 = 0;
    o2->m_10 = 0;
    o2->kind = OPTION_CHOICE;
    o2->count = (char)style2;
    o2->m_08 = p + 0x190;
    if (style2 > 1)
        o2->m_0e = 0;
    else
        o2->m_0e = 1;
    InitRangeInl((COption *)(p + 0x50), (const COptionRange *)(p + 0xc8), g_textBank->strings[0x2B3], 0, 0);
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, (const SMenuBody *)(p + 0x28));
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6c0);
        g_widgetMgr.m_w0B9C.SetItem(2, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x00079a00 (NONMATCHING same jle diamond vs setle as 0x79880 (cf. 0x8D490); prologue/store order follow from it; tried: if/else, narrow bool, count store after the diamond)
// The two-column variant of ShowMenuThreeCols (no third option, two items).
void C_vt_003AC0F8::ShowMenuTwoCols(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14B]);
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 2;
    InitChoiceInl((COption *)(p + 0x28), g_textBank->strings[685], p + 0xdc, (char)p[0xec], 0, 0);
    COption *o2 = (COption *)(p + 0x3c);
    o2->label = g_textBank->strings[698];
    int style2 = *(int *)(p + 0x1e0);
    o2->m_04 = 0;
    o2->m_10 = 0;
    o2->kind = OPTION_CHOICE;
    o2->count = (char)style2;
    o2->m_08 = p + 0x190;
    if (style2 > 1)
        o2->m_0e = 0;
    else
        o2->m_0e = 1;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, (const SMenuBody *)(p + 0x28));
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x00079bf0 (NONMATCHING only the stack slots of count/n and i are swapped ([esp+0x10]/[esp+0x14]); everything else identical incl. the 0x28 frame with two name buffers; tried: single name buffer, int i hoisted, local declaration orders)
// Picks a random track id among the listed tracks that are not enabled yet but are in the list and
// open in the profile (names with an 'M' in the fourth character are skipped). Callers 0x790B8, 0x796E1.
CgsID PickRandomTrackA()
{
    CgsID id;
    int count = 0;
    int i;
    char nameA[16];
    char nameB[16];
    for (i = 0; i < g_trackList.count; i++) {
        id = g_trackList.ids[i];
        CgsIDToString(id, nameA);
        if (nameA[3] == 'M')
            continue;
        if (g_trackList.IsEnabled(id))
            continue;
        if (g_trackList.Find(id) < 0)
            continue;
        int t = FindTrackIndex(id);
        if (t == -1 || g_trackOpen[t])
            count++;
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_trackList.count; i++) {
        id = g_trackList.ids[i];
        CgsIDToString(id, nameB);
        if (nameB[3] == 'M')
            continue;
        if (g_trackList.IsEnabled(id))
            continue;
        int f = -1;
        for (int j = 0; j < g_trackList.count; j++) {
            if (g_trackList.ids[j] == id) {
                f = j;
                break;
            }
        }
        if (f < 0)
            continue;
        int t = -1;
        for (int j = 0; j < kNumTrackVariants; j++) {
            if (g_trackVariants[j] == id) {
                t = j;
                break;
            }
        }
        if (t == -1 || g_trackOpen[t]) {
            if (pick == n)
                break;
            n++;
        }
    }
    return id;
}
