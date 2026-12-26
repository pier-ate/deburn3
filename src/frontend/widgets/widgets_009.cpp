// Icon-row size callbacks and CB3TableComponent helpers (config/tu_split.csv tu 325,
// 0xED680-0xED960, .CRT$XCU segment 307: headers H1 H2 H3 H5 H4 H6).
//
// 0xED680 / 0xED6A0 are the "size" halves of the {draw, size, data} records that the 2D text
// layout (0x1C4BF2) calls for inline icons: `CVec2 size(text, data)`, cdecl through a pointer,
// result in a hidden slot. They are installed next to the draw callbacks 0xED530
// (DrawFeIconRow, widgets_008) and 0xED280 (widgets_007) by 0xA2B0D and 0xA2AB7/0xB1E16.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krTextLineCount = 3.0f;
const float krRowIconHeight = 12.0f;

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
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fedraw.h"

#include "core/conv.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "frontend/febar.h"
#include "frontend/fecommon.h"
#include "frontend/fetextfit.h"
#include "cg1/fenode.h"
#include "cg1/wstring.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"       // g_frontEndRequest, FindGoalSlot
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "track/texdict.h"
#include "cg1/cgsid.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "frontend/fetitle.h"           // g_feTexture46468C
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"           // g_carIds
#include "frontend/fetext.h"            // FormatTime, FormatDistance
#include "assets/vehicledb.h"           // FindVehicleIndex
#include "assets/events.h"              // FindTrackIndex
#include "game/savegame.h"              // g_progress
#include "profile/records.h"            // SRecords (FeListScroll's record tables)
#include "core/rdataconst.h"            // g_k3A1248 (pi/180: the game reads the .rdata object, esc208)
#include "render/graphicsmgr.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order (row 320 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krRowIconGap  = 2.0f;
const float krFrameBorder = 3.0f;
const float krArrowGap    = 5.0f;

const CVec2 kUpArrowPivot(0.0f, 0.0f);                                  // 0x004A34C0
const CVec2 kDownArrowPivot(0.0f, 1.0f);                                // 0x004085A0
const CVec2 kArrowSize(24.0f, 12.0f);                                   // 0x004085A8
const CVec2 kUpArrowUV0(0.0f, 0.0f);                                    // 0x004A34C8
const CVec2 kDownArrowUV1(0.3125f, 0.0f);                               // 0x004085B0
const CVec2 kDownArrowUV0(0.0f, 0.34375f);                              // 0x004085B8
const CVec2 kUpArrowUV1(0.3125f, 0.34375f);                             // 0x004085C0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants320(float r) { return r * krTextLineCount + r * krFrameBorder; }

// ---- from widgets_007.cpp (tools/filemerge.py --move) ----
#define FLU_ALLOC(n)                                                    \
    w->Raw<int>(0x58) = (n);                                            \
    for (int k = 0; k < w->Raw<int>(0x58); k++)                         \
        (&w->Raw<CFeSpriteDef *>(0x4C))[k] = g_feFade.m_texDict.Alloc(root, w->m_layer);
#undef FLU_ALLOC

// FUNCTION: 0x000eca20 ?Func_ECA20@CB3TableComponent@@QAE_NPBX000@Z
// (dds1: matches with the real-body CFeTexDict::Alloc stand-in in the driver; history: was NONMATCHING scheduling only: push root before its [ebp+8] spill (esc122: the second `back = *size` x/y store order was the FeTextCharSize stand-in not reading memory; it now reads text->+0x10, 8 -> 6); tried esc122: Alloc result local, FeTextCharSize on a sprite local, no `r` local; tried: explicit x/y copy, CVec2 ctor copy, cs/back/head scopes, text local, root load first; suspect: scheduler tie; best score 8)
bool CB3TableComponent::Func_ECA20(const void *a, const void *b, const void *c, const void *d)
{
    const CVec2 *anchor = (const CVec2 *)a;
    const CVec2 *size = (const CVec2 *)c;
    m_active = true;
    m_0B = false;
    unsigned long root = g_feFade.m_texDict.m_textureId;
    m_flags = 5;
    Raw<int>(0x1C) = 0;
    int layer = m_layer + 1;
    m_0c = g_feFade.m_texDict.Alloc(root, layer);
    ((CFeSpriteDef *)m_0c)->SetupAnchoredRect(d, anchor, &g_feFade.m_black, (const CVec2 *)b, size);
    CVec2 cs;
    CVec2 back;
    {
        CVec2 head;
        head.x = anchor->x;
        CVec2 pos;
        head.y = FeTextCharPos((CFeSpriteDef *)m_0c, &pos, 1)->y;
        back = *size;
        back.y = back.y - (head.y - anchor->y);
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
        m_10 = (int)panel;
        pos.x = 0.0f;
        pos.y = 0.0f;
        panel->SetupPanelEx(&head, &pos, &back, 0x1E, 0);
    }
    {
        back = *size;
        CVec2 *r = FeTextCharSize((CFeSpriteDef *)m_0c, &cs, 0);
        back.y = r->y;
        CFeSpriteSetup *strip = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
        Raw<CFeSpriteSetup *>(0x14) = strip;
        CVec2 zero(0.0f, 0.0f);
        strip->SetupPanelEx(anchor, &zero, &back, 0x1D, 0);
    }
    return true;
}

extern float g_hudGridBottom;            // 0x0054F374
extern float g_hudGridTop;             // 0x0054F394
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx);        // 0x48430

extern int  g_feArrowsEnabled;                // 0x004A1D70 (the `a` of the last Func_ECB60: arrows wanted)

// FUNCTION: 0x000ecb60 ?Func_ECB60@CB3TableComponent@@QAE_NPAX0H0_NPBX2@Z
// j1x MATCH (8 -> 0, harness only: the real render2d_005 / 006, CTexDict::Find and render_026 bodies, and the driver no
// longer escapes g_feArrowsEnabled; the link matched already). History: (h6w 45 -> 8: ky and the zero pivot are locals of the loop body as in Func_ECE60 (45 -> 20), `first` before `root` (14), one block per arrow position (11), the text sprite read into a local before the second arrow's sums (8). Left: only `push esi`, which the game has before the g_feArrowsEnabled store; tried: the store / local orders, each CONV_STACK dropped, 360 s permuter. Before: w3a 72 -> 45 (permuter 200 s): `int i = first;` before the `m_20 = e` store, `white.w` stored after k, invSize written `(inv * kx) * sz.y` / `(scale.y * inv) * sz.y` with no sx/sy locals; left: 28 stack-slot rows (the game's root is at [esp+0x18] and the scale.y float at [esp+0x1c], ours 0x14 / 0x3c: the whole frame below is 8 lower), `push esi` order; tried w3a: `float ky` instead of CVec2 scale (58), pv before scale (same), count read through e / `((const int *)e)[2]` (same 72 before the rest))
// Convention, frame (and esp,-16; 0x54), call sequence, loop body and arrow set-up are in the game's shape;
// differs: the game's `push esi` sits right after the 0x4A1D70 store (ours later), the loop-invariant
// constants (k*19, k*38, white, zero) are hoisted into XMM4-XMM6/stack differently, and the SetImage
// position temporaries use other stack slots. tried: m_20 vs e for the first count test, k/white/pv
// hoisted before the loop vs inside, bool return (game: mov al,1). esc536 (80): named `ky = k * 19` /
// `kx = k * 38` scalars put root and ky at the game's 0x18/0x1C but cost the push order and loop regalloc (94;
// direct invSize expressions 116-124), `for` loops (108-111), the guard reading e (80).
// Like Func_ECE60 (a text box over a list: a text sprite and one bar sprite per line, from line 1
// when `flag` is clear), plus, when `a` is set, the two CarArrow arrows right of the first bar and
// below the text. this on the stack, a=EAX, size=ECX, ret 0x18.
bool CB3TableComponent::Func_ECB60(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS();
    CONV_STACK(c);
    CONV_STACK(d);
    CONV_STACK(flag);
    CONV_STACK(e);
    CONV_STACK(f);
    const CVec2 *size = (const CVec2 *)b;
    const CVec2 *anchor = (const CVec2 *)c;
    const CVec2 *pivot = (const CVec2 *)d;
    g_feArrowsEnabled = a;
    m_active = true;
    m_0B = false;
    int first = 1;
    int root = g_feFade.m_texDict.m_textureId;
    m_flags = 9;
    if (flag) {
        first = 0;
        m_flags = 0x19;
    }
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_0c = text;
    text->SetupAnchoredRect(e, anchor, &g_feFade.m_black, pivot, size);
    m_18 = (CFeSpriteDef **)f;
    int i = first;
    m_20 = (void *)e;
    if (i < *(int *)((char *)m_20 + 8)) {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
        float kx = k * 38.0f;
        do {
            CVec2 head;
            head.x = anchor->x;
            CVec2 pos;
            head.y = FeTextCharPos((CFeSpriteDef *)m_0c, &pos, i)->y;
            CVec2 sz = *size;
            CVec2 cs;
            sz.y = FeTextCharSize((CFeSpriteDef *)m_0c, &cs, i)->y;
            CFeSpriteDef *s = g_feFade.m_texDict.Alloc(root, m_layer);
            m_18[i] = s;
            s = m_18[i];
            float inv = 1.0f / sz.x;
            float ky = k * 19.0f;           // h6w: a scalar in the loop, as in Func_ECE60 (VC hoists it to the game's slot)
            CVec2 *invSize = &s->invSize;   // esc628 (esc610's sub-object pointer): 80 -> 72
            invSize->x = (inv * kx) * sz.y;     // w3a: no sx/sy locals
            invSize->y = (ky * inv) * sz.y;
            CVec2 pv(0.0f, 0.0f);
            s->pos = head - pv * sz;
            s->size = sz;
            s->colour = white;
            s->draw = (PFN_FeSpriteDraw)DrawSplitBar;
            i++;
        } while (i < *(int *)((char *)m_20 + 8));
    }
    if (g_feArrowsEnabled) {
        CTexture *arrow = g_feTextures->Find("CarArrow");
        m_arrow0 = 0;
        m_arrow1 = 0;
        m_arrow0 = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_arrow1 = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        // h6w: one block per arrow (esc667 rule 1): both positions share the game's slot
        {
            CVec2 at;
            at.x = m_18[0]->size.x + m_18[0]->pos.x + krArrowGap;
            at.y = ((CFeSpriteDef *)m_0c)->pos.y;
            ((CFeSprite *)m_arrow0)->SetImage(&at, &kUpArrowPivot, &kArrowSize, &g_feFade.m_white,
                                              arrow, &kUpArrowUV0, &kUpArrowUV1, 0);
        }
        {
            CVec2 at;
            const CFeSpriteDef *label = (CFeSpriteDef *)m_0c;
            at.x = m_18[0]->size.x + m_18[0]->pos.x + krArrowGap;
            at.y = label->size.y + label->pos.y;
            ((CFeSprite *)m_arrow1)->SetImage(&at, &kDownArrowPivot, &kArrowSize, &g_feFade.m_white,
                                              arrow, &kDownArrowUV0, &kDownArrowUV1, 0);
        }
    }
    return true;
}

// FUNCTION: 0x000ece60 ?Func_ECE60@CB3TableComponent@@QAE_NPBXPBUCVec2@@11HPAPAUCFeSpriteDef@@@Z
// esc668 MATCH: the last two "stack-slot" rows were a BEHAVIOUR BUG, not packing: the i == 0 arm passed
// SetupPanelEx(&sz, &zero, &head) where the game passes (&head, &zero, &sz) (anchor = ESI = head's slot).
// History: esc610: 19 -> 2 with invSize through a named `CVec2 *invSize` (SetRowType 0xE3F20's MATCH form); left
// only the &head/&sz slots of the i == 0 arm (game sz [esp+0x1C], head [esp+0x2C]); declaration orders, ctor forms
// of head/sz (40-124), a 360 s permuter run: 2 or worse. Best score 2.
// esc582: 19; fieldcheck's FLOAT rows (38 vs 19) are which constant VC hoists into XMM6, not a wrong
// literal; all orders of k/ky/kx/inv and of the two stores 19, one of ky/kx unnamed 35-45, 38 read through
// g_k399654 59, permuter 600 s. esc534: 77 -> 19: `k * 19` and `k * 38` as named locals (one statement each) stop VC from
// CSE-ing k*inv*sz.y and reassociating both products (the game multiplies each constant first), and the
// zero pivot is built after the Alloc/Raw store (the game stores it right before the SetupPanelEx call). Left:
// the two invSize chains swap roles (the game keeps y in k's own XMM0 and stores it at once, 38.0 hoisted
// in XMM6; ours hoists 19.0 and does x in place) and the &head/&sz slots of the i == 0 arm swap. Tried, no
// change: kx before ky, x statement first, `19.0f * k`, `k *= 38`, pos declared before head; worse: CVec2
// scale(k*38, k*19) like 0xECB60 above (38 diff lines), ky/kx including inv (39), divisions `/ sz.x` (23).
// Older: convention, frame, call args and stores agree; the game hoists 0.0/1.0/38.0 into
// xmm3/xmm2/xmm6 before the loop (zero kept in a register, stored from it in the i==0 arm) and ours
// loads them in the else arm, so the XMM numbers and temp-slot order differ. Tried: list reaches EAX
// only with size->x read once (sz.x); pivot zero hoisted before the loop with the white colour (worse).
// Builds a text box over a string list: a text sprite plus one bar sprite per extra line (a
// panel for the first), each line sized from the laid-out text. this on the stack, list=EAX.
bool CB3TableComponent::Func_ECE60(const void *list, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int rows, CFeSpriteDef **sprites)
{
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    m_flags = 0x19;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_0c = text;
    text->SetupAnchoredRect(list, anchor, &g_feFade.m_black, pivot, size);
    m_18 = sprites;
    Raw<int>(0x1C) = rows;
    m_20 = (void *)list;
    for (int i = 0; i < *(int *)((char *)m_20 + 8); i++) {
        CVec2 head;
        head.x = anchor->x;
        CVec2 pos;
        head.y = FeTextCharPos((CFeSpriteDef *)m_0c, &pos, i)->y;
        CVec2 sz = *size;
        CVec2 cs;
        sz.y = FeTextCharSize((CFeSpriteDef *)m_0c, &cs, i)->y;
        if (i == 0) {
            CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
            Raw<CFeSpriteSetup *>(0x1C) = panel;
            CVec2 zero(0.0f, 0.0f);
            panel->SetupPanelEx(&head, &zero, &sz, 0x1B, 0);    // esc668: (anchor, pivot, size); the draft had head and sz swapped
        } else {
            CFeSpriteDef *s = g_feFade.m_texDict.Alloc(root, m_layer);
            m_18[i - 1] = s;
            s = m_18[i - 1];
            float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
            float inv = 1.0f / sz.x;
            float ky = k * 19.0f;
            float kx = k * 38.0f;
            CVec2 *invSize = &s->invSize;   // esc610: the slot form of SetRowType 0xE3F20 (19 -> 2)
            invSize->x = kx * inv * sz.y;
            invSize->y = ky * inv * sz.y;
            CVec2 pv(0.0f, 0.0f);
            s->pos = head - pv * sz;
            s->size = sz;
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            s->colour = white;
            s->draw = (PFN_FeSpriteDraw)DrawSplitBar;
        }
    }
    return true;
}

// FUNCTION: 0x000ed090 ?Func_ED090@CB3TableComponent@@QAE_N_NPBUCVec2@@11PBX0@Z
// (match_m26: the old residual, g_feTextureId loaded before the two byte stores, was CFeTexDict::Alloc's
// argument order; it matches with the original's (parent, layer) declaration.)
// Builds the box: a text sprite, and with `panel` a backing panel (the size of the text sprite
// when `panelBox`, else `size`).
bool CB3TableComponent::Func_ED090(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(data);
    CONV_STACK(panelBox);
    CVec2 pad(1.0f, 2.0f);                 // dead: reproduces the original's aligned (ebp) frame
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    m_flags = 0;
    if (panel)
        m_flags = 1;
    if (panelBox)
        m_flags |= 2;
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_0c = text;
    text->SetupAnchoredRect(data, anchor, &g_feFade.m_black, pivot, size);
    if (m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, m_layer);
        m_10 = (int)back;
        if (m_flags & 2)
            back->SetupPanelEx(anchor, pivot, &((CFeSpriteDef *)m_0c)->size, 0x1F, 0);
        else
            back->SetupPanelEx(anchor, pivot, size, 0x1F, 0);
    }
    return true;
}

// FUNCTION: 0x000ed140 ?Func_ED140@CB3TableComponent@@ (i4x 25 -> MATCH: the second loop's start set by an if / else. History: only the second loop's start index differs: the game does not cl; movzx edi,cl; shr edi,4; and edi,1 with the row count already loaded in ECX, ours folds to shr ecx,4; and ecx,1 and compares against memory; tried: unsigned char flags, byte inv local, (flags&0x10)==0, ?: form, bool start local, int-from-byte local, while loop, guarded do-while with a count local, if-assigned start, unsigned start local: all the same score, m_flags re-read is worse; suspect: the start value's register web: the game builds it straight in EDI and keeps the count in ECX; best score 25; esc662: the count as esc660's 4-byte aggregate does not give the game's `mov ecx,[eax+8]` + `cmp edi,ecx` here: forceinline / plain inline by-value getters in the loop condition, a memcpy getter, a guarded do-while with an aggregate / memcpy / plain count local (declared before or after the start index), comma form: all 25 (9 forms))
// Frees the box's sprites (this is also the widget's Release, vtable slot 1): the text sprite and
// the panel, then the optional extra sprites picked by the m_flags bits (4: one more, 8: a row
// of sprites), then the two arrow sprites while the arrows are enabled.
void CB3TableComponent::Func_ED140()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer + 1, m_0c);
    m_0c = 0;
    if (m_10)
        g_feFade.m_texDict.Free(m_layer, (void *)m_10);
    m_10 = 0;
    if (m_flags & 4) {
        if (Raw<void *>(0x14))
            g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x14));
        Raw<void *>(0x14) = 0;
    }
    unsigned flags = m_flags;
    if (flags & 8) {
        if (Raw<void *>(0x1C)) {
            g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x1C));
            for (int i = 0; i < ((int *)m_20)[2] - 1; i++) {
                if (m_18[i])
                    g_feFade.m_texDict.Free(m_layer, m_18[i]);
                m_18[i] = 0;
            }
        } else {
            // i4x: written as an if / else, which VC turns into `not cl; movzx edi,cl; shr edi,4; and edi,1`
            int first;
            if (flags & 0x10)
                first = 0;
            else
                first = 1;
            for (int i = first; i < ((int *)m_20)[2]; i++) {
                if (m_18[i])
                    g_feFade.m_texDict.Free(m_layer, m_18[i]);
                m_18[i] = 0;
            }
        }
    }
    if (g_feArrowsEnabled) {
        if (m_arrow0) {
            g_feFade.m_texDict.Free(m_layer + 1, m_arrow0);
            m_arrow0 = 0;
        }
        if (m_arrow1) {
            g_feFade.m_texDict.Free(m_layer + 1, m_arrow1);
            m_arrow1 = 0;
        }
        g_feArrowsEnabled = 0;
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// The inline icon box of the text layout (see fedraw.h CFeIconBox): a vehicle-image name, the
// frame index inside it and the placement.
struct CFeIconBoxData
{
    CgsID id;                           // +0x00 name of the image (CgsID text, trailing spaces cut)
    int   index;                        // +0x08 frame number, wraps over the image's frame count
    int   m_0c;
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};

// The point `pos + pivot * size`.
static __forceinline void PlaceAt(CVec2 &at, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size)
{
    CVec2 off = pivot * size;
    at = pos + off;
}

// Moves a sprite's rectangle by an icon transform.
static __forceinline void XformRect(CVec2 &pos, CVec2 &size, const CFeIconXform &xf)
{
    CVec2 scaledPos = pos * xf.scale;
    pos = scaledPos + xf.offset;
    CVec2 scaledSize = xf.scale * size;
    size = scaledSize;
}

// FUNCTION: 0x000ed280 ?DrawFeIconBox@@YAXPBUCVec2@@0HHPAUCFeIconBox@@@Z (h15w MATCH 28 -> 0: the placement and the transform as two forced-inline helpers, each product in a named local of the helper (22, 6), the size product written scale first (0); h6w 48 -> 28: separate `white`, a 13-byte name at function scope, and the position in a block closed after SetImage: frame and every stack slot are the game's. Left: only the operand order of the two x products of the transform; an extra product `off = box->pivot * *size;` that nothing reads gives 6 (the matched twin 0x1C4320 has such a line), and a permuter run 0 with `at` assigned three times, neither kept: dead code. Tried: 75 forms (block nesting, name sizes 12-16, forms of the sums, uv order). Before: 48; h1j: a 540 s permuter run reaches 26 only through empty `if (name) {}` nests, i.e. more references to `name` move its slot to the game's: not kept; tried: name sizes 13 / 14 (same) and 32 (89), trim loop as for / break / index / helper (48-138), the look-up in a helper 68, xf operand orders (same), a clamp-to-white helper 139-160; w3a permuter form 39, NOT kept (implausible source: a second pointer copy `boxView_0 = boxView`, a dead `SFeIconRect tmp2 = place` between the colour.y and colour.z stores, nested blocks with tmp0/tmp1/tmp3 copies; each alone is worse); the lead is the dead copy of `place` there, i.e. a second rect local; esc668 96 -> 53: uv1/uv0 in a block closed after SetImage (esc667 rule 1; the game builds the tint product over their slots at 0x20). Left: the frame is still 0x10 bigger: the game puts the Vec4Min result in the placed position's dead 16 bytes (0x70) while white (0x80) stays live, ours keeps `place` whole and takes a new slot (0x90 for the product, the result at 0x20); name is 4 lower in the game (0x60); the x half of `out.pos * scale + offset` loads the product first. Tried esc668 (specs build/agent_esc668/sed280_*.py), all with the uv block: a separate white + `CVec2 at` in the outer block 131 (aligned at: same), white + a {pos, size} struct in the outer block 88, that struct declared before white 116, at before white 171, without the nested uv block: white + at block 131, at block then white 173, at outside 106, place itself in the block 125. Before: instruction sequence, calls and frame size (0xc4, and esp,-16) match; stack slots differ (game: white vec at +0x80, name at +0x60, at at +0x70, uv at +0x18/+0x20; ours white +0x60, name +0x54), the white stores come after the box/size loads in the game, and the game computes box->pivot * size with the pivot loaded first; tried: size*pivot vs pivot*size (no change), local declaration order as DrawFeIcon; esc397 130 -> 96: `at` assigned apart from its declaration gives the pivot-first product (121), and at + white as the pos/colour of one SFeIconRect local puts them at the game's +0x70/+0x80 (96); left: the frame is 16 bigger (0xd4) because the tint product sits at +0x90 (game: +0x20, over the dead product temps) and the Vec4Min result at +0x60 (game: at's dead +0x70 slot, so the game's `at` is a plain CVec2 alone in a 16-byte slot, not a struct member); tried esc397: at/name/uv/SetImage in a block (120), spr/white/at/name declared in frame order (121), tint as an unnamed temporary (96, kept); esc404: separate `CVec4 white` + `CVec2 at` (assigned apart) with `out.pos = out.pos * xf->scale + xf->offset` as one expression gives the game's frame size 0xc4 but 121 (white at +0x60, temps at +0x10 not +0x18); `xf->offset + ...` and `xf->scale * out.size` change nothing (the add and the size product keep loading the xf operand first, the game loads the temp / out.size first); the struct form with the one-expression out.pos is 96 (kept))
// Draws one inline icon box (a draw callback; same five stack arguments as DrawFeIcon 0x1C4320):
// looks the image up by name (falling back to COMPCAR1), places the sprite at pos + size * pivot and
// draws it transformed by `b` like DrawFeIcon.
void DrawFeIconBox(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconBox *boxView)
{
    const CFeIconBoxData *box = (const CFeIconBoxData *)boxView;
    const CFeIconXform *xf = (const CFeIconXform *)b;
    CFeSprite spr;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    char name[13];                      // 12 characters and the terminator, as CgsIDToString writes them
    {
        // h6w: the placed position and the uv corners live in blocks closed after SetImage (esc667 rule 1): the game
        // builds the clamped colour over the position's slot and the tint product over the uvs'.
        CVec2 at;
        PlaceAt(at, *pos, box->pivot, *size);
        CgsIDToString(box->id, name);
        char *end = name + 11;
        while (*end == ' ' && end >= name)
            *end-- = 0;
        CTexture *tex = g_feTextures->Find(name);
        if (!tex)
            tex = g_feTextures->Find("COMPCAR1");
        int frame = box->index % *((unsigned char *)tex + 0x69);
        {
            CVec2 uv1(1.0f, 1.0f);
            CVec2 uv0(0.0f, 0.0f);
            spr.SetImage(&at, &box->pivot, &box->size, &g_feFade.m_white, tex, &uv0, &uv1, frame);
        }
    }
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    XformRect(out.pos, out.size, *xf);
    out.colour = Vec4Min(out.colour * xf->tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, spr.m_20);
}
// ---- end of it ----

// ---- widgets_008.cpp until q2x (tools/filemerge.py) ----
// m25w: a 16-aligned size / position pair, as two of them lie in the game's frame.
struct __declspec(align(16)) SFeIconBounds
{
    CVec2 size;
    CVec2 pos;
};

// FUNCTION: 0x000ed530  (m25w MATCH 4 -> 0, plain C++: the frame holds TWO 16-aligned {size, pos} pairs, the first with
// the anchor offset and the draw position, the second with only pos used (the game's 8-byte hole at [esp+0x20]); fields
// written one by one, no reference to `cur.pos`; `* one` keeps the scale the first factor. One pair alone: 21.)
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    SFeIconBounds cur, work;
    work.pos = *pos;
    float one = 1.0f;
    const CVec2 &scale = row->scale;
    cur.size.x = (scale.x * one) * size->x;
    cur.size.y = scale.y * size->y;
    cur.pos = cur.size;
    CVec2 right(cur.pos.x + work.pos.x, work.pos.y + cur.pos.y);
    work.pos.x = row->scale.x * 18.0f;
    work.pos.y = row->scale.y * krRowIconHeight;
    cur.pos = work.pos;
    work.pos.x = right.x - cur.pos.x;
    work.pos.y = right.y - cur.pos.y;
    cur.pos = work.pos;
    cur.pos.x = cur.pos.x + 18.0f - 1.0f - row->spacing;
    cur.pos.y = cur.pos.y + 1.0f;
    for (int i = 0; i < row->count; i++) {
        DrawFeIcon(&cur.pos, size, a, b, row);
        cur.pos.x = cur.pos.x - row->spacing - krRowIconGap;
    }
}
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);        // 0x1C4A60 (sprite=ESI)

// FUNCTION: 0x000ed680
// The fixed size of one icon of a row (pairs with DrawFeIconRow 0xED530).
CVec2 SizeFeIconRow(void *text, CFeIconRow *row)
{
    return CVec2(18.0f, krRowIconHeight);
}

// FUNCTION: 0x000ed6a0
// The size stored in the record (pairs with the draw callback 0xED280).
CVec2 SizeFeIconBox(void *text, CFeIconBox *box)
{
    return CVec2(box->size.x, box->size.y);
}

// FUNCTION: 0x000ed6c0 ?Func_ED6C0@CB3TableComponent@@QAEXXZ (i7x 20 -> MATCH: the row index set by an if / else. Older: h13w 56 -> 20: k after white, kx named in front of
// the loop, k * 19 written in the loop, inv named, x stored first (climber, about 1,800 variants; the notes below say these
// forms were worse one at a time). Left: the game's `movzx edi,al` for i with the bound loaded before the shift: 72 forms of
// the index and bound, none gives it. Older: esc627 57 -> 56: invSize->y written
// before ->x (h4l 56 unchanged: invSize through an inlined setter or a (w, h, k) helper, y first 56, x first 57; the row
// index through an inlined helper with its argument read first, a uchar or unsigned local 56) (the game stores +0x20 first; both orders keep k*38/k*19 in the wrong homes: the game XMM6 = k*38 and
// [esp+0xc] = k*19, ours the reverse); `(flags & 0x10) == 0` for i 59, the bound read first 56; esc610 73 -> 58: invSize through a named
// `CVec2 *invSize` (SetRowType 0xE3F20's slot form; with ky/kx/inv locals 77-85); esc400 140 -> 96 -> 73: the CharPos/CharSize
// stand-ins store through an unknown pointer (`*g_wild9 = 0`), so the caller reloads m_18 and m_18[i] after each call as
// the game does (with the real-body leaves LTCG kept &m_18[i] in ESI); k*38 / k*19 written inline in the two products
// (no k19/k38 locals: the game's k19 lands in [esp+0xc] after the white stores, k38 in XMM6). Left: the two invSize
// stores sink below Place's stores in ours (game: right after the products, 1/sz.x in XMM1), and `i` misses the game's
// `movzx edi,al` (ours computes in EAX then copies). Variants esc400: k38 declared first, white before k, `inv` local:
// all worse than the inline products.)
// Before esc400: conventions, frame size (0x44, via CFeSprite::Place with named locals), this=EBX, i=EDI agreed.
// Tried then: real CharPos/CharSize bodies as stand-ins (leaves; clobbering stand-ins spill x/y), ESI-param 1C4A60 stand-in
// via two opaque calls, Place helper, k19/k38 locals, escaping the widget.
// f9d: the game's pre-header computes k*19 first (in k's own register, then spilled to [esp+0xc]) and k*38 in the
// copy (XMM6), while its loop stores +0x20 (the k*38 product) first; ours computes k*38 first. k19/k38 locals before
// or after `white` with either store order 83-87, an `inv` local 77, spr->invSize.x/.y direct 73, a CVec2
// constructor 98, x before y 57. Index forms for the missing `movzx edi,al`: uchar local, bitfield view, forceinline
// helper taking uchar, bound local (all 56: VC narrows them the same), bool `!` 59, unsigned i 60.
// Re-lays out the box's sprites after the text changed: the panel takes the text sprite's rect
// (m_flags 2), or the row sprites (m_flags 8) are placed one per text line under it with their
// text scale refreshed.
void CB3TableComponent::Func_ED6C0()
{
    CONV_STACK_THIS();
    FeSpriteFunc_1C4A60((CFeSpriteDef *)m_0c);
    unsigned flags = m_flags;
    if (flags & 1) {
        if (flags & 2) {
            CFeSpriteDef *text = (CFeSpriteDef *)m_0c;
            CVec2 zero(0.0f, 0.0f);
            ((CFeSpriteSetup *)m_10)->SetupPanelEx(&text->pos, &zero, &text->size, 0x1F, 0);
            return;
        }
        if (flags & 8) {
            int i;                          // i7x: an if / else, as in Func_ED140 (20 -> 0)
            if (flags & 0x10)
                i = 0;
            else
                i = 1;
            if (i < ((int *)m_20)[2]) {
                CVec2 pv(0.0f, 0.0f);
                CVec4 white;
                white.x = 1.0f;
                white.y = 1.0f;
                white.z = 1.0f;
                white.w = 1.0f;
                float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
                float kx = k * 38.0f;
                do {
                    float one = 1.0f;
                    float x = m_18[i]->pos.x;
                    CVec2 at;
                    float y = FeTextCharPos((CFeSpriteDef *)m_0c, &at, i)->y;
                    CVec2 sz = m_18[i]->size;
                    CVec2 cs;
                    float h = FeTextCharSize((CFeSpriteDef *)m_0c, &cs, i)->y;
                    CFeSpriteDef *spr = m_18[i];
                    sz.y = h;
                    CVec2 anchor(x, y);
                    float inv = one / sz.x;
                    CVec2 *invSize = &spr->invSize;     // esc610 slot form (0xE3F20): 73 -> 58
                    float ix = inv * kx;                // two statements: the game multiplies by kx before h
                    invSize->x = ix * h;
                    invSize->y = h * inv * (k * 19.0f);
                    ((CFeSprite *)spr)->Place(anchor, pv, sz, white, (PFN_FeSpriteFn)DrawSplitBar);
                    i++;
                } while (i < ((int *)m_20)[2]);
            }
        }
    }
}

// FUNCTION: 0x000ed8a0
void CB3TableComponent::SetArrows(int which)
{
    CVec4 on;
    on.x = 1.0f;
    on.y = 1.0f;
    on.z = 1.0f;
    on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f;
    dim.y = 1.0f;
    dim.z = 1.0f;
    dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        switch (which) {
        case 0:
            m_arrow0->colour = on;
            m_arrow1->colour = on;
            break;
        case 1:
            m_arrow0->colour = on;
            m_arrow1->colour = dim;
            break;
        case 2:
            m_arrow0->colour = dim;
            m_arrow1->colour = on;
            break;
        }
    }
}
