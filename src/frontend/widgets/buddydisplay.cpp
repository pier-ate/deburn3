// The list of friends in the online menus: nine rows with a picture of the friend's state, a loudspeaker if he has a
// headset, the name and a text on what the friend is doing. It scrolls when there are more.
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
const float krStateIconColumnWidth = 24.0f;
const float krVoiceColumnWidth = 24.0f;
const float krHeaderRowHeight  = 24.0f;
const float krBuddyRowHeight   = 24.0f;
const float krNameHeaderSize   = 24.0f;
const float krFriendStateTextSize     = 24.0f;
const float krFriendNameTextSize    = 24.0f;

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
#include "frontend/buddydisplay.h"
#include "frontend/fesprite.h"
#include <string.h>
#include "cg1/buddyclient.h"
#include "frontend/fetextpos.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"

#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "cg1/unicode.h"
#include "frontend/fedraw.h"            // DrawFeIcon
#include "cg1/fenode.h"                 // FeGetIconSize
#include "frontend/barsprites.h"        // DrawFePanelEx
#include "frontend/fecommon.h"          // g_frontEndShared.m_white
#include "frontend/scrollbar.h"         // g_iconRects
#include "game/eventrequest.h"          // g_carSlots
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krListAnchorY        = 1.0f;
const float krStateHeaderSize    = 24.0f;
const float krIconColumnGap    = 9.0f;
const float krHeaderRowGap     = 1.0f;
const float krBuddyRowGap      = 1.0f;
const float krColumnGap          = 10.0f;
const float krNameColumnWidth   = 155.0f;
const float krTwoColumns         = 2.0f;
const float krSelectedBrightness = 1.2f;

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants285(float r) { return r * krTwoColumns; }

#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x0057C1CC
void MeasureSpriteGrid(CFeSpriteDef *spr);    // 0x1C4A60
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);       // 0x1C4750
extern "C" int BuddyRosterPresence(BuddyRosterT *entry);     // 0x211460 a number that the friend's game sends: 1 = a headset is plugged in (CNetSession::Update)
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
// Sets a node back to the origin, size 1, white. Prepare must do it twice, for the local and for m_root.
static inline void ResetSprite(CFeSpriteDef *s)
{
    s->pos.x = 0.0f;
    s->pos.y = 0.0f;
    s->size.x = 1.0f;
    s->size.y = 1.0f;
    SetWhite(s->colour);
}
// The pictures for the state of a friend, in g_feIconTextures.
enum
{
    BUDDY_ICON_BLOCKED = 124,           // texture "Blocked": a friend who is blocked
    BUDDY_ICON_ASKED_US = 125,          // "Gotfriendrequest": his request, still without our answer
    BUDDY_ICON_INVITE_SENT = 126,       // "Invitation": we have invited him to our game
    BUDDY_ICON_MESSAGE = 127,           // "Mail"
    BUDDY_ICON_PENDING = 128,           // "Sentfriendrequest": a request of ours without an answer
    BUDDY_ICON_ONLINE = 130,            // "Friendonline"
    BUDDY_ICON_INVITE_RECEIVED = 131,   // "GotInvitation": he has invited us to his
};
static inline int BuddyIcon(int icon) { return (int)g_feIconTextures[icon]; }
// Gives entry i the picture `icon`. Each statement must look the row up again.
static __forceinline void SetBuddyIconAt(CB3BuddyDisplayComponent *w, int i, int icon)
{
    w->m_icons[i - w->m_scroll].size = CVec2(krBuddyIconWidth, krBuddyIconHeight);
    w->m_icons[i - w->m_scroll].uv0 = g_iconRects[0].uv0;
    w->m_icons[i - w->m_scroll].uv1 = g_iconRects[0].uv1;
    if (icon == BUDDY_ICON_MESSAGE)
        w->m_icons[i - w->m_scroll].pivot = CVec2(0.0f, 0.5f);
    w->m_icons[i - w->m_scroll].texture = BuddyIcon(icon);
}
// WStrCmp (0x1B3150), inline, with the same results. RefreshPage needs it in this form: a do-while loop that steps `a` and
// reaches `b` by its distance.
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
        // ONLY-MATCHING: equal arms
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

// FUNCTION: 0x000bab00 ?Prepare@CB3BuddyDisplayComponent@@QAE_NH@Z
// Opens the list. `arg` is memory from the caller for the texts: per row 100 characters for the state and 16 for the name.
// Makes the panel and a table of a title row and nine rows with four columns (picture, loudspeaker, name, state) and fills in
// the first page. The cells of the pictures have no drawing function until UpdateFrame gives them one. The members of a row
// must be reached by their full path, without pointers or references.
bool CB3BuddyDisplayComponent::Prepare(int arg)
{
    m_active = true;
    m_0B = false;
    {
        char *buf = (char *)arg;
        for (int i = 0; i < 9; i++) {
            m_stateText[i] = (unsigned short *)buf;
            buf += 0xC8;
            m_nameText[i] = (unsigned short *)buf;
            buf += 0x20;
        }
        m_textEnd = (unsigned short *)buf;
    }
    char name[0x10];                        // must be declared here
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_scroll = 0;
    m_inputEnabled = false;
    m_cursorBar = 0;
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
    ((CGt2dFrame *)root)->parent = (CGt2dFrame *)tex;
    ResetSprite(root);
    m_root = root;
    ResetSprite(m_root);
    m_root->pos = g_buddyListPosition;

    CFeSpriteDef *panel = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer);
    m_panel = panel;
    {
        CVec2 anchor(0.0f, 0.0f);
        CVec2 pivot(0.0f, 0.0f);
        const CVec2 *size = &g_buddyPanelSize;
        CVec2 *inv = &panel->invSize;       // +0x20 to +0x2C must go through one pointer
        *inv = CVec2(1.0f / size->x, 1.0f / size->y);
        ((int *)inv)[2] = FEPANEL_SMALL_BOX;    // the `flags` and
        ((int *)inv)[3] = 0;                // `wideFrame` of CFeSpriteSetup::SetupPanelEx, which is written out here
        panel->pos = anchor - pivot * *size;
        panel->size = *size;
        panel->colour = g_frontEndShared.m_white;
        panel->draw = DrawFePanelEx;
    }

    m_tableSprite = g_frontEndShared.m_spritePool.Alloc((int)m_root, m_layer + 2);
    {
        CVec2 listPivot(0.0f, 0.0f);
        CVec2 listAnchor(0.0f, krListAnchorY);
        m_tableSprite->SetupGrid(&m_table, &listAnchor, &g_frontEndShared.m_black, &listPivot, &g_buddyTableSize);
    }

    m_table.rowMetrics = &m_rowDims[0];
    m_table.colMetrics = &m_colDims[0];
    m_table.rows = 10;
    m_table.cols = 4;
    m_table.cells = m_hdrRow.cell;
    m_table.textBuffer = m_textEnd;
    m_table.maxSize = g_buddyTableSize;
    m_colDims[0].gap = krIconColumnGap;
    m_colDims[0].size = krStateIconColumnWidth;
    m_colDims[0].flexible = true;
    m_colDims[1].gap = krColumnGap;
    m_colDims[1].size = krVoiceColumnWidth;
    m_colDims[1].flexible = true;
    m_colDims[2].gap = krColumnGap;
    m_colDims[2].size = krNameColumnWidth;
    m_colDims[2].flexible = false;
    m_colDims[3].gap = krColumnGap;
    m_colDims[3].size = 0.0f;
    m_colDims[3].flexible = true;
    m_rowDims[0].gap = krHeaderRowGap;
    m_rowDims[0].size = krHeaderRowHeight;
    m_rowDims[0].flexible = false;
    int i;
    for (i = 1; i < 10; i++) {
        m_rowDims[i].gap = krBuddyRowGap;
        m_rowDims[i].size = krBuddyRowHeight;
        m_rowDims[i].flexible = false;
    }

    m_titles[0].colour = g_frontEndShared.m_dimmed;
    m_titles[0].height = krNameHeaderSize;
    m_titles[0].font = g_graphicsManager.m_fontSmall;
    m_titles[0].style = 0;
    m_titles[0].text = g_textBank->strings[TEXT_FRIEND_NAME];
    m_titles[0].pivot = CVec2(0.0f, 0.5f);
    m_titles[1].colour = g_frontEndShared.m_dimmed;
    m_titles[1].height = krStateHeaderSize;
    m_titles[1].font = g_graphicsManager.m_fontSmall;
    m_titles[1].style = 0;
    m_titles[1].text = g_textBank->strings[TEXT_FRIEND_PRESENCE];
    m_titles[1].pivot = CVec2(0.0f, 0.5f);
    m_hdrRow.cell[2].draw = (void *)DrawFeCellFitB;
    m_hdrRow.cell[2].measure = (void *)FeGetCellTextSize;
    m_hdrRow.cell[2].data = &m_titles[0];
    m_hdrRow.cell[3].measure = (void *)FeGetCellTextSize;
    m_hdrRow.cell[3].draw = (void *)DrawFeCellFitB;
    m_hdrRow.cell[3].data = &m_titles[1];
    m_hdrRow.cell[0].draw = 0;
    m_hdrRow.cell[0].measure = 0;
    m_hdrRow.cell[0].data = 0;

    for (i = 0; i < 9; i++) {
        m_icons[i].size = CVec2(krBuddyIconWidth, krBuddyIconHeight);
        m_icons[i].colour = White();
        m_icons[i].texture = BuddyIcon(BUDDY_ICON_MESSAGE);
        m_icons[i].uv0 = g_iconRects[0].uv0;
        m_icons[i].uv1 = g_iconRects[0].uv1;
        m_icons[i].pivot = CVec2(0.5f, 0.5f);
        m_headsetIcons[i].size = CVec2(krVoiceIconWidth, krVoiceIconHeight);
        m_headsetIcons[i].colour = White();
        m_headsetIcons[i].texture = (int)g_lobbyIconsTexture;
        m_headsetIcons[i].uv0 = g_iconRects[4].uv0;
        m_headsetIcons[i].uv1 = g_iconRects[4].uv1;
        m_headsetIcons[i].pivot = CVec2(0.0f, 0.5f);
        m_states[i].colour = g_frontEndShared.colour;
        m_states[i].height = krFriendStateTextSize;
        m_states[i].font = g_graphicsManager.m_fontSmall;
        m_states[i].text = m_stateText[i];
        m_states[i].pivot = CVec2(0.0f, 0.5f);
        m_states[i].style = 0;
        m_names[i].colour = g_frontEndShared.colour;
        unsigned short *nameText = m_nameText[i];
        m_names[i].height = krFriendNameTextSize;
        m_names[i].font = g_graphicsManager.m_fontSmall;
        m_names[i].style = 0;
        m_names[i].pivot = CVec2(0.0f, 0.5f);
        m_names[i].text = nameText;
        *nameText = 0;
        for (int j = 0; j < 4; j++) {
            if (j == 3) {
                m_rows[i].cell[j].draw = (void *)DrawFeCellFitB;
                m_rows[i].cell[j].measure = (void *)FeGetCellTextSize;
                m_rows[i].cell[j].data = &m_states[i];
            } else if (j == 2) {
                m_rows[i].cell[j].draw = (void *)DrawFeCellFitB;
                m_rows[i].cell[j].measure = (void *)FeGetCellTextSize;
                m_rows[i].cell[j].data = &m_names[i];
            } else if (j == 0) {
                m_rows[i].cell[j].draw = 0;
                m_rows[i].cell[j].measure = (void *)FeGetIconSize;
                m_rows[i].cell[j].data = &m_icons[i];
            } else if (j == 1) {
                m_rows[i].cell[j].draw = 0;
                m_rows[i].cell[j].measure = (void *)FeGetIconSize;
                m_rows[i].cell[j].data = &m_headsetIcons[i];
            }
        }
    }
    m_numOffline = -1;
    if (g_buddyClient.m_connected)
        RefreshPage(false);
    else
        MeasureSpriteGrid(m_tableSprite);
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

// FUNCTION: 0x000bb320 ?UpdateFrame@CB3BuddyDisplayComponent@@UAEXH@Z
// Slot 0: refreshes the page when the server has reported a change (m_changed), and gives each visible friend one picture: an
// invitation, a message, and so on down to being online, and the loudspeaker if he has a headset. Plays a sound when one of
// the visible friends has a message and none had one before.
void CB3BuddyDisplayComponent::UpdateFrame(int arg)
{
    if (!g_buddyClient.m_connected)
        return;
    bool changed = g_buddyClient.m_changed;
    g_buddyClient.m_changed = false;
    if (changed)
        RefreshPage(false);
    bool newMsg = false;
    for (int i = m_scroll; i < BuddyApiRosterCount(g_buddyClient.m_ref); i++) {
        if (i >= m_scroll + 9)
            break;
        char name[0x10];
        BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
        if (e)
            strncpy(name, BuddyRosterName(e), 0x10);
        bool blocked;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            blocked = false;
        else
            blocked = BuddyRosterIsMuted(e) == 1;
        bool askedUs;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            askedUs = false;
        else
            askedUs = BuddyRosterAskedUs(e) == 1;
        bool asked;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            asked = false;
        else
            asked = BuddyRosterIsAsked(e) == 1;
        bool temporary;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            temporary = false;
        else
            temporary = BuddyRosterIsTemp(e) == 1;
        bool invitedUs = false;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e) {
            unsigned f = BuddyRosterGetFlags(e);
            if ((f & 0x400000) && !(f & 8))     // BUDDY_GAME_RECEIVED, not yet BUDDY_GAME_ACCEPTED (eaonline/buddyapi.h)
                invitedUs = true;
        }
        int state;
        g_buddyClient.GetBuddyState(name, &state);
        bool invited = false;               // by us
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e) {
            unsigned f = BuddyRosterGetFlags(e);
            if ((f & 0x20000) && !(f & 8))      // BUDDY_GAME_SENT, not yet accepted
                invited = true;
        }
        int hasHeadset;
        e = BuddyApiFind(g_buddyClient.m_ref, name);
        if (e == NULL)
            hasHeadset = 0;
        else
            hasHeadset = BuddyRosterPresence(e);
        m_rows[i - m_scroll].cell[0].draw = (void *)DrawFeIcon;
        if (hasHeadset)
            m_rows[i - m_scroll].cell[1].draw = (void *)DrawFeIcon;
        else
            m_rows[i - m_scroll].cell[1].draw = 0;
        if (invitedUs) {
            SetBuddyIconAt(this, i, BUDDY_ICON_INVITE_RECEIVED);
        } else {
            int msgs;
            e = BuddyApiFind(g_buddyClient.m_ref, name);
            if (e == NULL)
                msgs = 0;
            else
                msgs = BuddyRosterMsgCount(e);
            if (msgs > 0) {
                SetBuddyIconAt(this, i, BUDDY_ICON_MESSAGE);
                newMsg = true;
            } else if (invited) {
                SetBuddyIconAt(this, i, BUDDY_ICON_INVITE_SENT);
            } else if (blocked) {
                SetBuddyIconAt(this, i, BUDDY_ICON_BLOCKED);
            } else if (askedUs) {
                SetBuddyIconAt(this, i, BUDDY_ICON_ASKED_US);
            } else if (asked) {
                SetBuddyIconAt(this, i, BUDDY_ICON_PENDING);
            } else if (state == BUDDYSTATE_ONLINE && !temporary) {
                SetBuddyIconAt(this, i, BUDDY_ICON_ONLINE);
            } else {
                m_rows[i - m_scroll].cell[0].draw = 0;
            }
        }
    }
    if (!m_hadMsg && newMsg)
        SfxPlayInline(g_sfx.m_frontEndBank, SOUND_MAILGOT, 0.5f, 1.0f, false, 0.0f);
    m_hadMsg = newMsg;
}

// FUNCTION: 0x000bbb10
// Slot 1: closes the list.
void CB3BuddyDisplayComponent::Release()
{
    m_active = false;
    if (m_panel)
        g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
    if (m_cursorBar)
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_cursorBar);
    if (m_tableSprite)
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_tableSprite);
    m_tableSprite = 0;
    m_cursorBar = 0;
    m_panel = 0;
    FeFreeNode(m_root);
    m_root = 0;
}

// WStrNCpy (0x1B2E20), inline.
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
// CBuddyClient::IsMuted (0x1BDD50), inline.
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
// What a friend is doing, as a text. Returns 0 = text set, 0x11 = empty text, 5 = no such friend, or the error of
// GetBuddyState, then with the text "Offline".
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

// FUNCTION: 0x000bbb90 ?RefreshPage@CB3BuddyDisplayComponent@@QAEX_N@Z
// Fills the page anew: name, text and colour of the nine visible friends, one sound when a friend has come online and another
// when one has gone, and the cursor. With `keepCursor` false the cursor follows the friend it was on, by name. `i - m_scroll`
// must be written out at every use, and the order of the tests must stay.
// m_numOffline counts the friends who are offline (state 0): fewer of them = one has come online.
void CB3BuddyDisplayComponent::RefreshPage(bool keepCursor)
{
    int newPos = m_list.pos;
    UTF16 saved[16];
    WStrNCpyInline(saved, m_nameText[newPos], 16);
    for (int i = 0; i < 9; i++) {
        *m_nameText[i] = 0;
        *m_stateText[i] = 0;
        m_states[i].text = m_stateText[i];
        m_rows[i].cell[0].draw = 0;
        m_rows[i].cell[1].draw = 0;
    }

    char name[0x10];
    int state;
    int count = BuddyApiRosterCount(g_buddyClient.m_ref);
    int numOffline = 0;
    int i;
    for (i = 0; i < count; i++) {
        BuddyRosterT *e = BuddyApiGetRoster(g_buddyClient.m_ref, i);
        if (e)
            strncpy(name, BuddyRosterName(e), 0x10);
        g_buddyClient.GetBuddyState(name, &state);
        if (state == BUDDYSTATE_OFFLINE)
            numOffline++;
    }

    // a sound when one has come or gone, unless the last one is still playing
    if (m_numOffline >= 0) {
        if (numOffline < m_numOffline && !g_sfx.m_busy) {
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_BUDDY_POS, 0.3f, 1.0f, false, 0.0f);
            g_sfx.m_busy = 0x3C;
        }
        if (numOffline > m_numOffline && !g_sfx.m_busy) {
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_BUDDY_NEG, 0.5f, 1.0f, false, 0.0f);
            g_sfx.m_busy = 0x3C;
        }
    }
    m_numOffline = numOffline;

    // the visible friends: name, what they are doing, colour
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
            bool blocked;
            BuddyGetFlag(&g_buddyClient, name, &blocked);
            m_rows[i - m_scroll].cell[1].draw = 0;
            if (blocked) {
                m_states[i - m_scroll].text = g_textBank->strings[TEXT_BLOCKED];
            } else if (state != BUDDYSTATE_OFFLINE) {
                if (state > 0 && state <= 5) {
                if (known) {
                    Utf8ToUnicode(text, m_stateText[i - m_scroll], 0x64);
                    m_states[i - m_scroll].text = m_stateText[i - m_scroll];
                } else {
                    m_states[i - m_scroll].text = g_textBank->strings[TEXT_ONLINE];
                }
                }
            } else {
                m_states[i - m_scroll].text = g_textBank->strings[TEXT_OFFLINE];
            }
            Utf8ToUnicode(name, m_nameText[i - m_scroll], 0x10);
            bool selected = i - m_scroll == m_list.pos;
            if (blocked) {
                m_names[i - m_scroll].colour = g_frontEndShared.m_dimmed;
                m_states[i - m_scroll].colour = g_frontEndShared.m_dimmed;
                if (selected) {
                    m_names[i - m_scroll].colour *= krSelectedBrightness;
                    m_states[i - m_scroll].colour *= krSelectedBrightness;
                }
            } else if (selected) {
                m_states[i - m_scroll].colour = g_frontEndShared.m_selected;
                m_names[i - m_scroll].colour = g_frontEndShared.m_selected;
            } else {
                m_states[i - m_scroll].colour = g_frontEndShared.colour;
                m_names[i - m_scroll].colour = g_frontEndShared.colour;
            }
            if (!keepCursor) {
                int row = i - m_scroll;
                if (WStrCmpInline(m_nameText[row], saved) == 0)
                    newPos = row;
            }
            i++;
        } while (i < count);
    }

    // the cursor: none without friends, and not below the last one
    if (m_cursorBar == 0 && count > 0) {
        m_list.pos = 0;
        m_list.count = count;
    } else if (m_cursorBar != 0) {
        if (BuddyApiRosterCount(g_buddyClient.m_ref) == 0) {
            g_frontEndShared.m_spritePool.FreeInline(m_cursorBar, m_layer + 1);
            m_cursorBar = 0;
        }
    }
    if (newPos < count) {
        m_list.pos = newPos;
        if (count < 9)
            m_list.count = count;
        else
            m_list.count = 9;
        PlaceCursorBar();
    } else if (count > 0) {
        if (count < 9) {
            m_list.pos = count - 1;
            m_list.count = count;
        } else {
            m_list.pos = 8;
            m_list.count = 9;
        }
        PlaceCursorBar();
    }
    MeasureSpriteGrid(m_tableSprite);
}

// FUNCTION: 0x000bc2f0
// Moves the cursor with up / down, and the page at its ends. Returns true when something has moved.
bool CB3BuddyDisplayComponent::UpdateCursor()
{
    if (!m_inputEnabled || !m_cursorBar)
        return false;
    int old = m_list.pos;
    if (g_game.input.MenuUp(0)) {
        if (m_list.pos != 0) {
            m_list.pos--;
            PlaceCursorBar();
            g_sfx.PlayVertical();
        } else if (m_scroll > 0) {
            m_scroll--;
            RefreshPage(true);
            PlaceCursorBar();
            g_sfx.PlayVertical();
            return true;
        }
    } else if (g_game.input.MenuDown(0)) {
        if (m_list.Next()) {
            PlaceCursorBar();
            g_sfx.PlayVertical();
        } else {
            int count = BuddyApiRosterCount(g_buddyClient.m_ref);
            if (m_list.pos < count - m_scroll - 1) {
                m_scroll++;
                RefreshPage(true);
                PlaceCursorBar();
                g_sfx.PlayVertical();
                return true;
            }
        }
    }
    if (old == m_list.pos)
        return false;
    RefreshPage(false);
    return true;
}

// FUNCTION: 0x000bc3e0 ?PlaceCursorBar@CB3BuddyDisplayComponent@@QAEXXZ
// Puts the cursor bar behind the chosen row.
void CB3BuddyDisplayComponent::PlaceCursorBar()
{
    if (!m_cursorBar)
        return;
    CVec2 anchor;
    {
        CVec2 t;
        anchor = *FeGridLinePos(m_tableSprite, &t, m_list.pos + 1);
    }
    anchor.x = 7.0f;
    CVec2 tmp;
    CVec2 size = *FeGridLineSize(m_tableSprite, &tmp, m_list.pos + 1);
    size.x = g_buddyTableSize.x - 4.0f;
    CVec2 pivot(0.0f, 0.0f);
    m_cursorBar->SetupBox(&anchor, &pivot, &size, FEBOX_FLAT_EDGES, 0.0f);
}

// FUNCTION: 0x000bc490
// Copies the name of the chosen friend into `out` (CBuddyClient::GetBuddyName, inline); false if there is none.
bool CB3BuddyDisplayComponent::GetSelectedName(char *out)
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

CVec2 g_buddyPanelSize(544.0f, 272.0f);                       // 0x00406780 size of the panel
CVec2 g_buddyTableSize(536.0f, 272.0f);                       // 0x00406788 size of the table
CVec2 g_buddyListPosition(48.0f, 112.0f);                        // 0x00406790 place of the list
#include "core/vec4init.h"
CVec4F g_buddySelectionBoxColour(0.0f, 0.0f, 0.0f, 0.25f);          // 0x004067A0 a quarter black; nothing reads it
