// Front-end widget CB3BuddyDisplayComponent (config/tu_split.csv tu 286, 0xBAB00-0xBC4F0, .CRT$XCU segment
// 271: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krVoiceIconWidth   = 21.0f;
const float krVoiceIconHeight  = 14.0f;
const float krBuddyIconWidth   = 24.0f;
const float krBuddyIconHeight  = 24.0f;
const float krIconColumnMargin = 24.0f;
const float krNameColumnMargin = 24.0f;
const float krHeaderRowMargin  = 24.0f;
const float krBuddyRowMargin   = 24.0f;
const float krNameHeaderSize   = 24.0f;
const float krNameTextSize     = 24.0f;
const float krStateTextSize    = 24.0f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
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
#include "frontend/fecommon.h"          // g_feTextureId, g_feFade.m_white
#include "frontend/C_vt_003AB5D8.h"     // g_iconRects
#include "game/eventrequest.h"          // g_carSlots
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 285 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krListAnchorY        = 1.0f;
const float krStateHeaderSize    = 24.0f;
const float krIconColumnWidth    = 9.0f;
const float krHeaderRowShare     = 1.0f;
const float krBuddyRowShare      = 1.0f;
const float krColumnGap          = 10.0f;
const float krStateColumnWidth   = 155.0f;
const float krTwoColumns         = 2.0f;
const float krSelectedBrightness = 1.2f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants285(float r) { return r * krTwoColumns; }

#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x0057C1CC
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60 (sprite=ESI)
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);       // 0x1C4750
extern "C" int BuddyRosterHasMessage(BuddyRosterT *entry);     // 0x211460 (placeholder name; non-LTCG, caller-pop)
extern "C" {
extern const float g_k3A7F34;  // 0x003A7F34
}

static inline void SetWhite(CVec4 &v) { v.x = 1.0f; v.y = 1.0f; v.z = 1.0f; v.w = 1.0f; }
static __forceinline CVec4 White()
{
    CVec4 c;
    SetWhite(c);
    return c;
}
// The two header captions (+0xDA0, 0x50 apart; not a member yet: the last one's tail overlaps m_nameA).
// A macro: a helper returning the reference costs 12 (i1x, 32 -> 44).
#define HeaderText(w, k) (((SBuddyRowText *)((char *)(w) + 0xDA0))[k])
// Resets a sprite node to the origin, unit size, white. Func_BAB00 resets the new root twice, once
// through the local and once through m_root (the reload of m_root keeps the first copy's stores).
static inline void ResetSprite(CFeSpriteDef *s)
{
    s->pos.x = 0.0f;
    s->pos.y = 0.0f;
    s->size.x = 1.0f;
    s->size.y = 1.0f;
    SetWhite(s->colour);
}
// The texture index of a car-slot icon (g_carSlots+0x5F0..0x60C hold one per state).
static inline int CarSlotIcon(int offset) { return *(int *)((char *)&g_carSlots + offset); }
// One row icon of Slot0, inlined into each icon branch: each statement indexes the row again (the stores
// into the widget may alias m_scroll, so the game reloads it every time).
static __forceinline void SetBuddyIconAt(CB3BuddyDisplayComponent *w, int i, int icon)
{
    w->m_icons[i - w->m_scroll].size = CVec2(krBuddyIconWidth, krBuddyIconHeight);
    w->m_icons[i - w->m_scroll].uv0 = g_iconRects[0].uv0;
    w->m_icons[i - w->m_scroll].uv1 = g_iconRects[0].uv1;
    if (icon == 0x5FC)
        w->m_icons[i - w->m_scroll].pivot = CVec2(0.0f, 0.5f);
    w->m_icons[i - w->m_scroll].texture = CarSlotIcon(icon);
}
// Inlined twin of WStrCmp 0x1B3150 (string_001.cpp, same results; esc164: the do-while keeps the loop
// unrotated like the game's). esc166: written with one walked pointer and a byte offset to the other
// string, because c2 always keeps the SECOND string's pointer as the loop's induction variable when it
// merges the two (`a++; b++` -> b walked, a = [off + b]; walk.cpp lab, 10 forms) and 0xBBB90 walks the
// first (the name). The out-of-line WStrCmp and 0xEAC60's copies walk b as usual.
static inline int WStrCmpInline(const UTF16 *a, const UTF16 *b)
{
    int off = (int)((const char *)b - (const char *)a);
    UTF16 c, d;
    do {
        c = *a;
        if (!c) {
            if (*(const UTF16 *)((const char *)a + off))
                return -1;
            return 0;
        }
        d = *(const UTF16 *)((const char *)a + off);
        if (!d)
            return 1;
        // m45x: the same test in two equal arms, needed for the MATCH of 0xBBB90 only. The compiler merges them and drops the outer compare
        // after it has chosen the registers, but both raise the key of c above that of off (EDX and ESI in the game).
        if ((size_t)a > 32) {
            if (c < d)
                return -1;
        } else {
            if (c < d)
                return -1;
        }
        if (c > d)
            return 1;
        a++;
    } while (c <= d);
    return 1;
}

// h7w 178 -> 120 (template climb, 498 builds): the panel's data slots through one `inv` pointer (the game's 1/x, flags,
// 1/y order), m_table.cells stored after cols, the three 10.0f widths as a chained assignment, header cell 2 before
// cell 3.
// i1x (122 -> 0, ~150 builds): no reference locals for the row's records, every member by its full indexed path (67); each
// white as the result of a helper (61); the header captions indexed instead of through a pointer (49); m_nameB[i] in a
// local read after the state's colour (53 -> 38 with `name` at function scope); the column and row sizes entry by entry
// (32); the cells as cell[j] inside the arms of j, m_states' m_2C before its pivot (0). The notes below are history.
// FUNCTION: 0x000bab00 ?Func_BAB00@CB3BuddyDisplayComponent@@QAE_NH@Z MATCH
// w50e (178, no change): the panel's invSize through a named `CVec2 *invSize = &panel->invSize` with x then y statements (the SetRowType esc610 form) 203: the game spills 1/x to [esp+0x18] and reloads it into EDX BEFORE dividing y, stores x, m_28, m_2C, then y through [esp+0x1c]/ECX (a CVec2 temporary copied with int moves, as the other 1/x,1/y pairs), so the pointer form that stores x directly is worse.
// w19d (178, no change): the game has no call to CFeSpriteSetup::SetupPanelEx (0xFAD30) here, the panel fields are
// written inline; calling the real body (a stand-in copy in the harness) stays an out-of-line call here (386), so the
// game's panel block is hand-written source or inlined under another threshold; the m_28/m_2C stores before the
// invSize assignment: 188. The game stores invSize.x, m_28, m_2C and only then invSize.y (spilled to [esp+0x1c] and
// reloaded after them); ours stores y before x and both before m_28.
// esc162 (691 -> 254). Fixed: returns bool (true), the list anchor is (0, 1) and the
// name/state pivots (0, 0.5) (were 0), name[0x10], the second root reset through m_root, a white
// CVec4 local per icon (hoisted temporaries + movaps), the used-list link through a local, the panel
// in SetupPanelEx's order. Left: (1) the panel's invSize temporary order (game: 1/x stored and
// copied out before 1/y is divided; CVec2(a, b), CVec2(1,1) / size and a named local all divide y
// first); (2) stack slots (ours keeps one white CVec4 at esp+0x10 below the CVec2 temporaries, the
// game puts both at 0x50/0x60; block-scoped, loop-body and function-scope whites are the same);
// (3) the strength-reduction bases of the row loop (game: names+0x20 height, icons+0x30 texture,
// rows+0x28; ours +0x24, +0x30, +0) and the game's EBX zero re-materialised per j iteration; a
// `nb = m_nameB[i]` local kills the reload but makes EBX a function-wide zero (323).
// esc192 (250 -> 178): `*m_nameB[i] = (unsigned short)st.m_2C` (the terminator from the field just stored)
// makes the second m_nameB[i] load the walker's last use: the walker is spilled across the j loop and j
// takes ESI as in the game (stack-slot rows 54 -> 1). Not the original form (the game loads m_nameB[i] once:
// `mov esi,[esi]`); an nb local or `*(unsigned short *)st.text = 0` give 308, chained `= st.m_2C = 0` 250,
// nm.m_2C 185, `!j` 178. Left: the inner loop's zero register (game `cmp esi,ebx` and `mov [..],ebx` for
// both draw = 0, re-zeroed at the loop head; ours `test esi,esi` and j copy-propagated into the j == 0 arm,
// an immediate in the j == 1 arm), the cell-table strength-reduction bases (ecx 4 lower), the panel
// invSize order. Lab build/agent_esc192/lab2.cpp: the zero register and `cmp j,zero` appear once the
// row body holds >= 2 more dword zero stores besides the word store; const-int/null-local forms are folded.
// esc184 (254 -> 250): the list pivot/anchor in a `{ }` block (their slots now ascend like the game's).
// The frame difference left is one slot: the game spills the &m_nameB[i] walker to [esp+0x10] across the
// j loop (j in ESI, a CSE'd zero in EBX re-zeroed at the inner loop head, `cmp esi,ebx` for j == 0), so the
// icon white cannot share 0x10 and sits at 0x50; ours keeps the walker in ESI, spills j instead and packs
// the white at 0x10 (every other temporary is then 0x10 higher). Ours copy-propagates j into the j == 0
// arm's `draw = 0` (`mov [edx],ebx` with ebx = j) and tests j with `test`, so no zero is CSE'd. Tried
// without gain: whites block/loop/function scope or declared first (254), invSize flags first (264) or
// between (259), a named inv (254), `!j` (254), r.cell[j] (254), a cell pointer (309), r hoisted out of the
// j loop (254), nb local (323, slots right but EBX function-wide), list pair anchor first (254) or at
// function scope (294).
// h9w (122, no change; 256 builds): the cells through a setter by reference / by pointer (a null argument included), the
// state text's buffer in a local or a helper storing text, 0 and the terminator, the row pointer outside the j loop, the
// column widths in another order.
// The cell table rows (draw 0x1C3750/0x1C4750, icons 0x1C4A00) follow the disassembly.
// Activate: lays the nine name buffers out in `arg`, builds the root, the panel and the table of
// icon/name/state cells, then fills the first page from the buddy library.
bool CB3BuddyDisplayComponent::Func_BAB00(int arg)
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
    char name[0x10];                        // function scope: a slot of its own above the two whites (0x70)
    int tex = g_feFade.m_texDict.m_textureId;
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
        CFeBlock *used = rl->used;
        if (used == 0) {
            block->next = 0;
        } else {
            block->next = used;
            used->prev = block;
        }
        rl->used = block;
        taken = block;
    }
    CFeSpriteDef *root = (CFeSpriteDef *)(taken + 1);
    *(int *)((char *)root + 0x48) = tex;
    ResetSprite(root);
    m_root = root;
    ResetSprite(m_root);
    m_root->pos = g_fe_406790;

    CFeSpriteDef *panel = g_feFade.m_texDict.Alloc((int)m_root, m_layer);
    m_E70 = panel;
    {
        CVec2 anchor(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        const CVec2 *size = &g_fe_406780;
        CVec2 *inv = &panel->invSize;       // h7w: the panel's data slots (+0x20..+0x2C) through one pointer
        *inv = CVec2(1.0f / size->x, 1.0f / size->y);
        ((int *)inv)[2] = 0x1F;             // m_28: the panel's corner flags
        ((int *)inv)[3] = 0;                // m_2C
        panel->pos = anchor - pivot * *size;
        panel->size = *size;
        panel->colour = g_feFade.m_white;
        panel->draw = DrawFePanelEx;
    }

    m_E6C = g_feFade.m_texDict.Alloc((int)m_root, m_layer + 2);
    {
        CVec2 listPivot(0.0f, 0.0f);
        CVec2 listAnchor(0.0f, krListAnchorY);
        m_E6C->SetupAnchoredRect(&m_table, &listAnchor, &g_feFade.m_black, &listPivot, &g_fe_406788);
    }

    m_table.rowDims = &m_rowDims[0];
    m_table.colDims = &m_colDims[0];
    m_table.rows = 10;
    m_table.cols = 4;
    m_table.cells = &m_hdrRow;
    m_table.textEnd = m_E68;
    m_table.size = g_fe_406788;
    // esc347: literals, not ddc03's g_k3A7F34 reads (219 -> 178): the game's movss loads of 9.0/10.0/155.0
    // from .rdata are ordinary literal-pool loads, and an opaque global changes the scheduling
    m_colDims[0].a = krIconColumnWidth;
    m_colDims[0].b = krIconColumnMargin;
    m_colDims[0].c = true;
    m_colDims[1].a = krColumnGap;
    m_colDims[1].b = krNameColumnMargin;
    m_colDims[1].c = true;
    m_colDims[2].a = krColumnGap;
    m_colDims[2].b = krStateColumnWidth;
    m_colDims[2].c = false;
    m_colDims[3].a = krColumnGap;
    m_colDims[3].b = 0.0f;
    m_colDims[3].c = true;
    m_rowDims[0].a = krHeaderRowShare;
    m_rowDims[0].b = krHeaderRowMargin;
    m_rowDims[0].c = false;
    int i;
    for (i = 1; i < 10; i++) {
        m_rowDims[i].a = krBuddyRowShare;
        m_rowDims[i].b = krBuddyRowMargin;
        m_rowDims[i].c = false;
    }

    HeaderText(this, 0).colour = g_feFade.m_highlight;
    HeaderText(this, 0).height = krNameHeaderSize;
    HeaderText(this, 0).font = g_graphicsManager.m_fontSmall;
    HeaderText(this, 0).m_2C = 0;
    HeaderText(this, 0).text = g_textBank->strings[0x26];
    HeaderText(this, 0).pivot = CVec2(0.0f, 0.5f);
    HeaderText(this, 1).colour = g_feFade.m_highlight;
    HeaderText(this, 1).height = krStateHeaderSize;
    HeaderText(this, 1).font = g_graphicsManager.m_fontSmall;
    HeaderText(this, 1).m_2C = 0;
    HeaderText(this, 1).text = g_textBank->strings[0x27];
    HeaderText(this, 1).pivot = CVec2(0.0f, 0.5f);
    m_hdrRow.cell[2].draw = (void *)DrawFeCellFitB;
    m_hdrRow.cell[2].drawText = (void *)FeDrawCellText;
    m_hdrRow.cell[2].data = (char *)this + 0xD80;
    m_hdrRow.cell[3].drawText = (void *)FeDrawCellText;
    m_hdrRow.cell[3].draw = (void *)DrawFeCellFitB;
    m_hdrRow.cell[3].data = (char *)this + 0xDD0;
    m_hdrRow.cell[0].draw = 0;
    m_hdrRow.cell[0].drawText = 0;
    m_hdrRow.cell[0].data = 0;

    for (i = 0; i < 9; i++) {
        // i1x: every row member by its full path, no reference locals (122 -> 61 with the two whites as results)
        m_icons[i].size = CVec2(krBuddyIconWidth, krBuddyIconHeight);
        m_icons[i].colour = White();
        m_icons[i].texture = CarSlotIcon(0x5FC);
        m_icons[i].uv0 = g_iconRects[0].uv0;
        m_icons[i].uv1 = g_iconRects[0].uv1;
        m_icons[i].pivot = CVec2(0.5f, 0.5f);
        m_icons2[i].size = CVec2(krVoiceIconWidth, krVoiceIconHeight);
        m_icons2[i].colour = White();
        m_icons2[i].texture = (int)g_feTexture46469C;
        m_icons2[i].uv0 = g_iconRects[4].uv0;
        m_icons2[i].uv1 = g_iconRects[4].uv1;
        m_icons2[i].pivot = CVec2(0.0f, 0.5f);
        m_names[i].colour = g_feFade.colour;
        m_names[i].height = krNameTextSize;
        m_names[i].font = g_graphicsManager.m_fontSmall;
        m_names[i].text = m_nameA[i];
        m_names[i].pivot = CVec2(0.0f, 0.5f);
        m_names[i].m_2C = 0;
        m_states[i].colour = g_feFade.colour;
        unsigned short *state = m_nameB[i];
        m_states[i].height = krStateTextSize;
        m_states[i].font = g_graphicsManager.m_fontSmall;
        m_states[i].m_2C = 0;
        m_states[i].pivot = CVec2(0.0f, 0.5f);
        m_states[i].text = state;
        *state = 0;
        for (int j = 0; j < 4; j++) {
            if (j == 3) {
                m_rows[i].cell[j].draw = (void *)DrawFeCellFitB;
                m_rows[i].cell[j].drawText = (void *)FeDrawCellText;
                m_rows[i].cell[j].data = (char *)&m_names[i] - 0x20;
            } else if (j == 2) {
                m_rows[i].cell[j].draw = (void *)DrawFeCellFitB;
                m_rows[i].cell[j].drawText = (void *)FeDrawCellText;
                m_rows[i].cell[j].data = (char *)&m_states[i] - 0x20;
            } else if (j == 0) {
                m_rows[i].cell[j].draw = 0;
                m_rows[i].cell[j].drawText = (void *)FeDrawIconTextAt;
                m_rows[i].cell[j].data = &m_icons[i];
            } else if (j == 1) {
                m_rows[i].cell[j].draw = 0;
                m_rows[i].cell[j].drawText = (void *)FeDrawIconTextAt;
                m_rows[i].cell[j].data = &m_icons2[i];
            }
        }
    }
    m_online = -1;
    if (g_buddyClient.m_connected)
        Func_BBB90(false);
    else
        FeSpriteFunc_1C4A60(m_E6C);
    i = m_scroll;
    if (i < BuddyApiRosterCount(g_buddyClient.m_ref)) {
        do {
            if (i >= m_scroll + 9)
                break;
            BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
            if (e)
                strncpy(name, BuddyRosterName(e), 0x10);
            BuddyRosterT *a = BuddyApiFind(g_buddyClient.m_ref, name);
            if (a && BuddyRosterMsgCount(a) > 0)
                m_hadMsg = true;
            i++;
        } while (i < BuddyApiRosterCount(g_buddyClient.m_ref));
    }
    return true;
}

// FUNCTION: 0x000bb320 ?Slot0@CB3BuddyDisplayComponent@@UAEXH@Z
// (formerly not matching: )
// NONMATCHING: frame 0x3c vs the game's 0x5c and a different loop shape. The game keeps the "new
// message" flag in a stack byte initialised before the loop and builds the icon fields through eight
// CVec2 stack temporaries (one per branch: esp+0x18..0x54, from inlined icon setters), with one
// copy of the field stores per branch; we share one store block (index chosen by `icon`). Logic
// (flag order, g_carSlots+0x5F0..0x60C texture per state, the 0xEDFC0000 cue) follows the disassembly.
// Tried: 1 structure only (shared setter); the per-branch inline setters were not attempted.
// Per-frame poll of the roster: refreshes the page after a kick/state change, and for each visible
// entry picks the status icon (and plays a cue when a new message arrives).
void CB3BuddyDisplayComponent::Slot0(int arg)
{
    if (!g_buddyClient.m_connected)
        return;
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        Func_BBB90(false);
    bool newMsg = false;
    for (int i = m_scroll; i < BuddyApiRosterCount(g_buddyClient.m_ref); i++) {
        if (i >= m_scroll + 9)
            break;
        char name[0x10];
        BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
        if (e)
            strncpy(name, BuddyRosterName(e), 0x10);
        bool pending;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            pending = false;
        else
            pending = BuddyRosterIsMuted(e) == 1;
        bool invited;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            invited = false;
        else
            invited = BuddyRosterAskedUs(e) == 1;
        bool blocked;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            blocked = false;
        else
            blocked = BuddyRosterIsAsked(e) == 1;
        bool inGame;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            inGame = false;
        else
            inGame = BuddyRosterIsTemp(e) == 1;
        bool hasInvite = false;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e) {
            unsigned f = BuddyRosterClearFlags(e);
            if ((f & 0x400000) && !(f & 8))
                hasInvite = true;
        }
        int state;
        g_buddyClient.GetBuddyState(name, &state);
        bool hasJoin = false;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e) {
            unsigned f = BuddyRosterClearFlags(e);
            if ((f & 0x20000) && !(f & 8))
                hasJoin = true;
        }
        int hasMsg;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            hasMsg = 0;
        else
            hasMsg = BuddyRosterHasMessage(e);
        m_rows[i - m_scroll].cell[0].draw = (void *)DrawFeIcon;
        if (hasMsg)
            m_rows[i - m_scroll].cell[1].draw = (void *)DrawFeIcon;
        else
            m_rows[i - m_scroll].cell[1].draw = 0;
        if (hasInvite) {
            SetBuddyIconAt(this, i, 0x60C);
        } else {
            int msgs;
            e = BuddyApiFind(g_buddyClient.m_ref, name);
            if (e == NULL)
                msgs = 0;
            else
                msgs = BuddyRosterMsgCount(e);
            if (msgs > 0) {
                SetBuddyIconAt(this, i, 0x5FC);
                newMsg = true;
            } else if (hasJoin) {
                SetBuddyIconAt(this, i, 0x5F8);
            } else if (pending) {
                SetBuddyIconAt(this, i, 0x5F0);
            } else if (invited) {
                SetBuddyIconAt(this, i, 0x5F4);
            } else if (blocked) {
                SetBuddyIconAt(this, i, 0x600);
            } else if (state == 1 && !inGame) {
                SetBuddyIconAt(this, i, 0x608);
            } else {
                m_rows[i - m_scroll].cell[0].draw = 0;
            }
        }
    }
    if (!m_hadMsg && newMsg)
        SfxPlayInline(g_sfx.m_channelB, 0x937D5199EDFC0000ui64, 0.5f, 1.0f, false, 0.0f);
    m_hadMsg = newMsg;
}

// FUNCTION: 0x000bbb10
// Slot 1: free the sprites (three layers) and the root node.
void CB3BuddyDisplayComponent::Release()
{
    m_active = false;
    if (m_E70)
        g_feFade.m_texDict.Free(m_layer, m_E70);
    if (m_E7C)
        g_feFade.m_texDict.Free(m_layer + 1, m_E7C);
    if (m_E6C)
        g_feFade.m_texDict.Free(m_layer + 2, m_E6C);
    m_E6C = 0;
    m_E7C = 0;
    m_E70 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

// Inline copies of library code that Func_BBB90 expands in place (RULES R6e: the out-of-line
// definitions stay where they are; these are the header-inline twins).
// WStrNCpy 0x1B2E20 (src/cg1/string/string_001.cpp), without its address-taken size.
static inline UTF16 *WStrNCpyInline(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}
// CBuddyClient::IsMuted 0x1BDD50 (src/cg1/online/online_007.cpp; also called out of line
// from 0x93FA4): the roster flag == 1 ("pending").
static inline int BuddyGetFlag(CBuddyClient *c, const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(c->m_ref, name);
    if (entry == 0) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsMuted(entry) == 1;
    return 0;
}
// The presence text of a buddy (no out-of-line copy: BuddyRosterStatusText 0x2113F0 has one caller,
// 0xBBED5 here): 0 = text set, 0x11 = empty text, 5 = no such buddy, else the state error with
// "Offline" (0x3B1654) as the text.
static inline int BuddyGetStatusText(CBuddyClient *c, const char *name, char *text)
{
    BuddyRosterT *entry = BuddyApiFind(c->m_ref, name);
    if (entry == 0)
        return 5;
    BuddyRosterStatusText(entry, text);
    int state;
    int err = c->GetBuddyState(name, &state);
    if (err != 0) {
        strncpy(text, "Offline", 0x64);
        return err;
    }
    return text[0] ? 0 : 0x11;
}

// FUNCTION: 0x000bbb90 ?Func_BBB90@CB3BuddyDisplayComponent@@QAEX_N@Z
// m45x (9 -> 0, 35 builds): `off` had key 68 and `c` 64, so `off` took EDX. The equal arms in WStrCmpInline give c more than off; then
// m_scroll follows: `sub ecx,[m_scroll]` is split after the colouring, its register comes from the ring of rule 238 (EAX ECX EDX ESI ..,
// counted from the block's end): `sub esi,eax` takes EDX, the next one ESI. Below: history from before that.
// m31w: 9 unchanged, 6 builds: other spellings of `row` on m4x's 2, one variable for m_scroll and the offset 14.
// m21w: 9 unchanged, 11 builds: m_scroll and the string offset in one variable, the offset set under a test on a memset zero, does put it in ESI
// (56: the test stays); no test found that folds late enough (`!keepCursor`, a bool local 14).
// m17w: 9 unchanged, on m4x's: the compared characters kept live into the loop (45, 69) do not push m_scroll out of EDX.
// m16w: 5 builds; one variable for m_scroll and then the string offset, on top of m4x's: 4 by reference, 14 with the compare taking the offset.
// m12w: 35 more forms on top of m4x's, none below 2: m_scroll in EDX when read once, in EAX when used in equal arms, never in ESI.
// m9w: 25 more forms on top of m4x's, none below 2.
// m4x: `WStrCmpInline(i ? m_nameB[row] : m_nameB[row], saved)` gives 2 (not applied: only m_scroll's register is left, game ESI,
// ours EDX; 30 forms on top of it, none below 2).
// esc579: 9 kept: no row local, row hoisted out of the if (88), bool result, `!Cmp`, `&& this` all 9; permuter 363
// variants 9.
// f15a: 9 kept, 12 more forms: the compare's parameters swapped in the signature (saved evaluated first), a copy of
// the walked pointer, `keepCursor == false`, __forceinline, off declared after c/d, `const UTF16 (&b)[16]`, a bool
// result local, a names-table pointer local, a `const int &` view of m_scroll, `c = a[0]` / `c == 0` (all 9); the
// offset computed at the call and passed in (WStrCmpAt(name, off)), also with one int reused for m_scroll and the
// offset: 16.
// f4d: 9 kept, 12 more forms of the inlined compare. ESI is the function's zero register, re-made by `xor esi,esi`
// at the page loop's bottom, so inside the loop it is a free scratch: the game puts m_scroll and then the string
// offset in it and the name's character in DX, ours m_scroll EAX, offset EDX, character SI. The same
// `mov esi,[edi+0xe80]; mov ecx,ebx; sub ecx,esi; mov eax,[edi+ecx*4+0xe44]` sequence in front of the
// Utf8ToUnicode(name, m_nameB[..]) call (0xBC031, where EAX/EDX are the call's argument registers) matches in ours.
// f38k (9 kept, 29 forms of the plain two-pointer body, build/agent_f38k/bbb90_a.py .. bbb90_c.py): with `a++; b++`
// c2 always walks `saved` (the stack array) and reaches the name through the offset, 61, whatever the increment
// order or spelling, pointer copies in either order, the signature (b, a) with the call swapped, name / saved
// locals in front of the call, forceinline, `!Cmp(..)`, and however often *a is read (c re-read at the compares,
// no c local 73, neither local 69). In that form the offset is ESI as in the game; only the walked string differs.
// Same code (9): the offset kept in the `b` parameter, an `unsigned` / `const char *` offset, no row local with
// `newPos = i - m_scroll`, name / saved pointer locals before the call. Worse: element offset `a[off]` 39, int c/d
// 47, `b[k]` with an index beside the walked name 79-82, `b[a - a0]` 115, `*(b + (a - a0))` in bytes 96.
// NONMATCHING (esc162: 713 -> 70; esc164: 70 -> 61; esc166: 61 -> 9, register choice only: the game
// keeps m_scroll and the string offset in ESI and the name's character in DX, ours EAX/EDX and SI.
// esc166: the loop-head padding was a side effect of ours being 2 bytes longer before the loop (c2 pads
// a loop head to 16 only when <= 8 bytes are needed; the game's head needs 10); walking the name with a
// byte offset to `saved` (WStrCmpInline) removed the extra `mov` and the pad. Tried for the registers:
// off declared before/after c,d, `UTF16 d, c`, int-cast offset, `i - m_scroll` inline (all 9); the
// swapped call WStrCmpInline(saved, name) with the two-pointer body 40; esc168: a `nm = m_nameB[row]` local
// before the call, `UTF16 d; UTF16 c;` as two declarations: 9). Older notes: everything but the name comparison at the end of
// the page loop matches up to jump offsets. esc164: the comparison is WStrCmpInline (WStrCmp 0x1B3150's
// matching do-while body): the loop is now unrotated like the game's, the `== 0` folds to the game's
// `cmp word [mem],0`. Left: (a) c2 pads the loop head (`jmp; lea ebx,[ebx]`, the game does not align
// it) and (b) ours walks `saved` with the name as an offset, the game walks the name (eax) with saved
// as the offset (esi). Tried for (a)/(b): hand do-while loop 61, d loaded before the c test 64-66
// (no pad, right walk, but the hoisted d load and a neg/sbb or test dx), ternary `d ? -1 : 0` 66-69,
// a bool WStrEq twin 71, index form 74, q/p copies, increment and declaration order (all 61). Before
// esc164: pointer and index WStrCmp twins, result variable, while/goto, an index k. What made the rest:
// the real GetBuddyState body in the stand-in (this=ECX), keepCursor bool, WStrNCpy inline, the
// IsMuted / status-text inlines, `i - m_scroll` written at every use, the state==0 arm as the
// last `else`, and the count clamp as if/else (shares the `= 9` store).
// Refreshes the roster page: the nine visible entries (name, state text, colour) from the buddy
// library, the online count (with a sound cue when it changes), the list cursor and the scroll.
// `keepCursor` false: follow the entry that had the cursor by its name.
void CB3BuddyDisplayComponent::Func_BBB90(bool keepCursor)
{
    int newPos = m_list.pos;
    UTF16 saved[16];
    WStrNCpyInline(saved, m_nameB[newPos], 16);
    for (int i = 0; i < 9; i++) {
        *m_nameB[i] = 0;
        *m_nameA[i] = 0;
        m_names[i].text = m_nameA[i];
        m_rows[i].cell[0].draw = 0;
        m_rows[i].cell[1].draw = 0;
    }

    char name[0x10];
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
        if (online < m_online && !g_sfx.m_busy) {
            SfxPlayInline(g_sfx.m_channelB, 0x565A446C20BEF600ui64, 0.3f, 1.0f, false, 0.0f);
            g_sfx.m_busy = 0x3C;
        }
        if (online > m_online && !g_sfx.m_busy) {
            SfxPlayInline(g_sfx.m_channelB, 0x565A446C12F79E00ui64, 0.5f, 1.0f, false, 0.0f);
            g_sfx.m_busy = 0x3C;
        }
    }
    m_online = online;

    char text[0x64];
    i = m_scroll;
    if (i < count) {
        do {
            if (i >= m_scroll + 9)
                break;
            BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
            if (e)
                strncpy(name, BuddyRosterName(e), 0x10);
            g_buddyClient.GetBuddyState(name, &state);
            bool known = BuddyGetStatusText(&g_buddyClient, name, text) == 0;
            bool pending;
            BuddyGetFlag(&g_buddyClient, name, &pending);
            m_rows[i - m_scroll].cell[1].draw = 0;
            if (pending) {
                m_names[i - m_scroll].text = g_textBank->strings[0x64 / 4];
            } else if (state != 0) {
                if (state > 0 && state <= 5) {
                if (known) {
                    Utf8ToUnicode(text, m_nameA[i - m_scroll], 0x64);
                    m_names[i - m_scroll].text = m_nameA[i - m_scroll];
                } else {
                    m_names[i - m_scroll].text = g_textBank->strings[0x58 / 4];
                }
                }
            } else {
                m_names[i - m_scroll].text = g_textBank->strings[0x54 / 4];
            }
            Utf8ToUnicode(name, m_nameB[i - m_scroll], 0x10);
            bool selected = i - m_scroll == m_list.pos;
            if (pending) {
                m_states[i - m_scroll].colour = g_feFade.m_highlight;
                m_names[i - m_scroll].colour = g_feFade.m_highlight;
                if (selected) {
                    m_states[i - m_scroll].colour *= krSelectedBrightness;
                    m_names[i - m_scroll].colour *= krSelectedBrightness;
                }
            } else if (selected) {
                m_names[i - m_scroll].colour = g_feFade.m_selected;
                m_states[i - m_scroll].colour = g_feFade.m_selected;
            } else {
                m_names[i - m_scroll].colour = g_feFade.colour;
                m_states[i - m_scroll].colour = g_feFade.colour;
            }
            if (!keepCursor) {
                int row = i - m_scroll;
                if (WStrCmpInline(m_nameB[row], saved) == 0)
                    newPos = row;
            }
            i++;
        } while (i < count);
    }

    if (m_E7C == 0 && count > 0) {
        m_list.pos = 0;
        m_list.count = count;
    } else if (m_E7C != 0) {
        if (BuddyApiRosterCount(g_buddyClient.m_ref) == 0) {
            g_feFade.m_texDict.FreeInline(m_E7C, m_layer + 1);
            m_E7C = 0;
        }
    }
    if (newPos < count) {
        m_list.pos = newPos;
        if (count < 9)
            m_list.count = count;
        else
            m_list.count = 9;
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
bool CB3BuddyDisplayComponent::Func_BC2F0()
{
    if (!m_E84 || !m_E7C)
        return false;
    int old = m_list.pos;
    if (g_game.input.MenuUp(0)) {
        if (m_list.pos != 0) {
            m_list.pos--;
            Func_BC3E0();
            g_sfx.Func_141400();
        } else if (m_scroll > 0) {
            m_scroll--;
            Func_BBB90(true);
            Func_BC3E0();
            g_sfx.Func_141400();
            return true;
        }
    } else if (g_game.input.MenuDown(0)) {
        if (m_list.Next()) {
            Func_BC3E0();
            g_sfx.Func_141400();
        } else {
            int count = BuddyApiRosterCount(g_buddyClient.m_ref);
            if (m_list.pos < count - m_scroll - 1) {
                m_scroll++;
                Func_BBB90(true);
                Func_BC3E0();
                g_sfx.Func_141400();
                return true;
            }
        }
    }
    if (old == m_list.pos)
        return false;
    Func_BBB90(false);
    return true;
}

// FUNCTION: 0x000bc3e0 ?Func_BC3E0@CB3BuddyDisplayComponent@@QAEXXZ
// Re-anchor the highlight sprite on the selected entry's text.
void CB3BuddyDisplayComponent::Func_BC3E0()
{
    if (!m_E7C)
        return;
    CVec2 anchor;
    {
        CVec2 t;
        anchor = *FeTextCharPos(m_E6C, &t, m_list.pos + 1);
    }
    anchor.x = 7.0f;
    CVec2 tmp;
    CVec2 size = *FeTextCharSize(m_E6C, &tmp, m_list.pos + 1);
    size.x = g_fe_406788.x - 4.0f;
    CVec2 pivot(0.0f, 0.0f);
    m_E7C->SetupText(&anchor, &pivot, &size, 0x20, 0.0f);
}

// FUNCTION: 0x000bc490
// Copies the name of the selected roster entry into `out` (CBuddyClient::GetBuddyName inlined).
bool CB3BuddyDisplayComponent::Func_BC490(char *out)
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fe_406780(544.0f, 272.0f);                       // 0x00406780 (q31x: these three from core/vecdata.cpp)
CVec2 g_fe_406788(536.0f, 272.0f);                       // 0x00406788
CVec2 g_fe_406790(48.0f, 112.0f);                        // 0x00406790
#include "core/vec4init.h"
CVec4F g_unread4067A0(0.0f, 0.0f, 0.0f, 0.25f);          // 0x004067A0 (q38x: a quarter black; nothing reads it)
// ==== end of data ====
