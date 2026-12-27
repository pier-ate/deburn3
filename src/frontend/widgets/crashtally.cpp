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
#include "fx/fxtypes.h"                 // g_breakerState
#include "game/raceobj.h"               // g_race.Is390
#include "game/racers.h"                // g_raceState
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "vehicle/netsnapshot.h"        // g_session
#include "debug/entitymgr.h"            // g_worldTime
#include "frontend/fetext.h"            // FormatMoney
#include "frontend/loadscreen.h"        // FormatWithText
#include "frontend/helpbar.h"
#include "gamemodes/modec.h"            // g_73B938
#include "core/rdataconst.h"            // g_k3B1684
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
    FreeBlockAt(g_feFade.m_texDict.m_layers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b5770 ?Open@CB3AftermathComponent@@QAE_NXZ
// Opens the tally: its big texts and icons under a node at (320,170), scaled 0.8, a node for each player's row of small
// icons at (35,344) and (565,344), the eight HUD_crash_* textures, and no icons yet.
// `n0` and `layer` must be used twice as they are.
bool CB3AftermathComponent::Open()
{
    char *self = (char *)this;
    int row;
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    ((CFeTallyObj *)&m_tally)->Init(&g_feFade.m_texDict, layer + 1, layer);
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    CGt2dFrame *n0 = FeAddChildInline(root);
    *(CGt2dFrame **)(self + 0x70) = n0;
    FeSetPos(n0, krTallyX, 170.0f);     // krTallyY, which must stand here as a number
    FeSetSize(*(CGt2dFrame **)(self + 0x70), krTallyScale, krTallyScale);
    CGt2dFrame *n1 = FeAddChildInline(root);
    *(CGt2dFrame **)(self + 0x74) = n1;
    FeSetPos(n1, krLeftMarkerX, krMarkerY);
    FeSetSize(*(CGt2dFrame **)(self + 0x74), 1.0f, 1.0f);
    *(CGt2dFrame **)(self + 0x78) = n0 = FeAddChildInline(root);
    FeSetPos(n0, krRightMarkerX, krMarkerY);
    FeSetSize(*(CGt2dFrame **)(self + 0x78), 1.0f, 1.0f);
    for (int i = 0; i < 8; i++)
        ((CTexture **)(self + 0xA4))[i] = g_hudTextures->Find(g_tallyTextureNames[i]);
    for (row = 0; row < 2; row++) {
        ((int *)(self + 0xC4))[row] = 0;
        ((int *)(self + 0xCC))[row] = 0;
        for (layer = 0; layer < 5; layer++)
            m_rows[row][layer] = 0;
    }
    *(float *)(self + 0xD4) = 0.0f;
    *(int *)(self + 0xDC) = -1;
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
    char *self = (char *)this;
    int layer = m_layer;
    FeFreeRootSprite(*(CFeSpriteDef **)(self + 0x70));
    CGt2dFrame **nodes = (CGt2dFrame **)(self + 0x74);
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
    t->FreeSprites();
    t->FreeAll();
    m_active = false;
}

// The icons of the bonuses 1 to 7, and one more for a stolen score.
const char *g_tallyTextureNames[8] = {                   // 0x003EB120
    "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_breaker", "HUD_crash_x2", "HUD_crash_x4",
    "HUD_crash_skull", "HUD_crash_stealer",
};

#define g_feWidget550C38 IN_OBJECT(g_widgetMgr, 0xd08, CB3HelpBarComponent *)  // 0x00550C38 = g_widgetMgr.m_w0D08
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// The animation of an icon, at +0x20 of its sprite (see DrawTallySprite in crashtallysprites.cpp).
struct STallyAnim
{
    char          pad00[8];
    float         time;                 // +0x28 of the sprite
    unsigned char state;                // +0x2C
    unsigned char flags : 1;            // +0x2D bit 0: with the strikeout ring
};
struct STallySpriteState
{
    char          pad00[0x20];
    STallyAnim    anim;                 // +0x20
};


// Starts the icon's animation `state` from the beginning.
static __forceinline void RestartSprite(CFeSprite *spr, unsigned char state)
{
    STallySpriteState *s = (STallySpriteState *)spr;
    if (s) {
        s->anim.state = state;
        s->anim.time = 0.0f;
    }
}

// Keeps the rectangle of text `i` at rest; CFeTally::Update swells the text from it.
static __forceinline void CopyRects(CFeTallyObj *t, int i, const CFeSpriteDef *sp)
{
    const int *r = (const int *)sp;
    ((int *)&t->m_v[0][i])[0] = r[0];
    ((int *)&t->m_v[0][i])[1] = r[1];
    ((int *)&t->m_v[1][i])[0] = r[2];
    ((int *)&t->m_v[1][i])[1] = r[3];
}

// The sound of bonus `mode` (1-7).
static __forceinline void PlayModeCue(int mode)
{
    switch (mode) {
    case 1: case 2: case 3:
        g_sfx.PlayCashBonus();
        break;
    case 4:
        g_sfx.PlayCBreak();
        break;
    case 5: case 6:
        g_sfx.PlayMulti();
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
}

static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour);

// The tally sub-object of the widget (+0x10), and the node its sprites go under (w+0x70; not a layer).
static __forceinline CFeTallyObj *TallyOf(CB3AftermathComponent *w) { return (CFeTallyObj *)&w->m_tally; }
static __forceinline int TallyLayer(CB3AftermathComponent *w) { return TallyOf(w)->m_layerW; }

// The tally's sprites go under `parent`; its own sprite is allocated on first use.
static __forceinline void TallySetParent(CFeTallyObj *t, int parent)
{
    t->m_parent = parent;
    if (!t->m_bannerText)
        t->m_bannerText = t->m_dict->Alloc(parent, t->m_layerA);
}

// The centre row shows `text` (FeTallySetMode mode 5).
static __forceinline void TallyShowCentre(CFeTallyObj *t, int parent, const wchar_t *text)
{
    if (!t->m_sprite[0] && text)
        t->ShowCentre(parent, false, text);
    CopyRects(t, 0, t->m_sprite[0]);
    t->m_text[0] = text;
    t->m_textStartTime = g_audioTime;
    t->m_pulsing[0] = 1;
    t->m_turnedBright[0] = 0;
    t->m_turnedBack[0] = 0;
    t->m_banner = 1;
}

// The left and right rows show `text` and `text2` (FeTallySetMode mode 6).
static __forceinline void TallyShowPair(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2)
{
    for (int i = 0; i < 2; i++) {
        if (!t->m_sprite[i]) {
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
        CopyRects(t, i, t->m_sprite[i]);
        if (i == 0)
            t->m_text[i] = text;
        else
            t->m_text[i] = text2;
        t->m_textStartTime = g_audioTime;
        t->m_pulsing[i] = 1;
        t->m_turnedBright[i] = 0;
        t->m_turnedBack[i] = 0;
        t->m_banner = 0;
    }
}

struct STallySide { int row, player; };     // case 6's loop position; row is never used

// The banner of step 8. Must stay a helper.
static __forceinline void TallyShowPrompt(CFeTallyObj *t, int parent, const wchar_t *text)
{
    TallySetParent(t, parent);
    t->FreeSprites();
    ShowPrompt(t, text, 4, &kTallyWhite);
}

// Steps 19 and 20: the total as a money amount in the middle. Must be called in both cases, not once after the switch.
static __forceinline void TallyShowPoints(CB3AftermathComponent *w, int points)
{
    unsigned short *s = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    FormatMoney(s, points);
    FeTallySetMode(TallyOf(w), TallyLayer(w), s, 0, 5, 0, 0);
    g_sfx.PlayTallySwoosh(1.0f, 1.0f);
    g_sfx.PlayCashBonus();
}
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int inv, int inv2);

// FUNCTION: 0x000b5d80 ?TallyStartRow@@
// Starts step `type` of the tally: notes the start time (+0xD4) and the duration (+0xD8), shows the texts and icons of
// the step and plays its sound. `arg` and `extra` come from the queue of the caller (0x72FE0): mostly the bonuses of
// player 1 and 2. Steps: 3 adds two small icons, 4 / 5 count the points of a bonus, 6 pays them into the money bar,
// 9 to 13 the multipliers, 14 to 16 a stolen score, 17 the medal, 18 who won, 19 / 20 the total; 0, 7, 8 are banners.
// Step 17 passes an unset text for any other award, as the game does.
void __stdcall TallyStartRow(int type, CB3AftermathComponent *w, int arg, int extra)
{
    bool breakerFlag = (&g_breakerState.m_cooperative)[1];         // 0x73A15B: CBreakerState +0x4FB, which has no name yet
#if defined(_M_IX86) && _MSC_VER < 1400
    const wchar_t *textL;                                   // cases 5 and 17; case 17 passes it unset for some awards
#else
    const wchar_t *textL = 0;
#endif

    *(float *)&w->m_a4[0xd4 - 0xa4] = g_audioTime;          // +0xD4 start time
    *(float *)&w->m_a4[0xd8 - 0xa4] = s_rowDuration[type];  // +0xD8 duration
    switch (type) {
    case 0:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0x229c / 4], 0, 0, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case 3:
        FeTallyAwardRows(arg, extra, w);
        return;
    case 4: {
        const wchar_t *text = (const wchar_t *)g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        FormatMoney((UTF16 *)text, w->AddPoints(arg, 0));
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        TallyShowCentre(t, parent, text);
        int row = ++*(int *)&w->m_a4[0xdc - 0xa4];
        STallyAnim *anim = &((STallySpriteState *)w->m_rows[0][row])->anim;   // the game does not test for null here
        anim->state = 0x18;
        anim->time = 0.0f;
        g_sfx.PlayCashBonus();
        return;
    }
    case 5: {
        int *score = (int *)&w->m_a4[0xcc - 0xa4];
        const wchar_t *textR;
        if (arg || score[0] > 0) {
            textL = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            FormatMoney((UTF16 *)textL, w->AddPoints(arg, 0));
        } else {
            textL = 0;
        }
        if (extra || score[1] > 0) {
            textR = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            FormatMoney((UTF16 *)textR, w->AddPoints(extra, 1));
        } else {
            textR = 0;
        }
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        TallyShowPair(t, parent, textL, textR);
        int &rowIdx = *(int *)&w->m_a4[0xdc - 0xa4];
        rowIdx++;
        for (int k = 0; k < 10; k += 5)
            RestartSprite(w->m_rows[0][rowIdx + k], 0x18);
        g_sfx.PlayCashBonus();
        return;
    }
    case 6: {
        // ONLY-MATCHING: the counter is the second member of a struct; a plain int changes the loop
        STallySide side;
        for (side.player = 0; side.player < 2; side.player++) {
            int idx = breakerFlag ? side.player == 0 : side.player;
            int count = ((int *)&w->m_a4[0xcc - 0xa4])[idx];
            if (count > 0)
                g_feWidget550C38.SetAmount(*(int *)((char *)&g_raceState.racerPool[side.player] + 0x1754) + count, idx == 1);
        }
        CFeTallyObj *t = TallyOf(w);
        if (g_session && (void *)g_session == (void *)&g_game.crashSetup2P) {
            int parent = t->m_layerW;
            TallySetParent(t, parent);
            TallyShowPair(t, parent, 0, 0);
            return;
        }
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        TallyShowCentre(t, parent, 0);
        g_sfx.PlayCashBonus();
        return;
    }
    case 7:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0x22a0 / 4], 0, 0, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case 8:
        TallyShowPrompt(TallyOf(w), TallyLayer(w), g_textBank->strings[0x22a4 / 4]);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case 9: {
        int n = w->GetCount(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        t->FreeSprites();
        t->Rebuild(parent, n);
        PlayModeCue(arg);
        return;
    }
    case 10: {
        int a = w->GetCount(extra);
        int b = w->GetCount(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        t->FreeSprites();
        t->RebuildPair(b, parent, a);
        PlayModeCue(arg);
        PlayModeCue(extra);
        return;
    }
    case 11: {
        int a = w->GetCount(extra);
        int b = w->GetCount(arg);
        CFeTallyObj *t = TallyOf(w);
        int parent = t->m_layerW;
        TallySetParent(t, parent);
        t->FreeSprites();
        t->RebuildPair(b, parent, a);
        TallySetParent(t, TallyLayer(w));
        t->m_pairMeeting = 1;
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    }
    case 12: {
        CFeTallyObj *t = TallyOf(w);
        if (arg == extra && arg && extra) {
            int n = w->GetCount(arg);
            TallySetParent(t, t->m_layerW);
            int i = 0;
            if (n) {
                do {
                    RestartSprite((CFeSprite *)t->m_extra[i], 1);
                } while (++i < 2);
            } else {
                do {
                    STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
                    if (s) {
                        s->anim.state = 0x21;
                        s->anim.flags = 1;
                        s->anim.time = 0.0f;
                    }
                } while (++i < 2);
            }
            g_sfx.PlayCount();
        } else {
            TallySetParent(t, t->m_layerW);
            int i = 0;
            do {
                STallySpriteState *s = (STallySpriteState *)t->m_extra[i];
                if (s) {
                    s->anim.state = 0x21;
                    s->anim.flags = 1;
                    s->anim.time = 0.0f;
                }
            } while (++i < 2);
            g_sfx.PlayNMulti();
        }
        return;
    }
    case 13: {
        if (breakerFlag) {
            if (arg)
                g_feWidget550C38.SetAmount(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), false);
            if (extra)
                g_feWidget550C38.SetAmount(g_73B938, true);
        } else {
            if (arg)
                g_feWidget550C38.SetAmount(g_73B938, false);
            if (g_game.Is390() && extra)
                g_feWidget550C38.SetAmount(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), true);
        }
        CFeTallyObj *t = TallyOf(w);
        TallySetParent(t, t->m_layerW);
        int i = 0;
        do {
            RestartSprite((CFeSprite *)t->m_extra[i], 1);
        } while (++i < 2);
        int &rowIdx = *(int *)&w->m_a4[0xdc - 0xa4];
        rowIdx++;
        for (int k = 0; k < 10; k += 5)
            RestartSprite(w->m_rows[0][rowIdx + k], 0x18);
        return;
    }
    case 14:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0x261c / 4], 0, 0xc,
                       *(int *)&w->m_a4[0xc0 - 0xa4], 0);
        g_sfx.PlaySteal();
        return;
    case 15:
        FeTallySetMode(TallyOf(w), TallyLayer(w), 0, 0, 0xd, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    case 16:
        g_feWidget550C38.SwapAmounts();
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        g_sfx.PlaySteal();
        return;
    case 17: {
#if defined(_M_IX86) && _MSC_VER < 1400
        int mode;                               // unset for other awards too: the game then passes what is in extra
#else
        int mode = extra;
#endif
        switch (arg) {                          // textL is left unset for other awards, as in the game
        case 13:
            textL = g_textBank->strings[0x99c / 4];
            mode = 2;
            g_engineDuckTime = g_worldTime + 0.25f;
            g_sfx.Play(g_sfx.m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);
            g_sfx.Play(g_sfx.m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
            break;
        case 12:
            textL = g_textBank->strings[0x998 / 4];
            mode = 3;
            g_sfx.PlayMedal(1, false);
            break;
        case 11:
            textL = g_textBank->strings[0x994 / 4];
            mode = 4;
            g_sfx.PlayMedal(2, false);
            break;
        }
        FeTallySetMode(TallyOf(w), TallyLayer(w), textL, 0, mode, 0, 0);
        return;
    }
    case 18: {
        const wchar_t *text;                    // must be one variable for all three arms
        if (arg == 10) {
            text = g_textBank->strings[0x2824 / 4];
        } else if (arg == 8) {
            text = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            const UTF16 *fmt = g_textBank->strings[0xbc0 / 4];
            CUniText name((const UTF16 *)((char *)&g_raceState.racerPool[0] + 0x1984));
            FormatWithText((UTF16 *)text, fmt, name);
        } else {
            text = (const wchar_t *)g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            const UTF16 *fmt = g_textBank->strings[0xbc0 / 4];
            CUniText name((const UTF16 *)((char *)&g_raceState.racerPool[1] + 0x1984));
            FormatWithText((UTF16 *)text, fmt, name);
        }
        FeTallySetMode(TallyOf(w), TallyLayer(w), text, 0, 0, 0, 0);
        g_sfx.PlayTallySwoosh(1.0f, 1.0f);
        return;
    }
    case 19:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0xb78 / 4], 0, 0, 0, 0);
        TallyShowPoints(w, g_73B938);
        return;
    case 20:
        FeTallySetMode(TallyOf(w), TallyLayer(w), g_textBank->strings[0xbbc / 4], 0, 0, 0, 0);
        TallyShowPoints(w, g_73B938 + *(int *)((char *)&g_raceState.racerPool[1] + 0x1768));
        return;
    default:
        return;
    }
}

// FUNCTION: 0x000b69a0
// Takes the big texts and icons off the screen and zeroes the clock.
void CB3AftermathComponent::ResetTally()
{
    *(float *)&m_a4[0xd4 - 0xa4] = 0.0f;
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_bannerText) {
        t->m_dict->Free(t->m_layerA, t->m_bannerText);
        t->m_bannerText = 0;
    }
    t->FreeSprites();
    t->FreeAll();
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
// that of each bonus from 4 to 7. Player 2's icon gets the points of bonus A, as in the game.
void FeTallyAwardRows(int modeA, int modeB, CB3AftermathComponent *w)
{
    if (modeA)
        w->AddTallyRow(true, w->GetCount(modeA), FeTallyPoints(modeA));
    if (modeB)
        w->AddTallyRow(false, w->GetCount(modeB), FeTallyPoints(modeA));
    g_sfx.Play(g_sfx.m_channelB, 0x59515E7D68200000ui64, 1.0f, 1.0f, false, 0.2f);
    switch (modeA) {
    case 4:
        g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
    case 6:
        g_sfx.Play(g_sfx.m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
    switch (modeB) {
    case 4:
        g_sfx.Play(g_sfx.m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
    case 6:
        g_sfx.Play(g_sfx.m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 7:
        g_sfx.PlayHBreak();
        break;
    }
}

// Must stay a wrapper: a direct call changes the registers of Setup (0xB6ED0).
static __forceinline void SetupTallySprite(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, int invX, int invY)
{
    ((CFeTallySprite *)spr)->Setup(anchor, pivot, size, invX, invY);
}

// FUNCTION: 0x000b6d00
// Adds a small icon to the row of player 1 (`first`) or 2: `count` is really its texture, `points` the number that rises
// from it. The rows grow from the edges of the screen inwards. The order of the locals must stay.
void CB3AftermathComponent::AddTallyRow(bool first, int count, int points)
{
    CB3AftermathComponent *const self = this;
    int n, col, sign;
    if (first) {
        n = *(int *)((char *)self + 0xc4);
        col = 0;
        sign = n;
        *(int *)((char *)self + 0xc4) = n + 1;
    } else {
        n = *(int *)((char *)self + 0xc8);
        col = 1;
        sign = -n;
        *(int *)((char *)self + 0xc8) = n + 1;
    }
    int parent = *(int *)((char *)self + 0x74 + col * 4);
    int layer = *(short *)((char *)self + 8);
    CVec2 size(krRowIconSize, krRowIconSize);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor((float)sign * 40.0f, 0.0f);
    CFeSprite **slot = &self->m_rows[col][n];
    CFeTexDict *dict = &g_feFade.m_texDict;
    CFeSpriteDef *spr = dict->Alloc(parent, layer);
    *slot = (CFeSprite *)spr;
    SetupTallySprite(spr, &anchor, &pivot, &size, count, points);
    char *tail = (char *)*slot + 0x20;
    *(tail + 0xc) = 6;
    *(float *)(tail + 8) = 0.0f;
}

// FUNCTION: 0x000b6dc0
// The texture of bonus `mode` (1-7; +0xA4, filled by Open), despite the name.
int CB3AftermathComponent::GetCount(int mode)
{
    int *counts = (int *)((char *)this + 0xa4);
    switch (mode) {
    case 1: return counts[0];
    case 2: return counts[1];
    case 3: return counts[2];
    case 4: return counts[3];
    case 5: return counts[4];
    case 6: return counts[5];
    case 7: return counts[6];
    default: return 0;
    }
}

// FUNCTION: 0x000b6e20
// The number to show for bonus `mode`: points, the factor of a multiplier, or -1 for "1/2" (heartbreaker).
int FeTallyPoints(int mode)
{
    switch (mode) {
    case 1:
    case 4:
        return 5000;
    case 2:
        return 10000;
    case 3:
        return 20000;
    case 5:
        return 2;
    case 6:
        return 4;
    case 7:
        return -1;
    default:
        return 0;
    }
}

// FUNCTION: 0x000b6e70
// Adds the points of bonus `mode` to the bonus total of player `idx` (+0xCC) and returns the total.
int CB3AftermathComponent::AddPoints(int mode, int idx)
{
    int *score = (int *)((char *)this + 0xcc) + idx;
    switch (mode) {
    case 2:
        *score += 10000;
        return *score;
    case 3:
        *score += 20000;
        return *score;
    case 1:
    case 4:
        *score += 5000;
        break;
    }
    return *score;
}

// Shows `text` as the banner (sprite m_bannerText), centred at the top; `style` picks the colours.
static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pivot(g_k3B1684, 0.0f);           // 0.5, which must come from 0x3B1684
    CVec2 pos(0.0f, 0.0f);
    ((CHudSprite *)t->m_bannerText)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, colour, style, 0, 0, 52.0f, text, 0, FLT_MAX);
}
