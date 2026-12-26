// Front-end widget C_vt_003AB488 (config/tu_split.csv tu 282, 0xB5770-0xB5D80, .CRT$XCU segment
// 267: headers H1 H2 H3 H5 H4 H6). (W4D)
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
#include "core/assign.h"                // AssignRef (esc631/esc636)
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
#include "frontend/C_vt_003AB4C0.h"
#include "gamemodes/modec.h"            // g_73B938
#include "core/rdataconst.h"            // g_k3B1684
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 281 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
// Per-row duration of TallyStartRow's row types (.rdata 0x3953C8).
static const float s_rowDuration[21] = {
    0.9f, 0.4f, 0.7f, 0.6f, 0.6f, 0.6f, 0.9f, 0.7f, 0.7f, 0.8f, 0.8f,
    1.5f, 1.0f, 0.9f, 1.0f, 1.0f, 1.5f, 2.0f, 2.0f, 1.2f, 1.2f,
};

const float krRowTextSize = krFontScaleX;                               // 0x0056FB2C 0.4 no reader known
const CVec4F kRowWhite(1.0f, 1.0f, 1.0f, 1.0f);                         // 0x00406440 no reader known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants281(float r) { return r * krDoubleStep + r * krFourfoldStep + r * krSmallPointStep + r * krMiddlePointStep + r * krLargePointStep + r * krTallyY + r * krRowValue2 + r * krRowShare + r * krRowStart + r * krPopupWidth; }

extern const char *g_tallyTextureNames[8];      // 0x003EB120 (.data: the HUD_crash_* texture names)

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
// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
    // the parent store comes first in the game, right after `add eax,8` (as [n+0x48]); a named slot gives that
    // (esc612: 23 -> 6; the block-relative store (esc254) went before the add, a plain n->parent after pos.y)
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    CGt2dFrame **par = &n->parent;
    *par = parent;
    n->pos.x = 0.0f;
    // matching (esc636, the esc631/esc633 dead-tuple lever): the discarded reference result of AssignRef is still a
    // tuple when the block is scheduled; it raises this 0.0f store's height, so the `xorps` that makes the zero is
    // scheduled before Open's 320.0 load as in the game (6 -> MATCH; same on any of the later size/colour stores,
    // none on pos.x or the parent store)
    AssignRef(n->pos.y, 0.0f);
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// The CVec2 is an expression temporary, not a named local (f38x): a named 8-aligned local makes Open a function
// its aligned caller (C_vt_003AC0A4::Slot0 0x72CC0) aligns for, so in the whole-program link Open lost its own
// `and esp,-8` and gave CFeTallyObj::Init 0xB79A0 an aligned entry too; a temporary is aligned on the frame but
// asks nothing of the callers (the game realigns in both).
static __forceinline void FeSetPos(CGt2dFrame *n, float x, float y)
{
    n->pos = CVec2(x, y);
}
static __forceinline void FeSetSize(CGt2dFrame *n, float x, float y)
{
    n->size = CVec2(x, y);
}

// Frees a node's children, then the node itself from its parent's list (FeFreeRootSprite's body).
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
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// The heap's block release (0x1C68C0's body).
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

// The row sprites' release: the same body, with the block header reached as `mem - 8` on an integer.
static __forceinline void FreeRowSprite(CFeSprite *&slot, int layer)
{
    FreeBlockAt(g_feFade.m_texDict.m_layers, slot, layer);
    slot = 0;
}

// FUNCTION: 0x000b5770 ?Open@C_vt_003AB488@@QAE_NXZ
// esc636 6 -> MATCH: AssignRef on FeAddChildInline's pos.y zero store moves the xorps above the 320.0 load.
// f38x whole-program MATCH (was 114 in the link: no `and esp,-8`, locals off EBP): FeSetPos / FeSetSize build
// their CVec2 as a temporary (see there), and CFeTallyObj::Init 0xB79A0 does the same; relink f38x_final +2, 0 lost.
// History (esc612 23 -> 6: FeAddChildInline's parent store
// through a named slot (`CGt2dFrame **par = &n->parent; *par = parent;` before the pos stores) lands right after
// `add eax,8` like the game's; left: the 320.0 load is hoisted above the xorps (game: after it); FeSetPos through a
// CVec2 pointer 80. Earlier: best 23 (esc254 from ddc, was 92): the index texture loop, the row clear indexed from +0xC4/+0xCC reusing `layer` as the inner counter, m_layer read after the flag stores, n0 reused for the third node, and the inlined AddChild's parent store through the block (+0x50) fixed the frame and loops; left only scheduling: the parent store lands before `add eax,8` (game: right after, as [n+0x48]; a typed/n-based store goes after pos.x/y, 30) and the 320.0 load order; tried before: inline AddChild with block local, early-return FeTakeBlock, pointer-walk texture loops, cc[row-2] pointer-IV row clear; esc304: n->parent first through n (30: lands after pos.y like the out-of-line AddChild 0x1C1530), block store after pos.y (59: n gets its own register); score 23)
// Builds the tally widget: the tally sub-object, three nodes (root at (320,170) scaled 0.8 and two
// markers at (35,344) and (565,344)), the eight HUD_crash_* textures, and clears the sprite rows.
bool C_vt_003AB488::Open()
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
    FeSetPos(n0, krTallyX, 170.0f);     // literal: the value's address is the pool's (q24x)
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
// The `push ebp; and esp,-8; push ecx` frame: a deleted CVec2 (CONV_ALIGN_OBJ) in a virtual that calls the
// aligned-entry 0xB7E60 (esc34).
// Slot 0: update the tally and advance the clock of every row sprite.
void C_vt_003AB488::Slot0(int arg)
{
    CONV_ALIGN_OBJ();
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

// FUNCTION: 0x000b5ae0 ?Release@C_vt_003AB488@@UAEXXZ (i4w 11 -> MATCH: the null test in FeFreeNodeInline's unlink, `nodes++, row++`. Older: only register choice: game keeps the heap pointer chain in ECX/EDX swapped in the node unlink and in the row sprites' [layers + layer*16 + 4] address (ecx=layer<<4, edx=layers); structure, `sub eax,8` header step and the loop all match; tried: FreeBlockAt/FreeInline/(int)mem-8 row helpers, block-before-list order, integer SIB arithmetic, sv48_10: FreeRows' matched FreeBlockAt row form (same 11), freeList head local (same), list-before-block in the node free (31), indexed node read (29), row pointer local (42); suspect: whole-function ECX/EDX colouring tie, not a source shape; best score 11)
// Widget slot 1: frees the root node, the two marker nodes, both rows of sprites and the tally.
// esc326 class: register tie (ECX/EDX swapped across the list unlinks, one SIB order); skip class.
// w20c (still 11): twin 0xB69E0 FreeRows is already ported (sv48_10); the two diff blocks are the same list->heap
// ECX/EDX tie as 0xC3620 plus the row address's ecx/edx and the loop counter's ecx/edx: one colouring decision.
void C_vt_003AB488::Release()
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
    if (t->m_0c) {
        FreeBlockAt(t->m_dict->m_layers, t->m_0c, t->m_layerA);
        t->m_0c = 0;
    }
    t->FreeSprites();
    t->FreeAll();
    m_active = false;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_tallyTextureNames[8] = {                   // 0x003EB120
    "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_breaker", "HUD_crash_x2", "HUD_crash_x4",
    "HUD_crash_skull", "HUD_crash_stealer",
};
// ==== end of data ====

// ---- from widgets_002.cpp (tools/filemerge.py --move) ----
#define g_feWidget550C38 IN_OBJECT(g_widgetMgr, 0xd08, CB3HelpBarComponent *)  // 0x00550C38 = g_widgetMgr.m_w0D08 (TODO(merge): use the member)
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// The tally's sprite state bytes as the row play-out writes them (TODO(merge): CFeSprite +0x2C/+0x2D are padding).
// The animation block at +0x20 (case 4 of TallyStartRow addresses it through its own pointer, `add edi,0x20`).
struct STallyAnim
{
    char          pad00[8];
    float         time;                 // +0x28 of the sprite
    unsigned char state;                // +0x2C
    unsigned char flags : 1;            // +0x2D bit 0 (the game sets it with a load/or/store: a bitfield)
};
struct STallySpriteState
{
    char          pad00[0x20];
    STallyAnim    anim;                 // +0x20
};


// Restarts the sprite's animation clock in `state` (the game does it for every existing sprite of a row).
static __forceinline void RestartSprite(CFeSprite *spr, unsigned char state)
{
    STallySpriteState *s = (STallySpriteState *)spr;
    if (s) {
        s->anim.state = state;
        s->anim.time = 0.0f;
    }
}

// The tally's two halves take their rectangles from the sprite the Show* call made (or the first).
static __forceinline void CopyRects(CFeTallyObj *t, int i, const CFeSpriteDef *sp)
{
    const int *r = (const int *)sp;
    ((int *)&t->m_v[0][i])[0] = r[0];
    ((int *)&t->m_v[0][i])[1] = r[1];
    ((int *)&t->m_v[1][i])[0] = r[2];
    ((int *)&t->m_v[1][i])[1] = r[3];
}

// Cue for a tally mode 1..7 (cash bonus, circuit break, multi, heartbreak).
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

// The tally sub-object of the widget (+0x10); TallyLayer(w) is its m_layerW (w+0x70), which the game
// re-reads through w at every FeTallySetMode call.
static __forceinline CFeTallyObj *TallyOf(C_vt_003AB488 *w) { return (CFeTallyObj *)&w->m_tally; }
static __forceinline int TallyLayer(C_vt_003AB488 *w) { return TallyOf(w)->m_layerW; }

// The tally's sprites go under `parent`; its own sprite is allocated on first use.
static __forceinline void TallySetParent(CFeTallyObj *t, int parent)
{
    t->m_parent = parent;
    if (!t->m_0c)
        t->m_0c = t->m_dict->Alloc(parent, t->m_layerA);
}

// The centre row shows `text` (FeTallySetMode mode 5).
static __forceinline void TallyShowCentre(CFeTallyObj *t, int parent, const wchar_t *text)
{
    if (!t->m_sprite[0] && text)
        t->ShowCentre(parent, false, text);
    CopyRects(t, 0, t->m_sprite[0]);
    t->m_text[0] = text;
    t->m_4c = g_audioTime;
    t->m_b50[0] = 1;
    t->m_b52[0] = 0;
    t->m_b54[0] = 0;
    t->m_b56 = 1;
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
        t->m_4c = g_audioTime;
        t->m_b50[i] = 1;
        t->m_b52[i] = 0;
        t->m_b54[i] = 0;
        t->m_b56 = 0;
    }
}

struct STallySide { int row, player; };     // case 6's loop position; row is not used there

// Type 8's prompt. l2x: a helper of its own, so its text is read before its parent as in the game (39 -> 36).
static __forceinline void TallyShowPrompt(CFeTallyObj *t, int parent, const wchar_t *text)
{
    TallySetParent(t, parent);
    t->FreeSprites();
    ShowPrompt(t, text, 4, &kTallyWhite);
}

// Types 19 and 20: the points total in the centre row. l2x: expanded in both cases, not shared after the switch (36 -> 1): VC
// joins the two copies, but only after they have advanced the EAX / ECX / EDX rotation.
static __forceinline void TallyShowPoints(C_vt_003AB488 *w, int points)
{
    unsigned short *s = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    FormatMoney(s, points);
    FeTallySetMode(TallyOf(w), TallyLayer(w), s, 0, 5, 0, 0);
    g_sfx.Func_141F90(1.0f, 1.0f);
    g_sfx.PlayCashBonus();
}
void __stdcall FeTallySetMode(CFeTallyObj *t, int parent, const wchar_t *text, const wchar_t *text2, int mode, int inv, int inv2);

// FUNCTION: 0x000b5d80 ?TallyStartRow@@
// l2x 39 -> MATCH: the two helpers above, and cases 5 and 17 share `textL` (the slot case 17 reads unset). History:
// k2x 59 -> 39: case 17's mode has no first value (945 insns as the game); k1x 175 -> 59: case 6's counter is a struct
// member, see there; the notes on `imul i,0x27E0` below are answered by that.
// i4x 191 -> 175 (case 6's idx set first, replaced under the flag); before: score 279 (w51h: the whole remaining diff is case 6 and what follows it (945 vs 944 insns, so every later jump / jump-table operand is shifted by 2: ~78 of the rows are only that); the cause is the game's EBX zero register, created before the loop (`xor ebx,ebx; xor esi,esi`, then `cmp esi,ebx`, `cmp ecx,ebx`, and after the loop `cmp eax,ebx`, `mov [edi+0x50],ebx`): with EBX taken, ESI = i has no free partner for a pointer IV, hence the `imul i,0x27E0`; ours has no zero register until after the loop (`test`, then `xor edx,edx`) and so strength-reduces; nothing in the source (index, accessor, row reference) changes that, see ltcg-matching esc50/esc192 on when a zero register exists); (f26a, was 340: FeTallySetMode declared (t, parent, text, ..): the game evaluates the text before the layer at all 9 sites), was 1525 before esc255's port of ddc's body (the 0x3B1684 pivot load in ShowPrompt, the case 4 `add edi,0x20` anim pointer, faithful sfx bodies + an aligned provider chain in the harness): entry convention, frame, case layout and the shared 19/20 tail follow the game; left: case 6 strength-reduces racerPool[i] into a pointer IV (game keeps `imul` and EBX=0 as a zero register; f26a: for-loop, an inline accessor, explicit `i * 0x27e0`, a copied index are all neutral), case 17 homes mode in EBX/text in [ebp+8] (game the reverse: mode stays in extra's home [ebp+8], text in EBX and read from [ebp-0x10] on the unset path; f26a: writing `extra` in place 406, a function-level text shared with case 5 / 18 neutral, mode declared at the top 411, mode before text neutral, a default arm 289), the register copies `mov ecx,esi; mov eax,ebx` at the last FeTallySetMode site are swapped ((parent, .., t) 371 and (parent, t, text) 314 do not fix it), register-allocation ties in cases 4, 9-11, 13)
// i3x 279 -> 191: case 17's mode exposed (CONV_EXPOSE), case 18 with one text variable. Left: case 6's
// `imul i,0x27E0` (~100 rows with the shifted jumps). ~75 more loop forms tried (goto, while, break, unsigned, enum,
// index copies, two increments, __int64 / struct / pointer copies, folded arithmetic): all are strength-reduced. An
// index VC cannot reduce proves the cause: with `racerPool[i & 1]` the whole case follows the game but for the extra
// `and eax,1` and the function scores 92; not used, the game has no `and`.
// Starts a tally row of type `type` on the tally widget w: stamps the row clock (+0xD4 time, +0xD8 duration)
// and then, per type, sets the prompt text and sprites of the tally (FeTallySetMode / Rebuild / RebuildPair)
// and plays the cue. arg and extra are the two counts/modes the caller (0x72FE0) reads from its row queue.
// Declared (type, w, arg, extra): see frontend/C_vt_003AB488.h. Case 17's default arm passes an unset text
// (the game reads an uninitialised local, [ebp-0x10]).
void __stdcall TallyStartRow(int type, C_vt_003AB488 *w, int arg, int extra)
{
    bool breakerFlag = (&g_breakerState.m_4fa)[1];         // 0x73A15B (TODO(merge): CBreakerState +0x4FB is unnamed)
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
        g_sfx.Func_141F90(1.0f, 1.0f);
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
        STallyAnim *anim = &((STallySpriteState *)w->m_rows[0][row])->anim;   // no null test here in the game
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
        // matching (k1x 175 -> 59): the player counter is the second member of a pair. VC does not strength-reduce an
        // index built from a struct member (at an offset other than 0), so racerPool[i] stays `imul i,0x27E0`.
        STallySide side;
        for (side.player = 0; side.player < 2; side.player++) {
            int idx = breakerFlag ? side.player == 0 : side.player;
            int count = ((int *)&w->m_a4[0xcc - 0xa4])[idx];
            if (count > 0)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[side.player] + 0x1754) + count, idx == 1);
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
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 8:
        TallyShowPrompt(TallyOf(w), TallyLayer(w), g_textBank->strings[0x22a4 / 4]);
        g_sfx.Func_141F90(1.0f, 1.0f);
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
        t->m_b57 = 1;
        g_sfx.Func_141F90(1.0f, 1.0f);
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
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), false);
            if (extra)
                g_feWidget550C38.Func_CA700(g_73B938, true);
        } else {
            if (arg)
                g_feWidget550C38.Func_CA700(g_73B938, false);
            if (g_game.Is390() && extra)
                g_feWidget550C38.Func_CA700(*(int *)((char *)&g_raceState.racerPool[1] + 0x1768), true);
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
        g_sfx.Func_141F90(1.0f, 1.0f);
        return;
    case 16:
        g_feWidget550C38.UpdateBounds();
        g_sfx.Func_141F90(1.0f, 1.0f);
        g_sfx.PlaySteal();
        return;
    case 17: {
#if defined(_M_IX86) && _MSC_VER < 1400
        int mode;                               // k2x: unset for other awards too (59 -> 39): it lives in extra's stack
                                                // slot, so the game passes extra there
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
        const wchar_t *text;                    // i3x: one variable for all three arms (ESI), no buffer local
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
        g_sfx.Func_141F90(1.0f, 1.0f);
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
// Frees the tally's sprites and zeroes the clock.
void C_vt_003AB488::ResetTally()
{
    *(float *)&m_a4[0xd4 - 0xa4] = 0.0f;
    CFeTallyObj *t = (CFeTallyObj *)&m_tally;
    if (t->m_0c) {
        t->m_dict->Free(t->m_layerA, t->m_0c);
        t->m_0c = 0;
    }
    t->FreeSprites();
    t->FreeAll();
}

// FUNCTION: 0x000b69e0
// Returns the two rows of five sprites to the heap.
void C_vt_003AB488::FreeRows()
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
// (esc123: matched by fixing the callee 0xB6D00's body, which now takes this=ECX, first=AL.)
// Adds a tally row for each non-zero mode (A to the first column, B to the second, both with the
// points step of mode A), plays the row cue and then the cue for each mode (4..7).
void FeTallyAwardRows(int modeA, int modeB, C_vt_003AB488 *w)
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

// Calls Setup from a frame with no aligned object (keeps Setup's this=EAX register entry, esc44).
static __forceinline void SetupTallySprite(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot,
                                           const CVec2 *size, int invX, int invY)
{
    ((CFeTallySprite *)spr)->Setup(anchor, pivot, size, invX, invY);
}

// FUNCTION: 0x000b6d00
// (esc123: this=ECX/first=AL once `this` is last used by the slot address, after the layer read:
// layer local after parent, slot after the CVec2s (48 -> 12); col before sign in each arm (-> MATCH).
// The convention fix also matches the caller 0xB6BB0.)
// Adds a row sprite to the first or second tally column (the column's counter steps up).
void C_vt_003AB488::AddTallyRow(bool first, int count, int points)
{
    C_vt_003AB488 *const self = this;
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
// The count kept for a game mode (1-7).
int C_vt_003AB488::GetCount(int mode)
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
// The points step for a game mode.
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
// Adds the mode's points to a slot's running score and returns it.
int C_vt_003AB488::AddPoints(int mode, int idx)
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

// Prompt text on the tally's own sprite (m_0c): centred at the top, `style` picks the layout.
static __forceinline void ShowPrompt(CFeTallyObj *t, const wchar_t *text, int style, const CVec4 *colour)
{
    CVec2 pivot(g_k3B1684, 0.0f);           // the game loads its 0.5 from 0x3B1684 (esc255 from ddc)
    CVec2 pos(0.0f, 0.0f);
    ((CHudSprite *)t->m_0c)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, colour, style, 0, 0, 52.0f, text, 0, FLT_MAX);
}
