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

extern CBuddyClient g_buddyClient;      // 0x0057C1CC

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
