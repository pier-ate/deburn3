// Online screen C_vt_003ABECC (config/tu_split.csv tu 256, 0x99510-0x9C330; no .CRT$XCU segment).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"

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
