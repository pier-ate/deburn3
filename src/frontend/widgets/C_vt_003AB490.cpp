// Widget CB3HeadingComponent (g_widgetMgr+0xA98), the title text (config/tu_split.csv tu 298,
// 0xC7C60-0xC9870, .CRT$XCU segment 283: headers H1 H2 H3 H5 H4 H6 H7). Release and SetText so far.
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
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"

const float krArrowPixelInset  = 2.0f;
const float krTitleSlant       = 0.2f;
const float krTitleShadowAlpha = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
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
#include "app/racetask.h"            // g_feFade.m_screen
#include <float.h>
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 297 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krBannerHeight      = 128.0f;
const float krHeadingTextSize   = 42.0f;
const float krBandOffsetY       = 25.0f;
const float krBandHeight        = 46.0f;
const float krTitlePanelWidth   = 176.0f;
const float krUnderlineWidth    = 320.0f;
const float krUnderlineHeight   = 80.0f;
const float krScreenLeft        = 0.0f;
const float krTitleTextSize     = 60.0f;
const float krTitleTextMaxWidth = 384.0f;
const float krBandLeftEnd       = 161.0f;
const float krBandRightEnd      = 76.0f;
const float krArrowSize         = 100.0f;
const float krHiddenAlpha       = 0.0f;
const float krTitleTextGap      = 160.0f;
const float krArrowGap          = 100.0f;
const float krRowIconWidth      = 44.0f;

extern const float krTitleBandTotalWidth = krMenuTotalWidth;            // 0x00570730 640
extern const float krBandBoxHeight = krBannerHeight;                    // 0x00570704 128
extern const float krPanelTextRightA = krMenuPageRightEdge - krHeadingTextSize * 0.3f; // 0x0057072C 597.4
extern const float krHeadingTextInsetY = krBandHeight + krArrowPixelInset; // 0x00570758 48
extern const float krBarTitleOutY = -krTitlePanelWidth;                 // 0x005707EC -176
extern const float krBarTitleSlidePixels = krTitlePanelWidth;           // 0x005707B0 176
const float krTitleTop = krScreenLeft;                                  // 0x00570748 0
const float krOutNameTopY = krHeadingTextInsetY + krBarTitleOutY - krTitleTextSize * 0.4f; // 0x00570798 -152
const CVec2 kTitlePanelSize(136.0f, 176.0f);                            // 0x00407240
const CVec4F kTitlePanelColour(1.0f, 1.0f, 1.0f, 0.5f);                 // 0x00407250
const float krHiddenArrowTop = krHeadingTextInsetY + krBarTitleOutY - krTitleTextSize * 0.5f; // 0x005707A8 -158
const float krTitleBackExtent = krMenuTotalWidth;                       // 0x005707F4 640
const float krPageSizeY = krLayoutSizeY;                                // 0x00570774 480
const float krPanelX = krMenuPageRightEdge;                             // 0x00570710 610
extern const float krNameInnerFarX = krPanelX - krTitleTextGap;         // 0x00570760 450
const float krArrowRollFactorInPixels = 360.0f / (krArrowSize * krPi);  // 0x005707F0 1.14592 degrees the arrow rolls per pixel it slides
const float krArrowX = krMenuPageRightEdge - krArrowGap;                // 0x005707CC 510
const float krLeftArrowX = krTitleTextSize * 0.5f;                      // 0x005707A4 30
const float krArrowSlideDistanceB = krLeftArrowX - krArrowX;            // 0x00570808 -480
extern const float krArrowsRowY = krRowIconWidth * 0.5f;                // 0x005707C0 22
const float krSecondArrowOriginYA = krRowIconWidth * 0.5f;              // 0x005707FC 22
const float krHeadingSmallArrowSpanX = krTitleTextSize * 0.5f;          // 0x005707BC 30
extern const float krPanelHeight = krTitlePanelWidth;                   // 0x00570744 176
extern const float krTextHeadingIndent = krTitleTextSize * krTitleSlant; // 0x00570754 12

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants297(float r) { return r * krTitleShadowAlpha + r * krBandOffsetY + r * krBandLeftEnd + r * krBandRightEnd + r * krHiddenAlpha; }

float g_fe_570704 = 128.0f;             // 0x00570704 (initialiser 0x2A77B0)   // q6x: until fetitle.h read krBandBoxHeight
float g_fe_57072C = 597.400024f;        // 0x0057072C (initialiser 0x2A77D0)   // q6x: until fetitle.h read krPanelTextRightA
float g_fe_570730 = 640.0f;             // 0x00570730 (initialiser 0x2A7790)   // q6x: until fetitle.h read krTitleBandTotalWidth
float g_fe_570744 = 176.0f;             // 0x00570744 (initialiser 0x2A7A20)   // q6x: until fetitle.h read krPanelHeight
float g_fe_570750 = 640.0f;             // 0x00570750 (initialiser 0x2A73F0)   // q6x: until fetitle.h read their inlined copy of the code that reads this file's krMenuTotalWidth
float g_fe_570754 = 12.0f;              // 0x00570754 (initialiser 0x2A7A40)   // q6x: until fetitle.h read krTextHeadingIndent
float g_fe_570758 = 48.0f;              // 0x00570758 (initialiser 0x2A77F0)   // q6x: until fetitle.h read krHeadingTextInsetY
float g_fe_570760 = 450.0f;             // 0x00570760 (initialiser 0x2A7920)   // q6x: until fetitle.h read krNameInnerFarX
float g_fe_5707C0 = 22.0f;              // 0x005707C0 (initialiser 0x2A79C0)   // q6x: until fetitle.h read krArrowsRowY

// 0xC8F10 FeTitleSetStyle: declared in frontend/widgetmgr.h (an 8-aligned frame).
extern signed char g_feTitleIconIdx[];  // 0x003EBC52 (icon index per title type)
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330 (the text bank after g_textBank)
// 0xC8710: the text id of the current event's caption (10 = none); no arguments.
int FeTitleEventTextId();
struct CTextSprite;
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *text, float maxWidth);   // 0xF8590 (frontend/textsprite.h)
// 0xC9370 (this=ESI, text on the stack, ret 4; an 8-aligned frame): lays the text out.
void __stdcall FeTitleLayoutText(CB3HeadingComponent *w, const unsigned short *text);

extern const float g_k3A7964;  // 0x003A7964
// 0xC8CD0 (style=EAX, this on the stack, ret 4; an 8-aligned frame): applies the title style.
void __stdcall FeTitleApplyStyle(CB3HeadingComponent *w, int style);
// esc44 wrapper (esc72): Func_C8A60 and FeTitleSetStyle hold CVec2 objects; their direct calls into
// FeTitleApplyStyle -> WStrFormat took EBX (WStrFormat's arg4) away in the whole program.
static __forceinline void FeTitleApplyStyleW(CB3HeadingComponent *w, int style)
{
    FeTitleApplyStyle(w, style);
}
// AddChild with the parent stored first, then the rect (SetText's first node).
static __forceinline CGt2dFrame *FeAddChildParentFirst(CGt2dFrame *parent)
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
// esc44 wrapper: FeTitleSetStyle's CVec2 locals would move SetupTextSprite's spr/pos/pivot (ESI/EBX/EDI) to the stack.
static __forceinline void FeTitleSetupTextW(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                                            const unsigned short *text, float maxWidth)
{
    SetupTextSprite(spr, pos, pivot, h, text, maxWidth);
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

extern const float g_k3A1248;  // 0x003A1248
// The strip's origin is an expression temporary in the game (w50i: by-reference parameter, then the address).
static __forceinline void ArrowStrip(const CVec4 *colour, const CVec2 &origin, const CVec2 *pts, int count,
                                     const CVec2 *uvs)
{
    Draw2DTexturedStrip(colour, &origin, pts, count, uvs);
}
// The arrow's rotation (degrees already scaled to radians), no translation.
static __forceinline CMatrix2D ArrowRotation(float angle)
{
    float s = Sin(angle);
    float co = Cos(angle);
    CMatrix2D r;
    r.y.x = s;
    r.y.y = co;
    r.x.x = co;
    r.x.y = 0.0f - s;
    r.t.x = 0.0f;
    r.t.y = 0.0f;
    return r;
}

// FUNCTION: 0x000c7cf0
// h7w 113 -> MATCH: the rotation comes from a helper returning a CMatrix2D by value, its y row set field by field before
// x and t (that is the temporary at [ebp-0x28] the game copies into m), and the two negated half sizes are locals.
// History: (w50i 114 -> 113: the strip origin as an expression temporary (ArrowStrip, const CVec2 &); frame 0x4C vs 0x40, the ctor temporaries still not shared; w27b 114 unchanged (read only, twin of 0xF9410): game temporaries: ctor CVec2 temps at [ebp-0x28..-0x14] in order (co,-s), (s,co), (0,0), copied into m = [ebp-0x40..-0x28], then m.t written over the zero copy; ours gives the (0,0) temp its own slot [0x40]/[0x3c] and keeps a cos copy in EBX. esc545 151 -> 114:TransformPoints 0x48090 made an `extern inline` COMDAT in
// render_024.cpp, so the zero is no longer kept in XMM4 across it (game: xorps xmm0 again at 0xC7ED7); left: frame
// 0x54+EBX vs 0x40 (ours keeps a cos copy in EBX and gives the CVec2 ctor temps their own slots; the game builds the
// temporary matrix at [ebp-0x28] in place); tried esc545: six-float ctor (115), direct init m(..) (118), three-CVec2
// ctor (115), m declared first (114), m.t.x/y written separately (135). Earlier: same maths and calls as DrawFeIconSprite 0xF9410; ours hoists the zero into XMM4 (game re-xors xmm0), frame 0x38 vs 0x40 (game keeps the half temp and an extra cos slot), uv stores scheduled after the corner/matrix stores; tried: texture read late, m.t zero-then-fields, half assignment forms, no named neg, uvs as CVec2 stores)
// Draw callback of the arrow sprite: the textured quad (ctx = the sprite's invSize slot: texture, angle in
// degrees), rotated about its centre.
void FeArrowDraw(CFeSpriteDef *spr, void *ctx)
{
    CVec2 half;
    half = spr->size * 0.5f;
    CMatrix2D m;
    m = ArrowRotation(((float *) ctx)[1] * g_k3A1248);
    m.t = CVec2(spr->pos.x + half.x, spr->pos.y + half.y);
    float nx = 0.0f - half.x;
    float ny = 0.0f - half.y;
    g_2dCorners[0].x = 0.0f - half.x;
    g_2dCorners[0].y = half.y;
    g_2dCorners[1] = CVec2(nx, 0.0f - half.y);
    g_2dCorners[2] = half;
    g_2dCorners[3] = CVec2(0.0f - g_2dCorners[0].x, ny);
    g_2dCorners[4].x = 0.0f;
    g_2dCorners[4].y = 1.0f;
    g_2dCorners[5].x = 0.0f;
    g_2dCorners[5].y = 0.0f;
    g_2dCorners[6].x = 1.0f;
    g_2dCorners[6].y = 1.0f;
    g_2dCorners[7].x = 1.0f;
    g_2dCorners[7].y = 0.0f;
    TransformPoints(g_2dCorners, g_2dCorners, m, 4);
    Set2DTexture(((CTexture **) ctx)[0]);
    ArrowStrip(&spr->colour, CVec2(0.0f, 0.0f), g_2dCorners, 4, &g_2dCorners[4]);
}

// FUNCTION: 0x000c7f10
// (this=EAX, pivot=ECX, anchor=EDX, caller-pop via the esc44 FeTitleSetupFullW wrapper in FeTitleSetStyle, R11;
// matched in the ddc project.)
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    CVec2 size(krTitleBandTotalWidth, krBandBoxHeight);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    pos = *anchor - *pivot * size;
    this->size = size;
    colour = g_feFade.m_white;
    draw = FeTitleBackDraw;
}

void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // 0x1C7C90 (game order, esc100)
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);   // 0x1C7EC0
#include "core/vec4init.h"
#include "core/vec2init.h"

// The dark banner strip and the two lines along its top and bottom edges.
static __forceinline void DrawTitleBanner(CFeSpriteDef *spr, const CVec2 &s, const CVec4 &tint)
{
    CVec2 half = CVec2(0.0f, 1.0f) * s;
    CVec2 off;
    off = s * CVec2(0.0f, 25.0f);
    CVec2 ext;
    ext = CVec2(krMenuTotalWidth, 46.0f) * s;
    CVec2 origin(0.0f, 0.0f);
    CVec2 *band = &g_2dCorners[22];
    band[0] = off + spr->pos;
    band[3] = ext + band[0];
    band[1].x = band[3].x;
    band[1].y = band[0].y;
    band[2].y = band[3].y;
    float x0 = band[0].x;
    band[0].x = s.x * 161.0f + x0;      // krBandLeftEnd, krBandRightEnd: by name they change the instruction order
    band[2].x = s.x * 76.0f + x0;
    Draw2DStrip(&tint, &origin, band, 4);

    CVec2 *q = &g_2dCorners[12];        // the two lines
    CVec4 *cols = (CVec4 *)g_2dCorners;
    q[0] = band[0] - half;
    q[1] = band[0] + half;
    q[4] = band[1] - half;
    q[5] = band[1] + half;
    float mx = spr->size.x * 0.5f;
    q[2].Set(mx, q[0].y);
    q[3].Set(mx, q[1].y);
    CVec4 ends = g_feFade.m_panelB * spr->colour;
    cols[0] = ends;
    cols[1] = ends;
    cols[4] = ends;
    cols[5] = ends;
    CVec4 mid = g_feFade.m_panelA * spr->colour;
    cols[2] = mid;
    cols[3] = mid;
    DrawFeColouredQuad(&origin, q, 6, cols);
    q[0] = band[2] - half;
    q[1] = band[2] + half;
    q[4] = band[3] - half;
    q[5] = band[3] + half;
    mx = spr->size.x * 0.5f;
    q[2].Set(mx, q[0].y);
    q[3].Set(mx, q[1].y);
    DrawFeColouredQuad(&origin, q, 6, cols);
}

// The blue arc texture: a 4-point strip and its mirrored 3-point continuation (uvs in g_2dCorners[18..21]).
static __forceinline void DrawTitleArc(CFeSpriteDef *spr, const CVec2 &s)
{
    CVec2 *q = &g_2dCorners[12];
    g_2dCorners[18].x = 1.0f;
    g_2dCorners[18].y = 0.0f;
    g_2dCorners[19].x = 0.0f;
    g_2dCorners[19].y = 0.0f;
    g_2dCorners[20].x = 1.0f;
    g_2dCorners[20].y = 0.5f;
    g_2dCorners[21].x = 0.0f;
    g_2dCorners[21].y = 1.0f;
    for (int i = 0; i < 4; i++)         // i3w: a loop over the uvs just set, which VC unrolls (113 -> 15)
        q[i] = kTitlePanelSize * g_2dCorners[18 + i] * s;
    Set2DTexture(g_feTitleArcTexture);
    Draw2DTexturedStrip(&spr->colour, &spr->pos, q, 4, &g_2dCorners[18]);
    g_2dCorners[18].x = 1.0f;
    g_2dCorners[18].y = 1.0f;
    g_2dCorners[19].x = 0.0f;
    g_2dCorners[19].y = 1.0f;
    g_2dCorners[20].x = 1.0f;
    g_2dCorners[20].y = 0.5f;
    q[1].Set(s.x * kTitlePanelSize.x + q[0].x, q[0].y);
    Draw2DTexturedStrip(&spr->colour, &spr->pos, q, 3, &g_2dCorners[18]);
}

// FUNCTION: 0x000c7ff0 ?FeTitleBackDraw@@ (MATCH i3w 113 -> 0: the arc's four points as a loop over the uvs just
// stored (113 -> 15, every stack slot), q[1] of the second strip and the line centres through CVec2::Set (15 -> 0); i1w: the
// banner with its two lines and the arc as inline helpers; h11w: the tint in two steps, off / ext assigned;
// spr/ctx cdecl, EBP frame with `and esp, -16`)
// The title backdrop: the dark banner strip at the top, two horizontal lines (1 px half-thickness, fading from the
// panel colour B at the ends to A at the screen centre) along its top and bottom edges, then the blue arc texture
// drawn as a 4-point strip and its mirrored 3-point continuation. All in the 2D scratch g_2dCorners
// (colours at +0, line corners at [12], uvs at [18], banner at [22]).
void FeTitleBackDraw(CFeSpriteDef *spr, void *ctx)
{
    CVec4 tint = spr->colour * kTitlePanelColour;
    tint = g_feFade.m_black * tint;
    CVec2 s = spr->size * *(const CVec2 *)ctx;
    DrawTitleBanner(spr, s, tint);
    DrawTitleArc(spr, s);
}

#define g_feScr_559680 IN_OBJECT(g_screenMgr, 0x2f0, char (*)[])  // 0x00559680
#define g_feScr_55A2A4 IN_OBJECT(g_screenMgr, 0xf14, char (*)[])  // 0x0055A2A4
#define g_feScr_55A388 IN_OBJECT(g_screenMgr, 0xff8, char (*)[])  // 0x0055A388
#define g_feScr_55C624 IN_OBJECT(g_screenMgr, 0x3294, char (*)[])  // 0x0055C624
#define g_feScr_55A394 IN_OBJECT(g_screenMgr, 0x1004, char (*)[])  // 0x0055A394
#define g_feScr_55A3C0 IN_OBJECT(g_screenMgr, 0x1030, char (*)[])  // 0x0055A3C0
#define g_feScr_55A3F8 IN_OBJECT(g_screenMgr, 0x1068, char (*)[])  // 0x0055A3F8
#define g_feScr_55A408 IN_OBJECT(g_screenMgr, 0x1078, char (*)[])  // 0x0055A408
#define g_feScr_55A420 IN_OBJECT(g_screenMgr, 0x1090, char (*)[])  // 0x0055A420
#define g_feScr_55A430 IN_OBJECT(g_screenMgr, 0x10a0, char (*)[])  // 0x0055A430
#define g_feScr_55AB60 IN_OBJECT(g_screenMgr, 0x17d0, char (*)[])  // 0x0055AB60
#define g_feScr_55AB68 IN_OBJECT(g_screenMgr, 0x17d8, char (*)[])  // 0x0055AB68
#define g_feScr_55AB74 IN_OBJECT(g_screenMgr, 0x17e4, char (*)[])  // 0x0055AB74
#define g_feScr_55AB9C IN_OBJECT(g_screenMgr, 0x180c, char (*)[])  // 0x0055AB9C
#define g_feScr_55ABA0 IN_OBJECT(g_screenMgr, 0x1810, char (*)[])  // 0x0055ABA0
#define g_feScr_55ABC4 IN_OBJECT(g_screenMgr, 0x1834, char (*)[])  // 0x0055ABC4
#define g_feScr_55ABEC IN_OBJECT(g_screenMgr, 0x185c, char (*)[])  // 0x0055ABEC
#define g_feScr_55AC44 IN_OBJECT(g_screenMgr, 0x18b4, char (*)[])  // 0x0055AC44
#define g_feScr_55AC80 IN_OBJECT(g_screenMgr, 0x18f0, char (*)[])  // 0x0055AC80
#define g_feScr_55B650 IN_OBJECT(g_screenMgr, 0x22c0, char (*)[])  // 0x0055B650
#define g_feScr_55B6B0 IN_OBJECT(g_screenMgr, 0x2320, char (*)[])  // 0x0055B6B0
#define g_feScr_55B6B4 IN_OBJECT(g_screenMgr, 0x2324, char (*)[])  // 0x0055B6B4
#define g_feScr_55CBA0 IN_OBJECT(g_screenMgr, 0x3810, char (*)[])  // 0x0055CBA0
#define g_feScr_55DF50 IN_OBJECT(g_screenMgr, 0x4bc0, char (*)[])  // 0x0055DF50
#define g_feScr_55DF8C IN_OBJECT(g_screenMgr, 0x4bfc, char (*)[])  // 0x0055DF8C
#define g_feScr_55E07C IN_OBJECT(g_screenMgr, 0x4cec, char (*)[])  // 0x0055E07C
#define g_feScr_55E0B0 IN_OBJECT(g_screenMgr, 0x4d20, char (*)[])  // 0x0055E0B0
#define g_feScr_55FBD0 IN_OBJECT(g_screenMgr, 0x6840, char (*)[])  // 0x0055FBD0
#define g_feScr_55FBDC IN_OBJECT(g_screenMgr, 0x684c, char (*)[])  // 0x0055FBDC
#define g_feScr_55FF70 IN_OBJECT(g_screenMgr, 0x6be0, char (*)[])  // 0x0055FF70
#define g_feScr_55FFCC IN_OBJECT(g_screenMgr, 0x6c3c, char (*)[])  // 0x0055FFCC
#define g_feScr_55FFEC IN_OBJECT(g_screenMgr, 0x6c5c, char (*)[])  // 0x0055FFEC
#define g_feScr_56014C IN_OBJECT(g_screenMgr, 0x6dbc, char (*)[])  // 0x0056014C
#define g_feScr_560184 IN_OBJECT(g_screenMgr, 0x6df4, char (*)[])  // 0x00560184
#define g_feScr_5601B0 IN_OBJECT(g_screenMgr, 0x6e20, char (*)[])  // 0x005601B0
#define g_feScr_5601D0 IN_OBJECT(g_screenMgr, 0x6e40, char (*)[])  // 0x005601D0
#define g_feScr_561100 IN_OBJECT(g_screenMgr, 0x7d70, char (*)[])  // 0x00561100
#define g_feScr_562890 IN_OBJECT(g_screenMgr, 0x9500, char (*)[])  // 0x00562890
#define g_feScr_5628A8 IN_OBJECT(g_screenMgr, 0x9518, char (*)[])  // 0x005628A8
#define g_feScr_5628E0 IN_OBJECT(g_screenMgr, 0x9550, char (*)[])  // 0x005628E0
#define g_feScr_564230 IN_OBJECT(g_screenMgr, 0xaea0, char (*)[])  // 0x00564230
#define g_feScr_564284 IN_OBJECT(g_screenMgr, 0xaef4, char (*)[])  // 0x00564284
#define g_feScr_564438 IN_OBJECT(g_screenMgr, 0xb0a8, char (*)[])  // 0x00564438
#define g_feScr_564490 IN_OBJECT(g_screenMgr, 0xb100, char (*)[])  // 0x00564490
#define g_feScr_564900 IN_OBJECT(g_screenMgr, 0xb570, char (*)[])  // 0x00564900
#define g_feScr_565008 IN_OBJECT(g_screenMgr, 0xbc78, char (*)[])  // 0x00565008
#define g_feScr_56500C IN_OBJECT(g_screenMgr, 0xbc7c, char (*)[])  // 0x0056500C
#define g_feScr_565010 IN_OBJECT(g_screenMgr, 0xbc80, char (*)[])  // 0x00565010
#define g_feScr_565060 IN_OBJECT(g_screenMgr, 0xbcd0, char (*)[])  // 0x00565060
#define g_feScr_565130 IN_OBJECT(g_screenMgr, 0xbda0, char (*)[])  // 0x00565130
#define g_feScr_565D50 IN_OBJECT(g_screenMgr, 0xc9c0, char (*)[])  // 0x00565D50
#define g_feScr_5663B0 IN_OBJECT(g_screenMgr, 0xd020, char (*)[])  // 0x005663B0
#define g_feScr_55B6D0 IN_OBJECT(g_screenMgr, 0x2340, char (*)[])  // 0x0055B6D0
#define g_feScr_5595A4 IN_OBJECT(g_screenMgr, 0x214, char (*)[])  // 0x005595A4
#define g_feScr_559648 IN_OBJECT(g_screenMgr, 0x2b8, char (*)[])  // 0x00559648
#define g_feScr_55C694 IN_OBJECT(g_screenMgr, 0x3304, char (*)[])  // 0x0055C694
#define g_feScr_55A070 IN_OBJECT(g_screenMgr, 0xce0, char (*)[])  // 0x0055A070
#define g_feScr_55BD98 IN_OBJECT(g_screenMgr, 0x2a08, char (*)[])  // 0x0055BD98
#define g_feScr_55C460 IN_OBJECT(g_screenMgr, 0x30d0, char (*)[])  // 0x0055C460
#define g_feScr_55C524 IN_OBJECT(g_screenMgr, 0x3194, char (*)[])  // 0x0055C524
#define g_feScr_559ED0 IN_OBJECT(g_screenMgr, 0xb40, char (*)[])  // 0x00559ED0
#define g_feScr_5595A4 IN_OBJECT(g_screenMgr, 0x214, char (*)[])  // 0x005595A4
// Text id of the current screen's caption (10 = none), picked by which front-end screen is active.
// The screens are the global screen objects (addresses only).
// FUNCTION: 0x000c8710
// Picks the text id of the title/event header for the current front-end screen: grouped by screen
// (3, 0, 4, 2), with the race-setup screens choosing by game mode and sub-mode. Defaults to 10.
int FeTitleEventTextId()
{
    void *screen = g_feFade.m_screen;
    int textId = 10;
    if (
        screen == g_feScr_559680 ||
        screen == g_feScr_55A2A4 ||
        screen == g_feScr_55A388 ||
        screen == g_feScr_55C624 ||
        screen == g_feScr_55A394 ||
        screen == g_feScr_55A3C0 ||
        screen == g_feScr_55A3F8 ||
        screen == g_feScr_55A408 ||
        screen == g_feScr_55A420 ||
        screen == g_feScr_55A430 ||
        screen == g_feScr_55AB60 ||
        screen == g_feScr_55AB68 ||
        screen == g_feScr_55AB74 ||
        screen == g_feScr_55AB9C ||
        screen == g_feScr_55ABA0 ||
        screen == g_feScr_55ABC4 ||
        screen == g_feScr_55ABEC ||
        screen == g_feScr_55AC44 ||
        screen == g_feScr_55AC80 ||
        screen == g_feScr_55B650 ||
        screen == g_feScr_55B6B0 ||
        screen == g_feScr_55B6B4)
        textId = 3;
    else if (
        screen == g_feScr_55CBA0 ||
        screen == g_feScr_55DF50 ||
        screen == g_feScr_55DF8C ||
        screen == g_feScr_55E07C ||
        screen == g_feScr_55E0B0 ||
        screen == g_feScr_55FBD0 ||
        screen == g_feScr_55FBDC ||
        screen == g_feScr_55FF70 ||
        screen == g_feScr_55FFCC ||
        screen == g_feScr_55FFEC ||
        screen == g_feScr_56014C ||
        screen == g_feScr_560184 ||
        screen == g_feScr_5601B0 ||
        screen == g_feScr_5601D0 ||
        screen == g_feScr_561100 ||
        screen == g_feScr_562890 ||
        screen == g_feScr_5628A8 ||
        screen == g_feScr_5628E0 ||
        screen == g_feScr_564230 ||
        screen == g_feScr_564284 ||
        screen == g_feScr_564438 ||
        screen == g_feScr_564490 ||
        screen == g_feScr_564900 ||
        screen == g_feScr_565008 ||
        screen == g_feScr_56500C ||
        screen == g_feScr_565010 ||
        screen == g_feScr_565060 ||
        screen == g_feScr_565130 ||
        screen == g_feScr_565D50 ||
        screen == g_feScr_5663B0)
        textId = 0;
    else if (
        screen == g_feScr_55B6D0 ||
        screen == g_feScr_5595A4 ||
        screen == g_feScr_559648 ||
        screen == g_feScr_55C694) {
        switch (g_gameMode) {
        case 0: textId = 2; break;
        case 1:
            if (screen == g_feScr_5595A4)
                textId = 8;
            else
                switch (g_gameSubMode) {
                case 0: textId = 5; break;
                case 1: textId = 9; break;
                case 2: textId = 6; break;
                case 3: textId = 1; break;
                }
            break;
        case 2: textId = 4; break;
        case 3: textId = 0; break;
        case 4: textId = 8; break;
        }
    } else if (screen == g_feScr_55A070)
        textId = 2;
    else if (
        screen == g_feScr_55BD98 ||
        screen == g_feScr_55C460 ||
        screen == g_feScr_55C524 ||
        screen == g_feScr_559ED0)
        textId = 4;
    return textId;
}

// FUNCTION: 0x000c8a60
// Applies the title style for state 10-12 (only while the widget sits in state 13) and, if the
// backdrop sprite now runs past the arrow, shrinks it proportionally to fit the available width.
void Func_C8A60(int newState, CB3HeadingComponent *heading)
{
    if (!heading->m_active) {
        return;
    } else if (!heading->m_active || heading->Raw < signed char > (0x26) != 13)
        return;
    int style;
    switch (newState) {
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
    FeTitleApplyStyleW(heading, style);
    CFeSpriteDef *backdrop = heading->m_0c;
    heading->Raw < signed char > (0x26) = newState;
    if (backdrop) {
        CVec2 size = backdrop->size;
        float maxWidth = krPanelTextRightA - (heading->m_14->size.x + heading->m_14->pos.x) - krTextHeadingIndent;
        if (size.x > maxWidth) {
            CFeSpriteDef *tmp0 = backdrop;
            CVec2 half, mid, scaled, newSize, newHalf;
            half = CVec2(size.x, size.y * 0.5f);
            CFeSpriteDef *tmp2 = tmp0;
            mid = tmp2->pos + half;
            scaled = size * maxWidth;
            backdrop->size = newSize = scaled * (1.0f / size.x);
            newHalf = CVec2(newSize.x, newSize.y * 0.5f);
            heading->m_0c->pos = mid - newHalf;
        }
    }
}

// esc683: the medal cue through an inline candidate. SetArrow / FeTitleSetStyle are reached from realigned
// frames in other objects (C_vt_003AC06C Show 0x86F70 -> SetText 0xC9240); their direct PlayMedal calls took
// FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 3: no aligned function in this
// object). esc568's rule, below the holder.
static __forceinline void HeadingMedalCue(int medal)
{
    g_sfx.PlayMedal(medal, false);
}

// FUNCTION: 0x000c8bf0
// Shows the arrow `dir` (0-2) once the title has reached state 3 and records the new state.
void CB3HeadingComponent::SetArrow(int dir, int value)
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
            m_14 = g_feFade.m_texDict.Alloc(g_feFade.m_texDict.m_textureId, m_layer + 2);
            CVec2 size(krArrowSize, krArrowSize);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(krMenuTotalWidth, krArrowsRowY);
            ((CFeTitleSprite *)m_14)->SetupArrow(&anchor, &pivot, &size, &g_feFade.m_white,
                                                 g_feTexture46468C[dir], 0.0f);
            HeadingMedalCue(dir);
        }
    store:
        Raw<signed char>(0x26) = (signed char)dir;
        Raw<short>(0x24) = (short)value;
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
    CVec2 *sz = &n->size;               // esc612: keeps the pos zeros ahead of the size stores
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

// FUNCTION: 0x000c8cd0
// Builds the title text for `style` (0 / 1: the local / second player's name, else the stored title text),
// formats it into the front-end text heap and lays it out in a new prompt sprite at the left of the screen.
void __stdcall FeTitleApplyStyle(CB3HeadingComponent *w, int style)
{
    // matching: pin a copy of w, not w itself (CONV_STACK(w) scores 8: the `lea eax,&pivot` lands after the
    // pivot.y store instead of between the two pivot stores)
    CB3HeadingComponent *wPin = w;
    CONV_STACK(wPin);
    UTF16 *heapText = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    UTF16 buf[0x40];
    struct { UTF16 empty[0x1E]; const UTF16 *name; } s;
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
    } else if (style < 2) {
        const UTF16 *fmt = g_textBank->strings[752];
        s.empty[0] = 0;
        s.name = (const UTF16 *)((char *)&g_raceState.racerPool[style] + 0x1984);
        WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
    } else {
        const UTF16 *src = g_textBank->strings[2569];
        UTF16 *dst = buf;
        *dst = *src;
        while (*src) {
            src++;
            dst++;
            *dst = *src;
        }
    }
    FormatTitleText(heapText, buf, 0x40, true);
    int tex = g_feFade.m_texDict.m_textureId;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, w->m_layer + 2);
    CVec2 pivot;
    pivot.x = 0.0f;
    pivot.y = 0.5f;
    w->m_14 = spr;
    ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, &CVec2(30.0f, krHeadingTextInsetY), &pivot, &g_feFade.m_white, 1, 1, 0, 44.0f, heapText, 0, FLT_MAX);
}


// Per-frame update of the title widget: slides the title text / arrow sprite in and out by the screen
// phase and fades the caption text over (dt = the frame time, passed as the 4-byte argument).
extern const float g_k3A2928;  // 0x003A2928

// Steps the timer and hands the flag back: the game reads the flag byte before the step (m12w; as a parameter of an
// inlined helper it is read first without a local of Slot0's own, which turned the operands of the slide-out sums).
static __forceinline char StepTitleTimer(char flag, float &timer, float dt)
{
    timer += dt;
    return flag;
}

// FUNCTION: 0x000c9460 ?Slot0@CB3HeadingComponent@@UAEXH@Z (MATCH in the harness since m12w, 19 -> 0: StepTitleTimer, and the slide-out product's first factor read through volatile (4 -> 0, the factor order). Older: m9w 19 unchanged, 23 forms: the timer's step written in both arms of the +0x28 test puts the byte test in the game's place (34, only a `movaps xmm1,xmm0` missing). 19, h18w 34 -> 19: the timer stepped through a reference and tested through it, the slide product read from the member; left: the +0x28 byte is loaded and tested after the step (the game: before it), ~690 forms. h10w 63 -> 34: the UV pair through one named pointer (63 -> 38), the timer step written on the member, and `k = g * timer`. Left: the game copies the new time (`movaps xmm1,xmm0`) before adding dt, so its XMM0/XMM1 are swapped in that arm; nine forms of the step and a re-read of v, none better. Before h10w, h6w: 15 more forms, none better (members instead of the t / v locals 74-76, other orders of case 2 156-260, CONV_EXPOSE(slide) 110-133). f10d: the XMM numbering follows two things: (a) the game multiplies with g_fe_57070C as the MEMORY operand (movaps xmm0,xmm1; mulss xmm0,[g] and movss xmm2,[this+0x1c]; mulss xmm2,[g]) where ours loads the global first and multiplies by the other operand, for either source order, `x = t; x *= g` (63) and a symbol+offset spelling (130); (b) in case 2 the game loads g_fe_557A60 straight into k's register and stores slide from it, ours loads XMM0 and copies; `k = g; if (..) slide = k / = g` moves the whole layout (223 / 227). Older:block layout and logic match the game (cases 2-5 first, slide-out block last, shared colour store), but XMM numbering differs: game keeps k=XMM2, zero=XMM3, 0.4=XMM4, -1=XMM5 and re-reads g_fe_57070C from memory, ours hoists g_fe_57070C into XMM2 (k lands in XMM3, zero XMM4, -1 XMM6); tried: goto-structured switch with 0/1 first and last (last gives the game layout), literal 0.0f vs a zero local, k/slide declaration order, operand order of the g_fe_57070C product)
void CB3HeadingComponent::Slot0(int arg)
{
    float k = 1.0f;
    float slide = -1.0f;
    float dt = *(float *) & arg;
    switch (g_feFade.m_phase) {
    case 2 :
        if (Raw < signed char > (0x26) < 3) {
            slide = g_feFade.m_progress;
        }
        k = g_feFade.m_progress;
        goto apply;
    case 3 :
    case 4 :
        k = g_feFade.m_progress;
        if (Raw < signed char > (0x26) < 3) {
            CVec4 c = m_14->colour;
            c.w = k;
            m_14->colour = c;
        }
        goto place;
    case 5 :
        if (Raw < char > (0x27)) {
            CVec2 size(krArrowSize, krArrowSize);
            CVec2 pv(0.0f, 0.0f);
            CVec2 at(krLeftArrowX, krArrowsRowY);
            const CFeUVRect *uv = &g_feIconUVs[0];
            CTexture *tex = g_feTexture46468C[Raw < signed char > (0x26)];
            ((CFeSprite *) m_14)->SetImage(&at, &pv, &size, &g_feFade.m_white, tex, &uv->uv0, &uv->uv1, 0);
            Raw < char > (0x27) = 0;
        }
        if (!m_18) {
            return;
        }
        if (Raw < float > (0x1c) < 0.0f) {
            if (Raw < short > (0x24) < 0xF90 || Raw < int > (0x20) != 0) {
                Raw < float > (0x1c) = 0.4f;
            }
        }
        {
            float v = Raw < float > (0x1c);
            if (!(v >= 0.0f)) {
                goto place;
            }
            if (Raw < short > (0x24) >= 0xF90 && Raw < int > (0x20) == 0) {
                float &timer = Raw < float > (0x1c);    // h18w: stepped through a reference (34 -> 19)
                if (StepTitleTimer(Raw < char > (0x28), timer, dt)) {
                    slide = Raw < float > (0x1c) * krInvFontScaleX;
                }
                if (timer > 0.4f) {
                    Raw < float > (0x1c) = -1.0f;
                    Raw < char > (0x28) = 0;
                    goto apply;
                }
            } else {
                float t = Raw < float > (0x1c) - dt;
                Raw < float > (0x1c) = t;
                if (t < 0.0f) {
                    short id = Raw < short > (0x24);
                    if (id < 0xF90) {
                        FeTitleLayoutText(this, (const unsigned short *) g_textBank->strings[id]);
                    } else {
                        FeTitleLayoutText(this, ((const unsigned short *) Raw < int > (0x20)));
                    }
                    Raw < short > (0x24) = 0xF90;
                    Raw < int > (0x20) = 0;
                    Raw < float > (0x1c) = 0.0f;
                }
            }
        }
        k = krInvFontScaleX * Raw < float > (0x1c);
        goto apply;
    case 0 :
    case 1 :
        goto slideOut;
    default :
        return;
    }
apply :
    if (slide >= 0.0f) {
        float f = krArrowSlideDistanceB * slide;
        *(float *)((char *) m_14 + 0x24) = (krArrowSlideDistanceB - f) * krArrowRollFactorInPixels;
        *(CVec2 *) m_14 = CVec2(krArrowX + f, krArrowsRowY);
        CVec4 c = m_14->colour;
        c.w = slide;
        m_14->colour = c;
    }
place :
    if (m_18) {
        float x;
        if (m_14 && !Raw < char > (0x28)) {
            x = (krPanelX - (krPanelX - (m_14->size.x + m_14->pos.x)) * k);
        } else {
            x = (krPanelX - krNameInnerFarX * k);
        }
        *(CVec2 *) m_18 = CVec2(x, 0.0f);
    }
    return;
slideOut :
    {
        float f = *(MATCH_VOLATILE float *) &g_feFade.m_progress * krBarTitleSlidePixels;     // m12w: the game loads g_feFade.m_progress first
        *(CVec2 *) m_10 = CVec2(0.0f, krBarTitleOutY + f);
        if (Raw < signed char > (0x26) == 4) {
            *(CVec2 *) m_14 = CVec2(30.0f, krOutNameTopY + f);
        }
    }
}

// FUNCTION: 0x000c97f0
void CB3HeadingComponent::Release()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer, m_10);
    m_10 = 0;
    if (m_0c) {
        int textLayer = m_layer + 1;
        g_feFade.m_texDict.m_layers[textLayer].m_0C = 0;
        FeFreeRootSprite(m_18);
        m_18 = 0;
        g_feFade.m_texDict.Free(textLayer, m_0c);
        m_0c = 0;
    }
    if (m_14) {
        g_feFade.m_texDict.Free(m_layer + 2, m_14);
        m_14 = 0;
    }
}

// FUNCTION: 0x000c8f10 ?FeTitleSetStyle@@YG_NPAVCB3HeadingComponent@@H@Z
// m33x: 21 -> 0 with the plain code, after c1x had linked the real SetupTextSprite 0xF8590. All forms below were tuned against
// the wrong stand-in and are not needed. (History: m21w 2 unchanged, 11 builds: `x ? x : x` on img, icon or &at 2 with the img local, 42-62 without it. m16w 2 unchanged, 48 builds: the texture would take EDX if one more single-use value took ECX between Alloc and the
// texture load (seen in a wrong form that sign-extends the icon there, 18); index / address / 64-bit / struct spellings, equal arms and changes in the other cases do not supply it (2-66). m12w 2 unchanged, 52 forms: icon kept alive past the load (an equal-arm store on `icon > (int)spr`) moves the texture from EDI to ECX (5-11), nothing gives EDX. m10w 2 unchanged, 8 forms: the texture by memcpy, volatile, equal arms 2-9. m9w 2 unchanged, 13 forms. f38s 17 -> 2: case 6-9 stores m_14 first and reads the icon texture through a `CTexture **icons = &g_feArrowTexture` local, `img = icons[icon]`; the m_14 store, the texture load, the &at lea and every push now sit as in the game. Left: the texture lands in EDI, the dead icon index's register, game EDX: `mov edx,[edi*4+0x464654]; push edx`. Still 2: icons / img / icon declared at function scope or on top of the case, icons shared with case 4, `*(icons + icon)`, `icons += icon`, unsigned icon, a uv or colour pointer local beside it, m_14 read back for spr; worse: img inline in the call 42, a `where = &at` pointer 42, `at` before the texture read 42, a slot pointer taken before Alloc 11, signed char icon 38; without the icons local the same order gives 21, with a real array declaration too. History: f6b 17 -> 17: with the m_14 store before the texture read the store and the read sit as in the game, but the texture takes ECX (game EDX) and that pushes &at's lea from before the colour push (game, ECX) to after it (EDX): 21 for img read inline in the call, img local after m_14 with size/pv after it, img local read after `at` with a named `const CVec2 *where = &at`; the sprite re-read as `w->m_14` for the call 52. The game has one more scratch temp between Alloc's this (ECX) and the texture; not found. esc627: 17; case 6-9's m_14 store sinks below the size/at stores (game: right after the uv1 push, img loaded after it into EDX); m_14 before the img read places the store but img takes ECX and the &at lea/colour push move (21), img inline in the call 21, img/at/m_14 order 17, m_14 through a `CFeSpriteDef **` slot 17 (does not pin it); older: XMM numbering and store schedule: game keeps zero in XMM4 and extra in XMM5 (ours XMM3/XMM4, SetupFull here is itself NONMATCHING and clobbers fewer XMMs), pushes esi/edi after the field stores, stores the pivot (0,0) pair at [ebp-8] before the (0,y) pair; the case bodies follow the disassembly and the byte-index table/dword table are reproduced; tried: FeTitleEventTextId stand-in as a clobber (spilled extra) vs a leaf, anchor/pivot declaration order. esc331: by 2026-11-02 only the case 6-9 tail differed (21): the game loads the icon texture into EDX after the m_14 store and computes &at (lea ecx) before pushing the colour; the `img` local loaded before the m_14 store gets the lea order right (17: the texture lands in EDI and the m_14 store sinks); img after the m_14 store or inline in the call 21. Class: register/schedule tie)
// f38t (2, unchanged). Game argument order at 0xC9198: push 0, push uv1, m_14 store, texture load into EDX,
// push, then &at into ECX before the colour push: the texture is an expression temporary there, with &at numbered
// before it. Tried: the position as an inline `&CVec2(x, y)` temporary with the texture inline (27: own slot, frame
// 0x24), texture inline + `where = &at` after the constructor (21: texture ECX, &at EDX after the colour push),
// texture inline + `CVec2 at; at.Set(x, y)` (21, same code), `style = g_feTitleIconIdx[style]` as the index (2).
// Activates the title widget in state `type` and builds the sprites for it: the backdrop always,
// then (types 0-2) an arrow with its sound, (4) the banner icon, (6-9) an icon from the icon table,
// (10-12) the caption of a style, (14) the caption text of the current event.
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int style)
{
    CONV_STACK_ASM(w);
    CONV_STACK_ASM(style);
    w->m_active = true;
    w->m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    w->Raw<unsigned char>(0x26) = (unsigned char)style;
    int layer = w->m_layer;
    w->Raw<short>(0x24) = 0xF90;
    w->Raw<int>(0x20) = 0;
    w->Raw<float>(0x1C) = -1.0f;
    w->Raw<char>(0x27) = 0;
    w->Raw<char>(0x28) = 0;
    w->m_0c = 0;
    w->m_10 = g_feFade.m_texDict.Alloc(tex, layer);
    float extra = 0.0f;
    if (g_feFade.m_phase != 0)
        extra = krBarTitleSlidePixels;
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(0.0f, krBarTitleOutY + extra);
    FeTitleSetupFullW(w->m_10, &anchor, &pivot);
    switch (style) {
    case 10:
        FeTitleApplyStyleW(w, 2);
        break;
    case 11:
        FeTitleApplyStyleW(w, 0);
        break;
    case 12:
        FeTitleApplyStyleW(w, 1);
        break;
    case 4: {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, w->m_layer + 2);
        CVec2 size(krUnderlineWidth, krUnderlineHeight);
        CVec2 pv(0.0f, 0.0f);
        w->m_14 = spr;
        CVec2 at(krTitleTop, krOutNameTopY + extra);
        ((CFeSprite *)spr)->SetImage(&at, &pv, &size, &g_feFade.m_white, g_feArrowTexture[2],
                                     &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, 0);
        break;
    }
    case 0:
    case 1:
    case 2: {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, w->m_layer + 2);
        w->m_14 = spr;
        CVec2 size(krArrowSize, krArrowSize);
        CVec2 pv(0.0f, 0.0f);
        CVec2 at(krMenuTotalWidth, krArrowsRowY);
        ((CFeTitleSprite *)spr)->SetupArrow(&at, &pv, &size, &g_feFade.m_white,
                                            g_feTexture46468C[w->Raw<signed char>(0x26)], 0.0f);
        int medal = w->Raw<signed char>(0x26);
        w->Raw<char>(0x27) = 1;
        HeadingMedalCue(medal);
        break;
    }
    case 14: {
        int id = FeTitleEventTextId();
        if (id != 10) {
            CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, w->m_layer + 2);
            w->m_14 = spr;
            const unsigned short *text = g_textBank2->strings[id];
            CVec2 pv(0.0f, 0.0f);
            CVec2 at(30.0f, krHiddenArrowTop + extra);
            FeTitleSetupTextW((CTextSprite *)spr, &at, &pv, krTitleTextSize, text, krTitleTextMaxWidth);
        }
        break;
    }
    case 6:
    case 7:
    case 8:
    case 9: {
        int icon = g_feTitleIconIdx[style];
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, w->m_layer + 2);
        w->m_14 = spr;
        CVec2 size(krArrowSize, krArrowSize);
        CVec2 pv(0.0f, 0.0f);
        CVec2 at(krHeadingSmallArrowSpanX, krSecondArrowOriginYA);
        // m33x: the texture as a plain argument, like case 4 (21 -> 0; no icons / img locals)
        ((CFeSprite *)spr)->SetImage(&at, &pv, &size, &g_feFade.m_white,
                                     g_feArrowTexture[icon], &g_feIconUVs[0].uv0,
                                     &g_feIconUVs[0].uv1, 0);
        break;
    }
    }
    return true;
}

// FUNCTION: 0x000c9240
// esc612 MATCH (31 -> 0): FeAddChildParentFirst writes size through `CVec2 *sz` and colour through `CVec4 *col`,
// FeResetRect size through `CVec2 *sz` (C_vt_003AB4E0 0xBD180's form); the pos zeros no longer sink. History: (NONMATCHING store order inside the two rect-reset groups (original pos stores first, parent store first; mine puts the xmm1 zero stores last) and the game returns bool (mov al,1; decl is void); tried: int-typed m_18 store, m_18-> per-field stores, forceinline helpers per group, parent-first order, reversed source order, AddChild's pos-before-parent order 37, `pos = CVec2(0,0)` 44; suspect: the scheduler sinks the xorps-zero stores, so the original likely reset the rects through another shape, e.g. a const CVec2/CVec4 copy or a CGt2dFrame reset helper; best score 31)
// Sets the title text: style, then a root node under the front end's root with the text layer.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    FeTitleSetStyle(this, style);
    int textLayer = m_layer + 1;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_18 = (CFeSpriteDef *)FeAddChildParentFirst(root);
    FeResetRect(m_18);
    FeSetPos(m_18, krPanelX, 0.0f);
    FeSetSize(m_18, krTitleBackExtent, krPageSizeY);
    g_feFade.m_texDict.m_layers[textLayer].m_0C = (int)m_18;
    m_0c = g_feFade.m_texDict.Alloc((int)root, textLayer);
    FeTitleLayoutText(this, text);
    return true;
}

// FUNCTION: 0x000c9370
// Lays the title text out right-aligned in the room left of the arrow, shrinking it to fit.
void __stdcall FeTitleLayoutText(CB3HeadingComponent *w, const unsigned short *text)
{
    CONV_STACK(text);
    float scale = krHeadingTextSize;
    float width = HudFontTextWidth(g_graphicsManager.m_font, text);
    float right = krPanelTextRightA;
    float room = right;
    if (w->Raw<signed char>(0x26) < 3) {
        room = right - krPanelHeight;
    } else if (w->m_14) {
        room = right - (w->m_14->size.x + w->m_14->pos.x) - krTextHeadingIndent;
    } else {
        room = right - (krPanelX - krNameInnerFarX);
    }
    if (width * krHeadingTextSize > room)
        scale = room / width;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(right, krHeadingTextInsetY);
    ((CFeSprite *)w->m_0c)->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, scale, 1.0f, text, 0x12, FLT_MAX);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_57087C;
float g_fe_57087C = 608.0f;                              // 0x0057087c (initialiser 0x2A8020)
extern float g_fe_570848;
float g_fe_570848 = 400.0f;                              // 0x00570848 (initialiser 0x2A8000)
extern float g_fe_570868;
float g_fe_570868 = 320.0f;                              // 0x00570868 (initialiser 0x2A7FE0)
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
signed char g_feTitleIconIdx[10] = { 0, 0, 47, 14, 11, 2, 14, 22, 20, 21 }; // 0x003EBC52
float g_fe_5707EC = StartValue(-176.0f);                 // 0x005707EC   // q6x: until C_vt_003ABF14.cpp, screens_004.cpp read krBarTitleOutY
float g_fe_5707B0 = StartValue(176.0f);                  // 0x005707B0   // q6x: until C_vt_003ABF14.cpp, screens_004.cpp read krBarTitleSlidePixels
// ==== end of data ====
