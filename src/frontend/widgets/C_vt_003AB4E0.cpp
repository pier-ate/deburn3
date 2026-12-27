// Front-end widget CB3CarouselComponent (config/tu_split.csv tu 288, 0xBCA70-0xBEB10, .CRT$XCU segment
// 273: headers H1 H2 H3 H5 H4 H6). 29 functions; only slot 0 is decompiled so far.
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
#include "core/rdataconst.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"      // g_calculatedData
#include "core/maths.h"
#include "core/conv.h"
#include "frontend/felobby.h"
#include "cg1/fenode.h"
#include "frontend/C_vt_003AB4E8.h"        // g_feShowCars
#include "frontend/C_vt_003AB5D8.h"        // CFeSprite
#include "frontend/fesprite.h"
#include "net/fesprites.h"             // g_feFade.m_text
#include "core/textbank.h"
#include <float.h>

// The file's own constants, in the game's order (row 287 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krArrowSheetU       = 0.0390625f;
const float krArrowSheetV       = 0.234375f;
const float krPanelWidth        = 600.0f;
const float krNarrowPanelX      = 32.0f;
const float krWidePanelX        = 96.0f;
const float krPanelY            = 72.0f;
extern const float g_k395BE0    = 128.0f;                // 0x00395BE0 (q37x: the copy all code reads)
#define krMenuRowPitch g_k395BE0
const float krSlideDistance     = 96.0f;
const float krWidePanelHeight   = 312.0f;
const float krNarrowPanelHeight = 344.0f;
const float krFirstRowY         = 232.0f;
const float krHighlightY        = 224.0f;
const float krShortListY        = 232.0f;
const float krShortHighlightY   = 224.0f;
const float krMedalSize         = 60.0f;
const float krMedalRowPitch     = 105.0f;
const float krIconRowPitch      = 90.0f;
const float krIconRowHeight     = 120.0f;
const float krIconWidth         = 60.0f;
const float krFadeInTime        = 0.1f;
const float krFadeOutTime       = 0.2f;
const float krSlideTime         = 0.2f;
const float krPulseTime         = 1.25f;
const float krCaptionY          = 76.0f;
const float krCaptionTextSize   = 26.0f;
const float krCaptionGap        = 8.0f;
const float krPromptY           = 380.0f;

const float krSecondCaptionY = krWidePanelHeight - krNarrowPanelX;      // 0x00570064 280
const float krRowPitch = krMenuRowPitch;                                // 0x0056FFD8 128
const float krItemMove = krSlideDistance;                               // 0x0056FFCC 96
const float krArrowLastX = krMenuPageRightEdge - krTilePixels;          // 0x0056FFC4 594
const float krIconCaptionIconCentreY = krCaptionY + krCaptionTextSize * 0.5f; // 0x0057004C 89
const float krMenuPromptRightEdgeOnScreen = krMenuPageRightEdge - krTilePixels; // 0x0057005C 594
const float krIconHelpFontHeightPixels = krCaptionTextSize;             // 0x00570014 26

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants287(float r) { return r * krArrowSheetU + r * krArrowSheetV + r * krPanelWidth + r * krHighlightY + r * krShortListY + r * krMedalSize + r * krIconWidth + r * krFadeInTime + r * krFadeOutTime + r * krSlideTime + r * krPulseTime; }

extern const int g_carTextIds[];        // 0x0039FFB8 (.rdata: text id per car)
extern CVec2 g_fe_406900, g_fe_406908, g_fe_406910, g_fe_406918, g_fe_406920, g_fe_406928, g_fe_406930;   // 0x00406900.. (arrow pivot / pos / size / uvs)
extern CVec2 g_fe_4A3210;               // 0x004A3210 (uv0 of the arrows)
extern CVec2 g_fe_406938;               // 0x00406938 (12, 24: arrow size)
extern CVec2 g_fe_406940;               // 0x00406940 (0.3125, 0)
extern CVec2 g_fe_406948;               // 0x00406948 (0.5, 0)
extern CVec2 g_fe_406950;               // 0x00406950 (0.3125, 0.65625)
extern CVec2 g_fe_406958;               // 0x00406958 (0.5, 0.65625)

// FUNCTION: 0x000bca70
// Position of a vehicle among the vehicles of its class (counting only the enabled ones when
// asked), or -1.
int FeVehicleIndexInClass(CgsID id, bool onlyEnabled)
{
    int cls = GetVehicleClass(id);
    int pos = 0;
    for (int i = 0; i < g_vehicleList.CountOfClass(cls); i++) {
        CgsID v = g_vehicleList.GetNthOfClass(cls, i);
        if (onlyEnabled && !g_vehicleList.IsEnabled(v))
            continue;
        if (v == id)
            return pos;
        pos++;
    }
    return -1;
}

// FUNCTION: 0x000bcb10
// Registers the widget (one layer group of four) and clears its list state (called by the
// widget manager's set-up).
void CB3CarouselComponent::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_feFade.m_nextLayer;
    g_feFade.m_nextLayer += 4;
    m_next = g_feFade.m_widgets;
    g_feFade.m_widgets = this;
    Raw<int>(0x20C) = 0;
    m_mode = 9;
    Raw<int>(0x260) = -1;
    m_page = 0;
    Raw<int>(0x254) = 0;
    m_pos = 0;
    m_prevPos = 0;
    Raw<int>(0x250) = 0;
    Raw<int>(0x210) = 0;
    Raw<int>(0x218) = 0;
    Raw<int>(0x21C) = 0;
    Raw<int>(0x220) = 0;
    Raw<int>(0x224) = 0;
    Raw<int>(0x228) = 0;
    Raw<int>(0x22C) = 0;
}

// FUNCTION: 0x000bcef0
int FeLobbyPageTextId(int page)
{
    switch (page) {
    case 0: return 0xBDA;
    case 1: return 0xBDB;
    case 2: return 0xBDC;
    case 3: return 0xBDD;
    case 4: return 0xBDE;
    case 6: return 0xBDF;
    default: return 0xBE0;
    }
}

// FUNCTION: 0x000bcf50
// Lays out the page caption and the two arrows beside it (only in the paged mode).
void __stdcall Func_BCF50(CB3CarouselComponent *w)
{
    CONV_STACK(w);
    CB3CarouselComponent *w_0 = w;
    if (w_0->m_mode == 9) {
        const UTF16 *text = g_textBank->strings[FeLobbyPageTextId(w_0->m_page)];
        CTexture *tex = g_feTextures->Find("CarArrow");
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(krArrowLastX, krIconCaptionIconCentreY);
            w_0->Raw < CFeSprite * > (0x22C)->SetImage(&pos, &pivot, &g_fe_406938, &g_feFade.m_white, tex, &g_fe_406948, &g_fe_406950, 0);
        }
        {
            CVec2 pivot(1.0f, 0.0f);
            CVec2 pos(krArrowLastX - (g_fe_406938.x + krCaptionGap), krCaptionY);
            w_0->Raw < CFeSprite * > (0x218)->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, krCaptionTextSize, 1.5f, text, 0x21, FLT_MAX);
        }
        {
            CVec2 pivot(1.0f, 0.5f);
            CVec2 pos(w->Raw < CFeSprite * > (0x218)->pos.x - krCaptionGap, krIconCaptionIconCentreY);
            w_0->Raw < CFeSprite * > (0x228)->SetImage(&pos, &pivot, &g_fe_406938, &g_feFade.m_white, tex, &g_fe_406940, &g_fe_406958, 0);
        }
    }
}

// FUNCTION: 0x000bd0d0
// Shows the name of the car at the cursor (this = the lobby, which is this widget) in the
// caption sprite, unless a prompt is up.
void CB3CarouselComponent::Func_BD0D0()
{
    if (Raw<int>(0x230) == 0) {
        unsigned __int64 car = ((CFeLobby *)this)->SlotCar(m_pos);
        int idx = FindCarIndex(car);
        int textId;
        if (idx > -1)
            textId = g_carTextIds[idx];
        else
            textId = 0x4EA;
        const UTF16 *text = g_textBank->strings[textId];
        {
            CVec2 pivot(1.0f, 1.0f);
            CVec2 pos(krMenuPromptRightEdgeOnScreen, krPromptY);
            Raw<CFeSprite *>(0x21C)->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, krIconHelpFontHeightPixels, 1.5f, text, 0x21, FLT_MAX);
        }
    }
}

// esc59 (esc44 wrapper): the callers of 0xBE250 hold CVec2 objects; called directly, the call took EBX away as
// a parameter register below 0xBE250 (CIdList::CountOfClass 0x1574A0's this, shared with the matched
// FeVehicleIndexInClass 0xBCA70). Called through this wrapper (no aligned object) it keeps EBX, as in the game.
// CGt2dFrame::AddChild (0x1C1530) expanded in place, as C_vt_003AB480 writes it: the free-list pop, the
// parent link, then the node reset.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlockList *list = &parent->kids;
    CFeBlock *block = list->heap->freeList;
    if (block) {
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
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    CVec4 *col = &n->colour;
    col->x = 1.0f;
    col->y = 1.0f;
    col->z = 1.0f;
    col->w = 1.0f;
    return n;
}

// Resets a sprite node to the origin, unit size, white (C_vt_003AB560's ResetSprite).
static inline void ResetSpriteDef(CFeSpriteDef *s)
{
    s->pos.x = 0.0f;
    s->pos.y = 0.0f;
    CVec2 *sz = &s->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    s->colour.x = 1.0f;
    s->colour.y = 1.0f;
    s->colour.z = 1.0f;
    s->colour.w = 1.0f;
}

static __forceinline void FillEntries(CB3CarouselComponent *w)
{
    Func_BE250(w);
}

#ifndef HARNESS_STANDIN_BD180          // harness only: the C_vt_003AC03C case stands this function in
// FUNCTION: 0x000bd180 ?Func_BD180@CB3CarouselComponent@@QAE_NHHH_N@Z
// esc612 MATCH (38 -> 0): the AddChild expansion and ResetSpriteDef write the size pair through `CVec2 *sz` and
// the AddChild's colour through `CVec4 *col` (the pos zeros then stay first in both groups and the 0x389568 load
// lands after the size stores); a slot parent went before `add eax,8` (11), plain parent + size pointers 8.
// History (esc531 63 -> 38: `CVec2 pivot` declared before `anchor` in both the caption and the bar blocks (the game stores the pivot zeros first); left: the first reset's stores (ours: size/colour, parent, pos; game: parent, pos, size/colour with the 72.0/y loads in between); esc397 128 -> 63:SetVariant takes an int (the game pushes EAX raw; char gave xor/mov cl), the inlined allocation is CGt2dFrame::AddChild (parent link at +0x48, `!used` arm first) followed by a second reset through the member, as Func_BAB00; left: the first reset's stores are scheduled after the 72.0/y loads (game: in source order, the loads in between), the caption anchor.y store lands before the pivot zeros, the bar's pivot/anchor stores and the CarArrow SetImage `this` in EDX (game ECX); tried before: sel-in-ESI via Raw<int>(0x230) for the second test, branch arms computing y/h together, CVec2 declaration order, bool c; esc397: a typed CGt2dFrame parent store (same as the int store))
// Sets the widget up for a new list view: the caption text and bar (when `c`), the arrows with
// their "CarArrow" images, the page caption, and the preview sprite at +0x214 (allocated from
// g_feTextureId's block list, inlined here). `sel` (+0x230): 0 = car list, 1 = the other layout.
bool CB3CarouselComponent::Func_BD180(int a, int sel, int mode, bool c)
{
    m_pos = a;
    m_prevPos = a;
    m_active = true;
    m_0B = false;
    m_state = 0;
    m_stateTime = 0.0f;
    m_234 = mode;
    Raw<int>(0x230) = sel;
    int texture = g_feFade.m_texDict.m_textureId;
    float x, w, y, h;
    if (sel == 1) {
        x = krWidePanelX;
        w = krSlideDistance;        // (q37x) 0x00395BE4 by name: final-link.md "q37x"
        h = krWidePanelHeight;
        y = h;
    } else {
        float t = krSecondCaptionY;
        x = krNarrowPanelX;
        w = 128.0f;
        h = krNarrowPanelHeight;
        y = t;
    }
    if (c) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(texture, m_layer);
        Raw<CFeSpriteDef *>(0x20C) = spr;
        CVec2 size(w, h);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(x, krPanelY);
        spr->SetupText(&anchor, &pivot, &size, 5, 0.0f);
    }
    FillEntries(this);
    for (int i = 0; i < 2; i++)
        Raw<unsigned char>(0x14 + i * 12) = 0;
    Func_BCBA0(this);
    if (sel == 0) {
        if (Raw<int>(0x250) != 0)
            ((CFeLobby *)this)->SetVariant(Raw<int>(0x250));
        CTexture *tex = g_feTextures->Find("CarArrow");
        if (Raw<int>(0x260) == -1) {
            Raw<CFeSprite *>(0x220) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
            Raw<CFeSprite *>(0x224) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
        }
        if (m_mode == 9) {
            Raw<CFeSprite *>(0x228) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
            Raw<CFeSprite *>(0x22C) = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer + 3);
        }
        if (Raw<int>(0x260) == -1) {
            Raw<CFeSprite *>(0x220)->SetImage(&g_fe_406908, &g_fe_406900, &g_fe_406918, &g_feFade.m_white, tex, &g_fe_4A3210, &g_fe_406930, 0);
            Raw<CFeSprite *>(0x224)->SetImage(&g_fe_406910, &g_fe_406900, &g_fe_406918, &g_feFade.m_white, tex, &g_fe_406928, &g_fe_406920, 0);
        }
    }
    // The block allocation of g_feFade.m_texDict.Alloc, inlined (list at +0x40 of the texture record).
    CFeSpriteDef *spr = (CFeSpriteDef *)FeAddChildInline((CGt2dFrame *)texture);
    // The node is reset again through the member (as Func_BAB00 does).
    Raw<CFeSpriteDef *>(0x214) = spr;
    ResetSpriteDef(Raw<CFeSpriteDef *>(0x214));
    Raw<CFeSpriteDef *>(0x214)->pos = CVec2(x, krPanelY);
    Raw<CFeSpriteDef *>(0x214)->size = CVec2(w, y);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = (int)Raw<CFeSpriteDef *>(0x214);
    if (c) {
        CFeSpriteDef *bar = g_feFade.m_texDict.Alloc(texture, m_layer + 2);
        Raw<CFeSpriteDef *>(0x210) = bar;
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, krShortHighlightY);      // 0x395BFC, the second of the file's two 224s (q24x)
        ((CFeSpriteSetup *)bar)->SetupBar(&anchor, &pivot, 300.0f, x - krCaptionGap, w + 16.0f, &g_feFade.m_white);
    }
    Raw<int>(0x218) = 0;
    Raw<int>(0x21C) = 0;
    if (Raw<int>(0x230) == 0) {
        if (m_mode == 9) {
            Raw<CFeSpriteDef *>(0x218) = g_feFade.m_texDict.Alloc(texture, m_layer + 2);
            Func_BCF50(this);
        }
        Raw<CFeSpriteDef *>(0x21C) = g_feFade.m_texDict.Alloc(texture, m_layer + 2);
        Func_BD0D0();
    }
    Func_BD730();
    return true;
}
#endif

// FUNCTION: 0x000bd580
bool __stdcall FeVehicleAvailable(CgsID id)
{
    if (g_vehicleList.IsEnabled(id) && g_vehicleList.Contains(id)) {
        int car = FindCarIndex(id);
        if (car == -1 || g_calculatedData.m_carUnlocked[car])
            return true;
    }
    return false;
}

// FUNCTION: 0x000bd5e0
// (esc81: the id local makes the game push `1` after the GetNthOfClass call; the nested call pushed it first)
// Positions the list on a vehicle: normalises the class/slot for the paged mode, falls back to
// the first available vehicle of the class, then stores the selection and rebuilds the list.
void CB3CarouselComponent::Func_BD5E0(int cls, int mode, int sel, int n, bool f264, bool f265, int extra)
{
    if (!f265) {
        if (mode == 9 && (cls == 5 || cls == 6)) {
            cls = 0;
            n = 0;
        } else if (n == 9) {
            n = 0;
        }
    } else if (!f264 && mode == 9 && cls == 6) {
        cls = 0;
        n = 0;
    }
    int pos;
    if (sel != -1) {
        pos = 0;
    } else {
        if (!FeVehicleAvailable(g_vehicleList.GetNthOfClass(cls, n))) {
            int i;
            for (i = 0; i < g_vehicleList.CountOfClass(cls); i++) {
                if (FeVehicleAvailable(g_vehicleList.GetNthOfClass(cls, i))) {
                    n = i;
                    break;
                }
            }
            if (i == g_vehicleList.CountOfClass(cls)) {
                if (mode == 9) {
                    cls = 0;
                    n = 0;
                } else {
                    n = 0;
                }
            }
        }
        CgsID id = g_vehicleList.GetNthOfClass(cls, n);
        pos = FeVehicleIndexInClass(id, true);
    }
    m_mode = mode;
    Raw<int>(0x260) = sel;
    Raw<bool>(0x264) = f264;
    m_page = cls;
    Raw<int>(0x254) = cls;
    m_pos = pos;
    m_prevPos = pos;
    Raw<bool>(0x265) = f265;
    Raw<int>(0x250) = extra;
    Func_BD180(pos, 0, 4, 0);
}

// FUNCTION: 0x000bd730
// Greys out the four arrow sprites (step back/forward, page back/forward) that cannot be used right
// now: full colour when the move is possible, dimmed (alpha 0.3) otherwise. Only when the mode
// at +0x230 is not 1 and +0x260 is -1 (the sprites are fetched from the widget).
void CB3CarouselComponent::Func_BD730()
{
    CVec4 on, off;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    off.x = 1.0f; off.y = 1.0f; off.z = 1.0f; off.w = 0.3f;
    if (Raw<int>(0x230) != 1) {
        if (Raw<int>(0x260) == -1) {
            if (m_state == 0 && m_pos > 0)
                Raw<CFeSprite *>(0x220)->colour = on;
            else
                Raw<CFeSprite *>(0x220)->colour = off;
            if (m_state == 0 && m_pos < m_count - 1)
                Raw<CFeSprite *>(0x224)->colour = on;
            else
                Raw<CFeSprite *>(0x224)->colour = off;
        }
        if (m_mode == 9) {
            if (m_state == 0 && m_page > 0)
                Raw<CFeSprite *>(0x228)->colour = on;
            else
                Raw<CFeSprite *>(0x228)->colour = off;
            if (CanPageForward())
                Raw<CFeSprite *>(0x22C)->colour = on;
            else
                Raw<CFeSprite *>(0x22C)->colour = off;
        }
    }
}

// FUNCTION: 0x000bd850
// Per-frame update of the slide animation (states 1-4; this = EAX, dt a float frame time passed
// in the int slot). States 1/2 slide the page by the current step, states 3/4 finish a page move.
void CB3CarouselComponent::Update(int dt)
{
    float ft = *(float *)&dt;
    switch (m_state) {
    case 1:
    case 2:
        if (Raw<int>(0x230) == 0)
            m_stateTime = ft * 5.0f + m_stateTime;
        else
            m_stateTime = ft * g_k3A7F34 + m_stateTime;
        if (1.0f > m_stateTime) {
            Func_BD9C0();
            Func_BCBA0(this);
        } else {
            m_prevPos = m_pos;
            m_stateTime = 0.0f;
            m_state = 0;
            Func_BD9C0();
            Func_BCBA0(this);
            Func_BD0D0();
            Func_BD730();
        }
        break;
    case 3:
    case 4:
        m_stateTime = ft * 5.0f + m_stateTime;
        if (1.0f > m_stateTime) {
            Func_BD9C0();
            Func_BCBA0(this);
        } else {
            Raw<int>(0x254) = m_page;
            m_pos = 0;
            m_prevPos = 0;
            m_stateTime = 0.0f;
            m_state = 0;
            Func_BD9C0();
            FillEntries(this);
            for (int i = 0; i < 2; i++)
                Raw<unsigned char>(0x14 + i * 12) = 0;
            Func_BCBA0(this);
            Func_BCF50(this);
            Func_BD0D0();
            Func_BD730();
        }
        break;
    }
}

// FUNCTION: 0x000bd9a0
// (formerly not matching: formerly not matching, see below)
// NONMATCHING: harness artefact only. The code is identical (`mov eax,ecx; cmp; jne; jmp Update; ret 4`), but tools/harness.py reads the tail jump as an internal branch when the stand-in lies after the target in our image, because the `jne` over it extends the function (wave3-frontend-2.md, friction).
// Slot 0: update only while the screen is idle (tail call).
void CB3CarouselComponent::Slot0(int arg)
{
    if (g_feFade.m_phase == 5)
        Update(arg);
}

// FUNCTION: 0x000bd9c0
// Frees the eight sprites of the two groups of four (this = EBX).
void CB3CarouselComponent::Func_BD9C0()
{
    void **p = (void **)((char *)this + 0x1FC);
    for (int i = 4; i != 0; i--) {
        if (p[-4]) {
            g_feFade.m_texDict.FreeInline(p[-4], m_layer + 1);
            p[-4] = 0;
        }
        if (p[0]) {
            g_feFade.m_texDict.FreeInline(p[0], m_layer + 1);
            p[0] = 0;
        }
        p++;
    }
}

// CFeTexDict::FreeInline forced inline (p587: four expansions in Release exceed the plain inline
// limit in the final link, where the game inlines all of them).
static __forceinline void FreeBlockLocal(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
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

// FUNCTION: 0x000bda90
// Slot 1: frees the widget's sprites (the first with the out-of-line FeFree, the rest inlined) and the
// root node's block, which is unlinked from its parent node's child list.
void CB3CarouselComponent::Release()
{
    m_active = false;
    if (Raw<void *>(0x20C)) {
        g_feFade.m_texDict.Free(m_layer, Raw<void *>(0x20C));
        Raw<void *>(0x20C) = 0;
    }
    Func_BD9C0();
    if (Raw<void *>(0x220)) {
        FreeBlockLocal(Raw<void *>(0x220), m_layer + 3);
        Raw<void *>(0x220) = 0;
    }
    if (Raw<void *>(0x224)) {
        FreeBlockLocal(Raw<void *>(0x224), m_layer + 3);
        Raw<void *>(0x224) = 0;
    }
    if (Raw<void *>(0x228)) {
        FreeBlockLocal(Raw<void *>(0x228), m_layer + 3);
        Raw<void *>(0x228) = 0;
    }
    if (Raw<void *>(0x22C)) {
        FreeBlockLocal(Raw<void *>(0x22C), m_layer + 3);
        Raw<void *>(0x22C) = 0;
    }
    CGt2dFrame *node = Raw<CGt2dFrame *>(0x214);
    if (node) {
        node->FreeChildren();
        CFeBlockList *list = &node->parent->kids;
        CFeBlock *block = (CFeBlock *)node - 1;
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
        Raw<CGt2dFrame *>(0x214) = 0;
    }
    if (Raw<void *>(0x210)) {
        FreeBlockLocal(Raw<void *>(0x210), m_layer + 2);
        Raw<void *>(0x210) = 0;
    }
    if (Raw<void *>(0x218)) {
        FreeBlockLocal(Raw<void *>(0x218), m_layer + 2);
        Raw<void *>(0x218) = 0;
    }
    if (Raw<void *>(0x21C)) {
        FreeBlockLocal(Raw<void *>(0x21C), m_layer + 2);
        Raw<void *>(0x21C) = 0;
    }
}

// FUNCTION: 0x000bdd90 (MATCH; m63x: plain C++, 0 as before. y written in BOTH arms of the state test puts index / the position in ESI / EDI and
// 3.0 in XMM0; it replaces m21w's equal arms and `s * one`. Older tries, all with one y behind the test: m8w-m21w.)
// Position of list row `index` in the sliding list: rows are spaced by a mode-dependent step
// below a base y, and while the cursor is moving (states 1-4) the whole list eases (a double
// smoothstep of the state time) one step or slides sideways.
CVec2 CB3CarouselComponent::Func_BDD90(int index)
{
    int mode = Raw<int>(0x230);
    float baseY = krFirstRowY;
    float step, slide;
    if (mode == 0) {
        step = krIconRowPitch;
        slide = krRowPitch;
    } else {
        step = krMedalRowPitch;
        slide = krItemMove;                 // q24x: 0x56FFCC (96); was krMenuPromptRightEdgeOnScreen (594), which the harness masks
    }
    if (Raw<int>(0x230) == 1 && m_234 == 2) // f42d: re-read; with `mode` the mode == 0 arm is threaded past this test
        baseY = 231.902344f;                // 0x4367E700 at 0x3B18A0 (esc208: was 231.902f)
    float x = 100.0f;
    if (mode != 0)
        x = 144.0f;
    int state = m_state;
    float y;                                // m63x: written in both arms (the compiler joins them behind the position's load)
    if (state == 3 || state == 4)
        y = (float)(index - m_prevPos) * step + baseY;
    else
        y = (float)(index - m_pos) * step + baseY;
    float s = (3.0f - m_stateTime * 2.0f) * m_stateTime * m_stateTime;
    s = (3.0f - s * 2.0f) * s * s;
    if (state == 1)
        y = (y - step) + s * step;
    else if (state == 2)
        y = y + step - s * step;
    else if (state == 4)
        x += s * slide;
    else if (state == 3)
        x -= s * slide;
    return CVec2(x, y);
}

// FUNCTION: 0x000bded0
// True when idle and not on the last entry.
bool CB3CarouselComponent::CanStepForward()
{
    if (m_state != 0)
        return false;
    if (m_pos < m_count - 1)
        return true;
    return false;
}

// FUNCTION: 0x000bdef0
// True when idle and not on the first entry.
bool CB3CarouselComponent::CanStepBack()
{
    if (m_state != 0)
        return false;
    if (m_pos > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdf10
// True in paged mode (9) while idle and the page count has room (4, 5 or 6 pages by the two flags).
bool CB3CarouselComponent::CanPageForward()
{
    if (m_mode == 9 && m_state == 0) {
        if (!m_260[5]) {
            if (m_page < 4)
                return true;
        } else if (!m_260[4]) {
            if (m_page < 5)
                return true;
        } else if (m_page < 6)
            return true;
    }
    return false;
}

// FUNCTION: 0x000bdf60
// True in paged mode (9), idle, and past the first page.
bool CB3CarouselComponent::CanPageBack()
{
    if (m_mode != 9)
        return false;
    if (m_state != 0)
        return false;
    if (m_page > 0)
        return true;
    return false;
}

// FUNCTION: 0x000bdff0
// Start stepping forward one entry (state 2) when idle and not on the last entry.
void CB3CarouselComponent::BeginStepForward()
{
    if (m_state == 0 && m_pos < m_count - 1) {
        m_prevPos = m_pos;
        m_state = 2;
        m_stateTime = 0.0f;
        m_pos = m_pos + 1;
    }
}

// FUNCTION: 0x000be030
// Start stepping back one entry (state 1) when idle and not on the first entry.
void CB3CarouselComponent::BeginStepBack()
{
    if (m_state == 0 && m_pos > 0) {
        m_prevPos = m_pos;
        m_state = 1;
        m_stateTime = 0.0f;
        m_pos = m_pos - 1;
    }
}

// FUNCTION: 0x000beae0
unsigned char CB3CarouselComponent::EntryFlag(int index)
{
    if (m_234 == 4 && (m_state == 3 || m_state == 4))
        return m_entriesB[index].flag;
    return m_entriesA[index].flag;
}

// The lobby player of the car shown at the lobby cursor (raw: the showroom car's +0x50 holds an
// object whose +0x60 is the player).
static __forceinline CFeLobbyPlayer *FeCursorPlayer(int cursor)
{
    char *car = (char *)&g_feShowCars[cursor];
    return *(CFeLobbyPlayer **)(*(char **)(car + 0x50) + 0x60);
}

// FUNCTION: 0x000bdf90
// True when a cursor is set and its player has more than one variant (count capped at 6).
bool FeLobbyCursorHasVariants()
{
    int cursor = g_widgetMgr.m_w60C0.m_slotB;
    if (cursor == -1)
        return false;
    int count = FeCursorPlayer(cursor)->count;
    if (Min(count, 6) > 1)
        return true;
    return false;
}

// FUNCTION: 0x000be070
// Start paging forward (state 3) when allowed.
void CB3CarouselComponent::BeginPageForward()
{
    if (CanPageForward()) {
        Raw<int>(0x254) = m_page;
        m_page = m_page + 1;
        m_prevPos = m_pos;
        m_pos = 0;
        FillEntries(this);
        Func_BD9C0();
        Func_BCBA0(this);
        m_state = 3;
        m_stateTime = 0.0f;
    }
}

// FUNCTION: 0x000be0d0
// Start paging back (state 4) in paged mode while idle and past the first page.
void CB3CarouselComponent::BeginPageBack()
{
    if (m_mode == 9 && m_state == 0 && m_page > 0) {
        Raw<int>(0x254) = m_page;
        m_page = m_page - 1;
        m_prevPos = m_pos;
        m_pos = 0;
        FillEntries(this);
        Func_BD9C0();
        Func_BCBA0(this);
        m_state = 4;
        m_stateTime = 0.0f;
    }
}

// FUNCTION: 0x000be140
// Steps the selected slot to its next variant, wrapping at the cursor player's variant count.
void CFeLobby::NextVariant()
{
    int count = FeCursorPlayer(g_widgetMgr.m_w60C0.m_slotB)->count;
    SetVariant((m_entries[m_selected].index + 1) % Min(count, 6));
}

// FUNCTION: 0x000bea70
// The car id of a slot (0 when out of range); the in-race states use the second group.
unsigned __int64 CFeLobby::SlotCar(int slot)
{
    if (m_234 == 4 && (m_state == 3 || m_state == 4)) {
        if (slot >= *(int *)((char *)this + 0x24C))
            return 0;
        const signed char *row = (const signed char *)this + slot * 12;
        return g_vehicleList.GetNthOfClass(row[0x101], row[0x100]);
    }
    if (slot >= *(int *)((char *)this + 0x248))
        return 0;
    const signed char *row = (const signed char *)this + slot * 12;
    return g_vehicleList.GetNthOfClass(row[0x11], row[0x10]);
}

// FUNCTION: 0x000be1b0
// Stores the selected slot's variant and, when the cursor sits on a player with variants, mirrors
// it (modulo the player's variant count, at most 6) into the matching preview object.
void CFeLobby::SetVariant(int variant)
{
    CONV_STACK(variant);
    m_entries[m_selected].index = (char)variant;
    if (*(int *)((char *)this + 0x260) == -1) {
        CFeLobbyRow *entry = (CFeLobbyRow *)((char *)this + m_selected * 12);
        int count = entry->player->count;
        if (count) {
            int index = entry->index;
            int v = index % Min(count, 6);
            if (m_selected == 0)
                (*(char **)((char *)this + 0x1EC))[0x31] = (char)v;
            else
                (*(char **)((char *)this + 0x1F0))[0x31] = (char)v;
        }
    }
}

#ifndef HARNESS_STANDIN_BE250          // harness only: the C_vt_003AC03C case stands this function in
#include "game/savegame.h"              // g_profile
#include "cg1/cgsid.h"
#include "frontend/feicons.h"
#include "track/texdict.h"

// The unlocked flag of a player car (1 for a car outside the 67-car table); inlined three times in 0xBE250.
static __forceinline int FeCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++)
        if (g_carIds[i] == id)
            return i;
    return -1;
}
// esc483: the game tests the index against -1 after the search (0xBE501 `cmp ecx,-1`).
static __forceinline unsigned char FeCarUnlockedFlag(CgsID id)
{
    int i = FeCarIndex(id);
    if (i == -1)
        return 1;
    return g_calculatedData.m_carUnlocked[i];
}

// CIdList::IsEnabled 0x1575A0 expanded (mode 9 only): an id not in the list counts as enabled.
static __forceinline bool FeListEnabled(CgsID id)
{
    for (int k = 0; k < g_vehicleList.count; k++)
        if (g_vehicleList.ids[k] == id)
            return g_vehicleList.enabled[k] != 0;
    return true;
}

static __forceinline bool FeInVehicleList(CgsID id)
{
    for (int i = 0; i < g_vehicleList.count; i++)
        if (g_vehicleList.ids[i] == id)
            return true;
    return false;
}

// The thumbnail of the n-th car of class cls: the texture named after the car's id, the fallback icon
// when there is none, the "missing" icon for n == -1.
static __forceinline C2DTexture *FeCarThumb(int cls, int n)
{
    if (n == -1)
        return g_feIconTextures[FEICON_MISSING];
    CgsID id = g_vehicleList.GetNthOfClass(cls, n);
    if (id == 0)
        return 0;
    char name[16];
    CgsIDToTrimmedString(id, name);
    C2DTexture *tex = (C2DTexture *)g_feTextures->Find(name);
    if (tex == 0)
        tex = g_feIconTextures[FEICON_VEHICLE_FALLBACK];
    return tex;
}
// esc483: the list loops expand CgsIDToTrimmedString 0x1AED30 too (CgsIDToString + the trim loop,
// 0xBE54D..0xBE57C); only the single-car arm calls it.
static __forceinline C2DTexture *FeCarThumbInline(int cls, int n)
{
    if (n == -1)
        return g_feIconTextures[FEICON_MISSING];
    CgsID id = g_vehicleList.GetNthOfClass(cls, n);
    if (id == 0)
        return 0;
    char name[16];
    CgsIDToString(id, name);
    for (char *q = &name[CGSID_MAX_CHARS - 1]; *q == ' ' && q >= name; q--)
        *q = 0;
    C2DTexture *tex = (C2DTexture *)g_feTextures->Find(name);
    if (tex == 0)
        tex = g_feIconTextures[FEICON_VEHICLE_FALLBACK];
    return tex;
}

// One 12-byte list entry at this+0x0C+12*i (+0 thumbnail, +4 index in class, +5 class, +6/+7 flags).
struct SFeCarEntry { C2DTexture *tex; signed char idx; signed char cls; unsigned char f6, f7; int m_08; };
struct SFeCarList { char pad00[0x0C]; SFeCarEntry e[40]; };     // the widget's entry table as a member array
static __forceinline void FeFillCarEntries(CB3CarouselComponent *w, SFeCarEntry *a, SFeCarEntry *b,
                                           int &countA, int &countB);

// h7w (109, no change): 347 builds over the count declarations (order, chained, stack-pinned, exposed), the zero loop,
// one shared i, the icon loop's forms and the store order: none below 109.
// h10w 109 -> 74: the icon arm stores both counts through one named pointer (through two pointers 85). There is one
// zero register now, as in the game. Left: it is EDI (game ESI), the zero loop's pointer / counter are ESI / EDX (game
// EDX / ESI) and the two count slots are crossed; 13 forms of the declarations and of kind 2's loop: all 74, declaring
// the counts before the zero loop 254. The loop bounded by counts[0] is 109 again.
// h14w 74 -> 0: kind 2 counts in countA itself (4), countB is declared first (2), and the driver defines g_profile and
// g_fe_44D0FA (undefined they shared one address, the last 2). The notes above and below are older.
// FUNCTION: 0x000be250 Func_BE250 (older notes: f27a 109, unchanged: every remaining row follows from ONE decision at the top: ours keeps countA in EDI from its zero through the switch (`xor ebx,ebx; xor edi,edi`, `mov edi,[countA]` at the join) and so needs a second zero, the game keeps countA in memory only and one zero in ESI that is also countB / n / the icon loop's i (no fresh xor there, `mov [+0x24C],esi`), and reloads countA inside each arm (`mov edx,[esp+0x10]; mov eax,edx` in the icon arm). Not the helper's shape: the car-list body pasted into the function, pointer parameters and reference parameters give the same code. No change: an early return for kind 4, `int count = countA` in the icon arm, `countA = countB` at the top, the icon loop from countB; worse: the icon arm first 399, a function-level j for the icon loop 113. f21a 462 -> 109 (insns 615 vs 618): (a) the flag as `if (!FeInVehicleList(id)) flag = 0; else flag = FeCarUnlockedFlag(id);` (462 -> 310: the game zeroes CL on the search's fall-through, so the search index can use ECX and the id stays in EAX:EDX; `flag = 0` first kept CL busy and spilled the id; the positive if/else and a combined helper tail-duplicate, 560 / 554), (b) no `mode` local, w->m_mode re-read (-> 271), (c) kind 2 stores its loop counter, `countA = i` (-> 165; `countA++` in the loops 483, countA as the loop variable 262 with 257 moved rows), (d) ONE `int n` for the three car loops (the game keeps it in the dead argument slot: -> 142), (e) the single-car arm through a member-array view of the widget (`lea edi,[ebp+edx*4]`, +0xC folded into each store) with the flag by if/else (-> 109). Left: countA is register-cached across the switch in ours (a second zero register, a reload before the kind test) where the game keeps one zero register (ESI: countA, countB, n and the icon loop's i) and loads countA in each arm; the zero loop's pointer / counter registers (game EDX / ESI). Tried, no change: countB declared first, i at function scope, `+0x24C = 0`; worse: `int count[2]` (202), the icon loop bounded by countA (114). Earlier: w33b 594 -> 462 (skeleton diff 103 -> 47):(1) `a[i].f7 = a[i].f6 = x` (chain order: the game stores f6 first and walks its pointer based at f7, +7; `f6 = f7 =` stored f7 first and based the pointer at +6), (2) the three car loops index `a[countA]` / `b[countB]` (no `e++` pointer: the game computes `&a[countA]` after the CountOfClass call and walks it itself, +0x13), (3) `unsigned char flag = 0; if (FeInVehicleList(id)) flag = FeCarUnlockedFlag(id);` instead of the `? :` (the ternary's constant arm made VC tail-duplicate the entry stores into it: 554 -> 462). Left: countA/countB slots and frame 0x1c vs 0x20, EBX/ESI/EDI homes. Older: MVP draft, mvploop11; harness-visible since esc59: its callers reach it through FillEntries above, which keeps CountOfClass 0x1574A0's this in EBX for the matched FeVehicleIndexInClass 0xBCA70 (p566 had kept it under B3_MVP); esc483 1353 -> 594: CgsIDToString/Trimmed real bodies in the harness (were unresolved), kind 4 first with the fixed-icon kinds as the else arm, two mode-9 loops (B tests enabled before "all"), members re-read per use, walked entry pointers, IsEnabled expanded in mode 9 (FeListEnabled), FeCarUnlockedFlag via an index with the -1 test, the Trimmed trim loop expanded in the loops (FeCarThumbInline), case 1 reads the flag twice, the zero loop as four stores; left: the game's walked pointers are based at +7 (f7) where ours use +6/+0xC, frame 0x1c vs 0x20 (one more slot), countA/countB slots)
// Fills the list's entries (this on the stack, ret 4). Kinds 0/1/2 (m_234) are 10/10/20 fixed entries with
// flags from the profile; kind 4 is the car list: mode 9 lists the cars of the two classes at +0x254/+0x258
// (into the A and B halves), otherwise the class m_mode, or only car m_260 of it.
void __stdcall Func_BE250(CB3CarouselComponent *w)
{
    char *p = (char *)w;
    SFeCarEntry *a = (SFeCarEntry *)(p + 0x0C);
    SFeCarEntry *b = (SFeCarEntry *)(p + 0xFC);
    unsigned char *prof = (unsigned char *)g_profile;
    for (int i = 0; i < 20; i++) {
        a[i].f6 = 0;
        a[i].f7 = 0;
        a[i + 20].f6 = 0;
        a[i + 20].f7 = 0;
    }
    int countB = 0, countA = 0;
    switch (w->m_234) {
    case 0:
        for (int i = 0; i < 10; i++) {
            unsigned char f = prof[0x447 + i];
            a[i].f6 = f;
            a[i].f7 = f;
        }
        countA = 10;
        break;
    case 1:
        for (int i = 0; i < 10; i++) {
            a[i].f6 = g_calculatedData.m_specialGold[i];
            a[i].f7 = g_calculatedData.m_specialGold[i];
        }
        countA = 10;
        break;
    case 2:
        for (countA = 0; countA < 20; countA++)     // h14w: counted in countA itself (74 -> 4)
            a[countA].f7 = a[countA].f6 = prof[0x433 + countA];
        break;
    }
    // esc483: the fixed-icon kinds are the else arm (placed after the car list's return, 0xBEA10).
    if (w->m_234 == 4) {
        FeFillCarEntries(w, a, b, countA, countB);
        w->m_count = countA;
        *(int *)(p + 0x24C) = countB;
    } else {
        // h10w: both counts stored through one pointer to the pair (+0x248 / +0x24C): 109 -> 74
        int *counts = &w->m_count;
        counts[0] = countA;
        counts[1] = countB;
        for (int i = 0; i < w->m_count; i++) {
            a[i].idx = -1;
            a[i].cls = 9;
            a[i].tex = GetFeIcon(i, w->m_234);
        }
    }
}

// The car list of Func_BE250 (kind 4). esc483: the game reads the class/mode/car members and the +0x265
// "all" byte at every use, walks an entry pointer beside the count, and has two separate mode-9 loops
// (A: the "all" test first; B: GetNthOfClass and the enabled test first).
static __forceinline void FeFillCarEntries(CB3CarouselComponent *w, SFeCarEntry *a, SFeCarEntry *b,
                                           int &countA, int &countB)
{
    char *p = (char *)w;
    int n;                              // f21a: one counter for the three loops (the game keeps it in one slot)
    if (w->m_mode == 9) {
        for (n = 0; n < g_vehicleList.CountOfClass(*(int *)(p + 0x254)); n++) {
            if (!*(bool *)(p + 0x265) && n == 9)
                continue;
            CgsID id = g_vehicleList.GetNthOfClass(*(int *)(p + 0x254), n);
            if (!FeListEnabled(id))
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            a[countA].f7 = a[countA].f6 = flag;
            a[countA].idx = (signed char)n;
            a[countA].cls = *(signed char *)(p + 0x254);
            a[countA].tex = FeCarThumbInline(*(int *)(p + 0x254), n);
            countA++;
        }
        for (n = 0; n < g_vehicleList.CountOfClass(*(int *)(p + 0x258)); n++) {
            CgsID id = g_vehicleList.GetNthOfClass(*(int *)(p + 0x258), n);
            if (!FeListEnabled(id))
                continue;
            if (!*(bool *)(p + 0x265) && n == 9)
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            b[countB].f7 = b[countB].f6 = flag;
            b[countB].idx = (signed char)n;
            b[countB].cls = *(signed char *)(p + 0x258);
            b[countB].tex = FeCarThumbInline(*(int *)(p + 0x258), n);
            countB++;
        }
    } else if (*(int *)(p + 0x260) == -1) {
        for (n = 0; n < g_vehicleList.CountOfClass(w->m_mode); n++) {
            if (!*(bool *)(p + 0x265) && n == 9)
                continue;
            CgsID id = g_vehicleList.GetNthOfClass(w->m_mode, n);
            if (!g_vehicleList.IsEnabled(id))
                continue;
            unsigned char flag;
            if (!FeInVehicleList(id))
                flag = 0;
            else
                flag = FeCarUnlockedFlag(id);
            a[countA].f7 = a[countA].f6 = flag;
            a[countA].idx = (signed char)n;
            a[countA].cls = (signed char)w->m_mode;
            a[countA].tex = FeCarThumbInline(w->m_mode, n);
            countA++;
        }
    } else {
        CgsID id = g_vehicleList.GetNthOfClass(w->m_mode, *(int *)(p + 0x260));
        // f21a: through the member-array view (the game forms w + countA * 12 and folds +0xC into each store)
        SFeCarList *list = (SFeCarList *)w;
        list->e[countA].f6 = 1;
        unsigned char flag;
        if (!g_vehicleList.Contains(id))
            flag = 0;
        else
            flag = FeCarUnlockedFlag(id);
        list->e[countA].f7 = flag;
        list->e[countA].idx = *(signed char *)(p + 0x260);
        list->e[countA].cls = (signed char)w->m_mode;
        list->e[countA].tex = FeCarThumb(w->m_mode, *(int *)(p + 0x260));
        countA++;
    }
}
#endif

#ifndef HARNESS_STANDIN_BCBA0          // harness only: the C_vt_003AC03C case stands this function in
#include "core/vec4init.h"
extern SVec4Init g_fe_406960Data;  // 0x00406960 (0, 0, 0, 0.65) a locked car's tint
#define g_fe_406960 ((const CVec4 &)g_fe_406960Data)
extern SVec4Init g_fe_406970Data;  // 0x00406970 the lock glyph's colour
#define g_fe_406970 ((const CVec4 &)g_fe_406970Data)
extern const unsigned short g_feLockGlyph[];    // 0x00395C34 L"?"

// esc43/esc44 (ported from ddc by esc265): Func_BCBA0 holds 16-aligned colours; calling these through
// wrappers without aligned objects keeps Func_BDD90's index in EDX and SetupVehicleIcon's id in EBX, as in
// the game.
static __forceinline CVec2 EntryPos(CB3CarouselComponent *w, int index)
{
    return w->Func_BDD90(index);
}
// m63x: the position is computed inside SetupIcon's argument list, as in the game (0xBCE71 stands between the pushes);
// named, or through EntryPos, it comes in front of them (46).
static __forceinline void SetIcon(CFeSpriteDef *spr, CB3CarouselComponent *w, int index, const CVec2 &size, int kind, const CVec4 &colour)
{
    spr->SetupIcon(&(const CVec2 &)w->Func_BDD90(index), &g_fe_406900, &size, kind, index, &colour, false);
}
static __forceinline void SetVehicleIcon(CFeSpriteDef *spr, const CVec2 *anchor, const CVec4 *colour, int cls, int id,
                                         const CVec2 *size, bool flag)
{
    spr->SetupVehicleIcon(anchor, &g_fe_406900, colour, cls, size, id, flag);
}

// FUNCTION: 0x000bcba0 Func_BCBA0 (MATCH; m63x 6 -> 0: Func_BDD90 returns the vector, so the lea of its hidden result pointer hangs on the call
// and `push 0` comes before the colour's lea; the CONV_STACK pin on w is gone. m42x 14 -> 6: SetupVehicleIcon takes (.., size, id, flag).
// Older: esc265 (ddc's body), lock[-4] as the icon slot, the locked tint by memcpy (a CVec4 assignment 142), h16w SetupIcon's order.)
// Lays out the four visible entries around the cursor (this on the stack, ret 4): per entry a sprite at
// +0x1EC (layer + 1), plus for a locked car a "?" sprite at +0x1FC. Cars (kind 4) get the vehicle icon in
// the car's palette (120 high, 150 for the selected one); the other kinds their icon 60 wide.
void __stdcall Func_BCBA0(CB3CarouselComponent *w)
{
    char *p = (char *)w;
    if (w->m_234 == 4 && *(int *)(p + 0x260) != -1)
        return;
    int texture = g_feFade.m_texDict.m_textureId;
    int idx = w->m_prevPos - 1;
    if (w->m_state == 1)
        idx--;
    SFeCarEntry *items = (SFeCarEntry *)(p + 0x0C);
    int used = 0;
    for (int k = 4; k != 0; k--, idx++) {
        if (idx < 0 || idx >= w->m_count)
            continue;
        SFeCarEntry *it = &items[idx];
        CFeSpriteDef **lock = &((CFeSpriteDef **)(p + 0x1FC))[used];
        if (!it->f6 && w->m_234 == 4)
            *lock = g_feFade.m_texDict.Alloc(texture, w->m_layer + 1);
        else
            *lock = 0;
        CFeSpriteDef *s = g_feFade.m_texDict.Alloc(texture, w->m_layer + 1);
        lock[-4] = s;                   // the icon slot: +0x1EC = +0x1FC - 4 entries
        int kind = w->m_234;
        if (kind == 4) {
            int id = it->idx;
            float h = krIconRowHeight;           // (120, 60) / the selected (150, 75): local_60, local_70 of 0xBCBA0
            float glyph = 60.0f;
            if (w->m_state == 0 && w->m_pos == idx && it->f6) {
                h = 150.0f;
                glyph = 75.0f;
            }
            int pal = (signed char)it->m_08 % Min(((unsigned char *)it->tex)[0x69], 6);
            CVec2 pos = EntryPos(w, idx);
            if (!it->f6)
                ((CFeSprite *)*lock)->SetText(&pos, &g_fe_406900, &g_fe_406970, &g_fe_406970, glyph * 0.5f, 1.5f, g_feLockGlyph, 0x21, FLT_MAX);
            CVec4 colour;
            if (!it->f6)
                memcpy(&colour, &g_fe_406960, sizeof colour);
            else
                colour = ((const CVec4 *)&g_feFade)[0x11];
            CVec2 size(h, glyph);
            // The game pushes pal itself (0xBCD8C: no bool conversion) and SetupVehicleIcon stores the byte at
            // +0x31: the parameter is the palette index, declared bool (merge item, esc265). The byte read
            // passes the palette as the game does; `pal != 0` stored 1 for every non-zero palette.
            SetVehicleIcon(lock[-4], &pos, &colour, it->cls, id, &size, *(bool *)&pal);
        } else {
            CVec4 colour;
            float ar;
            if (it->f6) {
                C2DTexture *tex = GetFeIcon(idx, kind);
                ar = (float)((int *)tex)[0x3C / 4] * 60.0f / (float)((int *)tex)[0x38 / 4];
                colour = ((const CVec4 *)&g_feFade)[0x11];
            } else {
                C2DTexture *tex = GetFeIcon(idx, kind);
                ar = (float)((int *)tex)[0x3C / 4] * 60.0f / (float)((int *)tex)[0x38 / 4];
                colour.x = 0.15f;
                colour.y = 0.15f;
                colour.z = 0.15f;
                colour.w = 0.92f;
            }
            CVec2 size(60.0f, ar);
            SetIcon(s, w, idx, size, kind, colour);
        }
        used++;
    }
    for (; used < 4; used++) {
        ((CFeSpriteDef **)(p + 0x1EC))[used] = 0;
        ((CFeSpriteDef **)(p + 0x1FC))[used] = 0;
    }
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const unsigned short g_feLockGlyph[2] = { 63, 0 }; // 0x00395C34
CVec2 g_fe_406900(0.5f, 0.5f);                           // 0x00406900 (q31x: with the next eleven, from core/vecdata.cpp)
CVec2 g_fe_406908(96.0f, 97.0f);                         // 0x00406908
CVec2 g_fe_406910(96.0f, 367.0f);                        // 0x00406910
CVec2 g_fe_406918(24.0f, 12.0f);                         // 0x00406918
CVec2 g_fe_406920(0.3125f, 0.0f);                        // 0x00406920
CVec2 g_fe_406928(0.0f, 0.34375f);                       // 0x00406928
CVec2 g_fe_406930(0.3125f, 0.34375f);                    // 0x00406930
CVec2 g_fe_406938(12.0f, 24.0f);                         // 0x00406938
CVec2 g_fe_406940(0.3125f, 0.0f);                        // 0x00406940
CVec2 g_fe_406948(0.5f, 0.0f);                           // 0x00406948
CVec2 g_fe_406950(0.3125f, 0.65625f);                    // 0x00406950
CVec2 g_fe_406958(0.5f, 0.65625f);                       // 0x00406958
SVec4Init g_fe_406960Data(0.0f, 0.0f, 0.0f, 0.65f);      // 0x00406960
SVec4Init g_fe_406970Data(0.65f, 0.65f, 0.65f, 1.0f);    // 0x00406970
CVec2 g_fe_4A3210(0.0f, 0.0f);                           // 0x004A3210
// ==== end of data ====
