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
#include "frontend/online/lobbyflow.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "camera/tracktables.h"
#include "frontend/textpanel.h"
#include "assets/trackregion.h"         // TrackIdRegion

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

// FUNCTION: 0x00099b20 ?Slot0@COnlineScreen3ABECC@@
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
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == id) {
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
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == id) {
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

// The region of a track id (CIdList::GetRegion 0x157630, first letter of its name) is TrackIdRegion in
// assets/trackregion.h (esc167 replaced this TU's private copy).

// FUNCTION: 0x0009adb0
// Same as PickRandomTrackB but only counts/picks tracks of the given region.
// Callers 0x6D820, 0x8CB9B, 0x8D1FA, 0x99981, 0x9A61C. Returns the id in EDX:EAX (this-less, ret 4).
CgsID __stdcall PickRandomTrackInRegion(int region)
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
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
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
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

// FUNCTION: 0x00099b90 ?Func_99B90@COnlineScreen3ABECC@@
// The accept tail is written out with the g_fe_557A6C store after the timer/phase stores (OnlineScreenAccept's
// order gives the store before them); same in 0x9A0D0.
// Option list input (mode 0): accept stores the choice into the output block and fades out, back
// leaves, up/down move the cursor, left/right open the value picker 0x9A3A0.
void COnlineScreen3ABECC::Func_99B90()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_701 = m_6e8 == 0;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionPair pr = ((COptionPair *)m_pairs)[m_6ec];
            COptionSink *sink = m_sink;
            sink->SetPair(pr.a, pr.b);
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            m_sink->OrLang(g_language);
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            g_fe_557A6C = g_game.input.m_b38;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    int cmode = m_mode;
    if (!(m_disabled && cmode >= 0 && cmode <= m_maxDisabled && m_disabled[cmode])) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        Func_9A3A0();
}

// FUNCTION: 0x00099e20 ?Func_99E20@COnlineScreen3ABECC@@
// The pair copy goes through a COptionPair ev local + COptionSink *sink local; the timer store in the
// accept tail through a float* local (esc138).
// Option list input (the other modes): like 0x99B90, but the accept stores a second pair table and the
// event track of the picked entry; left/right open the picker 0x9A8D0.
void COnlineScreen3ABECC::Func_99E20()
{
    if (g_game.input.MenuAccept(0)) {
        int amode = m_mode;
        if (!(m_disabled && amode >= 0 && amode <= m_maxDisabled && m_disabled[amode])) {
            int mode = amode;
            m_701 = false;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionPair ev = ((COptionPair *)((char *)this + 0x218))[m_6ec];
            COptionSink *sink = m_sink;
            sink->m_24.a = ev.a;
            sink->m_24.b = ev.b;
            CgsID track = GetEventTrack(*(CgsID *)&((COptionPair *)((char *)this + 0x218))[m_6ec]);
            m_sink->SetPair((int)track, (int)(track >> 32));
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            m_sink->OrLang(g_language);
            // OnlineScreenAccept written out, the timer stored through a pointer local: that keeps
            // the g_fe_557838 load below OrMid's byte store (esc138).
            float *timer = &g_feScreenTimer;
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_fe_557A6C = g_game.input.m_b38;
            *timer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    int mode = m_mode;
    if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        Func_9A8D0();
}

// FUNCTION: 0x0009a0d0 ?Func_9A0D0@COnlineScreen3ABECC@@
// Option list input (mode 1): like 0x99B90 with two more selection fields (m_6f8, m_6fc) in the sink.
void COnlineScreen3ABECC::Func_9A0D0()
{
    if (g_game.input.MenuAccept(0)) {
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
                COptionSink *s = m_sink;
                s->b18[2] = 0;
                s->m_18 |= 0x10000;
            } else {
                m_sink->b18[2] = 0;
            }
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            g_fe_557A6C = g_game.input.m_b38;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    int cmode = m_mode;
    if (!(m_disabled && cmode >= 0 && cmode <= m_maxDisabled && m_disabled[cmode])) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        Func_9A3A0();
}

extern const int g_fe_393758[];         // 0x00393758 (.rdata: text ids of the page-0 options)
extern float g_fe_572104[];             // 0x00572104 the scale per item type

// Whether item `mode` of a menu body is flagged disabled (inlined at each use).
static CVec2 s_textPos    = CVec2(320.0f, 352.0f);      // 0x4052F0 description text box
static CVec2 s_textPivot  = CVec2(0.5f, 0.5f);          // 0x4052F8
// esc153: the game passes 0x405300 as the panel anchor (ESI) and 0x405308 as its size (ECX), box height =
// size.x - 16 (the same pair as 0x98BC0's 0x405180/0x405188).
extern CVec2 g_fe_4A2F90;               // 0x004A2F90 (0, 0) the panel pivot (esc153: not 0x4A3000)
static CVec2 s_panelAnchor = CVec2(64.0f, 304.0f);      // 0x405300
static CVec2 s_panelSize  = CVec2(512.0f, 96.0f);       // 0x405308

static __forceinline char BodyDisabled(const SMenuBody *b, int mode)
{
    if (b->m_10 && mode >= 0 && mode <= b->style)
        return ((const char *)b->m_10)[mode];
    return 0;
}

bool __stdcall IsTrackOpen(CgsID id);   // 0x1BCC0 (profile_001)
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// esc575: Func_9A3A0 and Func_9A8D0 sit under aligned callers; their direct g_sfx calls carried the aligned context
// down to FindSound 0x1C9E50 (EBX param lost in the whole-program link; ltcgfull sublink audioengine + C_vt_003AD188 +
// C_vt_003ABECC). A call written in a forceinline helper carries none (esc500).
static __forceinline void OptionsSfx141440() { g_sfx.Func_141440(); }
// esc602: the CVec2 temporary in a call-free inline helper (R11). Written in Func_9A3A0/Func_9A8D0's bodies it made
// them aligned-class callers of Func_D5DA0, and AddHint 0xD3F30 / Func_D45E0 0xD45E0 lost their EBX `this` for the
// whole program (keep-ddmin round 4 named this object; sublink with the helper: both EBX = game). Same as
// OnlineEnterWait's WaitTextBoxOffset (C_vt_003ABE34).
static __forceinline void PanelTextBoxOffset() { g_feTextBoxParams.offset = CVec2(0.0f, 0.0f); }

// FUNCTION: 0x0009a3a0 ?Func_9A3A0@COnlineScreen3ABECC@@ (NONMATCHING score 20 (esc155 lead: IsTrackOpen 0x1BCC0 has exactly two callers, 0x9A660 here and 0x797A6 in 0x79590, the only two functions with this dead g_profile store; 0x8D020 and 0x78DD0 run the same loop without IsTrackOpen and have no store. So the store is a hoisted loop-invariant `g_profile` spilled for the IsTrackOpen call (its profile/this argument, dropped by LTCG after the caller's register allocation). esc155 tried in the harness, all eliminated the load entirely (20): `g_profile->IsOpen(id)` as a thiscall and as a __stdcall member stand-in, a stand-in with a dead `*(int *)this` read, a free `IsOpen2(g_profile, id)` with an unused first param; untried: the real profile_001 body as that member, a this-using body. esc153:the text box is solved (two texture reads, member-form SetupTextBox, anchor/size statics and pivot 0x4A2F90 fixed, BodyDisabled); left: the game loads g_profile (0x44CFBC) into region's home [ebp-0xc] right before PickRandomTrackInRegion (a dead store; the same in 0x79590), which shifts the loop padding and the pair-index register (EDX vs EAX); tried: SetItemOn int overload (fixed the setne), CgsID pair store, per-field pair stores, esc153: PickRandomTrackInRegion through an inline member on g_profile (by value and by const ref), an unused `prof = g_profile` local, `region = (int)g_profile` first)
// Left/right on one option column of page 1 (the column picked by m_list.pos, seven of them): steps the
// value with wrap-around, redraws the item and, on the first two columns, rebuilds the dependent track
// list, then shows the matching description text box and the select/disabled hint.
void COnlineScreen3ABECC::Func_9A3A0()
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
        hi = *(int *)((char *)this + 0x11c);
        sel = &m_6e8;
        lo = 0;
        break;
    case 2:
        hi = *(int *)((char *)this + 0x210);
        sel = &m_6ec;
        lo = 0;
        break;
    case 3:
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
        sel = &m_6f0;
        hi++;
        break;
    case 4:
        hi = m_count;
        sel = &m_6f4;
        lo = 0;
        break;
    case 5:
        hi = m_count;
        sel = &m_6f8;
        lo = 0;
        break;
    case 6:
        sel = &m_6fc;
        hi = 2;
        lo = 0;
        break;
    default:
        return;
    }
    int old = *sel;
    if (g_game.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != 0) {
        m_f4 = 0;
        OptionsSfx141440();
        if (m_list.pos == 6) {
            // SetSeparatorOn (0xF0CF0) expanded: only a separator item (type 6) takes the value.
            if (m_6fc == 1) {
                if (g_widgetMgr.m_w0B9C.Items()[6].type == 6)
                    g_widgetMgr.m_w0B9C.SetItem(6, 0, g_fe_572104[6]);
            } else {
                if (g_widgetMgr.m_w0B9C.Items()[6].type == 6)
                    g_widgetMgr.m_w0B9C.SetItem(6, 1, g_fe_572104[6]);
            }
        } else {
            g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        }
    }
    if (m_list.pos == 0) {
        unsigned char page = *((unsigned char *)this + 0x700);
        m_f4 = 0;
        if (page != 0 && page != 1) {
            m_6e8 = 0;
            m_6ec = 0;
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        }
        OptionsSfx141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        if (g_widgetMgr.m_w4A30.m_active)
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
    } else if (m_list.pos == 2) {
        goto rebuild;
    } else if (m_list.pos == 1) {
        m_6ec = 0;
        if (m_6e8 == 0) {
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        } else {
            int region = *(int *)((char *)this + 0xfc + m_6e8 * 4);
            CgsID pick = PickRandomTrackInRegion(region);
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
            for (int i = 0; i < g_game.trackList.count; i++) {
                CgsID id = g_game.trackList.ids[i];
                if (IsTrackOpen(id) && g_game.trackList.GetRegion(id) == region) {
                    *(CgsID *)&m_pairs[*(int *)((char *)this + 0x210)] = id;
                    int t = FindTrackIndex(id);
                    int text = t > -1 ? g_optionTextIds[t] : 0x4e9;
                    *(int *)((char *)this + 0x1c0 + *(int *)((char *)this + 0x210) * 4) = text;
                    (*(int *)((char *)this + 0x210))++;
                }
            }
        }
    rebuild:
        switch (m_mode) {
        case 0:
            Func_9AFE0();
            break;
        case 1:
            Func_9B530();
            break;
        }
    }
    if (m_list.pos != 0)
        return;
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;        w.Func_D5DA0(flags, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        // ShowTextPanel (frontend/textpanel.h) written out: the header inline is declined here (esc153: called
        // out of line, 186 vs 223 instructions).
        // esc153: the texture is read twice (ShowTextPanel's root for the panel, BuildText's for the box): the
        // copy `mov ebx,ecx` keeps the panel's in EBX and the text takes EDI.
        const unsigned short *text = g_textBank->strings[textId];
        float height = s_panelSize.x - 16.0f;
        int root = g_feTexDict.m_textureId;
        {
            g_widgetMgr.m_w4A30.m_active = true;
            g_widgetMgr.m_w4A30.m_0B = false;
            int texture = g_feTexDict.m_textureId;
            PanelTextBoxOffset();
            g_feTextBoxParams.scale = 1.0f;
            g_feTextBoxParams.font = g_font;
            g_feTextBoxParams.size = 26.0f;
            g_feTextBoxParams.a = -1;
            g_feTextBoxParams.b = -1;
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feTexDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer + 1);
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(height, &s_textPos, &s_textPivot, &g_feFade,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer);
        g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
        panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A2F90, &s_panelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 0x10;    w.Func_D5DA0(flags, 3);
}

// FUNCTION: 0x0009a8d0 ?Func_9A8D0@COnlineScreen3ABECC@@
// (esc153: MATCH from the written-out ShowTextPanel reading the texture twice (root for the panel, then BuildText's
// own read for the box: `mov ecx,[tex]; mov ebx,ecx`), SetupTextBox through the m_30 member, the anchor/size
// statics swapped to the game's 0x405300 anchor / 0x405308 size, pivot 0x4A2F90, and case 2 taking sel first)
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
        sel = &m_6f0;
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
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
    if (g_game.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != 0) {
        m_f4 = 0;
        OptionsSfx141440();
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
        OptionsSfx141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        if (g_widgetMgr.m_w4A30.m_active)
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
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;        w.Func_D5DA0(flags, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        // ShowTextPanel (frontend/textpanel.h) written out: the header inline is declined here (esc153: called
        // out of line, 186 vs 223 instructions).
        const unsigned short *text = g_textBank->strings[textId];
        float height = s_panelSize.x - 16.0f;
        int root = g_feTexDict.m_textureId;
        {
            g_widgetMgr.m_w4A30.m_active = true;
            g_widgetMgr.m_w4A30.m_0B = false;
            int texture = g_feTexDict.m_textureId;
            PanelTextBoxOffset();
            g_feTextBoxParams.scale = 1.0f;
            g_feTextBoxParams.font = g_font;
            g_feTextBoxParams.size = 26.0f;
            g_feTextBoxParams.a = -1;
            g_feTextBoxParams.b = -1;
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feTexDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer + 1);
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(height, &s_textPos, &s_textPivot, &g_feFade,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer);
        g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
        panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A2F90, &s_panelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 0x10;    w.Func_D5DA0(flags, 3);
}

// FUNCTION: 0x0009afe0 ?Func_9AFE0@COnlineScreen3ABECC@@ (NONMATCHING esc414 184 -> 114: body3's then-arm calls BodyDisabled FIRST (`char d3 = ..` before the title store; with it first in both arms' shared statements ours hoisted title/style above the branch, 136), and each body's style source (+0x11C, +0x210) read into a local before the title store, as the game schedules it (121, 114); same score: `if (n < 5) count = n; else count = 4`. Left: ours drops the `count = n` store as redundant (the game keeps `jb; mov [edi],4; jmp; mov [edi],ax`), the first BodyDisabled forwards the stored 5 (the game re-reads [ebx+0xc]), and the register homes that follow (5 in EDX vs ECX))
// Rebuilds the five-column option menu of the track page (mode 0 of the first column): the region list
// (one entry per region that has an open track, at +0xFC / +0x10C, count +0x11C), the header and the five
// bodies, then redraws the item values and sets the hint. Called from 0x995F0, 0x9A8D0 and 0x9AA39.
// The region loop (first ~100 instructions) agrees with the game. Differs: the game keeps the constant 5
// in ECX (header->columns and body->style) and re-reads the style byte from [ebx+0xc] in BodyDisabled
// where ours forwards 5 (same unresolved pattern as 0x9BBA0); the game lays the header count out as
// `jb else; mov [edi],4; jmp; else: mov [edi],ax` where ours moves the ax store out of line; the later
// bodies' stores follow. Tried: BodyDisabled stored first vs in field order with a hoisted local per
// body, `n < 5 ? n : 4` (worse: movzx/mov eax,4).
void COnlineScreen3ABECC::Func_9AFE0()
{
    CONV_STACK_THIS();
    char *p = (char *)this;
    *(int *)(p + 0xfc) = 3;
    *(int *)(p + 0x10c) = 0x2cb;
    *(int *)(p + 0x11c) = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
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
                if (TrackIdRegion(id) == region) {
                    *(int *)(p + 0xfc + *(int *)(p + 0x11c) * 4) = region;
                    int text;
                    switch (region) {
                    case 0: text = 0x2cc; break;
                    case 1: text = 0x2cd; break;
                    case 2: text = 0x2ce; break;
                    default: text = 0; break;
                    }
                    *(int *)(p + 0x10c + *(int *)(p + 0x11c) * 4) = text;
                    (*(int *)(p + 0x11c))++;
                    break;
                }
            }
        }
    }
    SMenuHeader *header = (SMenuHeader *)(p + 4);
    unsigned short n = header->count;
    header->columns = 5;
    if (n >= 5)
        header->count = 4;
    else
        header->count = n;
    SMenuBody *body = (SMenuBody *)(p + 8);
    body->title = g_textBank->strings[0x2b9];
    body->items = (void *)g_fe_393758;
    body->style = 5;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = (int)(p + 0x98);
    body->m_04 = 0;
    SMenuBody *body2 = (SMenuBody *)(p + 0x1c);
    char d2 = BodyDisabled(body, m_mode);
    unsigned char n2 = (unsigned char)*(int *)(p + 0x11c);    // esc414: read before the title store, as the game
    body2->title = g_textBank->strings[0x2ad];
    body2->items = p + 0x10c;
    body2->style = n2;
    body2->kind = 4;
    body2->m_0e = d2;
    body2->m_10 = 0;
    body2->m_04 = 0;
    SMenuBody *body3 = (SMenuBody *)(p + 0x30);
    if (*(int *)(p + 0x210) > 1) {
        char d3 = BodyDisabled(body, m_mode);
        unsigned char n3 = (unsigned char)*(int *)(p + 0x210);
        body3->title = g_textBank->strings[0x2ba];
        body3->style = n3;
        body3->m_0e = d3;
    } else {
        unsigned char n3 = (unsigned char)*(int *)(p + 0x210);
        body3->title = g_textBank->strings[0x2ba];
        body3->style = n3;
        body3->m_0e = 1;
    }
    body3->items = p + 0x1c0;
    body3->kind = 4;
    body3->m_10 = 0;
    body3->m_04 = 0;
    SMenuBody *body4 = (SMenuBody *)(p + 0x44);
    char d4 = BodyDisabled(body, m_mode);
    body4->title = g_textBank->strings[0x2bc];
    body4->items = p + 0x94;
    body4->style = (unsigned char)(p[0x96] - p[0x94]);
    body4->kind = 5;
    body4->m_0e = d4;
    body4->m_10 = 0;
    body4->m_04 = 0;
    BuildOptionList();
    SMenuBody *body5 = (SMenuBody *)(p + 0x58);
    char d5 = BodyDisabled(body, m_mode);
    body5->title = g_textBank->strings[0x2be];
    body5->items = p + 0xa0;
    body5->style = (unsigned char)m_count;
    body5->kind = 4;
    body5->m_0e = d5;
    body5->m_10 = 0;
    body5->m_04 = 0;
    if (g_widgetMgr.m_w0B9C.m_active)
        g_widgetMgr.m_w0B9C.Release();
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    if (m_6f4 >= m_count)
        m_6f4 = 0;
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, m_mode, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, m_6e8, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, m_6ec, g_fe_572104[type]);
    bool on;
    if (g_game.trackList.IsEnabled(*(CgsID *)&m_pairs[m_6ec])) {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, g_fe_572104[type]);
        on = false;
    } else {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, m_6f0, g_fe_572104[type]);
        on = !BodyDisabled(body, m_mode);
    }
    g_widgetMgr.m_w0B9C.SetItemEnabled(3, on);
    type = g_widgetMgr.m_w0B9C.Items()[4].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(4, m_6f4, g_fe_572104[type]);
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags | 0x10, 3);
    }
}

// FUNCTION: 0x0009b530 ?Func_9B530@COnlineScreen3ABECC@@ (NONMATCHING esc414 322 -> 283 with 0x9afe0's body fixes: BodyDisabled first in body3's then-arm, style sources read before the title stores)
// NONMATCHING: the game holds the constant 0 in ESI from entry (cmp eax,esi in the region loops, so
// g_game.trackList.count is reloaded each pass; ours hoists it into ESI), re-reads the body style byte from
// [ebx+0xc] in BodyDisabled where ours folds the constant 5, and computes the disabled byte before the
// title/style stores of the body3 then-arm; same unresolved pattern as 0x9AFE0/0x9BBA0.
// tried: volatile style read inside BodyDisabled (no gain); 9AFE0's region loop shape.
// w55b (283 unchanged): the same zero-register split in all three of 0x9B530 / 0x9BBA0 / 0x9BF20: the game has the
// zero constant in a callee-saved register (ESI here, EBX there) from entry and compares through it (`cmp eax,esi`
// for `f < 0`, `cmp byte [..],bl`, region = 0 stored from the register), so nothing else (count) gets the register;
// ours takes the zero late (`xor esi,esi` after the loops) and loads count into ESI. conv of every callee is SAME,
// stand-ins are not the cause. Not tried: a source form that makes the zero a shared value from entry.
// w58d (283 unchanged): the competitor for ESI is the hoisted g_game.trackList.count (ours `mov esi,[count]` before the
// region loop); VC hoists a global across an opaque call in a probe too, and the driver's escape of &g_game.trackList does not
// matter. In 0xCF2E0 the zero formed once the OTHER web that held the register was changed (batches/w58d.md): look for a
// source form that makes the three loops re-read count, not for more zero uses.
// Rebuilds the seven-column option menu of the track page (region list as in 0x9AFE0, then the header and
// the seven bodies, the item values and the hint). Called from 0x995F0, 0x9A3A0 and 0x9A8D0.
void COnlineScreen3ABECC::Func_9B530()
{
    CONV_STACK_THIS();
    char *p = (char *)this;
    *(int *)(p + 0xfc) = 3;
    *(int *)(p + 0x10c) = 0x2cb;
    *(int *)(p + 0x11c) = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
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
                if (TrackIdRegion(id) == region) {
                    *(int *)(p + 0xfc + *(int *)(p + 0x11c) * 4) = region;
                    int text;
                    switch (region) {
                    case 0: text = 0x2cc; break;
                    case 1: text = 0x2cd; break;
                    case 2: text = 0x2ce; break;
                    default: text = 0; break;
                    }
                    *(int *)(p + 0x10c + *(int *)(p + 0x11c) * 4) = text;
                    (*(int *)(p + 0x11c))++;
                    break;
                }
            }
        }
    }
    SMenuHeader *header = (SMenuHeader *)(p + 4);
    unsigned short n = header->count;
    header->columns = 7;
    if (n >= 7)
        header->count = 6;
    else
        header->count = n;
    SMenuBody *body = (SMenuBody *)(p + 8);
    body->title = g_textBank->strings[0x2b9];
    body->items = (void *)g_fe_393758;
    body->style = 5;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = (int)(p + 0x98);
    body->m_04 = 0;
    SMenuBody *body2 = (SMenuBody *)(p + 0x1c);
    char d2 = BodyDisabled(body, m_mode);
    unsigned char n2 = (unsigned char)*(int *)(p + 0x11c);    // esc414: read before the title store, as the game
    body2->title = g_textBank->strings[0x2ad];
    body2->items = p + 0x10c;
    body2->style = n2;
    body2->kind = 4;
    body2->m_0e = d2;
    body2->m_10 = 0;
    body2->m_04 = 0;
    SMenuBody *body3 = (SMenuBody *)(p + 0x30);
    if (*(int *)(p + 0x210) > 1) {
        char d3 = BodyDisabled(body, m_mode);
        unsigned char n3 = (unsigned char)*(int *)(p + 0x210);
        body3->title = g_textBank->strings[0x2ba];
        body3->style = n3;
        body3->m_0e = d3;
    } else {
        unsigned char n3 = (unsigned char)*(int *)(p + 0x210);
        body3->title = g_textBank->strings[0x2ba];
        body3->style = n3;
        body3->m_0e = 1;
    }
    body3->items = p + 0x1c0;
    body3->kind = 4;
    body3->m_10 = 0;
    body3->m_04 = 0;
    SMenuBody *body4 = (SMenuBody *)(p + 0x44);
    char d4 = BodyDisabled(body, m_mode);
    body4->title = g_textBank->strings[0x2bc];
    body4->items = p + 0x94;
    body4->style = (unsigned char)(p[0x96] - p[0x94]);
    body4->kind = 5;
    body4->m_0e = d4;
    body4->m_10 = 0;
    body4->m_04 = 0;
    BuildOptionList();
    SMenuBody *body5 = (SMenuBody *)(p + 0x58);
    char d5 = BodyDisabled(body, m_mode);
    body5->title = g_textBank->strings[0x2bf];
    body5->items = p + 0xa0;
    body5->style = (unsigned char)m_count;
    body5->kind = 4;
    body5->m_0e = d5;
    body5->m_10 = 0;
    body5->m_04 = 0;
    SMenuBody *body6 = (SMenuBody *)(p + 0x6c);
    char d6 = BodyDisabled(body, m_mode);
    body6->title = g_textBank->strings[0x2c0];
    body6->items = p + 0xa0;
    body6->style = (unsigned char)m_count;
    body6->kind = 4;
    body6->m_0e = d6;
    body6->m_10 = 0;
    body6->m_04 = 0;
    SMenuBody *body7 = (SMenuBody *)(p + 0x80);
    char d7 = BodyDisabled(body, m_mode);
    body7->title = g_textBank->strings[0x2c3];
    body7->items = 0;
    body7->style = 0;
    body7->kind = 6;
    body7->m_0e = d7;
    body7->m_10 = 0;
    body7->m_04 = 0;
    if (g_widgetMgr.m_w0B9C.m_active)
        g_widgetMgr.m_w0B9C.Release();
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    if (m_6f4 >= m_count)
        m_6f4 = 0;
    if (m_6f8 >= m_count)
        m_6f8 = 0;
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, m_mode, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, m_6e8, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, m_6ec, g_fe_572104[type]);
    bool on;
    if (g_game.trackList.IsEnabled(*(CgsID *)&m_pairs[m_6ec])) {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, g_fe_572104[type]);
        on = false;
    } else {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, m_6f0, g_fe_572104[type]);
        on = !BodyDisabled(body, m_mode);
    }
    g_widgetMgr.m_w0B9C.SetItemEnabled(3, on);
    type = g_widgetMgr.m_w0B9C.Items()[4].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(4, m_6f4, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[5].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(5, m_6f8, g_fe_572104[type]);
    type = g_widgetMgr.m_w0B9C.Items()[6].type;
    if (m_6fc == 1) {
        if (type == 6)
            g_widgetMgr.m_w0B9C.SetItem(6, 0, g_fe_572104[6]);
    } else {
        if (type == 6)
            g_widgetMgr.m_w0B9C.SetItem(6, 1, g_fe_572104[6]);
    }
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags | 0x10, 3);
    }
}

// FUNCTION: 0x0009bba0 ?Func_9BBA0@COnlineScreen3ABECC@@ (NONMATCHING block structure matches; game keeps 0 in EBX (cmp [mem],bl) and re-reads the body style byte from [ebp+0xc] where ours forwards the constant 5 and uses ESI/DL, header pointer in ESI vs direct [edi+4] stores, IsLocked loop temps (bl/test) differ; tried: do-while loop (rolled like the game), IsLocked helper, char-valued BodyDisabled, mode2 store-0-then-1)
// w55b (342 unchanged): conv of every callee is SAME (PickRandomUnlocked's 7-byte stand-in vs the real 0x8D630 is not
// the cause: the real body, harness/flow/flow_019.drv.cpp's, was not linked). The game's IsLocked loop is
// `cmp byte [eax+0x44D068],bl; sete cl; cmp cl,bl` with the zero in EBX from entry (`xor ebx,ebx` before the mode
// test, mode2's initial store `mov [esp+0x13],bl`); the matching PickRandomUnlocked 0x8D630 has `mov bl,[..];
// test bl,bl` instead, so the zero register is specific to this function (see 0x9B530's note).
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
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags | 0x10, 3);
    }
}

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// FUNCTION: 0x0009bf20 ?Func_9BF20@@YGXPAVCOnlineScreen3ABECC@@_K@Z (NONMATCHING w34b: the game's tail is CIdList::IsEnabled expanded (`return enabled[i] != 0` in the find loop, `return true` when absent: setne al / test al,al / je, no `idx < 0` test); writing it that way (forceinline helper or a bool flag) gives the tail's shape but moves the zero into EBX and the track loop's i/count into registers: 214 -> 258, reverted; `list[i]` instead of the walked pointer in the first loop 233. Older: esc424: the harness's conv DIFF on CgsIDToString 0x1AECC0 (ours regs[edx ebx edi]) is a false positive: our real body reads EDX/EBX after __aulldvrm, which returns the remainder in EBX:ECX; not a stand-in lever. In the track loop the game loads tid (esi/ebx) before the count and does not pad the inner find loop's head (ours: count first, `jmp` over a pad into the loop). Older: path-2 loop: the game loads count first and computes the pair pointer after the id loads, and the track loop's count reload / loop entry differ (ours hoists the count load and jumps into the find loop); tried: pointer walks, CgsID compare, hoisted tid/i, guard+do-while (worse))
// w55b (214 unchanged; its score is mostly branch-offset rows): `g_game.trackList.Find(tid) < 0` for the find loop
// calls CIdList::Find out of line (331, the game expands the loop); the head difference of the track loop is that
// ours keeps i/count in registers across the back edge (jumps into the loop after the reloads) where the game
// reloads both from [esp+0x2c] / [0x4d3004] at the loop head.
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
        if (*lq == TrackIdRegion(id)) {
            unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_w0B9C.SetItem(1, k, g_fe_572104[type]);
            screen->m_6e8 = k;
            break;
        }
    }
    int region = *(int *)(p + 0xfc + screen->m_6e8 * 4);
    *(int *)(p + 0x210) = 1;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID tid = g_game.trackList.ids[i];
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == tid) {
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
            if (TrackIdRegion(tid) == region) {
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
    g_widgetMgr.m_w0B9C.SetItemEnabled(2, true);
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
    for (int j = 0; j < g_game.trackList.count; j++) {
        if (g_game.trackList.ids[j] == id) {
            idx = j;
            break;
        }
    }
    if (idx < 0 || g_game.trackList.enabled[idx] != 0) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, g_fe_572104[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, BodyDisabled((const SMenuBody *)(p + 8), screen->m_mode) != 0);
    } else {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, screen->m_6f0, g_fe_572104[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, true);
    }
}

// Screen fields the open routine pokes (beyond the named ones in the class).
#define ONL_FLD(T, base, off) (*(T *)((char *)(base) + (off)))
// The lobby game record's fields as the open routine reads them.
#define ONL_GAME(T, game, off) (*(T *)((char *)(game) + (off)))

// The lobby game's track id: low dword at +0xC, high dword at +0x20.
static __forceinline CgsID OnlGameTrack(void *game)
{
    union { struct { unsigned lo, hi; } p; CgsID id; } u;
    u.p.lo = ONL_GAME(unsigned, game, 0xC);
    u.p.hi = ONL_GAME(unsigned, game, 0x20);
    return u.id;
}

// The tail shared by the first-open paths: the picked track against the unlocked list, then the pick bar item.
static __forceinline void OpenScreenPickTail(COnlineScreen3ABECC *screen)
{
    if (g_game.trackList.IsEnabled(*(CgsID *)&screen->m_pairs[screen->m_6ec])) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, g_fe_572104[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, false);
    } else {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, screen->m_6f0, g_fe_572104[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, true);
    }
}

// FUNCTION: 0x000995f0 ?OpenOnlineScreen995F0@@YG_NPAX0_N@Z (NONMATCHING prologue, heap bump, every call and the switch/jump-table layout follow the disassembly; differs in: the game stores the SetCurrentScreen globals right after the heap bump and before the +0xEC store/textBank load (ours sinks them below), the zero register is ESI in the game (EDI here, request/2 swap), Func_9BF20/FindTrackIndex get the two track dwords pushed straight from the record (+0xC/+0x20) where ours still or-combines a 64-bit value, and the two copies of the pick tail (flag arm / non-flag arm) are laid out differently; tried: heap local, union id build, SetCurrentScreen first)
// Opens the online game-setup screen for the lobby game record `request` (EAX); `screen` and `flag` are on the
// stack (ret 8). flag: host / join caption and result code. Returns true.
bool __stdcall OpenOnlineScreen995F0(void *request, void *screenArg, bool flag)
{
    COnlineScreen3ABECC *screen = (COnlineScreen3ABECC *)screenArg;
    SetCurrentScreen(screen);
    unsigned short *title = g_feTextHeap;
    g_feTextHeap += 3;
    ONL_FLD(unsigned short *, screen, 0xEC) = title;
    if (flag) {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x417]);
        ONL_FLD(int, screen, 0xF8) = 0x2C4;
    } else {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x8F]);
        ONL_FLD(int, screen, 0xF8) = 0x2AC;
    }
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    ONL_FLD(void *, screen, 0xF0) = request;
    screen->m_f4 = 0;
    screen->m_mode = ONL_GAME(int, request, 0x14);
    screen->m_6f0 = ONL_GAME(unsigned char, request, 0x1F);
    screen->m_6fc = ONL_GAME(char, request, 0x1A) == 1;
    screen->m_6e8 = 0;
    screen->m_6ec = 0;
    ONL_FLD(int, screen, 0x1C0) = 0x2CB;
    *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
    ONL_FLD(int, screen, 0x210) = 1;
    ONL_FLD(short, screen, 0x94) = 1;
    ONL_FLD(short, screen, 0x96) = 6;
    ONL_FLD(bool, screen, 0x98) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) > 6;
    ONL_FLD(bool, screen, 0x99) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) > 6;
    ONL_FLD(bool, screen, 0x9A) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) != 2;
    ONL_FLD(bool, screen, 0x9B) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) != 2;
    ONL_FLD(char, screen, 0x9C) = 0;
    if (ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) > 6)
        screen->m_mode = 4;
    if (ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) != 2) {
        if (screen->m_mode == 2 || screen->m_mode == 3)
            screen->m_mode = 0;
    }
    ONL_FLD(short, screen, 4) = 0;
    ONL_FLD(short, screen, 6) = 5;
    screen->BuildOptionList();
    screen->m_6f4 = 0;
    screen->m_6f8 = 0;
    for (int i = 0; i < screen->m_count; i++) {
        if (screen->m_optionIds[i] == ONL_GAME(unsigned char, ONL_FLD(void *, screen, 0xF0), 0x1D))
            screen->m_6f4 = i;
        if (screen->m_optionIds[i] == ONL_GAME(unsigned char, ONL_FLD(void *, screen, 0xF0), 0x19))
            screen->m_6f8 = i;
    }
    switch (screen->m_mode) {
    case 0:
        screen->Func_9AFE0();
        break;
    case 1:
        screen->Func_9B530();
        break;
    case 2:
    case 3:
    case 4:
        screen->Func_9BBA0();
        break;
    }
    if (flag) {
        screen->m_6ec = 0;
        switch (screen->m_mode) {
        case 0:
        case 1:
            *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
            OpenScreenPickTail(screen);
            return true;
        case 2:
        case 3:
        case 4:
            *(CgsID *)((char *)screen + 0x218) = PickRandomUnlocked();
            return true;
        }
    } else {
        switch (screen->m_mode) {
        case 0:
        case 1:
            if (screen->m_701) {
                if (screen->m_702)
                    *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
                else
                    Func_9BF20(screen, OnlGameTrack(ONL_FLD(void *, screen, 0xF0)));
            } else if (screen->m_702) {
                void *game = ONL_FLD(void *, screen, 0xF0);
                int region = GetTrackRegion(FindTrackIndex(OnlGameTrack(game)));
                CgsID pick = PickRandomTrackInRegion(region);
                *(CgsID *)&screen->m_pairs[0] = pick;
                int i = 0;
                const int *regions = &ONL_FLD(int, screen, 0xFC);
                do {
                    if (regions[i] == g_game.trackList.GetRegion(pick))
                        break;
                    i++;
                } while (i < 4);
                if (i < 4) {
                    unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
                    if (type != 0 && type != 6)
                        g_widgetMgr.m_w0B9C.SetItem(1, i, g_fe_572104[type]);
                    screen->m_6e8 = i;
                }
                g_widgetMgr.m_w0B9C.SetItemEnabled(1, true);
            } else {
                Func_9BF20(screen, OnlGameTrack(ONL_FLD(void *, screen, 0xF0)));
            }
            OpenScreenPickTail(screen);
            return true;
        case 2:
        case 3:
        case 4:
            if (screen->m_702)
                *(CgsID *)((char *)screen + 0x218) = PickRandomUnlocked();
            else
                Func_9BF20(screen, ONL_GAME(CgsID, ONL_FLD(void *, screen, 0xF0), 0x24));
            return true;
        }
    }
    return true;
}
