// Front-end widget C_vt_003AB560 (config/tu_split.csv tu 286, 0xBAB00-0xBC4F0, .CRT$XCU segment
// 271: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB560.h"
#include "frontend/fesprite.h"
#include <string.h>
#include "cg1/buddyclient.h"
#include "frontend/fetextpos.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"

#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "cg1/unicode.h"

extern CBuddyClient g_buddyClient;      // 0x0057C1CC
extern CVec4 g_feColourSelected;        // 0x00557890
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60 (sprite=ESI)

// FUNCTION: 0x000bbb10
// Slot 1: free the sprites (three layers) and the root node.
void C_vt_003AB560::Release()
{
    m_active = false;
    if (m_E70)
        g_feTexDict.Free(m_E70, m_layer);
    if (m_E7C)
        g_feTexDict.Free(m_E7C, m_layer + 1);
    if (m_E6C)
        g_feTexDict.Free(m_E6C, m_layer + 2);
    m_E6C = 0;
    m_E7C = 0;
    m_E70 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

// FUNCTION: 0x000bbb90 ?Func_BBB90@C_vt_003AB560@@QAEXH@Z (NONMATCHING register homes: game keeps the zero in ESI and the loop index in EBX with count/online in memory; ours puts zero in EBX and spills the index; frame 0xC8 vs 0xB8; tried: while-loop vs for-loop bounded name copy, shared vs per-loop index)
// Refreshes the roster page: the nine visible entries (name, state text, colour) from the buddy
// library, the online count (with a sound cue when it changes), the list cursor and the scroll.
// `keepCursor` false: follow the entry that had the cursor by its name.
void C_vt_003AB560::Func_BBB90(int keepCursor)
{
    int newPos = m_list.pos;
    unsigned short saved[16];
    {
        const unsigned short *s = m_nameB[newPos];
        unsigned short *d = saved;
        unsigned short *end = saved + 15;
        for (; d < end; s++, d++) {
            *d = *s;
            if (!*s)
                goto copied;
        }
        *end = 0;
    copied:;
    }
    for (int i = 0; i < 9; i++) {
        *m_nameB[i] = 0;
        *m_nameA[i] = 0;
        m_names[i].text = m_nameA[i];
        m_rows[i].m_00 = 0;
        m_rows[i].m_0C = 0;
    }

    char name[0x14];
    int state;
    int count = BuddyApiRosterCount(g_buddyClient.m_ref);
    int online = 0;
    int i;
    for (i = 0; i < count; i++) {
        BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
        if (e)
            strncpy(name, BuddyRosterName(e), 0x10);
        g_buddyClient.GetBuddyState(name, &state);
        if (state == 0)
            online++;
    }

    if (m_online >= 0) {
        char mark = 0x3C;
        if (online < m_online && !g_sfx.m_busy) {
            g_sfx.Play(g_sfx.m_channelB, 0x565A446C20BEF600ui64, 0.3f, 1.0f, false, 0.0f);
            g_sfx.m_busy = mark;
        }
        if (online > m_online && !g_sfx.m_busy) {
            g_sfx.Play(g_sfx.m_channelB, 0x565A446C12F79E00ui64, 0.5f, 1.0f, false, 0.0f);
            g_sfx.m_busy = mark;
        }
    }
    m_online = online;

    bool known;
    char text[0x64];
    for (i = m_scroll; i < count && i < m_scroll + 9; i++) {
        BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
        if (e)
            strncpy(name, BuddyRosterName(e), 0x10);
        int unused;
        g_buddyClient.GetBuddyState(name, &state);
        int err;
        BuddyRosterT *a = BuddyApiFind(g_buddyClient.m_ref, name);
        if (!a) {
            err = 5;
        } else {
            BuddyRosterStatusText(a, text);
            int r = g_buddyClient.GetBuddyState(name, &unused);
            if (r) {
                strncpy(text, "Offline", 0x64);
                err = r;
            } else {
                err = text[0] ? 0 : 0x11;
            }
        }
        known = err == 0;
        bool pending;
        BuddyRosterT *b = BuddyApiFind(g_buddyClient.m_ref, name);
        if (!b)
            pending = false;
        else
            pending = BuddyRosterFlag(b) == 1;

        int row = i - m_scroll;
        m_rows[row].m_0C = 0;
        if (pending) {
            m_names[row].text = g_textBank->strings[0x64 / 4];
        } else if (state == 0) {
            m_names[row].text = g_textBank->strings[0x54 / 4];
        } else if (state > 0 && state <= 5) {
            if (known) {
                Utf8ToUnicode(text, m_nameA[row], 0x64);
                m_names[row].text = m_nameA[row];
            } else {
                m_names[row].text = g_textBank->strings[0x58 / 4];
            }
        }
        Utf8ToUnicode(name, m_nameB[row], 0x10);
        bool selected = row == m_list.pos;
        if (pending) {
            m_states[row].colour.v = g_feColourHighlight.v;
            m_names[row].colour.v = g_feColourHighlight.v;
            if (selected) {
                m_states[row].colour *= 1.2f;
                m_names[row].colour *= 1.2f;
            }
        } else if (selected) {
            m_names[row].colour.v = g_feColourSelected.v;
            m_states[row].colour.v = g_feColourSelected.v;
        } else {
            m_names[row].colour.v = g_feFade.colour.v;
            m_states[row].colour.v = g_feFade.colour.v;
        }
        if (!keepCursor) {
            const unsigned short *p = m_nameB[row];
            const unsigned short *q = saved;
            for (;;) {
                unsigned short x = *p;
                if (x == 0) {
                    if (*q == 0)
                        newPos = row;
                    break;
                }
                unsigned short y = *q;
                if (y == 0 || x < y || x > y)
                    break;
                p++;
                q++;
            }
        }
    }

    if (m_E7C == 0 && count > 0) {
        m_list.pos = 0;
        m_list.count = count;
    } else if (m_E7C != 0) {
        if (BuddyApiRosterCount(g_buddyClient.m_ref) == 0) {
            g_feTexDict.FreeInline(m_E7C, m_layer + 1);
            m_E7C = 0;
        }
    }
    if (newPos < count) {
        m_list.pos = newPos;
        m_list.count = count < 9 ? count : 9;
        Func_BC3E0();
    } else if (count > 0) {
        if (count < 9) {
            m_list.pos = count - 1;
            m_list.count = count;
        } else {
            m_list.pos = 8;
            m_list.count = 9;
        }
        Func_BC3E0();
    }
    FeSpriteFunc_1C4A60(m_E6C);
}

// FUNCTION: 0x000bc2f0
// Menu-pad navigation of the buddy list: returns true when the selection or the scroll changed.
bool C_vt_003AB560::Func_BC2F0()
{
    if (!m_E84 || !m_E7C)
        return false;
    int old = m_list.pos;
    if (g_race.input.MenuUp(0)) {
        if (m_list.pos != 0) {
            m_list.pos--;
            Func_BC3E0();
            g_sfx.Func_141400();
        } else if (m_scroll > 0) {
            m_scroll--;
            Func_BBB90(1);
            Func_BC3E0();
            g_sfx.Func_141400();
            return true;
        }
    } else if (g_race.input.MenuDown(0)) {
        if (m_list.Next()) {
            Func_BC3E0();
            g_sfx.Func_141400();
        } else {
            int count = BuddyApiRosterCount(g_buddyClient.m_ref);
            if (m_list.pos < count - m_scroll - 1) {
                m_scroll++;
                Func_BBB90(1);
                Func_BC3E0();
                g_sfx.Func_141400();
                return true;
            }
        }
    }
    if (old == m_list.pos)
        return false;
    Func_BBB90(0);
    return true;
}

// FUNCTION: 0x000bc3e0 ?Func_BC3E0@C_vt_003AB560@@QAEXXZ (NONMATCHING the frame slots of the anchor and pivot CVec2 are swapped (game: out of FeTextCharPos/pivot at ebp-0x18, anchor ebp-0x10) and the g_fe_406788 load is scheduled before the second call's result copy; tried: separate/shared posTmp and pivot, declaration orders, field-wise vs CVec2 pivot stores)
// Re-anchor the highlight sprite on the selected entry's text.
void C_vt_003AB560::Func_BC3E0()
{
    if (!m_E7C)
        return;
    CVec2 pivot;
    CVec2 anchor = *FeTextCharPos(m_E6C, &pivot, m_list.pos + 1);
    anchor.x = 7.0f;
    CVec2 sizeTmp;
    CVec2 size = *FeTextCharSize(m_E6C, &sizeTmp, m_list.pos + 1);
    size.x = g_fe_406788 - 4.0f;
    pivot.x = 0.0f;
    pivot.y = 0.0f;
    m_E7C->SetupText(&anchor, &pivot, &size, 0x20, 0.0f);
}

// FUNCTION: 0x000bc490
// Copies the name of the selected roster entry into `out` (CBuddyClient::GetBuddyName inlined).
bool C_vt_003AB560::Func_BC490(char *out)
{
    int index = m_list.pos + m_scroll;
    int err;
    BuddyRosterT *entry = BuddyApiGetRoster(g_buddyClient.m_ref, index);
    if (entry == 0) {
        err = 5;
    } else {
        strncpy(out, BuddyRosterName(entry), 0x10);
        err = 0;
    }
    return err == 0;
}
