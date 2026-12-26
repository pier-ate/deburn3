// Front-end widget C_vt_003AB578 (config/tu_split.csv, 0xBEB10-0xC0xxx, g_widgetMgr+0x6428):
// two grid-cursor sprites that ease towards a size taken from the lobby state. (W4D)
// 0xBEB10 is not a member of the widget: it reads the lobby object at 0x5560F0.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
#include "core/maths.h"
#include "cg1/fenode.h"                // CGt2dFrame (FreeRootInline)
#include "frontend/C_vt_003AB578.h"
#include "frontend/felobby.h"
#include "frontend/widgetmgr.h"         // g_widgetMgr.m_w60C0 (the lobby cursor, busy flag, pairs; esc71)
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "render/graphicsmgr.h"

// q3x: Update and Slot0 read these through g_feTune, one float array over 0x00406A30..0x00406A88 of the game's layout. They are separate
// objects; in our link the array ran into the wrong ones (0xBF5F0 took the arrow's offset for its uv, 0xBF7F0 white for the root's place).
#include "core/vec2init.h"

#include "frontend/freeroot.h"             // FreeRootInline (0xBF860, both roots)

#include "cg1/fenode.h"                // CFeNode, HudFontTextWidth
#include "core/textbank.h"
#include "track/texdict.h"
#include "core/vec4init.h"

// The file's own constants, in the game's order (row 288 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krCursorTextSize  = 20.0f;
const float krFillSpeed       = 3.0f;
const float krSmallestFill    = 0.1f;
const float krCursorValue205  = 205.0f;
const float krCursorValue140  = 140.0f;
const float krCursorValue2500 = 2500.0f;
const float krCursorValue500  = 500.0f;

extern const CVec2 kCursorTextPivot(0.5f, 0.0f);                        // 0x00406A20
extern const CVec2 kCursorArrowPivot(0.5f, 0.5f);                       // 0x00406A28
extern const CVec2 kCursorArrowSize(0.25f, 0.4f);                       // 0x00406A30 times kCursorScale
const CVec2 kCursorTopRight(1.0f, 0.0f);                                // 0x00406A38 no reader known, as the next two
const CVec2 kCursorBottomLeft(0.0f, 1.0f);                              // 0x00406A40
const CVec2 kCursorBottomRight(1.0f, 1.0f);                             // 0x00406A48
extern const CVec2 kCursorArrowUV0(0.015625f, 0.6875f);                 // 0x00406A50
extern const CVec2 kCursorArrowUV1(0.953125f, 1.0f);                    // 0x00406A58
extern const CVec2 kCursorTextOffset(256.0f, 384.0f);                   // 0x00406A60
extern const CVec2 kCursorArrowOffset(256.0f, 408.0f);                  // 0x00406A68
extern const CVec2 kCursorScale(384.0f, 32.0f);                         // 0x00406A70
extern const CVec2 kCursorRootPosition(0.0f, 384.0f);                   // 0x00406A78
extern const CVec2 kCursorRootSize(640.0f, 32.0f);                      // 0x00406A80
extern const CVec4F kCursorArrowColourB(1.0f, 1.0f, 1.0f, 1.0f);        // 0x00406A90
extern const CVec4F kCursorArrowColourA(0.3f, 0.3f, 0.3f, 1.0f);        // 0x00406AA0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants288(float r) { return r * krCursorValue205 + r * krCursorValue2500 + r * krCursorValue500 + r * krPopupWidth; }

// FUNCTION: 0x000beb10
int CFeLobby::SlotIndex(int slot)
{
    if (m_state != 3 && m_state != 4) {
        CFeLobbyRow *e = (CFeLobbyRow *)((char *)this + slot * 12);
        int n = 0;
        if (e->player)
            n = e->player->count;
        return e->index % Max(n, 1);
    }
    return 0;
}

// Where the two stat-label cursors sit in the scaled box (Init writes 0.481 / 0.789 with y 0; Open reads
// them). .data 0x00570088, NOT g_feTune+0x58 (that is 0x406A88, the arrow colour in .rdata: with the old
// store the labels sat at 0 and the arrows were purple; mvploop89).
extern CVec2 g_carCursorPos[2];         // 0x00570088

// FUNCTION: 0x000beb80
void C_vt_003AB578::Init()
{
    Register(3);
    m_cur[0] = g_k3A69C4;
    m_target[0] = g_k3A69C4;
    m_cur[1] = g_k3A69C4;
    m_target[1] = g_k3A69C4;
    m_a[0] = 0;
    m_sprites[0] = 0;
    m_b[0] = 0;
    m_a[1] = 0;
    m_sprites[1] = 0;
    m_b[1] = 0;
    g_carCursorPos[0].x = 0.481f;       // movss [0x570088] ...: the stat labels' positions, not g_feTune
    g_carCursorPos[0].y = 0.0f;
    g_carCursorPos[1].x = 0.789f;
    g_carCursorPos[1].y = 0.0f;
}

extern "C" int __cdecl _stricmp(const char *a, const char *b);

// 0x1C1530 CGt2dFrame::AddChild inlined (render2d_005's body; esc251: decompdecomp's form of Open's helpers).
static __forceinline CGt2dFrame *CursorAddChild(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// A node back at (0,0), size 1x1, white.
static __forceinline void CursorResetNode(CGt2dFrame *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}

// 0x2DDF0 CTexDict::Find inlined (track_006's body).
static __forceinline CTexture *CursorFindTexture(CTexDict *dict, const char *name)
{
    for (int i = 0; i < dict->count; i++) {
        CTexture *t = dict->entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// 0x1C1B20 CFeSpriteDef::SetupFontText inlined.
static __forceinline void CursorSetupText(CFeSpriteDef *spr, CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                          const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                          float height)
{
    float w = HudFontTextWidth(font, text);
    float sw = w * height;
    CVec2 sz(sw, height);
    *(CFont **)&spr->invSize.x = font;
    *(const unsigned short **)&spr->invSize.y = text;
    *(float *)&spr->m_28 = 1.0f / w;
    CVec2 off = *pivot * sz;
    spr->pos = *anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

static __forceinline void CursorSetupTextAt(CFeSpriteDef *spr, CFont *font, const CVec2 &anchor, const CVec2 *pivot,
                                            const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                            float height)
{
    CursorSetupText(spr, font, &anchor, pivot, colour, text, draw, height);
}

// 0x1C19A0 CFeSprite::SetImage (Draw2DImage callback) inlined.
static __forceinline void CursorSetImage(CFeSpriteDef *def, const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                                         const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1)
{
    CFeSprite *spr = (CFeSprite *)def;
    int *raw = (int *)spr;
    raw[0xC] = (int)texture;
    raw[0xD] = 0;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    *(CVec2 *)&raw[0xA] = *uv1;
    spr->pos = *pos - *pivot * *size;
    spr->size = *size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// m22w: the same for the second player's text, with the font and text stores in front of the scaled width (one shared
// order gives 8 or 12 instead of 0).
static __forceinline void CursorSetupTextAt2(CFeSpriteDef *spr, CFont *font, const CVec2 &anchor, const CVec2 *pivot,
                                             const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw,
                                             float height)
{
    float w = HudFontTextWidth(font, text);
    *(CFont **)&spr->invSize.x = font;
    *(const unsigned short **)&spr->invSize.y = text;
    float sw = w * height;
    CVec2 sz(sw, height);
    *(float *)&spr->m_28 = 1.0f / w;
    CVec2 off = *pivot * sz;
    spr->pos = anchor - off;
    spr->size = sz;
    spr->colour = *colour;
    spr->draw = draw;
}

// m22w: t + o, the first text's anchor. o.x is read volatile because the game loads it before the stack copy of t.x
// (the only matching form found; a plain read 11).
static __forceinline CVec2 CursorPlus(const CVec2 &t, const CVec2 &o)
{
    CVec2 r;
    r.x = *(MATCH_VOLATILE const float *)&o.x + t.x;
    r.y = t.y + o.y;
    return r;
}

// h7w 33 -> 18 (template climb, 682 builds): CursorSetImage copies uv1 as a CVec2 and subtracts `*pivot * *size` as an
// expression temporary (fixes both sprite mulss rows); left: the first text's offset.x load / x store order, one
// `sw` mulss a row early, and the first CursorFindTexture's `[ebx+edx+8]` base/index.
// FUNCTION: 0x000bec10 ?Open@C_vt_003AB578@@ (MATCH since m22w, 18 -> 0: a dead first expansion of one text and one arrow, see the body; m9w's text forms, now without its `one`; two of the 18 were the harness's own: g_carCursorPos ended where g_carCursorArrowPivot began. History: m17w 18 unchanged, 11 builds on m9w's 3: a do-while for either loop, a `const int &` index in either find or the first loop 3; one counter for both loops 119.
// m16w 18 unchanged, 18 builds: the forms that turn the first find (71-120) turn the second find and the arrow size's two products with it;
// repairing those with a volatile entry pointer, volatile size reads or shared scale locals 71-190. m12w 18 unchanged, 12 forms of the first find on m9w's 3: byte offsets into the entries 3, an own offset counter 88, `i ? i : i` 95-203, a count test in front 146. m10w 18 unchanged, 25 more forms, best still m9w's 3: the first CursorFindTexture's SIB order;
// the entry pointer read volatile turns only the second one, equal arms on address or index 98 and up. m9w, not applied, 3 (77 builds): m6x's form with a volatile read of o.x in its add helper, and for the second text `one = 1.0f`, the font and text stores, then `sw = w * one * height`, the size stores, 1 / w. Left: the SIB order of the first CursorFindTexture's `[ebx+edx+8]`; `CTexDict *const &d = g_feTextures` for both finds turns it but costs the mulss order (120). m6x, not applied, 9: the first text's anchor through an add helper of
// its own that reads the global volatile, `*(MATCH_VOLATILE const float *)&o.x + t.x`; left then: the second text's mulss one
// row early and CursorFindTexture's base/index. h8w 18, no change: 239 forms of the first text's anchor and the arrow sizes, 21 of the inlined SetImage / SetupFontText / Find bodies; w15b 45 -> 33: the first text's anchor is written `pos[0] * scale + offset`
// like the second's: the written operand order of CVec2 operator*(a, b) decides which global the first mulss loads, and
// it is INVERTED for this site (written `scale * pos[0]` ours loaded pos.x first, the game loads scale first; the
// second text's `pos[1] * scale` loads pos first as the game does); the add's written order and a named anchor local
// change nothing, a by-value `CVec2(off.x + t.x, t.y + off.y)` builder 262); permuter 400 s: 45; the rest as below.
// f5d (33 -> 33): CursorSetImage's `*pivot * *size` compiles to the same code as `*size * *pivot` (VC orders the
// two memory operands itself); the first text's x add and SetImage's size.x * pivot.x are the same tie in opposite
// directions (one side loads the global first and takes the just-copied stack slot as the memory operand), and the
// first CursorFindTexture's `[ebx+edx+8]` has base and index swapped only in the first of two expansions.
// esc337 (45, not attempted beyond reading): every
// difference is a scheduler/commutative-operand tie: the first text offset's x add takes offset.x as the
// register operand (y matches the other way round), two mulss one row late, `[ebx+edx+8]` base/index order,
// and SetImage's size.x * pivot.x loads pivot.x before the size store; esc251: decompdecomp's body (CGt2dFrame::AddChild, CTexDict::Find, SetupFontText and SetImage inlined as forceinline helpers; returns true) and its driver (CFeTexDict::Alloc stand-in, Open's globals defined, the call on 0x556358 as OpenCarShow); was a p567 harness build of the mvploop12 draft)
// f40b (33, no change): the extern declaration order of the g_carCursor* constants (block reversed, block above
// g_carCursorPos, both) gives identical code, so the operand ties do not follow symbol order; the constants as
// views of g_feTune (0x406A30, which overlaps ArrowSize..ColourA) score 103 (scale only) to 207 (all).
// Opens the widget: two root nodes (+0x34 the sprites' parent, +0x38 the clip of the three layers at
// (0,384) 640x32), per player a name text (strings 0x16E/0x170) on layer +0 and two "CarArrow" images
// (dim on layer +1, white on layer +2) at g_carCursorPos.
bool C_vt_003AB578::Open(bool b)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_rootPos = (CFeSpriteDef *)CursorAddChild(root);
    CursorResetNode((CGt2dFrame *)m_rootPos);
    m_3e = b;
    for (int i = 0; i < 2; i++) {
        m_b[i] = g_feFade.m_texDict.Alloc((int)m_rootPos, m_layer);
        m_a[i] = g_feFade.m_texDict.Alloc((int)m_rootPos, m_layer + 1);
        m_sprites[i] = g_feFade.m_texDict.Alloc((int)m_rootPos, m_layer + 2);
    }
    m_root = (CFeSpriteDef *)CursorAddChild(root);
    CursorResetNode((CGt2dFrame *)m_root);
    m_root->pos = kCursorRootPosition;
    m_root->size = kCursorRootSize;
    g_feFade.m_texDict.m_layers[m_layer].m_0C = (int)m_root;
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = (int)m_root;
    g_feFade.m_texDict.m_layers[m_layer + 2].m_0C = (int)m_root;
    // m22w: never runs. VC numbers the values of an inlined expression at its first expansion, and the first expansion
    // orders its operands differently from the later ones; the game's code is that of later ones throughout. With one text
    // and one arrow expanded here, the first FindTexture's index order and the arrows' products are the game's (both needed).
    if (0) {
        CursorSetupTextAt(m_b[0], g_graphicsManager.m_fontSmall, g_carCursorPos[0] * kCursorScale + kCursorTextOffset,
                          &kCursorTextPivot, &kCursorArrowColourA, g_textBank->strings[0x16E],
                          (PFN_FeSpriteDraw)Draw2DTextA, krCursorTextSize);
        CVec2 size = kCursorArrowSize * kCursorScale;
        CVec2 anchor = g_carCursorPos[0] * kCursorScale + kCursorArrowOffset;
        CursorSetImage(m_a[0], &anchor, &kCursorArrowPivot, &size, &kCursorArrowColourA, 0,
                       &kCursorArrowUV0, &kCursorArrowUV1);
    }
    CVec4 colour(g_feFade.colour.v);
    {
        const unsigned short *text = g_textBank->strings[0x16E];
        CursorSetupTextAt(m_b[0], g_graphicsManager.m_fontSmall, CursorPlus(g_carCursorPos[0] * kCursorScale, kCursorTextOffset),
                          &kCursorTextPivot, &colour, text, (PFN_FeSpriteDraw)Draw2DTextA, krCursorTextSize);
    }
    {
        const unsigned short *text = g_textBank->strings[0x170];
        CursorSetupTextAt2(m_b[1], g_graphicsManager.m_fontSmall, g_carCursorPos[1] * kCursorScale + kCursorTextOffset,
                          &kCursorTextPivot, &colour, text, (PFN_FeSpriteDraw)Draw2DTextA, krCursorTextSize);
    }
    for (int i = 0; i < 2; i++) {
        CTexture *tex = CursorFindTexture(g_feTextures, "CarArrow");
        CVec2 size = kCursorArrowSize * kCursorScale;
        CVec2 anchor = g_carCursorPos[i] * kCursorScale + kCursorArrowOffset;
        CursorSetImage(m_a[i], &anchor, &kCursorArrowPivot, &size, &kCursorArrowColourA, tex,
                       &kCursorArrowUV0, &kCursorArrowUV1);
        tex = CursorFindTexture(g_feTextures, "CarArrow");
        CVec2 sizeB = kCursorArrowSize * kCursorScale;
        CVec2 anchorB = g_carCursorPos[i] * kCursorScale + kCursorArrowOffset;
        CursorSetImage(m_sprites[i], &anchorB, &kCursorArrowPivot, &sizeB, &kCursorArrowColourB, tex,
                       &kCursorArrowUV0, &kCursorArrowUV1);
    }
    m_want = false;
    m_shown = false;
    return true;
}

// FUNCTION: 0x000bf4c0
void C_vt_003AB578::RefreshTargets()
{
    int cur = g_widgetMgr.m_w60C0.m_slotB;
    unsigned char flag;
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        flag = g_feLobby.m_entries[g_feLobby.m_selected + 20].flag;
    else
        flag = g_feLobby.m_entries[g_feLobby.m_selected].flag;
    m_want = (flag == 0);
    if (cur > -1 && g_widgetMgr.m_w60C0.m_a4 != 1) {
        m_target[0] = ClampF((g_widgetMgr.m_w60C0.m_phys[cur][1] - krCursorValue140) * (1.0f / 65.0f), g_k3A69C4, 1.0f);
        m_target[1] = ClampF((g_widgetMgr.m_w60C0.m_phys[cur][0] - g_k3A2808) * 0.0005f, g_k3A69C4, 1.0f);
    } else {
        m_target[0] = g_k3A69C4;
        m_target[1] = g_k3A69C4;
    }
}

// FUNCTION: 0x000bf5f0
void C_vt_003AB578::Update(float dt)
{
    if (m_target[0] > m_cur[0]) {
        m_cur[0] = dt * krFillSpeed + m_cur[0];
        if (m_cur[0] > m_target[0])
            m_cur[0] = m_target[0];
    } else if (m_cur[0] > m_target[0]) {
        m_cur[0] = m_cur[0] - dt * krFillSpeed;
        if (m_cur[0] < krSmallestFill)
            m_cur[0] = krSmallestFill;
    }
    if (m_target[1] > m_cur[1]) {
        m_cur[1] = dt * krFillSpeed + m_cur[1];
        if (m_cur[1] > m_target[1])
            m_cur[1] = m_target[1];
    } else if (m_cur[1] > m_target[1]) {
        m_cur[1] = m_cur[1] - dt * krFillSpeed;
        if (m_cur[1] < krSmallestFill)
            m_cur[1] = krSmallestFill;
    }
    for (int i = 0; i < 2; i++) {
        CFeSpriteDef *s = m_sprites[i];
        float v = (float)(int)((m_cur[i] + 0.0001f) * 10.0f) * 0.1f;
        CVec2 sz(kCursorScale.x * kCursorArrowSize.x * v, kCursorScale.y * kCursorArrowSize.y);   // esc62: operand order = the game's loads
        CVec2 uv((kCursorArrowUV1.x - kCursorArrowUV0.x) * v + kCursorArrowUV0.x, kCursorArrowUV1.y);
        s->size = sz;
        s = m_sprites[i];
        CVec2 *p = &s->invSize;
        p[0] = kCursorArrowUV0;
        p[1] = uv;
    }
    if (g_feLobby.m_state == 0 && m_want != m_shown) {
        bool hide;
        if (!m_want || m_3e)
            hide = true;
        else
            hide = false;
        int mode = !hide;
        g_feFade.m_texDict.m_layers[m_layer].mode = mode;
        g_feFade.m_texDict.m_layers[m_layer + 1].mode = mode;
        g_feFade.m_texDict.m_layers[m_layer + 2].mode = mode;
        m_shown = m_want;
    }
}

// Link-only (RULES p572, esc227): the harness escapes both; in the final link Slot0 scheduled its CVec2
// copy's first load ahead of the g_feFade.m_progress read (game: after it). /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeFe578[] = { &g_feFade.m_progress, &g_feFade.m_phase };

// FUNCTION: 0x000bf7f0
void C_vt_003AB578::Slot0(int arg)
{
    if (g_feFade.m_phase == 2 || g_feFade.m_phase == 3) {
        CVec2 p(kCursorRootPosition.x, (1.0f - g_feFade.m_progress) * kCursorRootSize.y);
        m_rootPos->pos = p;
    }
    RefreshTargets();
    Update(*(float *)&arg);
}

// FUNCTION: 0x000bf860
// MATCH i5x: i4w's null test in the root node's unlink. Older notes (w21d: twin 0xD1440 uses the FreeInline of the TexDict (list-shaped, item frees) which already is what the sprite frees here do; the 8 rows are only the two root-free tails (game `mov ecx,[esi]; mov ecx,[ecx+0x10]` ... `mov edx,[esi]`, ours edx then ecx); the matched out-of-line twin 0x1C1610 ends differently (edx, then ecx after `pop esi`), so it does not show the game's inline-copy register choice (esc563 class); two register swaps in the tail of each inlined root-free (4 lines; ecx/edx order); tried: 4 spellings of the tail, shared list helper, harness FeListFree `if (f = block->next = ..)` tail; suspect: the inlined root-free is another header-inline helper, see ltcg-matching.md esc87 free-list push tie; best score 8; esc325 class: register tie (the free-list push re-reads list->heap into ECX then EDX in the game, EDX then ECX here), skipped)
void C_vt_003AB578::Release()
{
    m_active = false;
    for (int i = 0; i < 2; i++) {
        if (m_b[i]) {
            g_feFade.m_texDict.FreeInline(m_b[i], m_layer);
            m_b[i] = 0;
        }
        if (m_a[i]) {
            g_feFade.m_texDict.FreeInline(m_a[i], m_layer + 1);
            m_a[i] = 0;
        }
        if (m_sprites[i]) {
            g_feFade.m_texDict.FreeInline(m_sprites[i], m_layer + 2);
            m_sprites[i] = 0;
        }
    }
    g_feFade.m_texDict.m_layers[m_layer].m_0C = 0;
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = 0;
    g_feFade.m_texDict.m_layers[m_layer + 2].m_0C = 0;
    FreeRootInline(m_root);
    m_root = 0;
    FreeRootInline(m_rootPos);
    m_rootPos = 0;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
#include "core/vec4init.h"
CVec2 g_carCursorPos[2];                                 // 0x00570088 (q33x: from core/zerodata.cpp)
// ==== end of data ====
