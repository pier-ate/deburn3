// The tally at the end of a crash event: the bonuses each player has collected stand as two rows of small icons at the
// bottom, and are counted up one after another in the middle of the screen (CFeTallyObj, crashtallysprites.cpp).
// Bonuses 1 to 7: 5000, 10000, 20000, crashbreaker (5000), x2, x4, heartbreaker.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krDoubleStep      = 2.0f;
const float krFourfoldStep    = 4.0f;
const float krSmallPointStep  = 5000.0f;
const float krMiddlePointStep = 10000.0f;
const float krLargePointStep  = 20000.0f;

#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetally.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"
#include "track/texdict.h"
#include "hud/hudwidget.h"              // g_hudTextures
#include "core/vec2.h"
#include "core/conv.h"
#include "core/assign.h"                // AssignRef
#include "core/inobject.h"
#include <float.h>
#include "frontend/feicons.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "core/maths.h"                 // Cos (x87 fcos)
#include "cg1/twod.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "fx/fxtypes.h"                 // g_crashScore
#include "game/b3game.h"                // g_game.IsSplitScreen
#include "game/racers.h"                // g_raceState
#include "game/eventrequest.h"          // g_game.crashSetup2P
#include "vehicle/snapshotbuffer.h"     // g_session
#include "world/entitymgr.h"            // g_worldTime
#include "frontend/fetext.h"            // FormatMoney
#include "frontend/loadscreen.h"        // FormatWithText
#include "frontend/helpbar.h"
#include "gamemodes/onlinemodeglobals.h" // g_localCrashScore
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
const float krTallyY       = 170.0f;
const float krTallyX       = 320.0f;
const float krTallyScale   = 0.8f;
const float krMarkerY      = 344.0f;
const float krLeftMarkerX  = 35.0f;
const float krRightMarkerX = 565.0f;
const float krRowIconSize  = 38.0f;
const float krRowValue2    = 2.0f;
const float krRowShare     = 0.8f;
const float krRowStart     = 0.0f;
// How long each step of the tally takes, by TallyStartRow's `type` (0x3953C8).
static const float s_rowDuration[21] = {
    0.9f, 0.4f, 0.7f, 0.6f, 0.6f, 0.6f, 0.9f, 0.7f, 0.7f, 0.8f, 0.8f,
    1.5f, 1.0f, 0.9f, 1.0f, 1.0f, 1.5f, 2.0f, 2.0f, 1.2f, 1.2f,
};

const float krRowTextSize = krFontScaleX;                               // 0x0056FB2C 0.4 no reader known
const CVec4F kRowWhite(1.0f, 1.0f, 1.0f, 1.0f);                         // 0x00406440 no reader known

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants281(float r) { return r * krDoubleStep + r * krFourfoldStep + r * krSmallPointStep + r * krMiddlePointStep + r * krLargePointStep + r * krTallyY + r * krRowValue2 + r * krRowShare + r * krRowStart + r * krPopupWidth; }

extern const char *g_tallyTextureNames[8];      // 0x003EB120

// Takes a block from the list's heap free list and links it in front of the used blocks.
static __forceinline CFeBlock *FeTakeBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = list->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    list->used = block;
    return block;
}
// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    CGt2dFrame **par = &n->parent;      // must be a pointer
    *par = parent;
    n->pos.x = 0.0f;
    AssignRef(n->pos.y, 0.0f);          // ONLY-MATCHING: a plain store changes the order of the instructions
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// The CVec2 here and in FeSetSize must not get a name: that would change the stack frames of Open and of
// CFeTallyObj::Init (0xB79A0).
static __forceinline void FeSetPos(CGt2dFrame *n, float x, float y)
{
    n->pos = CVec2(x, y);
}
static __forceinline void FeSetSize(CGt2dFrame *n, float x, float y)
{
    n->size = CVec2(x, y);
}

// FeFreeRootSprite (0x1C1610), inline: frees a node's children, then the node itself from its parent's list.
static __forceinline void FeFreeNodeInline(CGt2dFrame *node)
{
    node->FreeChildren();
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// The heap's release of a block (0x1C68C0), inline.
static __forceinline void FreeBlockAt(CFeHeapLayer *layers, void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)((char *)mem - 8);
    CFeBlockList *list = &layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// Frees one small icon and forgets it.
static __forceinline void FreeRowSprite(CFeSprite *&slot, int layer)
{
    FreeBlockAt(g_frontEndShared.m_spritePool.m_layers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b5770 ?Open@CB3AftermathComponent@@QAE_NXZ
// Opens the tally: its big texts and icons under a node at (320,170), scaled 0.8, a node for each player's row of small
// icons at (35,344) and (565,344), the eight HUD_crash_* textures, and no icons yet.
// `n0` and `layer` must be used twice as they are.
bool CB3AftermathComponent::Open()
{
    int row;
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    ((CFeTallyObj *)&m_tally)->Init(&g_frontEndShared.m_spritePool, layer + 1, layer);
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    CGt2dFrame *n0 = FeAddChildInline(root);
    m_root = n0;
    FeSetPos(n0, krTallyX, 170.0f);     // krTallyY, which must stand here as a number
    FeSetSize(m_root, krTallyScale, krTallyScale);
    CGt2dFrame *n1 = FeAddChildInline(root);
    m_rowNodes[0] = n1;
    FeSetPos(n1, krLeftMarkerX, krMarkerY);
    FeSetSize(m_rowNodes[0], 1.0f, 1.0f);
    m_rowNodes[1] = n0 = FeAddChildInline(root);
    FeSetPos(n0, krRightMarkerX, krMarkerY);
    FeSetSize(m_rowNodes[1], 1.0f, 1.0f);
    for (int i = 0; i < 8; i++)
        m_textures[i] = g_hudTextures->Find(g_tallyTextureNames[i]);
    for (row = 0; row < 2; row++) {
        m_numIcons[row] = 0;
        m_bonusPoints[row] = 0;
        for (layer = 0; layer < 5; layer++)
            m_rows[row][layer] = 0;
    }
    m_stepStart = 0.0f;
    m_countedIcon = -1;
    return true;
}

// FUNCTION: 0x000b5a40
// Slot 0: updates the tally and advances the clock of every small icon.
void CB3AftermathComponent::UpdateFrame(int arg)
{
    CONV_ALIGN_OBJ();                   // ONLY-MATCHING
    float dt = *(float *)&arg;
    m_tally.Update(dt);
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i < 5; i++) {
            CFeSprite *spr = m_rows[row][i];
            if (spr)
                spr->time += dt;
        }
    }
}

// FUNCTION: 0x000b5ae0 ?Release@CB3AftermathComponent@@UAEXXZ
// Slot 1: closes the tally: frees the three nodes, both rows of small icons and the big texts and icons.
void CB3AftermathComponent::Release()
{
    int layer = m_layer;
    FeFreeRootSprite((CFeSpriteDef *)m_root);
    CGt2dFrame **nodes = m_rowNodes;
    for (int row = 0; row < 2; nodes++, row++) {
        FeFreeNodeInline(*nodes);
        if (m_rows[row][0]) { FreeRowSprite(m_rows[row][0], layer); }
        if (m_rows[row][1]) { FreeRowSprite(m_rows[row][1], layer); }
        if (m_rows[row][2]) { FreeRowSprite(m_rows[row][2], layer); }
        if (m_rows[row][3]) { FreeRowSprite(m_rows[row][3], layer); }
        if (m_rows[row][4]) { FreeRowSprite(m_rows[row][4], layer); }
    }
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_bannerText) {
        FreeBlockAt(t->m_dict->m_layers, t->m_bannerText, t->m_layerA);
        t->m_bannerText = 0;
    }
    t->FreeTexts();
    t->FreeIcons();
    m_active = false;
}

// The icons of the bonuses 1 to 7, and one more for a stolen score.
const char *g_tallyTextureNames[8] = {                   // 0x003EB120
    "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_breaker", "HUD_crash_x2", "HUD_crash_x4",
    "HUD_crash_skull", "HUD_crash_stealer",
};

#define g_helpBar IN_OBJECT(g_widgetMgr, 0xd08, CB3HelpBarComponent *)  // 0x00550C38 = g_widgetMgr.m_helpBar
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// Starts the icon's animation `state` from the beginning.
static __forceinline void RestartSprite(CFeSprite *spr, unsigned char state)
{
    STallySprite *s = (STallySprite *)spr;
    if (s) {
        s->anim.state = state;
        s->anim.time = 0.0f;
    }
}

// Keeps the rectangle of text `i` at rest; CFeTally::Update swells the text from it.
static __forceinline void CopyRects(CFeTallyObj *t, int i, const CFeSpriteDef *sp)
{
    const int *r = (const int *)sp;
    ((int *)&t->m_textRest[0][i])[0] = r[0];
    ((int *)&t->m_textRest[0][i])[1] = r[1];
    ((int *)&t->m_textRest[1][i])[0] = r[2];
    ((int *)&t->m_textRest[1][i])[1] = r[3];
}

// The sound of bonus `mode` (1-7).
static __forceinline void PlayModeCue(int mode)
{
    switch (mode) {
    case TALLYAWARD_5000: case TALLYAWARD_10000: case TALLYAWARD_20000:
        g_sfx.PlayCashBonus();
        break;
    case TALLYAWARD_CRASHBREAKER:
        g_sfx.PlayCBreak();
        break;
    case TALLYAWARD_DOUBLE: case TALLYAWARD_FOUR_TIMES:
        g_sfx.PlayMulti();
        break;
    case TALLYAWARD_HEARTBREAKER:
        g_sfx.PlayHBreak();
        break;
    }
}

static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour);

// The tally sub-object of the widget (+0x10), and the node its sprites go under (w+0x70; not a layer).
static __forceinline CFeTallyObj *TallyOf(CB3AftermathComponent *w) { return (CFeTallyObj *)&w->m_tally; }
static __forceinline int TallyLayer(CB3AftermathComponent *w) { return TallyOf(w)->m_root; }

// The tally's sprites go under `parent`; its own sprite is allocated on first use.
static __forceinline void TallySetParent(CFeTallyObj *t, int parent)
{
    t->m_parent = parent;
    if (!t->m_bannerText)
        t->m_bannerText = t->m_dict->Alloc(parent, t->m_layerA);
}

// The centre row shows `text` (TALLYMODE_POINTS of FeTallySetMode).
static __forceinline void TallyShowCentre(CFeTallyObj *t, int parent, const wchar_t *text)
{
    if (!t->m_textSprites[0] && text)
        t->ShowCentre(parent, false, text);
    CopyRects(t, 0, t->m_textSprites[0]);
    t->m_text[0] = text;
    t->m_textStartTime = g_audioTime;
    t->m_pulsing[0] = 1;
    t->m_turnedBright[0] = 0;
    t->m_turnedBack[0] = 0;
    t->m_centred = 1;
}

// The left and right rows show `text` and `text2` (TALLYMODE_POINTS_PAIR).
static __forceinline void TallyShowPair(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2)
{
    for (int i = 0; i < 2; i++) {
        if (!t->m_textSprites[i]) {
            if (i == 0) {
                if (!text)
                    continue;
                t->ShowLeft(parent, false, text);
            } else {
                if (!text2)
                    continue;
                t->ShowRight(parent, false, text2);
            }
        }
        CopyRects(t, i, t->m_textSprites[i]);
        if (i == 0)
            t->m_text[i] = text;
        else
            t->m_text[i] = text2;
        t->m_textStartTime = g_audioTime;
        t->m_pulsing[i] = 1;
        t->m_turnedBright[i] = 0;
        t->m_turnedBack[i] = 0;
        t->m_centred = 0;
    }
}

struct STallySide { int row, player; };     // TALLYSTEP_PAY_BONUSES' loop position; row is never used

// The banner "HEARTBREAKER". Must stay a helper.
static __forceinline void TallyShowPrompt(CFeTallyObj *t, int parent, const wchar_t *text)
{
    TallySetParent(t, parent);
    t->FreeTexts();
    ShowPrompt(t, text, 4, &kTallyWhite);
}

// The total, or both players' total, as a money amount in the middle. Must be called in both cases, not once after the switch.
static __forceinline void TallyShowPoints(CB3AftermathComponent *w, int points)
{
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x10;
    FormatMoney(text, points);
    FeTallySetMode(TallyOf(w), TallyLayer(w), text, 0, TALLYMODE_POINTS, 0, 0);
    g_sfx.PlayTallySwoosh(1.0f, 1.0f);
    g_sfx.PlayCashBonus();
}
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int iconTexture, int iconTexture2);

// FUNCTION: 0x000b5d80 ?TallyStartRow@@
// Starts step `type` (ETallyStep) of the tally: notes the start time and the duration, shows the texts and icons of
// the step and plays its sound. `arg` and `extra` (ETallyAward) come from the queue of the caller (0x72FE0): mostly the
// bonuses of player 1 and 2.
// TALLYSTEP_MEDAL passes an unset text for any other award, as the game does.
void __stdcall TallyStartRow(int type, CB3AftermathComponent *w, int arg, int extra)
{
    bool scoreStolen = g_crashScore.m_scoreStealer;
#if defined(_M_IX86) && _MSC_VER < 1400
    const wchar_t *textL;                                   // TALLYSTEP_COUNT_BOTH and _MEDAL; the medal passes it unset for some awards
#else
    const wchar_t *textL = 0;
#endif

    w->m_stepStart = g_audioTime;
    w->m_stepDuration = s_rowDuration[type];
    switch (type) {
    // The cash bonuses: their banner, the small icons, then the points of one after the other.
    case TALLYSTEP_CASH_BONUS:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[TEXT_CASH_BONUS], 0, TALLYMODE_BANNER, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case TALLYSTEP_ADD_ICONS:
        FeTallyAwardRows(arg, extra, w);
        return;
    case TALLYSTEP_COUNT_ONE: {
        const wchar_t *text = (const wchar_t *)g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        FormatMoney((UTF16 *)text, w->AddPoints(arg, 0));
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_root;
        TallySetParent(t, parent);
        TallyShowCentre(t, parent, text);
        int counted = ++w->m_countedIcon;
        STallyAnim *anim = &((STallySprite *)w->m_rows[0][counted])->anim;   // the game does not test for null here
        anim->state = TALLYFX_SWELL | TALLYFX_NUMBER;
        anim->time = 0.0f;
        g_sfx.PlayCashBonus();
        return;
    }
    case TALLYSTEP_COUNT_BOTH: {
        int *score = w->m_bonusPoints;
        const wchar_t *textR;
        if (arg || score[0] > 0) {
            textL = (const wchar_t *)g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x10;
            FormatMoney((UTF16 *)textL, w->AddPoints(arg, 0));
        } else {
            textL = 0;
        }
        if (extra || score[1] > 0) {
            textR = (const wchar_t *)g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x10;
            FormatMoney((UTF16 *)textR, w->AddPoints(extra, 1));
        } else {
            textR = 0;
        }
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_root;
        TallySetParent(t, parent);
        TallyShowPair(t, parent, textL, textR);
        int &counted = w->m_countedIcon;
        counted++;
        for (int rowStart = 0; rowStart < 10; rowStart += 5)    // the icon in both players' rows
            RestartSprite(w->m_rows[0][counted + rowStart], TALLYFX_SWELL | TALLYFX_NUMBER);
        g_sfx.PlayCashBonus();
        return;
    }
    // The sum of the bonuses goes into the money bar. After a stolen score the players' amounts are crossed.
    case TALLYSTEP_PAY_BONUSES: {
        // ONLY-MATCHING: the counter is the second member of a struct; a plain int changes the loop
        STallySide side;
        for (side.player = 0; side.player < 2; side.player++) {
            int idx = scoreStolen ? side.player == 0 : side.player;
            int count = w->m_bonusPoints[idx];
            if (count > 0)
                g_helpBar.SetAmount(g_raceState.racerPool[side.player].progress.finalScore.crashDamage + count, idx == 1);
        }
        CFeTallyObj *t = TallyOf(w);
        if (g_session && g_session == &g_splitScreenStage) {
            int parent = t->m_root;
            TallySetParent(t, parent);
            TallyShowPair(t, parent, 0, 0);
            return;
        }
        int parent = t->m_root;
        TallySetParent(t, parent);
        TallyShowCentre(t, parent, 0);
        g_sfx.PlayCashBonus();
        return;
    }
    // The multipliers: their banner, then a big icon of each player's.
    case TALLYSTEP_MULTIPLIER:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[TEXT_CASH_MULTIPLIER], 0, TALLYMODE_BANNER, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case TALLYSTEP_HEARTBREAKER:
        TallyShowPrompt(TallyOf(w), TallyLayer(w), g_textBank->strings[TEXT_HEARTBREAKER]);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case TALLYSTEP_ICON: {
        int texture = w->BonusTexture(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_root;
        TallySetParent(t, parent);
        t->FreeTexts();
        t->ShowIcon(parent, texture);
        PlayModeCue(arg);
        return;
    }
    case TALLYSTEP_ICON_PAIR: {
        int rightTexture = w->BonusTexture(extra);
        int leftTexture = w->BonusTexture(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_root;
        TallySetParent(t, parent);
        t->FreeTexts();
        t->ShowIconPair(leftTexture, parent, rightTexture);
        PlayModeCue(arg);
        PlayModeCue(extra);
        return;
    }
    case TALLYSTEP_PAIR_MEETS: {
        int rightTexture = w->BonusTexture(extra);
        int leftTexture = w->BonusTexture(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_root;
        TallySetParent(t, parent);
        t->FreeTexts();
        t->ShowIconPair(leftTexture, parent, rightTexture);
        TallySetParent(t, TallyLayer(w));
        t->m_pairMeeting = 1;
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    }
    // Both players have the same multiplier: it counts, and glows. Otherwise the ring strikes the icons out.
    case TALLYSTEP_PAIR_RESULT: {
        CFeTallyObj *t = TallyOf(w);
        if (arg == extra && arg && extra) {
            int texture = w->BonusTexture(arg);
            TallySetParent(t, t->m_root);
            int i = 0;
            if (texture) {
                do {
                    RestartSprite((CFeSprite *)t->m_icons[i], TALLYFX_GLOW);
                } while (++i < 2);
            } else {
                do {
                    STallySprite *icon = (STallySprite *)t->m_icons[i];
                    if (icon) {
                        icon->anim.state = TALLYFX_GLOW | TALLYFX_RING;
                        icon->anim.ringed = 1;
                        icon->anim.time = 0.0f;
                    }
                } while (++i < 2);
            }
            g_sfx.PlayCount();
        } else {
            TallySetParent(t, t->m_root);
            int i = 0;
            do {
                STallySprite *icon = (STallySprite *)t->m_icons[i];
                if (icon) {
                    icon->anim.state = TALLYFX_GLOW | TALLYFX_RING;
                    icon->anim.ringed = 1;
                    icon->anim.time = 0.0f;
                }
            } while (++i < 2);
            g_sfx.PlayNMulti();
        }
        return;
    }
    // The money bar shows the multiplied total.
    case TALLYSTEP_PAY_MULTIPLIED: {
        if (scoreStolen) {
            if (arg)
                g_helpBar.SetAmount(g_raceState.racerPool[1].progress.finalScore.crashTotal, false);
            if (extra)
                g_helpBar.SetAmount(g_localCrashScore, true);
        } else {
            if (arg)
                g_helpBar.SetAmount(g_localCrashScore, false);
            if (g_game.IsSplitScreen() && extra)
                g_helpBar.SetAmount(g_raceState.racerPool[1].progress.finalScore.crashTotal, true);
        }
        CFeTallyObj *t = TallyOf(w);
        TallySetParent(t, t->m_root);
        int i = 0;
        do {
            RestartSprite((CFeSprite *)t->m_icons[i], TALLYFX_GLOW);
        } while (++i < 2);
        int &counted = w->m_countedIcon;
        counted++;
        for (int rowStart = 0; rowStart < 10; rowStart += 5)
            RestartSprite(w->m_rows[0][counted + rowStart], TALLYFX_SWELL | TALLYFX_NUMBER);
        return;
    }
    // A stolen score: the banner with the icon, the icon drops, and the two amounts change places.
    case TALLYSTEP_STEALER:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[TEXT_STEALER_ACTIVATED], 0, TALLYMODE_ICON_BANNER,
                       (int)w->m_textures[7], 0);
        g_sfx.PlaySteal();
        return;
    case TALLYSTEP_STEALER_DROPS:
        FeTallySetMode(TallyOf(w), TallyLayer(w), 0, 0, TALLYMODE_DROP, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case TALLYSTEP_SWAP_SCORES:
        g_helpBar.SwapAmounts();
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        g_sfx.PlaySteal();
        return;
    // The end: the medal, who won, or the total.
    case TALLYSTEP_MEDAL: {
#if defined(_M_IX86) && _MSC_VER < 1400
        int mode;                               // unset for other awards too: the game then passes what is in extra
#else
        int mode = extra;
#endif
        switch (arg) {                          // textL is left unset for other awards, as in the game
        case TALLYAWARD_GOLD:
            textL = g_textBank->strings[TEXT_CRASH_GOLD];
            mode = TALLYMODE_GOLD;
            g_engineDuckTime = g_worldTime + 0.25f;
            g_sfx.Play(g_sfx.m_gameBank, SOUND_MEDAL2, 1.0f, 1.0f, false, 0.0f);
            g_sfx.Play(g_sfx.m_gameBank, SOUND_SWOOSH, 0.7f, 1.0f, true, 0.0f);
            break;
        case TALLYAWARD_SILVER:
            textL = g_textBank->strings[TEXT_CRASH_SILVER];
            mode = TALLYMODE_SILVER;
            g_sfx.PlayMedal(1, false);
            break;
        case TALLYAWARD_BRONZE:
            textL = g_textBank->strings[TEXT_CRASH_BRONZE];
            mode = TALLYMODE_BRONZE;
            g_sfx.PlayMedal(2, false);
            break;
        }
        FeTallySetMode(TallyOf(w), TallyLayer(w), textL, 0, mode, 0, 0);
        return;
    }
    case TALLYSTEP_WINNER: {
        const wchar_t *text;                    // must be one variable for all three arms
        if (arg == TALLYAWARD_DRAW) {
            text = g_textBank->strings[TEXT_DRAW];
        } else if (arg == TALLYAWARD_PLAYER1_WINS) {
            text = (const wchar_t *)g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x10;
            const UTF16 *fmt = g_textBank->strings[TEXT_WINS];
            CUniText name(g_raceState.racerPool[0].progress.name);
            FormatWithText((UTF16 *)text, fmt, name);
        } else {
            text = (const wchar_t *)g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x10;
            const UTF16 *fmt = g_textBank->strings[TEXT_WINS];
            CUniText name(g_raceState.racerPool[1].progress.name);
            FormatWithText((UTF16 *)text, fmt, name);
        }
        FeTallySetMode(TallyOf(w), TallyLayer(w), text, 0, TALLYMODE_BANNER, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    }
    case TALLYSTEP_TOTAL:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[TEXT_TOTAL_SCORE], 0, TALLYMODE_BANNER, 0, 0);
        TallyShowPoints(w, g_localCrashScore);
        return;
    case TALLYSTEP_COMBINED_TOTAL:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[TEXT_COMBINED_SCORE], 0, TALLYMODE_BANNER, 0, 0);
        TallyShowPoints(w, g_localCrashScore + g_raceState.racerPool[1].progress.finalScore.crashTotal);
        return;
    default:
        return;
    }
}

// FUNCTION: 0x000b69a0
// Takes the big texts and icons off the screen and zeroes the clock.
void CB3AftermathComponent::ResetTally()
{
    m_stepStart = 0.0f;
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_bannerText) {
        t->m_dict->Free(t->m_layerA, t->m_bannerText);
        t->m_bannerText = 0;
    }
    t->FreeTexts();
    t->FreeIcons();
}

// FUNCTION: 0x000b69e0
// Frees the two rows of five small icons.
void CB3AftermathComponent::FreeRows()
{
    int layer = m_layer;
    for (int row = 0; row < 2; row++) {
        if (m_rows[row][0]) FreeRowSprite(m_rows[row][0], layer);
        if (m_rows[row][1]) FreeRowSprite(m_rows[row][1], layer);
        if (m_rows[row][2]) FreeRowSprite(m_rows[row][2], layer);
        if (m_rows[row][3]) FreeRowSprite(m_rows[row][3], layer);
        if (m_rows[row][4]) FreeRowSprite(m_rows[row][4], layer);
    }
}

// FUNCTION: 0x000b6bb0
// Adds a small icon for each player's bonus (A = player 1, B = player 2; 0 = none), plays the common sound and then
// that of a crashbreaker or multiplier. Player 2's icon gets the points of bonus A, as in the game.
void FeTallyAwardRows(int modeA, int modeB, CB3AftermathComponent *w)
{
    if (modeA)
        w->AddTallyRow(true, w->BonusTexture(modeA), FeTallyPoints(modeA));
    if (modeB)
        w->AddTallyRow(false, w->BonusTexture(modeB), FeTallyPoints(modeA));
    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_CASH2, 1.0f, 1.0f, false, 0.2f);
    switch (modeA) {
    case TALLYAWARD_CRASHBREAKER:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_CBREAK, 1.0f, 1.0f, false, 0.0f);
        break;
    case TALLYAWARD_DOUBLE:
    case TALLYAWARD_FOUR_TIMES:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_MULTI, 1.0f, 1.0f, false, 0.0f);
        break;
    case TALLYAWARD_HEARTBREAKER:
        g_sfx.PlayHBreak();
        break;
    }
    switch (modeB) {
    case TALLYAWARD_CRASHBREAKER:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_CBREAK, 1.0f, 1.0f, false, 0.0f);
        break;
    case TALLYAWARD_DOUBLE:
    case TALLYAWARD_FOUR_TIMES:
        g_sfx.Play(g_sfx.m_gameBank, SOUND_MULTI, 1.0f, 1.0f, false, 0.0f);
        break;
    case TALLYAWARD_HEARTBREAKER:
        g_sfx.PlayHBreak();
        break;
    }
}

// Must stay a wrapper: a direct call changes the registers of Setup (0xB6ED0).
static __forceinline void SetupTallySprite(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, int texture, int number)
{
    ((CFeTallySprite *)spr)->Setup(anchor, pivot, size, texture, number);
}

// FUNCTION: 0x000b6d00
// Adds a small icon to the row of player 1 (`first`) or 2: `texture` is a CTexture, `number` the number that rises
// from it. The rows grow from the edges of the screen inwards. The order of the locals must stay.
void CB3AftermathComponent::AddTallyRow(bool first, int texture, int number)
{
    CB3AftermathComponent *const self = this;
    int n, row, place;                  // `place`: counted from the row's node, negative = to its left
    if (first) {
        n = self->m_numIcons[0];
        row = 0;
        place = n;
        self->m_numIcons[0] = n + 1;
    } else {
        n = self->m_numIcons[1];
        row = 1;
        place = -n;
        self->m_numIcons[1] = n + 1;
    }
    int parent = (int)self->m_rowNodes[row];
    int layer = self->m_layer;
    CVec2 size(krRowIconSize, krRowIconSize);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor((float)place * 40.0f, 0.0f);
    CFeSprite **slot = &self->m_rows[row][n];
    CFeSpritePool *dict = &g_frontEndShared.m_spritePool;
    CFeSpriteDef *spr = dict->Alloc(parent, layer);
    *slot = (CFeSprite *)spr;
    SetupTallySprite(spr, &anchor, &pivot, &size, texture, number);
    STallyAnim *anim = &((STallySprite *)*slot)->anim;
    anim->state = TALLYFX_SPIN | TALLYFX_BOUNCE;
    anim->time = 0.0f;
}

// FUNCTION: 0x000b6dc0
// The texture of bonus `mode` (1-7).
int CB3AftermathComponent::BonusTexture(int mode)
{
    int *textures = (int *)m_textures;
    switch (mode) {
    case TALLYAWARD_5000:         return textures[0];
    case TALLYAWARD_10000:        return textures[1];
    case TALLYAWARD_20000:        return textures[2];
    case TALLYAWARD_CRASHBREAKER: return textures[3];
    case TALLYAWARD_DOUBLE:       return textures[4];
    case TALLYAWARD_FOUR_TIMES:   return textures[5];
    case TALLYAWARD_HEARTBREAKER: return textures[6];
    default: return 0;
    }
}

// FUNCTION: 0x000b6e20
// The number to show for bonus `mode`: points, the factor of a multiplier, or -1 for "1/2" (heartbreaker).
int FeTallyPoints(int mode)
{
    switch (mode) {
    case TALLYAWARD_5000:
    case TALLYAWARD_CRASHBREAKER:
        return 5000;
    case TALLYAWARD_10000:
        return 10000;
    case TALLYAWARD_20000:
        return 20000;
    case TALLYAWARD_DOUBLE:
        return 2;
    case TALLYAWARD_FOUR_TIMES:
        return 4;
    case TALLYAWARD_HEARTBREAKER:
        return -1;
    default:
        return 0;
    }
}

// FUNCTION: 0x000b6e70
// Adds the points of bonus `mode` to the bonus total of player `idx` and returns the total.
int CB3AftermathComponent::AddPoints(int mode, int idx)
{
    int *score = &m_bonusPoints[idx];
    switch (mode) {
    case TALLYAWARD_10000:
        *score += 10000;
        return *score;
    case TALLYAWARD_20000:
        *score += 20000;
        return *score;
    case TALLYAWARD_5000:
    case TALLYAWARD_CRASHBREAKER:
        *score += 5000;
        break;
    }
    return *score;
}

// Shows `text` as the banner (sprite m_bannerText), centred at the top; `style` picks the colours.
static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pivot(kHalf, 0.0f);               // 0.5, which must come from 0x3B1684
    CVec2 pos(0.0f, 0.0f);
    ((CHudSprite *)t->m_bannerText)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, colour, style, 0, 0, 52.0f, text, 0, FLT_MAX);
}
