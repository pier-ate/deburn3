// Online screen C_vt_003ABECC (config/tu_split.csv tu 256, 0x99510-0x9C330; no .CRT$XCU segment).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/vehicledb.h"
#include "net/fesprites.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"

// FUNCTION: 0x00099510 ?BuildOptionList@COnlineScreen3ABECC@@
// Builds the list of selectable categories: two fixed entries, then every vehicle category (2-8)
// that has at least one unlocked vehicle (category 8 is hidden in modes 0 and 1).
void COnlineScreen3ABECC::BuildOptionList()
{
    m_count = 0;
    m_textIds[m_count] = 0x3bf;
    m_optionIds[m_count] = 0;
    m_count++;
    m_textIds[m_count] = 0x3be;
    m_optionIds[m_count] = 1;
    m_count++;
    int cat = 0;
    do {
        int id = cat + 2;
        if (cat != 7) {
            int i = 0;
            do {
                if (g_vehicleCategory[i] == cat && g_vehicleUnlocked[i]) goto add;
                i++;
            } while (i < ONL_NUM_VEHICLE_CLASSES);
            continue;
        }
    add:
        int mode = m_mode;
        if (id != 8 || (mode != 0 && mode != 1)) {
            m_textIds[m_count] = g_categoryTextIds[id];
            m_optionIds[m_count] = id;
            m_count++;
        }
    } while (++cat < 7);
}

// FUNCTION: 0x00099b20 ?Slot0@COnlineScreen3ABECC@@ (NONMATCHING block structure and and-esp frame match, but our callees take this in ECX where the game passes EAX (mov eax,ecx); tried: this stored first, ECX shift-busy, field-load first use, aligned frames in callees/callers)
void COnlineScreen3ABECC::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_f4) {
        case 1:
            if (m_mode == 1 || m_mode == 0)
                Func_9A3A0();
            else
                Func_9A8D0();
            break;
        case 0:
            if (m_mode == 1)
                Func_9A0D0();
            else if (m_mode == 0)
                Func_99B90();
            else
                Func_99E20();
            break;
        }
    }
}

extern bool g_trackOpen[];              // 0x0044D0CC per track variant

// FUNCTION: 0x0009ac40
// Picks a random track id among the listed tracks that are in the list and open in the profile
// (the same selection as PickRandomTrackA 0x79BF0, without the enabled/name filters).
// Callers 0x6D801, 0x8CB6F, 0x8D1CE, 0x99714, 0x9985B, 0x99947 ... Returns the id in EDX:EAX.
CgsID PickRandomTrackB()
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_trackList.count; i++) {
        id = g_trackList.ids[i];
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
        if (t == -1 || g_trackOpen[t])
            count++;
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_trackList.count; i++) {
        id = g_trackList.ids[i];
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

// Region of a track id from the first character of its name: 'U' 0, 'E' 1, 'A' 2, anything else 3.
static __forceinline int TrackRegionOf(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A': return 2;
    case 'E': return 1;
    default:  return name[0] == 'U' ? 0 : 3;
    }
}

// FUNCTION: 0x0009adb0
// Same as PickRandomTrackB but only counts/picks tracks of the given region.
// Callers 0x6D820, 0x8CB9B, 0x8D1FA, 0x99981, 0x9A61C. Returns the id in EDX:EAX (this-less, ret 4).
CgsID __stdcall PickRandomTrackInRegion(int region)
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_trackList.count; i++) {
        id = g_trackList.ids[i];
        if (TrackRegionOf(id) == region) {
            int f = -1;
            for (int j = 0; j < g_trackList.count; j++) {
                if (g_trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f >= 0) {
                int t = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        t = j;
                        break;
                    }
                }
                if (t == -1 || g_trackOpen[t])
                    count++;
            }
        }
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_trackList.count; i++) {
        id = g_trackList.ids[i];
        if (TrackRegionOf(id) == region) {
            int f = -1;
            for (int j = 0; j < g_trackList.count; j++) {
                if (g_trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f >= 0) {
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
        }
    }
    return id;
}

// FUNCTION: 0x00099b90 (NONMATCHING block structure matches; accept path differs in register choice for the pair copy (idx EDX/a ECX/b EDX vs ours EAX/EDX/EAX), hoisted g_fe_557838 load position and a call-this reg of 9A3A0 stub; tried: SetPair helper, split loads, per-group helpers, local sink pointer, m_14 store order)
// Option list input (mode 0): accept stores the choice into the output block and fades out, back
// leaves, up/down move the cursor, left/right open the value picker 0x9A3A0.
void COnlineScreen3ABECC::Func_99B90()
{
    if (g_race.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_701 = m_6e8 == 0;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            m_sink->SetPair(m_pairs[m_6ec].a, m_pairs[m_6ec].b);
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            COptionSink *s = m_sink;
            s->b18[3] = 0;
            s->m_18 |= (unsigned char)g_language << 24;
            OnlineScreenAccept();
            return;
        }
    }
    if (g_race.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    if (!(m_disabled && m_mode >= 0 && m_mode <= m_maxDisabled && m_disabled[m_mode])) {
        if (g_race.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_race.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_race.input.MenuLeft(0) || g_race.input.MenuRight(0))
        Func_9A3A0();
}

// FUNCTION: 0x00099e20 ?Func_99E20@COnlineScreen3ABECC@@ (NONMATCHING only the accept path differs, same family as 0x99B90: game loads the pair lo/hi into ECX/EDX before the sink pointer, hoists the g_fe_557838 load later and keeps idx in EAX; ours interleaves the pair loads with the sink load; tried: struct copy, local pair, a/b locals, int-wise copies, CgsID q local, sink local first (best, 11 lines))
// Option list input (the other modes): like 0x99B90, but the accept stores a second pair table and the
// event track of the picked entry; left/right open the picker 0x9A8D0.
void COnlineScreen3ABECC::Func_99E20()
{
    if (g_race.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_701 = false;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionSink *sk = m_sink;
            sk->m_24 = ((COptionPair *)((char *)this + 0x218))[m_6ec];
            CgsID track = GetEventTrack(*(CgsID *)&((COptionPair *)((char *)this + 0x218))[m_6ec]);
            m_sink->SetPair((int)track, (int)(track >> 32));
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            m_sink->OrLang(g_language);
            OnlineScreenAccept();
            return;
        }
    }
    if (g_race.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    if (!(m_disabled && m_mode >= 0 && m_mode <= m_maxDisabled && m_disabled[m_mode])) {
        if (g_race.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_race.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_race.input.MenuLeft(0) || g_race.input.MenuRight(0))
        Func_9A8D0();
}

// FUNCTION: 0x0009a0d0 ?Func_9A0D0@COnlineScreen3ABECC@@ (NONMATCHING accept path register choice only, same family as 0x99B90/0x99E20: idx/pair in EDX/ECX/EDX vs ours EAX/EDX/EAX, language OR through ESI, g_fe_557838 load position, 0x1a store arms; tried: sink local, explicit lang statement, a/b locals, reordered a/b, COptionPair copy (kept, fewest diffs))
// Option list input (mode 1): like 0x99B90 with two more selection fields (m_6f8, m_6fc) in the sink.
void COnlineScreen3ABECC::Func_9A0D0()
{
    if (g_race.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_701 = m_6e8 == 0;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionPair pr = ((COptionPair *)m_pairs)[m_6ec];
            m_sink->SetPair(pr.a, pr.b);
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            m_sink->OrMid18(m_optionIds[m_6f8]);
            m_sink->OrLang(g_language);
            if (m_6fc == 1) {
                m_sink->b18[2] = 0;
                m_sink->m_18 |= 0x10000;
            } else {
                m_sink->b18[2] = 0;
            }
            OnlineScreenAccept();
            return;
        }
    }
    if (g_race.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    if (!(m_disabled && m_mode >= 0 && m_mode <= m_maxDisabled && m_disabled[m_mode])) {
        if (g_race.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_race.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_race.input.MenuLeft(0) || g_race.input.MenuRight(0))
        Func_9A3A0();
}

extern const int g_fe_393758[];         // 0x00393758 (.rdata: text ids of the page-0 options)
extern float g_fe_572104[];             // 0x00572104 the scale per item type

// Whether item `mode` of a menu body is flagged disabled (inlined at each use).
static CVec2 s_textPos    = CVec2(320.0f, 352.0f);      // 0x4052F0 description text box
static CVec2 s_textPivot  = CVec2(0.5f, 0.5f);          // 0x4052F8
static CVec2 s_panelSize  = CVec2(64.0f, 304.0f);       // 0x405300
static CVec2 s_panelAnchor = CVec2(512.0f, 96.0f);      // 0x405308

static __forceinline char BodyDisabled(const SMenuBody *b, int mode)
{
    if (b->m_10 && mode >= 0 && mode <= b->style)
        return ((const char *)b->m_10)[mode];
    return 0;
}

// FUNCTION: 0x0009a8d0 ?Func_9A8D0@COnlineScreen3ABECC@@ (NONMATCHING structure and branch layout match; SetItemOn passes the dword as is in the game (our bool param adds cmp/setne; needs an int overload of SetItemOn 0xF0CB0), the case-2 loads/store order of lo/hi/sel, the g_feTextBoxParams store order and texture/text register homes (same unsolved region as 0xA59A0/0xA5EE0) differ; tried: --*sel form, early hi++, branch swap of the disabled arm, param store reorder)
// Left/right on one option column (the page picked by m_list.pos): steps the value with wrap-around,
// redraws the item and (on the first column) re-rolls the dependent pair, then shows the matching
// description text box and the select/disabled hint.
void COnlineScreen3ABECC::Func_9A8D0()
{
    int *sel;
    int hi;
    int lo;
    switch (m_list.pos) {
    case 0:
        sel = &m_mode;
        hi = 5;
        lo = 0;
        break;
    case 1:
        hi = *(int *)((char *)this + 0x6e0);
        sel = &m_6ec;
        lo = 0;
        break;
    case 2:
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
        sel = &m_6f0;
        hi++;
        break;
    case 3:
        hi = m_count;
        sel = &m_6f4;
        lo = 0;
        break;
    default:
        return;
    }
    int old = *sel;
    if (g_race.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_race.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != 0) {
        m_f4 = 0;
        g_sfx.Func_141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
    }
    if (m_list.pos == 0) {
        unsigned char page = *((unsigned char *)this + 0x700);
        m_f4 = 0;
        if (page == 0 || page == 1) {
            m_6e8 = 0;
            m_6ec = 0;
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        }
        g_sfx.Func_141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        if (g_fe_55496A)
            g_widgetMgr.m_w4A30.Release();
        switch (*sel) {
        case 0:
            Func_9AFE0();
            break;
        case 1:
            Func_9B530();
            break;
        case 2:
        case 3:
        case 4:
            Func_9BBA0();
            break;
        }
    } else if (m_list.pos == 1 && *sel == 0) {
        CgsID pick = PickRandomUnlocked();
        ((COptionPair *)((char *)this + 0x218))->a = (int)pick;
        ((COptionPair *)((char *)this + 0x218))->b = (int)(pick >> 32);
    }
    if (m_list.pos != 0)
        return;
    if (g_fe_55496A)
        g_widgetMgr.m_w4A30.Release();
    C_vt_003AB5D0 &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned a = w.Raw<unsigned>(0x10) & ~0x10u;
        int b = w.Raw<int>(0x14);
        w.Func_D5DA0(a, b, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        const unsigned short *text = g_textBank->strings[textId];
        CVec2 offset(0.0f, 0.0f);
        int texture = g_feTextureId;
        float height = s_panelAnchor.x - 16.0f;
        g_feTextBoxParams.offset = offset;
        g_feTextBoxParams.a = -1;
        g_feTextBoxParams.b = -1;
        g_feTextBoxParams.scale = 1.0f;
        g_feTextBoxParams.size = 26.0f;
        g_feTextBoxParams.font = g_font;
        g_fe_55496A = true;
        g_widgetMgr.m_w4A30.m_0B = false;
        CFeSpriteDef *box = g_feTexDict.Alloc(texture, g_fe_554968 + 1);
        g_fe_554990 = box;
        box->SetupTextBox(height, &s_textPos, &s_textPivot, &g_feFade, text, &g_feTextBoxParams, 3, 0);
        g_fe_554994 = 0;
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(texture, g_fe_554968);
        g_fe_554994 = panel;
        panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A3000, &s_panelSize, 0x11b, 0);
        return;
    }
    unsigned a = w.Raw<unsigned>(0x10) | 0x10u;
    int b = w.Raw<int>(0x14);
    w.Func_D5DA0(a, b, 3);
}

// FUNCTION: 0x0009bba0 ?Func_9BBA0@COnlineScreen3ABECC@@ (NONMATCHING block structure matches; game keeps 0 in EBX (cmp [mem],bl) and re-reads the body style byte from [ebp+0xc] where ours forwards the constant 5 and uses ESI/DL, header pointer in ESI vs direct [edi+4] stores, IsLocked loop temps (bl/test) differ; tried: do-while loop (rolled like the game), IsLocked helper, char-valued BodyDisabled, mode2 store-0-then-1)
// Rebuilds the four-column option menu of the vehicle page (modes 2-4): the unlocked-vehicle table, the
// header and the four bodies, then redraws the item values and sets the hint for the current mode.
void COnlineScreen3ABECC::Func_9BBA0()
{
    char *p = (char *)this;
    bool mode2 = false;
    if (m_mode == 2)
        mode2 = true;
    *(int *)(p + 0x548) = 0x2cb;
    CgsID first = PickRandomUnlocked();
    ((COptionPair *)(p + 0x218))->a = (int)first;
    ((COptionPair *)(p + 0x218))->b = (int)(first >> 32);
    *(int *)(p + 0x6e0) = 1;
    int i = 0;
    do {
        if (IsLocked(i))
            continue;
        int n = *(int *)(p + 0x6e0);
        CgsID id = g_vehicleIds[i];
        ((COptionPair *)(p + 0x218))[n].a = (int)id;
        ((COptionPair *)(p + 0x218))[n].b = (int)(id >> 32);
        *(int *)(p + 0x548 + *(int *)(p + 0x6e0) * 4) = i >= 0 ? 0x5ad + i : 0x47b;
        (*(int *)(p + 0x6e0))++;
    } while (++i < 100);
    SMenuHeader *header = (SMenuHeader *)(p + 4);
    unsigned short n = header->count;
    header->columns = 4;
    if (n < 4)
        header->count = n;
    else
        header->count = 3;
    SMenuBody *body = (SMenuBody *)(p + 8);
    body->title = g_textBank->strings[0x2b9];
    body->items = (void *)g_fe_393758;
    body->style = 5;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = (int)(p + 0x98);
    body->m_04 = 0;
    SMenuBody *body2 = (SMenuBody *)(p + 0x1c);
    body2->m_0e = BodyDisabled(body, m_mode);
    body2->title = g_textBank->strings[0x2bb];
    body2->items = p + 0x548;
    body2->style = (unsigned char)*(int *)(p + 0x6e0);
    body2->kind = 4;
    body2->m_10 = 0;
    body2->m_04 = 0;
    SMenuBody *body3 = (SMenuBody *)(p + 0x30);
    if (mode2) {
        body3->title = g_textBank->strings[0x2bd];
        body3->items = (void *)g_textBank->strings[0x3a7];
        body3->style = 1;
        body3->kind = 1;
        body3->m_0e = 1;
    } else {
        body3->title = g_textBank->strings[0x2bd];
        body3->items = p + 0x94;
        body3->style = (unsigned char)(p[0x96] - p[0x94]);
        body3->kind = 5;
        body3->m_0e = BodyDisabled(body, m_mode);
    }
    body3->m_10 = 0;
    body3->m_04 = 0;
    BuildOptionList();
    SMenuBody *body4 = (SMenuBody *)(p + 0x44);
    body4->title = g_textBank->strings[0x2be];
    body4->items = p + 0xa0;
    body4->style = (unsigned char)m_count;
    body4->kind = 4;
    body4->m_0e = BodyDisabled(body, m_mode);
    body4->m_10 = 0;
    body4->m_04 = 0;
    if (g_widgetMgr.m_w0B9C.m_active)
        g_widgetMgr.m_w0B9C.Release();
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, m_mode, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, m_6ec, g_fe_572104[type]);
    if (!mode2) {
        type = g_widgetMgr.m_w0B9C.Items()[2].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(2, m_6f0, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[3].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(3, m_6f4, g_fe_572104[type]);
    C_vt_003AB5D0 &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned a = w.Raw<unsigned>(0x10);
        int b = w.Raw<int>(0x14);
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(a & ~0x10u, b, 3);
    } else {
        unsigned a = w.Raw<unsigned>(0x10);
        int b = w.Raw<int>(0x14);
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(a | 0x10u, b, 3);
    }
}

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// FUNCTION: 0x0009bf20 ?Func_9BF20@@YGXPAVCOnlineScreen3ABECC@@_K@Z (NONMATCHING path-2 loop: the game loads count first and computes the pair pointer after the id loads, and the track loop's count reload / loop entry differ (ours hoists the count load and jumps into the find loop); tried: pointer walks, CgsID compare, hoisted tid/i, guard+do-while (worse))
// Selects the screen's entries for one track id: in modes 0/1 the region slot (m_6e8) that matches the track's
// region, then rebuilds the list of listed, open tracks of that region (pairs at +0x120, text ids at +0x1c0,
// count at +0x210) and re-selects the entry holding `id`; in the other modes it only finds `id` in the pair table
// at +0x218 (count +0x6e0). Callers 0x99a0e, 0x99acd (OpenOnlineScreen995F0), ret 0xc.
void __stdcall Func_9BF20(COnlineScreen3ABECC *screen, CgsID id)
{
    char *p = (char *)screen;
    if (screen->m_mode != 0 && screen->m_mode != 1) {
        COptionPair *list = (COptionPair *)(p + 0x218);
        COptionPair *q = list + 1;
        for (int i = 1; i < *(int *)(p + 0x6e0); i++, q++) {
            if (*(CgsID *)q == id) {
                unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
                if (type != 0 && type != 6)
                    g_widgetMgr.m_w0B9C.SetItem(1, i, g_fe_572104[type]);
                screen->m_6ec = i;
                return;
            }
        }
        return;
    }
    int *langs = (int *)(p + 0xfc);
    int *lq = langs;
    for (int k = 0; k < 4; k++, lq++) {
        if (*lq == TrackRegionOf(id)) {
            unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_w0B9C.SetItem(1, k, g_fe_572104[type]);
            screen->m_6e8 = k;
            break;
        }
    }
    int region = *(int *)(p + 0xfc + screen->m_6e8 * 4);
    *(int *)(p + 0x210) = 1;
    CgsID tid;
    int i;
    for (i = 0; i < g_trackList.count; i++) {
        tid = g_trackList.ids[i];
        int f = -1;
        for (int j = 0; j < g_trackList.count; j++) {
            if (g_trackList.ids[j] == tid) {
                f = j;
                break;
            }
        }
        if (f < 0)
            continue;
        int t = -1;
        for (int j = 0; j < kNumTrackVariants; j++) {
            if (g_trackVariants[j] == tid) {
                t = j;
                break;
            }
        }
        if (t == -1 || g_trackOpen[t]) {
            if (TrackRegionOf(tid) == region) {
                COptionPair *pairs = (COptionPair *)(p + 0x120);
                int n = *(int *)(p + 0x210);
                pairs[n].a = (int)tid;
                pairs[n].b = (int)(tid >> 32);
                int t2 = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == tid) {
                        t2 = j;
                        break;
                    }
                }
                int text = t2 > -1 ? g_optionTextIds[t2] : 0x4e9;
                *(int *)(p + 0x1c0 + *(int *)(p + 0x210) * 4) = text;
                (*(int *)(p + 0x210))++;
            }
        }
    }
    char disabled = BodyDisabled((const SMenuBody *)(p + 8), screen->m_mode);
    SMenuBody *body3 = (SMenuBody *)(p + 0x30);
    body3->title = g_textBank->strings[0x2ba];
    body3->items = p + 0x1c0;
    body3->style = (unsigned char)*(int *)(p + 0x210);
    body3->kind = 4;
    body3->m_0e = disabled;
    body3->m_10 = 0;
    body3->m_04 = 0;
    g_widgetMgr.m_w0B9C.SetItemEnabled(true, 2);
    COptionPair *pairs = (COptionPair *)(p + 0x120);
    COptionPair *pq = pairs + 1;
    for (int i = 1; i < *(int *)(p + 0x210); i++, pq++) {
        if (*(CgsID *)pq == id) {
            unsigned char type = g_widgetMgr.m_w0B9C.Items()[2].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_w0B9C.SetItem(2, i, g_fe_572104[type]);
            screen->m_6ec = i;
            break;
        }
    }
    int idx = -1;
    for (int j = 0; j < g_trackList.count; j++) {
        if (g_trackList.ids[j] == id) {
            idx = j;
            break;
        }
    }
    if (idx < 0 || g_trackList.enabled[idx] != 0) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, g_fe_572104[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(BodyDisabled((const SMenuBody *)(p + 8), screen->m_mode) != 0, 3);
    } else {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, screen->m_6f0, g_fe_572104[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(true, 3);
    }
}
