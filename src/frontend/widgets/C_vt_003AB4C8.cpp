// Front-end widget CB3VOptionsSelectComponent (config/tu_split.csv tu 331, 0xEF060-0xF0E70, g_widgetMgr+0xB9C):
// the options-style menu with up to 9 items per column. Init (0xEF060) heads the TU (moved from
// C_vt_003AB528.cpp by consolidation4); the virtuals (0xEFF90/0xF0910) and SetItem (0xEF600) aren't decompiled yet.
// (p12_fe)
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krRowOverlap  = 0.6f;
const float krArrowWidth  = 12.0f;
const float krArrowHeight = 21.0f;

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
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // g_feFade
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/C_vt_003AB5D8.h"       // CFeSprite, g_iconRects
#include "frontend/menudesc.h"
#include "render/graphicsmgr.h"


#include "core/vec2init.h"

// The file's own constants, in the game's order (row 326 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
// n6x: the labels' column. One named constant for the whole file: the game reads every loaded 68.0 of this file from 0x398DE0, outside the
// literal pool, because C2 makes the first NAMED constant whose load it folds the home of that value.
static const float kOptionLabelX = 68.0f;
const float krFlashTime      = 0.4f;
const float krValueInset30   = 30.0f;
const float krLabelHeight    = 40.0f;
const float krSlideOverlap   = 0.9f;
const float krSlideDistance  = 320.0f;
const float krHalf           = 0.5f;
const float krBarEndOffset   = 640.0f;
static const float kValueTextSize = 26.0f;
const float krBoxInset       = 5.0f;
const float krSmallestHeight = 18.0f;
const float krArrowGap       = 5.0f;
const float krLeaveRate      = 3.0f;
const float krFlashEnd       = 0.4f;
extern const unsigned short g_feEllipsis[2] = { 0x2026, 0 };      // 0x00398E18

#include "core/startvalue.h"
const CVec2 kSelectBorder(2.0f, 2.0f);                                  // 0x00408A20
const float krReciprocalSelectTime = 1.0f / krFlashTime;                // 0x00572090 2.5
const float krItemOverlapB = krRowOverlap;                              // 0x00572094 0.6
extern const float krBarSpace = krItemOverlapB * 13.5f + kSelectBorder.x; // 0x00572034 10.1
const float krItemOptionTimeDefault = 1.0f - krSlideOverlap;            // 0x005720FC 0.1
const float krOneOverRowWindow = 1.0f / krItemOptionTimeDefault;        // 0x00572060 10
extern const float krFreshItemX = kOptionLabelX - krSlideDistance;      // 0x00572044 -252
extern const float krItemTextCentreX[9] = { krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f, krSlideDistance + 209.0f, krSlideDistance + 1.0f, krSlideDistance + 1.0f }; // 0x00572104 321 321 321 321 321 321 529 321 321 the value column per item type
const float krStartItemCentre = krItemTextCentreX[0] + 320.0f;          // 0x005720F0 641
const float krLevelPerStepValue = StartValue(248.0f / 20.0f);           // 0x005720D0 12.4 the frame's width in 20 steps
const float krLevelSpacing = StartValue(248.0f / 19.0f);                // 0x005720A4 13.0526
const CVec2 kItemBoxSize(256.0f, 24.0f);                                // 0x00408A28
const CVec2 kVolumeFrameSize(248.0f, 16.0f);                            // 0x00408A30
const CVec2 kNotchSize(krLevelSpacing, 16.0f);                          // 0x00408A38 13.0526
const CVec2 kSwitchBoxSize(48.0f, 24.0f);                               // 0x00408A40

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants326(float r) { return r * krValueInset30 + r * krLabelHeight + r * krHalf + r * krLeaveRate + r * krFlashEnd + r * krPopupWidth; }

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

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


// ---------------------------------------------------------------------------------------------------
// MVP drafts (mvploop11), written from the disassembly and build/decomp/frontend/widgets/C_vt_003AB4C8.c.
// Slot0 0xEFF90 is harness-visible (p568); SetItem 0xEF600 too since esc494.
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include "audio/sfxplayer.h"
#include "core/maths.h"                 // ClampF (the staggered slide-in clamp)

// FUNCTION: 0x000ef060
void CB3VOptionsSelectComponent::Init()
{
    Register();
    for (int i = 0; i < 9; i++) {
        m_lists[0][i] = 0;
        m_lists[1][i] = 0;
        m_lists[2][i] = 0;
        m_lists[3][i] = 0;
        m_extra[i] = 0;
    }
    m_A4 = 0;
    m_A8 = 0;
    m_D0 = 0;
    m_D4 = 0;
    m_D8 = 0;
}


// 0x1C1530 CGt2dFrame::AddChild inlined into the widget (as in C_vt_003AB490.cpp).
// The block pop returns an explicit 0 when the free list is empty: the game materialises it
// (`jne pop; xor eax,eax; jmp stores`) because the list head was compared with a zero register.
static __forceinline CFeBlock *FePopBlock(CFeBlockList *kids)
{
    CFeBlock *block = kids->heap->freeList;
    if (!block)
        return 0;
    kids->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = kids->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    kids->used = block;
    return block;
}
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FePopBlock(&parent->kids);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}
static __forceinline void FeSetPos(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->pos = p;
}
static __forceinline void FeSetSize(CFeSpriteDef *n, float x, float y)
{
    CVec2 p(x, y);
    n->size = p;
}

// FUNCTION: 0x000ef170 ?Func_EF170@CB3VOptionsSelectComponent@@QAE_NPBUSMenuHeader@@MPBUSMenuBody@@@Z
// (f6b 12 -> MATCH: the flag stores first, then root, then layer: root's load then precedes layer's spill, so the two
// overlap and layer takes EDX with root in ECX (layer first: no overlap, both ECX); with that order m_10 is a plain
// member store again (the `int *` slot put the +0xE0 store before the spill: 7). Formerly not matching, esc612 30 -> 12:
// the AddChild's size pair through a CVec2 pointer and `block++; n = block` before the colour (the game's `add eax,8`
// after the size stores; 21), FeResetRect's size pair through a CVec2 pointer (the `h + 64` add after it: 13), m_10
// through an `int *` slot (12); a slot parent in the AddChild went one row too early (27); left: the prologue loads
// body ([ebp+8]) before the m_active/m_0B stores and homes layer in ECX (game EDX, body after the root load);
// layer after the flags 13, root first 19, header slot too 12. esc392 121 -> 89: FePopBlock returns an explicit 0 for an empty free list (the game's `jne pop; xor eax,eax; jmp stores`); esc395 89 -> 30: returns bool (`mov al,1`; header + 10 stand-ins changed together: 85), `g_feFade.m_strings.m_next += 6` (the game adds to the loaded copy: 45), `i++` before `item++` (30); left: the body param loaded at entry (game: after the m_0A/m_0B stores and the root load; an `item` local copied at the top: no change), the first AddChild's `add eax,8` (n) computed before the colour stores in the game, the h+64 addss placement; older notes: the body param loaded at entry (game: after the m_0A/m_0B stores), the first rect's `add eax,8` placed two stores later in ours, the text-heap bump `mov eax,ecx; add ecx,0xc` (ours lea) and the loop's column-count reload order; earlier tried: layer read at the top, layer read late; AddChild copied from 0x1C1530 as in C_vt_003AB490.cpp)
// Opens the menu (this=ESI, header=EAX, centreX=XMM1, body on the stack): two root nodes under
// the front end's root (the item column frame at m_D4, the item parent at m_D8), a label sprite
// per column entry (SetItem / Func_EF450), the highlight bar (m_D0) and the bar's position.
bool CB3VOptionsSelectComponent::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    int layer = m_layer;
    Raw<float>(0xE0) = -1.0f;
    m_0C = (int)header;
    m_10 = (int)body;
    Raw<int>(0xDC) = -1;
    float h = (float)header->columns * 32.0f;
    Raw<float>(0xE4) = centreX - h * 0.5f;
    m_D4 = (int)FeAddChildInline(root);
    FeResetRect((CFeSpriteDef *)m_D4);
    FeSetPos((CFeSpriteDef *)m_D4, krItemTextCentreX[0], Raw<float>(0xE4) - 48.0f);
    FeSetSize((CFeSpriteDef *)m_D4, kItemBoxSize.x - krBoxInset, h + 64.0f);
    g_feFade.m_texDict.m_layers[m_layer + 3].m_0C = m_D4;
    m_D8 = (int)FeAddChildInline(root);
    FeResetRect((CFeSpriteDef *)m_D8);
    if (((SMenuHeader *)m_0C)->columns > 0) {
        const SMenuBody *item = body;
        int i = 0;
        do {
            m_lists[0][i] = g_feFade.m_texDict.Alloc(m_D8, layer + 1);
            m_lists[1][i] = 0;
            m_lists[2][i] = 0;
            m_lists[3][i] = 0;
            if (item->kind != 0) {
                if (item->kind == 5 && m_extra[i] == 0) {
                    unsigned short *text = g_feFade.m_strings.m_next;
                    g_feFade.m_strings.m_next += 6;
                    m_extra[i] = text;
                    *text = 0;
                }
                SetItem(i, false, krStartItemCentre);
            }
            Func_EF450(i, *(const int *)&krFreshItemX, false);    // the word of a float: see labelBits below
            i++;
            item++;
        } while (i < ((SMenuHeader *)m_0C)->columns);
    }
    m_D0 = (int)g_feFade.m_texDict.Alloc(m_D8, layer);
    MoveBar(0.0f);
    return true;
}

// FUNCTION: 0x000ef450
// Lays out an item's label text (item = index, firstWord = the float x of the label anchor) and
// shrinks its height until it fits the item's column; falls back to the small font under 18.
void CB3VOptionsSelectComponent::Func_EF450(int item, int firstWord, bool selected)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(selected);
    CFont *font = g_graphicsManager.m_font;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    CItem4C8 *it = &Items()[item];
    int style;
    if (it->disabled)
        style = 2;
    else
        style = (selected != 0);
    float maxW;
    if (it->type == 0)
        maxW = krItemTextCentreX[1] + kItemBoxSize.x - kOptionLabelX;
    else
        maxW = krItemTextCentreX[it->type] - kOptionLabelX - 40.0f;
    float height;
    if (selected) {
        height = 40.0f;
        Raw<float>(0xE0) = 0.0f;
    } else {
        height = g_k3A7964;
    }
    const unsigned short *text = *(const unsigned short **)it;
    float w = HudFontTextWidth(font, text);
    if (w * height > maxW)
        height = maxW / w;
    if (krSmallestHeight > height) {
        font = g_graphicsManager.m_fontSmall;
        if (selected) {
            height = 40.0f;
            Raw<float>(0xE0) = 0.0f;
        } else {
            height = g_k3A7964;
        }
        text = *(const unsigned short **)it;
        w = HudFontTextWidth(font, text);
        if (w * height > maxW)
            height = maxW / w;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)m_lists[0][item];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(*(float *)&firstWord, y);
    spr->SetupFontText(height, font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (hud/hudwidget.h)
extern const unsigned short g_feEllipsis[];  // 0x00398E18 L"\x2026"

static inline const CVec4 *FeShade(int style) { return &((const CVec4 *)&g_feFade)[style]; }
// A sprite's colour: the disabled shade, or `colour` (written as the default and then overridden, as the game loads both). n6x: the colours as
// their own objects; indexed from g_feFade each entry is a symbol of its own to C2, and the constants of 0xEFF90 are then reloaded in another order.
static __forceinline void SetShade(CFeSpriteDef *s, bool disabled, const CVec4 &colour)
{
    __m128 c = g_feFade.m_highlight.v;
    if (!disabled)
        c = colour.v;
    s->colour.v = c;
}

// esc494: built everywhere. The last XMM5/XMM6 difference came from the harness's naked _stricmp (inside the real
// CTexDict::Find): it wrote no XMM register, so Find looked XMM-preserving and LTCG gave x another register; the
// game's Find calls the non-LTCG CRT _stricmp and clobbers all XMMs. With the stand-in clobbering XMM0-7: conv
// SAME (x XMM5), SetItemOn/SetSeparatorOn MATCH, 552 -> 455.
// esc600: IntToWStr written in an inline candidate. SetItem's direct call took IntToWStr's dst out of EAX for the
// whole program (sublink string_001 + this TU; the game keeps EAX), although SetItem has no `and esp`; through the
// helper the harness score went 450 -> 427 as well. Same rule as worldtime's RaceMsgDigits (esc598).
static __forceinline void OptionValueDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}

// esc487 (drafts build): the real SetupText/WStrCopy/IntToWStr/CTexDict::Find bodies in the harness
// (C_vt_003AB4C8.callees.cpp; they were opaque cdecl calls that clobber every XMM, so x went to the stack) plus
// CONV_STACK_THIS/CONV_STACK_ASM(item/value): conv now this/item/value on the stack, ret 0xC as the game, x in
// XMM6 (game XMM5); 767 -> 552, SetItemOn 0xF0CB0 30 -> 1, SetSeparatorOn 0xF0CF0 38 -> 1 (only movss xmm5/xmm6).
// Left: ours cross-jumps the two SetupText calls into one (the game keeps both: arm 6 `call; jmp`, the else arm
// `call; movss xmm4, 0.5`), and hoists the 0.5 into XMM5 before the branch, so x takes XMM6. Tried: arm-6
// declaration order (no change; the slots already swap per arm as in the game), xr computed after the arms
// (x back on the stack, 579).
// i2w 333 -> 44: each SetImage call has a block of its own that writes its pairs in reverse parameter order (uv1, uv0,
// size, pivot, pos), with pos / pivot / uv1 shared by the function; the style test indexes Items() itself and `it`
// comes after it; the three layers are sums of the member; `text` is re-read from the item's buffer (it lives in ESI).
// Left: frame 0x48 (game 0x40: one pair too many), the XMM reload order after the type 5 call, and the shortening
// loop's `ell + w`, which the game adds in a copy of ell.

// The length of a text (inlined in front of the shortening loop).
static __forceinline int TextLen(const unsigned short *s)
{
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

// m28w (rule 200): named constants, not literals: each name moves the pool constants' symbols and with them the order of
// the reloads behind IntToWStr (0.5, xr, y). 6 to 12 names give 0, 5 or fewer 7 to 11.
// (q37x) They are names of the function: the game's file has none of them among its constants, and a function's name leaves none.

// FUNCTION: 0x000ef600 (MATCH m28w 11 -> 0: the named constants above, and in the harness storage for three undefined names. Older: m18w 11 unchanged, 22 builds: a BLOCK_BORDER after the text load 10 (not applied); equal arms on that load on `(int)this > item` put 0.5 first, but y before xr and their slots exchanged 21; equal-arm re-reads of a float 56-108. m15w 11 unchanged, 27 builds: dead 0.5 assignments, half locals, pool-object literals 11 or worse. m13w 11 unchanged, 22 builds: after IntToWStr the game reloads 0.5, xr, y, ours xr, y, 0.5; xr later
// 191, equal arms on each of the three 11-226, 0.5 from the pool object 80. i3w 44 -> 14, frame 0x40 = game: uv0 is shared by the function and by the two value-box
// arms, one width local for the test and the shortening loop. Left: the text pivot's slot ([ebp-0x2c], game -0x3c) and the
// XMM4 / XMM6 / XMM3 reload order after the type 5 call. i2w 333 -> 44; older: h14w 341 -> 333:driver globals with storage of their own; older: h12w 412 -> 341: Find("volumebar") inside each SetImage argument list (412 -> 345),
// text = 0 at its declaration, w + ell, y before the layers; the four CVec2 groups stay named locals (w51d). Left: frame
// 0x50 vs 0x40 (the game shares slots between the arms), text in ESI in the game. Older: 412; w50i took it to 371 by passing the four volume-bar SetImage calls of cases 7/8 through a `static __forceinline SetImageRef(const CVec2 &..)` wrapper with expression temporaries, but that form costs DrawSplitBar 0x48430 its MATCH in the whole-program link (w51d bisect by relink.py: only this file restores it; both cases must be in the named-local form; a noinline wrapper loses too; mechanism not identified, DrawSplitBar has no direct callers): reverted to the named locals; docs/research/batches/w51d.md; older: MVP draft, mvploop11; p564: harness-visible with CONV_STACK_THIS + CONV_STACK_ASM(item/value), a forceinline bool overload and real callee stand-ins (string_001, render_010, track_006) it is only XMM5->XMM6 for x, but then 0xF0CB0 and 0xF0CF0 lose their match on the same movss xmm5/xmm6 at the call; esc69: two SetupText arms give x XMM5 (finallink_esc69: all 13 callers masked-equal); the body still differs: frame 0x50 vs 0x40 (the game shares slots: pivX with uv1.y, the layer+4 temp with size.y; case 7/8 look like one inline helper expanded twice, with Find("volumebar") evaluated inside the SetImage argument list), `text` lives in ESI in the game and in the value slot here, IntToWStr is called with 3 pushes (game: buf in EAX, 2 pushes))
// The value column of item `item` (x = its column, krItemTextCentreX[type]; game: this on the stack, x in XMM5,
// ret 0xC): the value box (m_lists[1]), then by type the value text (1/2 fixed string, 3 string table,
// 4 text-bank id table, 5 a number, 6 Off/On), or for 7/8 the volume bar frame + level (m_lists[2]/[3]).
// Long text is cut with an ellipsis into the item's buffer at +4.
void CB3VOptionsSelectComponent::SetItem(int item, int value, float x)
{
    static const float kValueRowHeight = 32.0f;
    static const float kValueTextInset = 5.0f;
    static const float kVolumeFrameU = 0.9375f;     // the volume bar's frame in "volumebar"
    static const float kVolumeStepU = 0.046875f;    // one volume step, also the width of the balance mark (the game reads g_k399524's 3/64)
    static const float kVolumeBarHeight = 16.0f;
    static const float kBalanceFrameU = 0.890625f;  // the frame of type 8
    static const float kBalanceSteps = 9.0f;        // steps left of the middle
    static const float kValueTextMargin = 10.0f;
    CONV_STACK_THIS();
    CONV_STACK_ASM(item);
    CONV_STACK_ASM(value);
    float y = (float)item * kValueRowHeight;
    y += Raw<float>(0xE4);
    int layerLevel = m_layer + 4;       // esc69: the game computes all three layers up front (+4, +3, +2)
    int layerText = m_layer + 3;
    int layerBox = m_layer + 2;
    float pivX = 0.0f;
    CVec2 pos;                          // i2w: the position, pivot and lower-right uv pairs the sprite calls share
    CVec2 uv1;
    CVec2 pivot;
    CVec2 uv0;                          // i3w: shared too; the two value-box arms use pos and uv0 as their pivot / anchor pairs
    float xr = x + kValueTextInset;
    if (m_lists[1][item] == 0)
        m_lists[1][item] = g_feFade.m_texDict.Alloc(m_D8, layerBox);
    // esc69: two arms, each with its own pivot/anchor and SetupText call (the game has two call sites). One
    // shared call made x the second XMM value after xr (XMM6, game XMM5), which the callers see.
    if (Items()[item].type == 6) {
        pos.x = 0.0f;                   // the pivot
        pos.y = 0.5f;
        uv0.x = x;                      // the anchor
        uv0.y = y;
        ((CFeSpriteDef *)m_lists[1][item])->SetupText(&uv0, &pos, &kSwitchBoxSize, 5, 0.0f);
    } else {
        uv0.x = 0.0f;                   // the pivot
        uv0.y = 0.5f;
        pos.x = x;
        pos.y = y;
        ((CFeSpriteDef *)m_lists[1][item])->SetupText(&pos, &uv0, &kItemBoxSize, 5, 0.0f);
    }
    int style = Items()[item].disabled ? 2 : (Raw<int>(0xDC) == item);
    CItem4C8 *it = &Items()[item];
    const unsigned short *text = 0;
    // The game tests the types one by one (cmp cl,1 / 2 / 3 ...), 7 and 8 each with their own copy.
    unsigned char type = it->type;
    if (type == 1 || type == 2) {
        text = *(const unsigned short **)((char *)it + 8);
    } else if (type == 3) {
        text = (*(const unsigned short ***)((char *)it + 8))[value];
    } else if (type == 4) {
        text = g_textBank->strings[(*(int **)((char *)it + 8))[value]];
    } else if (type == 5) {
        OptionValueDigits((UTF16 *)m_extra[item], value);
        text = (const unsigned short *)m_extra[item];
    } else if (type == 6) {
        if (value == 0)
            text = g_textBank->strings[0x698 / 4];
        else
            text = g_textBank->strings[0x69C / 4];
        pivX = 0.5f;
        xr = kSwitchBoxSize.x * 0.5f + x;
    } else if (type == 7) {
        if (m_lists[2][item] == 0)
            m_lists[2][item] = g_feFade.m_texDict.Alloc(m_D8, layerText);
        {
            uv1.x = kVolumeFrameU;
            uv1.y = 1.0f;
            uv0.x = 0.0f;
            uv0.y = 0.5f;
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_lists[2][item])->SetImage(&pos, &pivot, &kVolumeFrameSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        if (m_lists[3][item] == 0)
            m_lists[3][item] = g_feFade.m_texDict.Alloc(m_D8, layerLevel);
        {
            float u = (float)value * kVolumeStepU;
            if (style == 1)
                style = 0x11;
            uv1.x = u;
            uv1.y = 0.5f;
            uv0.x = 0.0f;
            uv0.y = 0.0f;
            CVec2 size((float)value * krLevelPerStepValue, kVolumeBarHeight);
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_lists[3][item])->SetImage(&pos, &pivot, &size, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        return;
    } else if (type == 8) {
        if (m_lists[2][item] == 0)
            m_lists[2][item] = g_feFade.m_texDict.Alloc(m_D8, layerText);
        {
            uv1.x = kBalanceFrameU;
            uv1.y = 1.0f;
            uv0.x = 0.0f;
            uv0.y = 0.5f;
            pivot.x = 0.0f;
            pivot.y = 0.5f;
            pos.x = xr;
            pos.y = y;
            ((CFeSprite *)m_lists[2][item])->SetImage(&pos, &pivot, &kVolumeFrameSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        if (m_lists[3][item] == 0)
            m_lists[3][item] = g_feFade.m_texDict.Alloc(m_D8, layerLevel);
        if (style == 1)
            style = 0x11;
        {
            uv1.x = kVolumeStepU;
            uv1.y = 0.5f;
            uv0.x = 0.0f;
            uv0.y = 0.0f;
            CVec2 levelPivot(0.0f, 0.5f);
            pos.x = ((float)value + kBalanceSteps) * krLevelSpacing + xr;
            pos.y = y;
            ((CFeSprite *)m_lists[3][item])->SetImage(&pos, &levelPivot, &kNotchSize, FeShade(style),
                                                      g_hudTextures->Find("volumebar"), &uv0, &uv1, 0);
        }
        return;
    }
    if (text != 0 && *text != 0) {
        if (m_lists[2][item] == 0)
            m_lists[2][item] = g_feFade.m_texDict.Alloc(m_D8, layerText);
        float avail = ((CFeSpriteDef *)m_lists[1][item])->size.x - kValueTextMargin;
        const unsigned short *own = *(const unsigned short **)((char *)&Items()[item] + 4);
        float w;                        // i3w: one width for the test and the loop (28 -> 14)
        if (own != 0 && (w = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize) > avail) {
            WStrCopy((UTF16 *)own, (const UTF16 *)text);
            text = *(const unsigned short **)((char *)&Items()[item] + 4);
            float ell = HudFontTextWidth(g_graphicsManager.m_fontSmall, g_feEllipsis) * kValueTextSize;
            int n = TextLen(text);
            w = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize;
            while (n > 1 && ell + w > avail) {
                n--;
                ((UTF16 *)text)[n] = 0;
                w = HudFontTextWidth(g_graphicsManager.m_fontSmall, text) * kValueTextSize;
            }
            WStrCat((UTF16 *)text, (const UTF16 *)g_feEllipsis);
        }
        CVec2 textPivot(pivX, 0.5f);
        pos.x = xr;
        pos.y = y;
        ((CFeSpriteDef *)m_lists[2][item])->SetupFontText(kValueTextSize, g_graphicsManager.m_fontSmall, &pos, &textPivot, FeShade(style), text, (PFN_FeSpriteDraw)Draw2DTextB);
        return;
    }
    if (m_lists[2][item] != 0) {
        g_feFade.m_texDict.Free(layerText, m_lists[2][item]);
        m_lists[2][item] = 0;
    }
}


// FUNCTION: 0x000efc60
// esc335: MATCH (78 -> 15 -> 0). The game re-stores size (12, 21) before the second SetImage and shares the
// pivot/pos slots between the two calls (frame 0x20): each call has its own block with its own size/pivot/pos;
// y is computed before layer.
// Selector arrows of an item (this=ESI, item on the stack, x=XMM5): a selectable, enabled item
// gets a left arrow at x - 5 and a right arrow behind its first label (right of the label's
// width); anything else frees both. The 0xD80 widget is re-opened with the 0x100 flag.
void CB3VOptionsSelectComponent::Func_EFC60(int item, float x)
{
    CItem4C8 *it = &Items()[item];
    unsigned char type = it->type;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    int layer = m_layer + 2;
    if ((type == 3 || type == 4 || type == 5 || type == 2 || type == 6 || type == 7 || type == 8) &&
        !it->disabled) {
        if (m_A4 == 0)
            m_A4 = (int)g_feFade.m_texDict.Alloc(m_D8, layer);
        if (m_A8 == 0)
            m_A8 = (int)g_feFade.m_texDict.Alloc(m_D8, layer);
        {
            CVec2 size(krArrowWidth, krArrowHeight);
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(x - krArrowGap, y);
            ((CFeSprite *)m_A4)->SetImage(&pos, &pivot, &size, &g_feFade.m_selected, g_feSelectArrowTexture,
                                          &g_iconRects[19].uv0, &g_iconRects[19].uv1, 0);
        }
        {
            CVec2 size(krArrowWidth, krArrowHeight);
            CVec2 pivot(0.0f, 0.5f);
            CVec2 pos(((CFeSprite *)m_lists[1][item])->size.x + x + krArrowGap, y);
            ((CFeSprite *)m_A8)->SetImage(&pos, &pivot, &size, &g_feFade.m_selected, g_feSelectArrowTexture,
                                          &g_iconRects[20].uv0, &g_iconRects[20].uv1, 0);
        }
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *w = &g_widgetMgr.m_w0D80;
            unsigned __int64 flags = w->Raw<unsigned __int64>(0x10);
            w->Release();
            g_widgetMgr.m_w0D80.Func_D4700(flags | 0x100, 0xF);
        } else {
            g_widgetMgr.m_w0D80.Func_D4700(0x100, 0xF);
        }
        Raw<float>(0xE8) = 0.0f;
        Raw<float>(0xEC) = 1.0f;
    } else {
        if (m_A4 != 0) {
            g_feFade.m_texDict.Free(layer, (void *)m_A4);
            m_A4 = 0;
        }
        if (m_A8 != 0) {
            g_feFade.m_texDict.Free(layer, (void *)m_A8);
            m_A8 = 0;
        }
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *w = &g_widgetMgr.m_w0D80;
            unsigned __int64 flags = w->Raw<unsigned __int64>(0x10);
            w->Release();
            g_widgetMgr.m_w0D80.Func_D4700(flags | 0x100, 3);
        }
    }
}

// FUNCTION: 0x000efed0
void CB3VOptionsSelectComponent::MoveBar(float t)
{
    int idx = ((CFeListPos *)m_0C)->pos;
    CFeSpriteDef *item = (CFeSpriteDef *)m_lists[0][idx];
    float top = item->size.x + krBarSpace;
    float base = krMenuTotalWidth + 136.0f;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * 32.0f + Raw<float>(0xE4));
    ((CFeSpriteSetup *)m_D0)->SetupBar(&anchor, &pivot, diff + krBarEndOffset, 68.0f, t, &g_feFade.m_white);
}

// A sprite's x position, written back as a whole CVec2 (the game reads the pair into a temporary, sets x and
// copies it back). n6x: the sprite by reference, and the list read again for size.x / pos.y in the two helpers below: together they number
// the item pointer so that the 3/4 loop adds up `offset + items + 0xD` in the game's order (0xF072E, 0xF07A7).
static __forceinline void SetPosX(CFeSpriteDef *const &s, float x, CVec2 &p)
{
    p = s->pos;
    p.x = x;
    s->pos = p;
}

// Slides the value column of item i (value box, value text, volume level) at its column x plus the offset x0, for the
// phases 3 / 4. The selected item's arrows follow. i7w: the caller passes the box it tested, so m_lists[1][i] is named
// once and VC bases the loop's pointer on m_lists[2] as in the game.
static __forceinline void C4C8SlideValue(CB3VOptionsSelectComponent *w, CFeSpriteDef *box, int i, float x0, CVec2 &bp)
{
    const float &col = krItemTextCentreX[w->Items()[i].type];     // i8w: by reference (10 -> 5)
    float x = col + x0;                 // h13w: the column before the pair copy (108 -> 88)
    bp = box->pos;
    bp.x = x;
    box->pos = bp;
    if (((CFeListPos *)w->m_0C)->pos == i)
        w->Func_EFC60(((CFeListPos *)w->m_0C)->pos, x);
    CFeSpriteDef *val = (CFeSpriteDef *)w->m_lists[2][i];
    if (val == 0)
        return;
    if (w->Items()[i].type == 6)
        x = (kSwitchBoxSize.x * 0.5f + x) - val->size.x * 0.5f;
    else
        x = x + 5.0f;
    float y = val->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    // n13x: a nested `if`, not an early return (0xEFF90's `cmp [i],keep`, 1 -> 0)
    if (CFeSpriteDef *lvl = (CFeSpriteDef *)w->m_lists[3][i]) {
        if (w->Items()[i].type == 8)
            bp.x += (float)((unsigned char *)&w->Items()[i])[0xC] * krLevelSpacing;
        lvl->pos = bp;
    }
}

// Places the value column of item i at rest (phase 5).
static __forceinline void C4C8PlaceValue(CB3VOptionsSelectComponent *w, int i, CVec2 &bp)
{
    CFeSpriteDef *box = (CFeSpriteDef *)w->m_lists[1][i];
    bp = box->pos;
    float x = krItemTextCentreX[w->Items()[i].type];
    bp.x = x;
    box->pos = bp;
    CFeSpriteDef *val = (CFeSpriteDef *)w->m_lists[2][i];
    if (val == 0)
        return;
    if (w->Items()[i].type == 6)
        x = (kSwitchBoxSize.x * 0.5f + x) - ((CFeSpriteDef *)w->m_lists[2][i])->size.x * 0.5f;
    else
        x = x + 5.0f;
    float y = val->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    CFeSpriteDef *lvl = (CFeSpriteDef *)w->m_lists[3][i];
    if (lvl == 0)
        return;
    if (w->Items()[i].type == 8)
        bp.x += (float)((unsigned char *)&w->Items()[i])[0xC] * krLevelSpacing;
    lvl->pos = bp;
}

// The same placement for the slide-in (phase 2), working on the pair's x directly (h9w: the game's case 2 copy
// adds the slide offset in place, 0xF0109).
static __forceinline void C4C8SlideValueIn(CB3VOptionsSelectComponent *w, int i, float x0, CVec2 &bp)
{
    CFeSpriteDef *box = (CFeSpriteDef *)w->m_lists[1][i];
    bp = box->pos;
    bp.x = krItemTextCentreX[w->Items()[i].type] + x0;
    ((CFeSpriteDef *)w->m_lists[1][i])->pos = bp;       // i6w: written back through the list again, not `box` (58 -> 24)
    if (((CFeListPos *)w->m_0C)->pos == i)
        w->Func_EFC60(((CFeListPos *)w->m_0C)->pos, bp.x);
    CFeSpriteDef *val = (CFeSpriteDef *)w->m_lists[2][i];
    if (val == 0)
        return;
    float x = bp.x;
    if (w->Items()[i].type == 6)
        x = (kSwitchBoxSize.x * 0.5f + x) - ((CFeSpriteDef *)w->m_lists[2][i])->size.x * 0.5f;
    else
        x += 5.0f;
    float y = ((CFeSpriteDef *)w->m_lists[2][i])->pos.y;
    bp.x = x;
    bp.y = y;
    val->pos = bp;
    CFeSpriteDef *lvl = (CFeSpriteDef *)w->m_lists[3][i];
    if (lvl == 0)
        return;
    if (w->Items()[i].type == 8)
        bp.x = (float)((unsigned char *)&w->Items()[i])[0xC] * krLevelSpacing + x;
    lvl->pos = bp;
}

static __forceinline void PlaceOptionsBar(CFeSpriteDef *bar, float x0, float y)
{
    bar->pos = CVec2(x0 + krItemTextCentreX[0], y - 48.0f);
}

// The label flash: `timer` counts up to 0.4 s; -1 switches the flash off.
static __forceinline float OptionsFlash(float timer)
{
    return timer < 0.4f ? timer * krReciprocalSelectTime : -1.0f;
}

static __forceinline void AdvanceTimer(float &timer, float dt)
{
    timer = dt + timer;
}

// The item list's cursor and count: the game re-reads the m_0C pointer at every use.
static __forceinline CFeListPos *ListOf(CB3VOptionsSelectComponent *w)
{
    return (CFeListPos *)w->m_0C;
}

// esc683: the move cue through an inline candidate. Slot0 is an aligned frame; its direct call took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void OptionsMoveCue()
{
    g_sfx.Func_141400();
}

// FUNCTION: 0x000eff90 ?Slot0@CB3VOptionsSelectComponent@@ (MATCH; n13x 1 -> 0, plain C++: `i != keep`, and a nested `if` for the volume level in C4C8SlideValue; with an early `return` there VC reloads i in front of the compare and gives `mov edx,[i]; cmp edx,[keep]`.
// What else the form rests on: ONE function-scope `CVec2 tmp` for the position writes, 68.0 from one named object, `(1.0f - t) * 320.0f` written out for the bar and in the 3/4 loop, the column through a reference,
// C4C8SlideValue taking the box already tested (VC then walks the lists from m_lists[2]), ListOf(this) and Items()[sel] read again at every use, x0 inside case 2's loop, the arms in the order 2, 5, 3/4)
// Slot 0, the per-frame update (this=ECX, dt on the stack): phase 2 slides the labels in (staggered) and the
// value column from the right; phases 3/4 slide out (3 keeps the selected label and fades it); phase 5
// redraws the old and new selection when it changes, then runs the label flash (+0xE0) and the arrow bob
// (+0xE8/+0xEC).
void CB3VOptionsSelectComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    const int labelBits = 0x42880000;   // 68.0f, the label column, pushed as an integer immediate
    int &sel = Raw<int>(0xDC);
    int i;
    CVec2 tmp;   // the one position temporary the label and value-box writes share (w60b)
    switch (g_feFade.m_phase) {
    case 2: {
        int n = ListOf(this)->count;
        float step = 0.9f / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < ListOf(this)->count; i++) {
            float x0 = (1.0f - t) * 320.0f;
            float off = (float)i * step;
            float v = ClampF(t, off, krItemOptionTimeDefault + off);
            CFeSpriteDef *label = (CFeSpriteDef *)m_lists[0][i];
            SetPosX(label, kOptionLabelX - (1.0f - (v - off) * krOneOverRowWindow) * 320.0f, tmp);
            PlaceOptionsBar((CFeSpriteDef *)m_D4, (1.0f - t) * 320.0f, Raw<float>(0xE4));
            if (m_lists[1][i])
                C4C8SlideValueIn(this, i, x0, tmp);
        }
        MoveBar(t);
        return;
    }
    case 5: {
        if ((int)ListOf(this)->pos != sel) {
            OptionsMoveCue();
            if (sel < 0) {
                for (i = 0; i < ListOf(this)->count; i++) {
                    CFeSpriteDef *label = (CFeSpriteDef *)m_lists[0][i];
                    SetPosX(label, kOptionLabelX, tmp);
                    if (m_lists[1][i])
                        C4C8PlaceValue(this, i, tmp);
                }
            } else {
                Func_EF450(sel, labelBits, false);
            }
            {
                // (runs for sel < 0 too: the game jumps here after the loop, 0xF0372, and reads the entry before the list)
                CFeSpriteDef *v = (CFeSpriteDef *)m_lists[2][sel];
                if (v && Items()[sel].type != 7 && Items()[sel].type != 8)
                    SetShade(v, Items()[sel].disabled, g_feFade.colour);
                CFeSpriteDef *l = (CFeSpriteDef *)m_lists[3][sel];
                if (l)
                    SetShade(l, Items()[sel].disabled, g_feFade.colour);
            }
            sel = ListOf(this)->pos;
            CFeSpriteDef *v = (CFeSpriteDef *)m_lists[2][sel];
            if (v && Items()[sel].type != 7 && Items()[sel].type != 8)
                SetShade(v, Items()[sel].disabled, g_feFade.m_selected);
            CFeSpriteDef *l = (CFeSpriteDef *)m_lists[3][sel];
            if (l)
                SetShade(l, Items()[sel].disabled, g_feFade.m_white);
            Func_EF450(sel, labelBits, true);
            Func_EFC60(sel, krItemTextCentreX[Items()[sel].type]);
            MoveBar(1.0f);
        }
        if (Raw<float>(0xE0) < 0.0f)
            return;
        AdvanceTimer(Raw<float>(0xE0), dt);
        float f = OptionsFlash(Raw<float>(0xE0));
        ((CFeSpriteDef *)m_lists[0][sel])->m_2C = f;
        CFeSpriteDef *la = (CFeSpriteDef *)m_A4;
        if (la == 0)
            return;
        float p = Raw<float>(0xEC) * dt;
        p = p + Raw<float>(0xE8);
        Raw<float>(0xE8) = p;
        if (p > 0.4f) {
            Raw<float>(0xE8) = 0.4f;
            Raw<float>(0xEC) = Raw<float>(0xEC) * -1.0f;
        } else if (p < 0.0f) {
            Raw<float>(0xE8) = 0.0f;
            Raw<float>(0xEC) = Raw<float>(0xEC) * -1.0f;
        }
        float d = dt * 2.5f;
        d *= Raw<float>(0xEC);
        d *= 3.0f;
        la->pos = CVec2(la->pos.x - d, la->pos.y);
        CFeSpriteDef *ra = (CFeSpriteDef *)m_A8;
        ra->pos = ra->pos + CVec2(d, 0.0f);
        return;
    }
    case 3:
    case 4: {
        float t = g_feFade.m_progress;
        int keep = g_feFade.m_phase == 3 ? (int)ListOf(this)->pos : -1;
        if (sel >= 0) {
            sel = -1;
            for (int i = 0; i < ListOf(this)->count; i++) {
                if (i == keep) {
                    Func_EF450(i, labelBits, true);
                    ((CFeSpriteDef *)m_lists[0][i])->m_2C = -1.0f;
                } else {
                    Func_EF450(i, labelBits, false);
                }
            }
        }
        float a, b;
        if (t < 0.5f) {
            b = t * 2.0f;
            a = 1.0f - b;
        } else {
            b = 1.0f;
            a = -1.0f;
        }
        float x0 = (1.0f - t) * 320.0f;
        CFeSpriteDef *bar = (CFeSpriteDef *)m_D4;
        // i8w: the offset is written out here and in the loop; only labelX uses x0 (16 -> 10)
        bar->pos = CVec2((1.0f - t) * 320.0f + krItemTextCentreX[0], Raw<float>(0xE4) - 48.0f);
        float labelX = kOptionLabelX - x0;
        for (i = 0; i < ListOf(this)->count; i++) {
            CFeSpriteDef *box = (CFeSpriteDef *)m_lists[1][i];
            if (box)
                C4C8SlideValue(this, box, i, (1.0f - t) * 320.0f, tmp);
            if (i != keep) {
                CFeSpriteDef *label = (CFeSpriteDef *)m_lists[0][i];
                SetPosX(label, labelX, tmp);
            }
        }
        if (keep >= 0) {
            CVec4 *colour = &((CFeSpriteDef *)m_lists[0][keep])->colour;
            CVec4 c = *colour;
            c.w = b;
            *colour = c;
            // The flash value +0x2C, through the sprite's draw data (+0x20), read again from the list (0xF08A8).
            float *drawData = (float *)&((CFeSpriteDef *)m_lists[0][keep])->invSize;
            if (a < 0.0f)
                drawData[3] = -1.0f;
            else
                drawData[3] = a + 2.0f;
        }
        MoveBar(t);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x000f0910 (i4w 4 -> MATCH: the null test in FeFreeNodeInline's unlink. Older: esc409 164 -> 4: one local per layer offset (layer1..layer4; the allocator
// rematerialises the unspilled ones as `lea ecx,[ebp+k]` before the shl instead of folding +k into the displacement),
// m_active stored right after reading m_layer, and g_feFade.m_phase address-escaped in the driver (the game loads it
// after the store). Left: the last FeFreeNodeInline (m_D8) takes EDX/ECX where the game takes ECX/EDX; permuter.
// Earlier: plain layer locals, named layer2 = layer + 2 alone. esc563: still 4, the free-list tie class shared with
// 0xC3620/0xEA640 (see 0xC3620's note: the game takes the heap in the else arm's next register; ours EDX whenever
// the list is in a callee-saved register); no source form tried there moves it; f2d: 15 more forms of the helper,
// all 4 unless noted (build/agent_f2d/gen_f0910*.py): heap local re-read, one variable for heap and head, a
// `CFeHeap *&` / `CFeHeap **` to list->heap, `&list->heap->freeList` pointer (33; re-taken before the store 4),
// the first or the second heap read through its own `*(CFeHeap **)list` cast, `void **` views of the list or of the
// block, a `prev` local, a `next` local reused for the head, `heap->freeList` re-read for the test (29).
// Only the m_D8 site differs (list = ESI, the dead node register); the m_D4 site (list = ECX) matches)
// f38n: not part of the 0xCD560 hoist family: every free of the loop is conditional, the game hoists nothing here
// and ours agrees; the 4 is only the tie above.
// Virtual slot 1: frees every sprite the menu owns (the four item columns on layers +1..+4, the arrow
// sprites, the two label nodes and the bar), unregisters the widget and clears its layer.
void CB3VOptionsSelectComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    int layer1 = layer + 1;
    int layer2 = layer + 2;
    int layer3 = layer + 3;
    int layer4 = layer + 4;
    if (g_feFade.m_phase == 6 || g_feFade.m_phase == 3 || g_feFade.m_phase == 4) {
        for (int i = 0; i < 9; i++)
            m_extra[i] = 0;
    }
    for (int i = 0; i < 9; i++) {
        if (m_lists[0][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[0][i], layer1);
            m_lists[0][i] = 0;
        }
        if (m_lists[1][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[1][i], layer2);
            m_lists[1][i] = 0;
        }
        if (m_lists[2][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[2][i], layer3);
            m_lists[2][i] = 0;
        }
        if (m_lists[3][i]) {
            g_feFade.m_texDict.FreeInline(m_lists[3][i], layer4);
            m_lists[3][i] = 0;
        }
    }
    if (m_A4) {
        g_feFade.m_texDict.FreeInline((void *)m_A4, layer2);
        m_A4 = 0;
    }
    if (m_A8) {
        g_feFade.m_texDict.FreeInline((void *)m_A8, layer2);
        m_A8 = 0;
    }
    g_feFade.m_texDict.FreeInline((void *)m_D0, layer);
    m_D0 = 0;
    g_feFade.m_texDict.m_layers[m_layer + 3].m_0C = 0;
    FeFreeNodeInline((CGt2dFrame *)m_D4);
    m_D4 = 0;
    FeFreeNodeInline((CGt2dFrame *)m_D8);
    m_D8 = 0;
}

// FUNCTION: 0x000f0cb0
// Switches an item on or off, unless it is an action or a separator.
void CB3VOptionsSelectComponent::SetItemOn(int item, int on)
{
    unsigned char type = Items()[item].type;
    if (type != 0 && type != 6)
        SetItem(item, on, krItemTextCentreX[type]);
}

// FUNCTION: 0x000f0cf0
void CB3VOptionsSelectComponent::SetSeparatorOn(int item, bool value)
{
    unsigned char type = Items()[item].type;
    int off = 0;
    if (type == 6) {
        if (!value)
            off = 1;
        SetItem(item, off, krItemTextCentreX[6]);   // the int 0/1 is passed as is (no setne)
    }
}

// FUNCTION: 0x000f0d30
// Shows an item as disabled (!on) and refreshes its colours.
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    Items()[item].disabled = !on;
    Func_EF450(item, *(int *)m_lists[0][item], Raw < int > (0xDC) == item);
    CFeSpriteDef *label = (CFeSpriteDef *)m_lists[2][item];
    if (label) {
        if ((&Items()[item])->type != 7) {
            if ((&Items()[item])->type != 8) {
                label->colour = ((CVec4 *)& g_feFade)[(&Items()[item])->disabled ? 2 : Raw < int > (0xDC) == item];
            }
        }
    }
    CFeSpriteDef *value = (CFeSpriteDef *)m_lists[3][item];
    if (value) {
        int shade;
        if (Items()[item].disabled)
            shade = 2;
        else
            if (Raw < int > (0xDC) == item) {
                shade = 0x11;
            } else {
                shade = 0;
            }
        value->colour = ((CVec4 *)& g_feFade)[shade];
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
// ==== end of data ====
