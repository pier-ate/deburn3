// Widget CB3HeadingComponent (g_widgetMgr+0xA98), the title text (config/tu_split.csv tu 298,
// 0xC7C60-0xC9870, .CRT$XCU segment 283: headers H1 H2 H3 H5 H4 H6 H7). Release and SetText so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "audio/sfxplayer.h"
#include "frontend/fetitle.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/conv.h"
#include "frontend/screens_026.h"      // Func_C8A60
#include "cg1/twod.h"
#include "game/racers.h"
#include "net/netsession_min.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "hud/timerwidget.h"
#include "hud/hudwidget.h"
#include "frontend/feheap.h"
#include "core/textbank.h"
#include "render/matrix2d.h"
#include "core/maths.h"
#include "vehicle/netsnapshot.h"      // g_gameMode
#include "app/racetask.h"            // g_feCurrentScreen
#include <float.h>

extern UTF16 *g_feTextHeap;             // 0x00559278 (frontend/online/screens_C_vt_003ABF04.h)
extern bool   g_fe_5A3759;              // 0x005A3759 (app/racetask.h)
extern float g_fe_570710;               // 0x00570710
extern float g_fe_5707f4;               // 0x005707f4
extern float g_fe_570774;               // 0x00570774
float g_fe_570710;
float g_fe_5707f4;
float g_fe_570774;
float g_fe_570704;
float g_fe_57072C;
float g_fe_570730;
float g_fe_570744;
float g_fe_570750;
float g_fe_570754;
float g_fe_570758;
float g_fe_570760;
float g_fe_5707C0;

// 0xC8F10 FeTitleSetStyle: declared in frontend/widgetmgr.h (an 8-aligned frame).
extern float g_fe_5707B0;               // 0x005707B0
extern float g_fe_5707EC;               // 0x005707EC
extern float g_fe_570748;               // 0x00570748
extern float g_fe_570798;               // 0x00570798
extern float g_fe_5707A8;               // 0x005707A8
extern float g_fe_5707BC;               // 0x005707BC
extern float g_fe_5707FC;               // 0x005707FC
extern signed char g_feTitleIconIdx[];  // 0x003EBC52 (icon index per title type)
extern CTextBank *g_textBank2;          // 0x004D5330 (the text bank after g_textBank)
// 0xC8710: the text id of the current event's caption (10 = none); no arguments.
int FeTitleEventTextId();
struct CTextSprite;
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *text, float maxWidth);   // 0xF8590 (frontend/textsprite.h)
// 0xC9370 (this=ESI, text on the stack, ret 4; an 8-aligned frame): lays the text out.
void __stdcall FeTitleLayoutText(CB3HeadingComponent *w, const unsigned short *text);

// 0xC8CD0 (style=EAX, this on the stack, ret 4; an 8-aligned frame): applies the title style.
void __stdcall FeTitleApplyStyle(CB3HeadingComponent *w, int style);
// esc44 wrapper (esc72): Func_C8A60 and FeTitleSetStyle hold CVec2 objects; their direct calls into
// FeTitleApplyStyle -> WStrFormat took EBX (WStrFormat's arg4) away in the whole program.
static __forceinline void FeTitleApplyStyleW(CB3HeadingComponent *w, int style)
{
    FeTitleApplyStyle(w, style);
}
// esc44 wrapper: FeTitleSetStyle's CVec2 locals otherwise push SetupFull's `this` to the stack (R11).
static __forceinline void FeTitleSetupFullW(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}

// FUNCTION: 0x000c7c60
void CFeTitleSprite::SetupArrow(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                const CVec4 *colour, struct CTexture *texture, float angle)
{
    CONV_STACK_THIS();
    CONV_STACK(colour);
    invSize.y = angle;
    *(CTexture **)&invSize.x = texture;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = FeArrowDraw;
}

// FUNCTION: 0x000c7cf0 (NONMATCHING same maths and calls as DrawFeIconSprite 0xF9410; ours hoists the zero into XMM4 (game re-xors xmm0), frame 0x38 vs 0x40 (game keeps the half temp and an extra cos slot), uv stores scheduled after the corner/matrix stores; tried: texture read late, m.t zero-then-fields, half assignment forms, no named neg, uvs as CVec2 stores)
// Draw callback of the arrow sprite: the textured quad (ctx = the sprite's invSize slot: texture, angle in
// degrees), rotated about its centre.
void FeArrowDraw(CFeSpriteDef *spr, void *ctx)
{
    CVec2 half = spr->size * 0.5f;
    float angle = ((float *)ctx)[1] * DEG_TO_RAD;
    float s = Sin(angle);
    float co = Cos(angle);
    CMatrix2D m;
    m.x = CVec2(co, -s);
    m.y = CVec2(s, co);
    m.t = CVec2(spr->pos.x + half.x, spr->pos.y + half.y);
    CVec2 neg = CVec2(0.0f - half.x, 0.0f - half.y);
    g_2dCorners[0] = CVec2(neg.x, half.y);
    g_2dCorners[1] = neg;
    g_2dCorners[2] = half;
    g_2dCorners[3] = CVec2(half.x, neg.y);
    g_2dCorners[4].x = 0.0f; g_2dCorners[4].y = 1.0f;
    g_2dCorners[5].x = 0.0f; g_2dCorners[5].y = 0.0f;
    g_2dCorners[6].x = 1.0f; g_2dCorners[6].y = 1.0f;
    g_2dCorners[7].x = 1.0f; g_2dCorners[7].y = 0.0f;
    TransformPoints(g_2dCorners, g_2dCorners, 4, m);
    CTexture *texture = ((CTexture **)ctx)[0];
    Set2DTexture(texture);
    CVec2 origin(0.0f, 0.0f);
    Draw2DTexturedStrip(&spr->colour, &origin, g_2dCorners, 4, &g_2dCorners[4]);
}

// FUNCTION: 0x000c7f10 (NONMATCHING convention right again (this=EAX, pivot=ECX, anchor=EDX, caller-pop) via the esc44 FeTitleSetupFullW wrapper in FeTitleSetStyle, R11; left: the game loads 570704 into xmm2 up front and divides 1/570704 first, temp slots esp+8/+0xc vs ours esp+0x10/+0x14; tried: member, free function (spr,pivot,anchor), invSize as CVec2 temp; suspect: a size local / CVec2(1,1)/size shape that reads both globals before the divides; best score 33)
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    invSize = CVec2(1.0f / g_fe_570730, 1.0f / g_fe_570704);
    pos = *anchor - *pivot * CVec2(g_fe_570730, g_fe_570704);
    size = CVec2(g_fe_570730, g_fe_570704);
    colour = *(const CVec4 *)g_feCameraTarget;
    draw = FeTitleBackDraw;
}

void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // 0x1C7C90 (game order, esc100)
void DrawFeColouredQuad(const CVec2 *corners, const CVec2 *origin, int count, const CVec4 *colours);   // 0x1C7EC0
extern CVec4     g_feBackdropColour;    // 0x00557980
extern CVec4     g_fePanelColourA;      // 0x005579A0
extern CVec4     g_fePanelColourB;      // 0x005579B0
extern CVec4     g_fe_407250;           // 0x00407250 (banner tint, times the sprite colour)
extern CVec2     g_fe_407240;           // 0x00407240 (size of one half of the arc texture, in pixels)
extern CTexture *g_feTitleArcTexture;   // 0x00464668 (g_carSlots+0x650; the blue arc)

// FUNCTION: 0x000c7ff0 ?FeTitleBackDraw@@ (NONMATCHING harness-visible draft from the disassembly; spr/ctx cdecl, EBP frame
// with `and esp, -16`)
// The title backdrop: the dark banner strip at the top, two horizontal lines (1 px half-thickness, fading from the
// panel colour B at the ends to A at the screen centre) along its top and bottom edges, then the blue arc texture
// drawn as a 4-point strip and its mirrored 3-point continuation. All in the 2D scratch g_2dCorners
// (colours at +0, line corners at [12], uvs at [18], banner at [22]).
void FeTitleBackDraw(CFeSpriteDef *spr, void *ctx)
{
    const CVec2 &scale = *(const CVec2 *)ctx;          // the sprite's 1/size (SetupFull)
    CVec4 tint = g_feBackdropColour * (spr->colour * g_fe_407250);
    float sx = spr->size.x * scale.x;
    float sy = spr->size.y * scale.y;
    CVec2 origin(0.0f, 0.0f);
    CVec2 half(sx * 0.0f, sy);
    float x = spr->pos.x + sx * 0.0f;
    float y = spr->pos.y + sy * 25.0f;
    CVec2 *band = g_2dCorners + 22;
    band[0] = CVec2(x + sx * 161.0f, y);
    band[1] = CVec2(x + sx * g_fe_570750, y);
    band[2] = CVec2(x + sx * 76.0f, y + sy * 46.0f);
    band[3] = CVec2(x + sx * g_fe_570750, y + sy * 46.0f);
    Draw2DStrip(&tint, &origin, band, 4);

    CVec2 *q = g_2dCorners + 12;
    CVec4 *cols = (CVec4 *)g_2dCorners;
    for (int line = 0; line < 2; line++) {
        const CVec2 &a = band[line * 2];
        const CVec2 &b = band[line * 2 + 1];
        q[0] = CVec2(a.x - half.x, a.y - half.y);
        q[1] = CVec2(a.x + half.x, a.y + half.y);
        q[4] = CVec2(b.x - half.x, b.y - half.y);
        q[5] = CVec2(b.x + half.x, b.y + half.y);
        q[2] = CVec2(spr->size.x * 0.5f, q[0].y);
        q[3] = CVec2(spr->size.x * 0.5f, q[1].y);
        if (line == 0) {
            CVec4 ends = g_fePanelColourB * spr->colour;
            cols[0] = ends;
            cols[1] = ends;
            cols[4] = ends;
            cols[5] = ends;
            CVec4 mid = g_fePanelColourA * spr->colour;
            cols[2] = mid;
            cols[3] = mid;
        }
        DrawFeColouredQuad(q, &origin, 6, cols);
    }

    CVec2 *uv = g_2dCorners + 18;
    uv[0] = CVec2(1.0f, 0.0f);
    uv[1] = CVec2(0.0f, 0.0f);
    uv[2] = CVec2(1.0f, 0.5f);
    uv[3] = CVec2(0.0f, 1.0f);
    q[0] = CVec2(g_fe_407240.x * sx, g_fe_407240.y * 0.0f * sy);
    q[1] = CVec2(g_fe_407240.x * 0.0f * sx, g_fe_407240.y * 0.0f * sy);
    q[2] = CVec2(g_fe_407240.x * sx, g_fe_407240.y * 0.5f * sy);
    q[3] = CVec2(g_fe_407240.x * 0.0f * sx, g_fe_407240.y * sy);
    Set2DTexture(g_feTitleArcTexture);
    Draw2DTexturedStrip(&spr->colour, &spr->pos, q, 4, uv);
    uv[0] = CVec2(1.0f, 1.0f);
    uv[1] = CVec2(0.0f, 1.0f);
    uv[2] = CVec2(1.0f, 0.5f);
    q[1] = CVec2(sx * g_fe_407240.x + q[0].x, q[0].y);
    Draw2DTexturedStrip(&spr->colour, &spr->pos, q, 3, uv);
}

extern char g_feScr_559680[];
extern char g_feScr_55A2A4[];
extern char g_feScr_55A388[];
extern char g_feScr_55C624[];
extern char g_feScr_55A394[];
extern char g_feScr_55A3C0[];
extern char g_feScr_55A3F8[];
extern char g_feScr_55A408[];
extern char g_feScr_55A420[];
extern char g_feScr_55A430[];
extern char g_feScr_55AB60[];
extern char g_feScr_55AB68[];
extern char g_feScr_55AB74[];
extern char g_feScr_55AB9C[];
extern char g_feScr_55ABA0[];
extern char g_feScr_55ABC4[];
extern char g_feScr_55ABEC[];
extern char g_feScr_55AC44[];
extern char g_feScr_55AC80[];
extern char g_feScr_55B650[];
extern char g_feScr_55B6B0[];
extern char g_feScr_55B6B4[];
extern char g_feScr_55CBA0[];
extern char g_feScr_55DF50[];
extern char g_feScr_55DF8C[];
extern char g_feScr_55E07C[];
extern char g_feScr_55E0B0[];
extern char g_feScr_55FBD0[];
extern char g_feScr_55FBDC[];
extern char g_feScr_55FF70[];
extern char g_feScr_55FFCC[];
extern char g_feScr_55FFEC[];
extern char g_feScr_56014C[];
extern char g_feScr_560184[];
extern char g_feScr_5601B0[];
extern char g_feScr_5601D0[];
extern char g_feScr_561100[];
extern char g_feScr_562890[];
extern char g_feScr_5628A8[];
extern char g_feScr_5628E0[];
extern char g_feScr_564230[];
extern char g_feScr_564284[];
extern char g_feScr_564438[];
extern char g_feScr_564490[];
extern char g_feScr_564900[];
extern char g_feScr_565008[];
extern char g_feScr_56500C[];
extern char g_feScr_565010[];
extern char g_feScr_565060[];
extern char g_feScr_565130[];
extern char g_feScr_565D50[];
extern char g_feScr_5663B0[];
extern char g_feScr_55B6D0[];
extern char g_feScr_5595A4[];
extern char g_feScr_559648[];
extern char g_feScr_55C694[];
extern char g_feScr_55A070[];
extern char g_feScr_55BD98[];
extern char g_feScr_55C460[];
extern char g_feScr_55C524[];
extern char g_feScr_559ED0[];
extern char g_feScr_5595A4[];
// Text id of the current screen's caption (10 = none), picked by which front-end screen is active.
// The screens are the global screen objects (addresses only).
// FUNCTION: 0x000c8710
int FeTitleEventTextId()
{
    void *s = g_feCurrentScreen;
    int id = 10;
    if (
        s == g_feScr_559680 ||
        s == g_feScr_55A2A4 ||
        s == g_feScr_55A388 ||
        s == g_feScr_55C624 ||
        s == g_feScr_55A394 ||
        s == g_feScr_55A3C0 ||
        s == g_feScr_55A3F8 ||
        s == g_feScr_55A408 ||
        s == g_feScr_55A420 ||
        s == g_feScr_55A430 ||
        s == g_feScr_55AB60 ||
        s == g_feScr_55AB68 ||
        s == g_feScr_55AB74 ||
        s == g_feScr_55AB9C ||
        s == g_feScr_55ABA0 ||
        s == g_feScr_55ABC4 ||
        s == g_feScr_55ABEC ||
        s == g_feScr_55AC44 ||
        s == g_feScr_55AC80 ||
        s == g_feScr_55B650 ||
        s == g_feScr_55B6B0 ||
        s == g_feScr_55B6B4)
        id = 3;
    else if (
        s == g_feScr_55CBA0 ||
        s == g_feScr_55DF50 ||
        s == g_feScr_55DF8C ||
        s == g_feScr_55E07C ||
        s == g_feScr_55E0B0 ||
        s == g_feScr_55FBD0 ||
        s == g_feScr_55FBDC ||
        s == g_feScr_55FF70 ||
        s == g_feScr_55FFCC ||
        s == g_feScr_55FFEC ||
        s == g_feScr_56014C ||
        s == g_feScr_560184 ||
        s == g_feScr_5601B0 ||
        s == g_feScr_5601D0 ||
        s == g_feScr_561100 ||
        s == g_feScr_562890 ||
        s == g_feScr_5628A8 ||
        s == g_feScr_5628E0 ||
        s == g_feScr_564230 ||
        s == g_feScr_564284 ||
        s == g_feScr_564438 ||
        s == g_feScr_564490 ||
        s == g_feScr_564900 ||
        s == g_feScr_565008 ||
        s == g_feScr_56500C ||
        s == g_feScr_565010 ||
        s == g_feScr_565060 ||
        s == g_feScr_565130 ||
        s == g_feScr_565D50 ||
        s == g_feScr_5663B0)
        id = 0;
    else if (
        s == g_feScr_55B6D0 ||
        s == g_feScr_5595A4 ||
        s == g_feScr_559648 ||
        s == g_feScr_55C694) {
        switch (g_gameMode) {
        case 0: id = 2; break;
        case 1:
            if (s == g_feScr_5595A4)
                id = 8;
            else
                switch (g_gameSubMode) {
                case 0: id = 5; break;
                case 1: id = 9; break;
                case 2: id = 6; break;
                case 3: id = 1; break;
                }
            break;
        case 2: id = 4; break;
        case 3: id = 0; break;
        case 4: id = 8; break;
        }
    } else if (s == g_feScr_55A070)
        id = 2;
    else if (
        s == g_feScr_55BD98 ||
        s == g_feScr_55C460 ||
        s == g_feScr_55C524 ||
        s == g_feScr_559ED0)
        id = 4;
    return id;
}

// FUNCTION: 0x000c8a60
// Called when the title widget's state changes to 10-12 (while it sits in state 13): applies the
// style for it and, if the backdrop sprite now runs past the arrow, shrinks it to fit the width.
void Func_C8A60(int value, CB3HeadingComponent *w)
{
    if (!w->m_active) {
        return;
    } else if (!w->m_active || w->Raw < signed char > (0x26) != 13)
        return;
    int style;
    switch (value) {
    case 10 :
        style = 2;
        break;
    case 11 :
        style = 0;
        break;
    case 12 :
        style = 1;
        break;
    default :
        return;
    }
    FeTitleApplyStyleW(w, style);
    CFeSpriteDef *s = w->m_0c;
    w->Raw < signed char > (0x26) = value;
    if (s) {
        CVec2 size = s->size;
        float limit = g_fe_57072C - (w->m_14->size.x + w->m_14->pos.x) - g_fe_570754;
        if (size.x > limit) {
            CFeSpriteDef *tmp0 = s;
            CVec2 half, mid, t, ns, half2;
            half = CVec2(size.x, size.y * 0.5f);
            CFeSpriteDef *tmp2 = tmp0;
            mid = tmp2->pos + half;
            t = size * limit;
            s->size = ns = t * (1.0f / size.x);
            half2 = CVec2(ns.x, ns.y * 0.5f);
            w->m_0c->pos = mid - half2;
        }
    }
}

// FUNCTION: 0x000c8bf0
// Shows the arrow `dir` (0-2) once the title has reached state 3 and records the new state.
void CB3HeadingComponent::SetArrow(int dir, short value)
{
    if (m_active && Raw<signed char>(0x26) == 3) {
        if (dir < 0)
            return;
        if (dir > 2) {
            if (dir == 3)
                goto store;
            return;
        } else {
            Raw<unsigned char>(0x28) = 1;
            m_14 = g_feTexDict.Alloc(g_feTexDict.m_textureId, m_layer + 2);
            CVec2 size(100.0f, 100.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(g_fe_570750, g_fe_5707C0);
            ((CFeTitleSprite *)m_14)->SetupArrow(&anchor, &pivot, &size, (const CVec4 *)g_feCameraTarget,
                                                 g_feTexture46468C[dir], 0.0f);
            g_sfx.PlayMedal(dir, false);
        }
    store:
        Raw<signed char>(0x26) = (signed char)dir;
        Raw<short>(0x24) = value;
    }
}

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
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

static __forceinline void FeResetRect(CFeSpriteDef *n)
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

// CNetSession::FindSlot (0xFE590) as the game inlines it here: an early return of &slots[i] (the found address is
// rebuilt from the index, 0 after the loop), so the slot lands in EAX and no callee-saved register is spent on it.
static __forceinline SNetSlot *FeTitleFindSlot(int id)
{
    for (int i = 0; i < g_netSession.m_numSlots; i++) {
        if (id == g_netSession.m_slots[i].id)
            return &g_netSession.m_slots[i];
    }
    return 0;
}

// FUNCTION: 0x000c8cd0 (NONMATCHING esc170 195 -> 22: WStrFormat through the WStrFormat1 forceinline wrapper (cg1/wstring.h; esc44/esc168: the body's CVec2s had moved WStrFormat's EBX arg onto the stack; 138), fmt read into a local before the name stores (118), `g_textBank->strings` in a local shared by the two non-g_fe_5A3759 arms (the game loads it above the `style < 2` branch; 91), `g_feTextHeap += 0x40` (the game adds to the loaded value; 38), the texture id read into a local before Alloc (22). Left: that strings local lands in ECX (game EDX) and the pivot push / w->m_14 store schedule at the SetPromptText call; tried: switch on style (219), m_14 store before pivot (25) or after pos (37), pos before pivot (48), pivot before Alloc (55), CTextBank local (22), fmt after the name stores (28), the `style >= 2` arm first (179), heap pointer post-increment (90); best score 22. esc157 284 -> 195: name + empty as one struct local (esc155 rule), pos/pivot as CVec2 (an AE W function, R7b), real Utf8ToUnicode (src=EDX))
// Builds the title text for `style` (0 / 1: the local / second player's name, else the stored title text),
// formats it into the front-end text heap and lays it out in a new prompt sprite at the left of the screen.
void __stdcall FeTitleApplyStyle(CB3HeadingComponent *w, int style)
{
    CONV_STACK(w);
    UTF16 *heapText = g_feTextHeap;
    g_feTextHeap += 0x40;
    UTF16 buf[0x40];
    struct { UTF16 empty[0x1E]; const UTF16 *name; } s;     // [ebp-0x54], name [ebp-0x18]: the stores stay
    if (g_fe_5A3759) {
        if (style == 0) {
            const UTF16 *fmt = g_textBank->strings[752];
            s.empty[0] = 0;
            s.name = (const UTF16 *)((char *)&g_raceState.racerPool[0] + 0x1984);
            WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
        } else if (style == 1) {
            int id = -1;
            for (int i = 0; i < g_netSession.m_numPlayers; i++)
                if (g_netSession.m_players[i])
                    id = g_netSession.m_players[i]->id;
            SNetSlot *slot = FeTitleFindSlot(id);
            const UTF16 *fmt = g_textBank->strings[752];
            s.name = 0;
            Utf8ToUnicode((const char *)&slot->m_04, s.empty, 30);
            WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
        } else {
            WStrCopy(buf, g_textBank->strings[2569]);
        }
    } else {
        const UTF16 **strings = g_textBank->strings;
        if (style < 2) {
            const UTF16 *fmt = strings[752];
            s.empty[0] = 0;
            s.name = (const UTF16 *)((char *)&g_raceState.racerPool[style] + 0x1984);
            WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
        } else {
            const UTF16 *src = strings[2569];
            UTF16 *dst = buf;
            *dst = *src;
            while (*src) {
                src++;
                dst++;
                *dst = *src;
            }
        }
    }
    FormatTitleText(heapText, buf, 0x40, true);
    int tex = g_feTexDict.m_textureId;
    CFeSpriteDef *spr = g_feTexDict.Alloc(tex, w->m_layer + 2);
    CVec2 pivot(0.0f, 0.5f);
    w->m_14 = spr;
    CVec2 pos(30.0f, g_fe_570758);
    ((CHudSprite *)spr)->SetPromptText(g_font, heapText, &pos, &pivot,
                                        (const CVec4 *)g_feCameraTarget, 1, 1, 0, 44.0f, 0, FLT_MAX);
}

extern float g_fe_57070C;               // 0x0057070C
extern float g_fe_570808;               // 0x00570808
extern float g_fe_5707F0;               // 0x005707F0
extern float g_fe_5707CC;               // 0x005707CC
extern float g_fe_5707A4;               // 0x005707A4

// Per-frame update of the title widget: slides the title text / arrow sprite in and out by the screen
// phase and fades the caption text over (dt = the frame time, passed as the 4-byte argument).
// FUNCTION: 0x000c9460 ?Slot0@CB3HeadingComponent@@UAEXH@Z (NONMATCHING block layout and logic match the game (cases 2-5 first, slide-out block last, shared colour store), but XMM numbering differs: game keeps k=XMM2, zero=XMM3, 0.4=XMM4, -1=XMM5 and re-reads g_fe_57070C from memory, ours hoists g_fe_57070C into XMM2 (k lands in XMM3, zero XMM4, -1 XMM6); tried: goto-structured switch with 0/1 first and last (last gives the game layout), literal 0.0f vs a zero local, k/slide declaration order, operand order of the g_fe_57070C product)
void CB3HeadingComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    float k = 1.0f;
    float slide = -1.0f;
    switch (g_feScreenPhase) {
    case 2:
        k = g_fe_557A60;
        if (Raw<signed char>(0x26) < 3)
            slide = k;
        goto apply;
    case 3:
    case 4:
        k = g_fe_557A60;
        if (Raw<signed char>(0x26) < 3) {
            CVec4 c = m_14->colour;
            c.w = k;
            m_14->colour = c;
        }
        goto place;
    case 5:
        if (Raw<char>(0x27)) {
            CVec2 size(100.0f, 100.0f);
            CVec2 at(g_fe_5707A4, g_fe_5707C0);
            CVec2 pv(0.0f, 0.0f);
            ((CFeSprite *)m_14)->SetImage(&at, &pv, &size, (const CVec4 *)g_feCameraTarget,
                                          g_feTexture46468C[Raw<signed char>(0x26)], &g_feIconUVs[0].uv0,
                                          &g_feIconUVs[0].uv1, 0);
            Raw<char>(0x27) = 0;
        }
        if (!m_18)
            return;
        if (Raw<float>(0x1c) < 0.0f) {
            if (Raw<short>(0x24) < 0xF90 || Raw<int>(0x20) != 0)
                Raw<float>(0x1c) = 0.4f;
        }
        if (Raw<float>(0x1c) < 0.0f)
            goto place;
        if (Raw<short>(0x24) >= 0xF90 && Raw<int>(0x20) == 0) {
            float t = Raw<float>(0x1c) + dt;
            Raw<float>(0x1c) = t;
            if (Raw<char>(0x28))
                slide = g_fe_57070C * t;
            if (t > 0.4f) {
                Raw<float>(0x1c) = -1.0f;
                Raw<char>(0x28) = 0;
                goto apply;
            }
        } else {
            float t = Raw<float>(0x1c) - dt;
            Raw<float>(0x1c) = t;
            if (t < 0.0f) {
                short id = Raw<short>(0x24);
                FeTitleLayoutText(this, id < 0xF90 ? (const unsigned short *)g_textBank->strings[id]
                                                   : (const unsigned short *)Raw<int>(0x20));
                Raw<short>(0x24) = 0xF90;
                Raw<int>(0x20) = 0;
                Raw<float>(0x1c) = 0.0f;
            }
        }
        k = Raw<float>(0x1c) * g_fe_57070C;
        goto apply;
    case 0:
    case 1:
        goto slideOut;
    default:
        return;
    }
apply:
    if (slide >= 0.0f) {
        float f = g_fe_570808 * slide;
        *(float *)((char *)m_14 + 0x24) = (g_fe_570808 - f) * g_fe_5707F0;
        *(CVec2 *)m_14 = CVec2(g_fe_5707CC + f, g_fe_5707C0);
        CVec4 c = m_14->colour;
        c.w = slide;
        m_14->colour = c;
    }
place:
    if (m_18) {
        float x;
        if (m_14 && !Raw<char>(0x28))
            x = g_fe_570710 - (g_fe_570710 - (m_14->size.x + m_14->pos.x)) * k;
        else
            x = g_fe_570710 - g_fe_570760 * k;
        *(CVec2 *)m_18 = CVec2(x, 0.0f);
    }
    return;
slideOut: {
        float f = g_fe_557A60 * g_fe_5707B0;
        *(CVec2 *)m_10 = CVec2(0.0f, g_fe_5707EC + f);
        if (Raw<signed char>(0x26) == 4)
            *(CVec2 *)m_14 = CVec2(30.0f, g_fe_570798 + f);
    }
}

// FUNCTION: 0x000c97f0
void CB3HeadingComponent::Release()
{
    m_active = false;
    g_feTexDict.Free(m_layer, m_10);
    m_10 = 0;
    if (m_0c) {
        int textLayer = m_layer + 1;
        g_feTexDict.m_layers[textLayer].m_0C = 0;
        FeFreeRootSprite(m_18);
        m_18 = 0;
        g_feTexDict.Free(textLayer, m_0c);
        m_0c = 0;
    }
    if (m_14) {
        g_feTexDict.Free(m_layer + 2, m_14);
        m_14 = 0;
    }
}

// FUNCTION: 0x000c8f10 ?FeTitleSetStyle@@YG_NPAVCB3HeadingComponent@@H@Z (NONMATCHING XMM numbering and store schedule: game keeps zero in XMM4 and extra in XMM5 (ours XMM3/XMM4, SetupFull here is itself NONMATCHING and clobbers fewer XMMs), pushes esi/edi after the field stores, stores the pivot (0,0) pair at [ebp-8] before the (0,y) pair; the case bodies follow the disassembly and the byte-index table/dword table are reproduced; tried: FeTitleEventTextId stand-in as a clobber (spilled extra) vs a leaf, anchor/pivot declaration order)
// Activates the title widget in state `type` and builds the sprites for it: the backdrop always,
// then (types 0-2) an arrow with its sound, (4) the banner icon, (6-9) an icon from the icon table,
// (10-12) the caption of a style, (14) the caption text of the current event.
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int type)
{
    CONV_STACK(w);
    CONV_STACK(type);
    w->m_active = true;
    w->m_0B = false;
    int texture = g_feTexDict.m_textureId;
    w->Raw<unsigned char>(0x26) = (unsigned char)type;
    int layer = w->m_layer;
    w->Raw<short>(0x24) = 0xF90;
    w->Raw<int>(0x20) = 0;
    w->Raw<float>(0x1C) = -1.0f;
    w->Raw<char>(0x27) = 0;
    w->Raw<char>(0x28) = 0;
    w->m_0c = 0;
    w->m_10 = g_feTexDict.Alloc(texture, layer);
    float extra = 0.0f;
    if (g_feScreenPhase != 0)
        extra = g_fe_5707B0;
    CVec2 anchor(0.0f, g_fe_5707EC + extra);
    CVec2 pivot(0.0f, 0.0f);
    FeTitleSetupFullW(w->m_10, &anchor, &pivot);
    switch (type) {
    case 0:
    case 1:
    case 2: {
        w->m_14 = g_feTexDict.Alloc(g_feTexDict.m_textureId, w->m_layer + 2);
        CVec2 size(100.0f, 100.0f);
        CVec2 pv(0.0f, 0.0f);
        CVec2 at(g_fe_570750, g_fe_5707C0);
        ((CFeTitleSprite *)w->m_14)->SetupArrow(&at, &pv, &size, (const CVec4 *)g_feCameraTarget,
                                                g_feTexture46468C[w->Raw<signed char>(0x26)], 0.0f);
        w->Raw<char>(0x27) = 1;
        g_sfx.PlayMedal(w->Raw<signed char>(0x26), false);
        return true;
    }
    case 4: {
        w->m_14 = g_feTexDict.Alloc(g_feTexDict.m_textureId, w->m_layer + 2);
        CVec2 size(320.0f, 80.0f);
        CVec2 at(g_fe_570748, g_fe_570798 + extra);
        CVec2 pv(0.0f, 0.0f);
        ((CFeSprite *)w->m_14)->SetImage(&at, &pv, &size, (const CVec4 *)g_feCameraTarget, (&g_feArrowTexture)[2],
                                         &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, 0);
        return true;
    }
    case 6:
    case 7:
    case 8:
    case 9: {
        int icon = g_feTitleIconIdx[type];
        w->m_14 = g_feTexDict.Alloc(g_feTexDict.m_textureId, w->m_layer + 2);
        CVec2 size(100.0f, 100.0f);
        CVec2 at(g_fe_5707BC, g_fe_5707FC);
        CVec2 pv(0.0f, 0.0f);
        ((CFeSprite *)w->m_14)->SetImage(&at, &pv, &size, (const CVec4 *)g_feCameraTarget,
                                         (&g_feArrowTexture)[icon], &g_feIconUVs[0].uv0,
                                         &g_feIconUVs[0].uv1, 0);
        return true;
    }
    case 10:
        FeTitleApplyStyleW(w, 2);
        return true;
    case 11:
        FeTitleApplyStyleW(w, 0);
        return true;
    case 12:
        FeTitleApplyStyleW(w, 1);
        return true;
    case 14: {
        int id = FeTitleEventTextId();
        if (id != 10) {
            w->m_14 = g_feTexDict.Alloc(g_feTexDict.m_textureId, w->m_layer + 2);
            CVec2 pv(0.0f, 0.0f);
            CVec2 at(30.0f, g_fe_5707A8 + extra);
            SetupTextSprite((CTextSprite *)w->m_14, &at, &pv, 60.0f, g_textBank2->strings[id], 384.0f);
        }
        return true;
    }
    default:
        return true;
    }
}

// FUNCTION: 0x000c9240 (NONMATCHING store order inside the two rect-reset groups (original pos stores first, parent store first; mine puts the xmm1 zero stores last) and the game returns bool (mov al,1; decl is void); tried: int-typed m_18 store, m_18-> per-field stores, forceinline helpers per group, parent-first order, reversed source order, AddChild's pos-before-parent order 37, `pos = CVec2(0,0)` 44; suspect: the scheduler sinks the xorps-zero stores, so the original likely reset the rects through another shape, e.g. a const CVec2/CVec4 copy or a CGt2dFrame reset helper; best score 31)
// Sets the title text: style, then a root node under the front end's root with the text layer.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    FeTitleSetStyle(this, style);
    CGt2dFrame *root = (CGt2dFrame *)g_feTexDict.m_textureId;
    int textLayer = m_layer + 1;
    m_18 = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_18);
    FeSetPos(m_18, g_fe_570710, 0.0f);
    FeSetSize(m_18, g_fe_5707f4, g_fe_570774);
    g_feTexDict.m_layers[textLayer].m_0C = (int)m_18;
    m_0c = g_feTexDict.Alloc((int)root, textLayer);
    FeTitleLayoutText(this, text);
    return true;
}

// FUNCTION: 0x000c9370
// Lays the title text out right-aligned in the room left of the arrow, shrinking it to fit.
void __stdcall FeTitleLayoutText(CB3HeadingComponent *w, const unsigned short *text)
{
    CONV_STACK(text);
    float scale = 42.0f;
    float width = HudFontTextWidth(g_font, text);
    float right = g_fe_57072C;
    float room = right;
    if (w->Raw<signed char>(0x26) < 3) {
        room = right - g_fe_570744;
    } else if (w->m_14) {
        room = right - (w->m_14->size.x + w->m_14->pos.x) - g_fe_570754;
    } else {
        room = right - (g_fe_570710 - g_fe_570760);
    }
    if (width * 42.0f > room)
        scale = room / width;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(right, g_fe_570758);
    ((CFeSprite *)w->m_0c)->SetText(&pos, &g_feTextColour, &g_feTextColour2, scale, 1.0f, 0x12, FLT_MAX,
                                    &pivot, text);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_57087C;
float g_fe_57087C;                                       // 0x0057087c
extern float g_fe_570848;
float g_fe_570848;                                       // 0x00570848
extern float g_fe_570868;
float g_fe_570868;                                       // 0x00570868
// ==== end datadefs ====
