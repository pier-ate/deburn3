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
#include "frontend/fedraw.h"            // DrawFeIcon
#include "cg1/fenode.h"                 // FeDrawIconTextAt
#include "net/fesprites.h"              // DrawFePanelEx
#include "frontend/fecommon.h"          // g_feTextureId, g_feCameraTarget
#include "frontend/C_vt_003AB5D8.h"     // g_feIconUVs
#include "game/eventrequest.h"          // g_carSlots

extern CBuddyClient g_buddyClient;      // 0x0057C1CC
extern CVec4 g_feColourSelected;        // 0x00557890
extern CVec4 g_feListColour;            // 0x00557980
extern CFont *g_fontSmall;              // 0x004D6188
extern int g_46469C;                    // 0x0046469C (texture of the second icon)
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60 (sprite=ESI)
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);       // 0x1C4750
extern "C" int BuddyRosterHasMessage(BuddyRosterT *entry);     // 0x211460 (placeholder name; non-LTCG, caller-pop)

// The texture index of a car-slot icon (g_carSlots+0x5F0..0x60C hold one per state).
static inline void SetWhite(CVec4 &v) { v.x = 1.0f; v.y = 1.0f; v.z = 1.0f; v.w = 1.0f; }
static inline int CarSlotIcon(int offset) { return *(int *)((char *)&g_carSlots + offset); }

// FUNCTION: 0x000bab00 ?Func_BAB00@C_vt_003AB560@@QAEXH@Z NONMATCHING
// NONMATCHING: frame (0x74, and esp,-16), prologue and the name-buffer chain match; the rest differs in
// scheduling. The game loads g_feTextureId after the chain (we hoist it), builds the root's fields
// through the node pointer after `add eax,8` (we fold the +8 into the offsets), and routes the panel's
// size/pivot/anchor through CVec2 stack temporaries (esp+0x10..0x1c) where we fold the zero pivot.
// Tried: pointer-chain vs indexed buffer layout (chain matches), if(block) vs if(block==0)/taken
// variable for the root alloc, field-wise vs CVec2 root stores. 3 attempts; permuter candidate.
// The cell table rows (draw 0x1C3750/0x1C4750, icons 0x1C4A00) follow the disassembly.
// Activate: lays the nine name buffers out in `arg`, builds the root, the panel and the table of
// icon/name/state cells, then fills the first page from the buddy library.
void C_vt_003AB560::Func_BAB00(int arg)
{
    m_active = true;
    m_0B = false;
    {
        char *buf = (char *)arg;
        for (int i = 0; i < 9; i++) {
            m_nameA[i] = (unsigned short *)buf;
            buf += 0xC8;
            m_nameB[i] = (unsigned short *)buf;
            buf += 0x20;
        }
        m_E68 = (unsigned short *)buf;
    }
    int tex = g_feTexDict.m_textureId;
    m_scroll = 0;
    m_E84 = false;
    m_E7C = 0;
    m_list.pos = 0;
    m_list.count = 1;
    CFeBlockList *rl = (CFeBlockList *)(tex + 0x40);
    CFeBlock *block = rl->heap->freeList;
    CFeBlock *taken;
    if (block == 0) {
        taken = 0;
    } else {
        rl->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (rl->used) {
            block->next = rl->used;
            rl->used->prev = block;
        } else {
            block->next = 0;
        }
        rl->used = block;
        taken = block;
    }
    CFeSpriteDef *root = (CFeSpriteDef *)(taken + 1);
    *(int *)((char *)root + 0x48) = tex;
    root->pos.x = 0.0f;
    root->pos.y = 0.0f;
    root->size.x = 1.0f;
    root->size.y = 1.0f;
    SetWhite(root->colour);
    m_root = root;
    m_root->pos.x = 0.0f;
    m_root->pos.y = 0.0f;
    m_root->size.x = 1.0f;
    m_root->size.y = 1.0f;
    SetWhite(m_root->colour);
    root->pos.x = g_fe_406790;
    root->pos.y = g_fe_406794;

    CFeSpriteDef *panel = g_feTexDict.Alloc((int)m_root, m_layer);
    m_E70 = panel;
    panel->invSize.x = 1.0f / g_fe_406780;
    panel->invSize.y = 1.0f / g_fe_406784;
    panel->m_28 = 0x1F;
    panel->m_2C = 0.0f;
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(0.0f, 0.0f);
    CVec2 size(g_fe_406780, g_fe_406784);
    panel->size = size;
    panel->pos = anchor - pivot * size;
    panel->colour = *(CVec4 *)g_feCameraTarget;
    panel->draw = DrawFePanelEx;

    m_E6C = g_feTexDict.Alloc((int)m_root, m_layer + 2);
    CVec2 listPivot(0.0f, 0.0f);
    CVec2 listAnchor(0.0f, 0.0f);
    m_E6C->SetupAnchoredRect((const CVec2 *)&g_fe_406788, &listPivot, &m_table, &listAnchor, &g_feListColour);

    m_table.cells = &m_hdrRow;
    m_table.textEnd = m_E68;
    m_table.rowDims = &m_rowDims[0];
    m_table.colDims = &m_colDims[0];
    m_table.rows = 10;
    m_table.cols = 4;
    m_table.size.x = g_fe_406788;
    m_table.size.y = g_fe_40678C;
    m_colDims[0].a = 9.0f;
    m_colDims[1].a = 10.0f;
    m_colDims[2].a = 10.0f;
    m_colDims[3].a = 10.0f;
    m_colDims[0].b = 24.0f;
    m_colDims[0].c = true;
    m_colDims[1].b = 24.0f;
    m_colDims[1].c = true;
    m_colDims[2].b = 155.0f;
    m_colDims[2].c = false;
    m_colDims[3].b = 0.0f;
    m_colDims[3].c = true;
    int i;
    for (i = 0; i < 10; i++) {
        m_rowDims[i].a = 1.0f;
        m_rowDims[i].b = 24.0f;
        m_rowDims[i].c = false;
    }

    // Header row: two caption labels in the name and state columns.
    SBuddyRowText *hdr = (SBuddyRowText *)((char *)this + 0xDA0);
    for (int h = 0; h < 2; h++) {
        hdr[h].colour = g_feColourHighlight;
        hdr[h].height = 24.0f;
        hdr[h].font = g_fontSmall;
        hdr[h].text = g_textBank->strings[h ? 0x27 : 0x26];
        hdr[h].m_2C = 0;
        hdr[h].pivot = CVec2(0.0f, 0.5f);
    }
    m_hdrRow.cell[0].draw = 0;
    m_hdrRow.cell[0].drawText = 0;
    m_hdrRow.cell[0].data = 0;
    m_hdrRow.cell[2].draw = (void *)DrawFeCellFitB;
    m_hdrRow.cell[2].drawText = (void *)FeDrawCellText;
    m_hdrRow.cell[2].data = (char *)this + 0xD80;
    m_hdrRow.cell[3].draw = (void *)DrawFeCellFitB;
    m_hdrRow.cell[3].drawText = (void *)FeDrawCellText;
    m_hdrRow.cell[3].data = (char *)this + 0xDD0;

    for (i = 0; i < 9; i++) {
        SBuddyIcon &ic = m_icons[i];
        SetWhite(ic.colour);
        ic.size = CVec2(24.0f, 24.0f);
        ic.pivot = CVec2(0.5f, 0.5f);
        ic.uv0 = g_feIconUVs[0].uv0;
        ic.uv1 = g_feIconUVs[0].uv1;
        ic.texture = CarSlotIcon(0x5FC);
        SBuddyIcon &ic2 = m_icons2[i];
        SetWhite(ic2.colour);
        ic2.size = CVec2(21.0f, 14.0f);
        ic2.pivot = CVec2(0.0f, 0.5f);
        ic2.uv0 = g_feIconUVs[4].uv0;
        ic2.uv1 = g_feIconUVs[4].uv1;
        ic2.texture = g_46469C;
        SBuddyRowText &nm = m_names[i];
        nm.colour = g_feFade.colour;
        nm.pivot = CVec2(0.0f, 0.0f);
        nm.height = 24.0f;
        nm.font = g_fontSmall;
        nm.text = m_nameA[i];
        nm.m_2C = 0;
        SBuddyRowText &st = m_states[i];
        st.colour = g_feFade.colour;
        st.pivot = CVec2(0.0f, 0.0f);
        st.height = 24.0f;
        st.font = g_fontSmall;
        st.text = m_nameB[i];
        st.m_2C = 0;
        *m_nameB[i] = 0;
        for (int j = 0; j < 4; j++) {
            SBuddyCell &c = m_rows[i].cell[j];
            if (j == 3) {
                c.draw = (void *)DrawFeCellFitB;
                c.drawText = (void *)FeDrawCellText;
                c.data = (char *)&m_names[i] - 0x20;
            } else if (j == 2) {
                c.draw = (void *)DrawFeCellFitB;
                c.drawText = (void *)FeDrawCellText;
                c.data = (char *)&m_states[i] - 0x20;
            } else if (j == 0) {
                c.draw = 0;
                c.drawText = (void *)FeDrawIconTextAt;
                c.data = &m_icons[i];
            } else if (j == 1) {
                c.draw = 0;
                c.drawText = (void *)FeDrawIconTextAt;
                c.data = &m_icons2[i];
            }
        }
    }
    m_online = -1;
    if (g_buddyClient.m_connected)
        Func_BBB90(0);
    else
        FeSpriteFunc_1C4A60(m_E6C);
    i = m_scroll;
    if (i < BuddyApiRosterCount(g_buddyClient.m_ref)) {
        char name[0x14];
        while (i < m_scroll + 9) {
            BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
            if (e)
                strncpy(name, BuddyRosterName(e), 0x10);
            BuddyRosterT *a = BuddyApiFind(g_buddyClient.m_ref, name);
            if (a && BuddyRosterMsgCount(a) > 0)
                m_hadMsg = true;
            i++;
            if (!(i < BuddyApiRosterCount(g_buddyClient.m_ref)))
                break;
        }
    }
}

// FUNCTION: 0x000bb320 ?Slot0@C_vt_003AB560@@UAEXH@Z NONMATCHING
// NONMATCHING: frame 0x3c vs the game's 0x5c and a different loop shape. The game keeps the "new
// message" flag in a stack byte initialised before the loop and builds the icon fields through eight
// CVec2 stack temporaries (one per branch: esp+0x18..0x54, from inlined icon setters), with one
// copy of the field stores per branch; we share one store block (index chosen by `icon`). Logic
// (flag order, g_carSlots+0x5F0..0x60C texture per state, the 0xEDFC0000 cue) follows the disassembly.
// Tried: 1 structure only (shared setter); the per-branch inline setters were not attempted.
// Per-frame poll of the roster: refreshes the page after a kick/state change, and for each visible
// entry picks the status icon (and plays a cue when a new message arrives).
void C_vt_003AB560::Slot0(int arg)
{
    if (!g_buddyClient.m_connected)
        return;
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        Func_BBB90(0);
    bool newMsg = false;
    int i = m_scroll;
    if (i < BuddyApiRosterCount(g_buddyClient.m_ref)) {
        for (; i < m_scroll + 9; ) {
            char name[0x14];
            BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
            if (e)
                strncpy(name, BuddyRosterName(e), 0x10);
            BuddyRosterT *a = BuddyApiFind(g_buddyClient.m_ref, name);
            bool pending = a ? BuddyRosterFlag(a) == 1 : false;
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            bool invited = a ? BuddyRosterIsInvited(a) == 1 : false;
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            bool blocked = a ? BuddyRosterIsBlocked(a) == 1 : false;
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            bool inGame = a ? BuddyRosterIsInGame(a) == 1 : false;
            bool hasInvite = false;
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            if (a) {
                unsigned f = BuddyRosterGetFlags(a);
                if ((f & 0x400000) && !(f & 8))
                    hasInvite = true;
            }
            int state;
            g_buddyClient.GetBuddyState(name, &state);
            bool hasJoin = false;
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            if (a) {
                unsigned f = BuddyRosterGetFlags(a);
                if ((f & 0x20000) && !(f & 8))
                    hasJoin = true;
            }
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            int hasMsg = a ? BuddyRosterHasMessage(a) : 0;
            int row = i - m_scroll;
            m_rows[row].cell[0].draw = (void *)DrawFeIcon;
            m_rows[row].cell[1].draw = hasMsg ? (void *)DrawFeIcon : 0;
            int icon = -1;
            a = BuddyApiFind(g_buddyClient.m_ref, name);
            if (hasInvite) {
                icon = 0x60C;
            } else if (a && BuddyRosterMsgCount(a) > 0) {
                icon = 0x5FC;
                newMsg = true;
            } else if (hasJoin) {
                icon = 0x5F8;
            } else if (pending) {
                icon = 0x5F0;
            } else if (invited) {
                icon = 0x5F4;
            } else if (blocked) {
                icon = 0x600;
            } else if (state == 1 && !inGame) {
                icon = 0x608;
            }
            if (icon >= 0) {
                SBuddyIcon &ic = m_icons[i - m_scroll];
                ic.size = CVec2(24.0f, 24.0f);
                ic.uv0 = g_feIconUVs[0].uv0;
                ic.uv1 = g_feIconUVs[0].uv1;
                if (icon == 0x5FC)
                    ic.pivot = CVec2(0.0f, 0.5f);
                ic.texture = CarSlotIcon(icon);
            } else {
                m_rows[i - m_scroll].cell[0].draw = 0;
            }
            i++;
            if (!(i < BuddyApiRosterCount(g_buddyClient.m_ref)))
                break;
        }
    }
    if (!m_hadMsg && newMsg)
        g_sfx.Play(g_sfx.m_channelB, 0x937D5199EDFC0000ui64, 0.5f, 1.0f, false, 0.0f);
    m_hadMsg = newMsg;
}

// FUNCTION: 0x000bbb10
// Slot 1: free the sprites (three layers) and the root node.
void C_vt_003AB560::Release()
{
    m_active = false;
    if (m_E70)
        g_feTexDict.Free(m_layer, m_E70);
    if (m_E7C)
        g_feTexDict.Free(m_layer + 1, m_E7C);
    if (m_E6C)
        g_feTexDict.Free(m_layer + 2, m_E6C);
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
        m_rows[i].cell[0].draw = 0;
        m_rows[i].cell[1].draw = 0;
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
        m_rows[row].cell[1].draw = 0;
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
    CVec2 size;
    CVec2 anchor;
    CVec2 pivot;
    CVec2 sizeTmp;
    anchor = *FeTextCharPos(m_E6C, &pivot, m_list.pos + 1);
    anchor.x = 7.0f;
    size = *FeTextCharSize(m_E6C, &sizeTmp, m_list.pos + 1);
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
