// CB3HeadingComponent (g_widgetMgr+0xA98): the heading at the top of nearly every front-end screen: the title at the
// right, a dark band behind it, and at the left a caption, an icon or a medal. What the names here call the "arrow" is
// the medal: it comes with the medal's sound and rolls along like a disc.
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
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "audio/sfxplayer.h"
#include "frontend/fetitle.h"
#include "frontend/scrollbar.h"
#include "core/conv.h"
#include "frontend/posteventpage.h"    // ShowWinnerCaption
#include "cg1/twod.h"
#include "game/racers.h"
#include "net/netsession.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "hud/timerwidget.h"
#include "hud/hudwidget.h"
#include "frontend/feheap.h"
#include "core/textbank.h"
#include "render/matrix2d.h"
#include "core/maths.h"
#include "vehicle/snapshotbuffer.h"   // g_gameMode
#include "app/racetask.h"            // g_frontEndShared.m_screen
#include <float.h>
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
const float krBannerHeight      = 128.0f;
const float krHeadingTextSize   = 42.0f;
const float krBandOffsetY       = 25.0f;
const float krBandHeight        = 46.0f;
const float krTitlePanelHeight   = 176.0f;
const float krWidePictureWidth    = 320.0f;
const float krWidePictureHeight   = 80.0f;
const float krScreenLeft        = 0.0f;
const float krMenuNameTextSize     = 60.0f;
const float krMenuNameMaxWidth = 384.0f;
const float krBandLeftEnd       = 161.0f;
const float krBandRightEnd      = 76.0f;
const float krMedalSize         = 100.0f;
const float krHiddenAlpha       = 0.0f;
const float krTitleLeftNoIcon      = 160.0f;
const float krMedalStartInset          = 100.0f;
const float krRowIconWidth      = 44.0f;

extern const float krTitleBandTotalWidth = krMenuTotalWidth;            // 0x00570730 640
extern const float krBandBoxHeight = krBannerHeight;                    // 0x00570704 128
extern const float krPanelTextRightA = krMenuPageRightEdge - krHeadingTextSize * 0.3f; // 0x0057072C 597.4
extern const float krHeadingTextInsetY = krBandHeight + krArrowPixelInset; // 0x00570758 48: middle of the title and of the winner
extern const float krBarTitleOutY = -krTitlePanelHeight;                 // 0x005707EC -176
extern const float krBarTitleSlidePixels = krTitlePanelHeight;           // 0x005707B0 176
const float krWidePictureX = krScreenLeft;                                  // 0x00570748 0: left edge of the wide picture
// krOutNameTopY and krHiddenArrowTop: where the wide picture and the menu's name stand while the band is out of sight.
// The order of the two sums must stay (0x2A7860, 0x2A7890).
const float krOutNameTopY = krBarTitleOutY + krHeadingTextInsetY - krMenuNameTextSize * 0.4f; // 0x00570798 -152
const CVec2 kTitlePanelSize(136.0f, 176.0f);                            // 0x00407240
const CVec4F kTitlePanelColour(1.0f, 1.0f, 1.0f, 0.5f);                 // 0x00407250
const float krHiddenArrowTop = krBarTitleOutY + krHeadingTextInsetY - krMenuNameTextSize * 0.5f; // 0x005707A8 -158
const float krTitleBackExtent = krMenuTotalWidth;                       // 0x005707F4 640
const float krPageSizeY = krLayoutSizeY;                                // 0x00570774 480
const float krPanelX = krMenuPageRightEdge;                             // 0x00570710 610
extern const float krNameInnerFarX = krPanelX - krTitleLeftNoIcon;         // 0x00570760 450: the width of the strip that is uncovered for a title without an icon
const float krArrowRollFactorInPixels = 360.0f / (krMedalSize * krPi);  // 0x005707F0 1.14592 degrees the medal turns per pixel it rolls
// the medal: x where it begins to roll, x where it rests, the way between them, y
const float krMedalStartX = krMenuPageRightEdge - krMedalStartInset;                // 0x005707CC 510
const float krMedalRestX = krMenuNameTextSize * 0.5f;                      // 0x005707A4 30
const float krMedalWay = krMedalRestX - krMedalStartX;            // 0x00570808 -480
extern const float krMedalY = krRowIconWidth * 0.5f;                // 0x005707C0 22
// y and x of the icons (HEADING_ICON_1 to 4)
const float krSecondArrowOriginYA = krRowIconWidth * 0.5f;              // 0x005707FC 22
const float krHeadingSmallArrowSpanX = krMenuNameTextSize * 0.5f;          // 0x005707BC 30
extern const float krPanelHeight = krTitlePanelHeight;                   // 0x00570744 176: here the width kept free for a medal
extern const float krTextHeadingIndent = krMenuNameTextSize * krTitleSlant; // 0x00570754 12

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants297(float r) { return r * krTitleShadowAlpha + r * krBandOffsetY + r * krBandLeftEnd + r * krBandRightEnd + r * krHiddenAlpha; }

// 0xC8F10 FeTitleSetStyle: declared in frontend/widgetmgr.h.
extern signed char g_feTitleIconIdx[];  // 0x003EBC58 (icon index of the title types 6 to 9)
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330 (the text bank after g_textBank)
// 0xC8710: the name of the menu that the open screen belongs to, as a number in g_textBank2 (CAPTION_, 10 = none).
int FeTitleMenuNameId();
struct CTextSprite;
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *text, float maxWidth);   // 0xF8590 (frontend/textsprite.h)
// 0xC9370: lays the title text out.
void __stdcall FeTitleLayoutText(CB3HeadingComponent *w, const unsigned short *text);

#include "core/rdataconst.h"

// 0xC8CD0: builds the caption that says who won.
void __stdcall FeTitleShowWinner(CB3HeadingComponent *w, int style);
// Must stay a wrapper: direct calls from ShowWinnerCaption and FeTitleSetStyle change the registers of WStrFormat.
static __forceinline void FeTitleApplyStyleW(CB3HeadingComponent *w, int style)
{
    FeTitleShowWinner(w, style);
}
// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`. The pointers to size and colour must stay.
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
// Must stay a wrapper: a direct call from FeTitleSetStyle changes the registers of SetupTextSprite.
static __forceinline void FeTitleSetupTextW(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                                            const unsigned short *text, float maxWidth)
{
    SetupTextSprite(spr, pos, pivot, h, text, maxWidth);
}
// Must stay a wrapper: a direct call from FeTitleSetStyle changes the registers of SetupFull.
static __forceinline void FeTitleSetupFullW(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}
#include "core/vec4init.h"
#include "core/vec2init.h"

// FUNCTION: 0x000c7c60
// Makes the sprite a picture that can be turned: `angle` in degrees.
void CFeTitleSprite::SetupMedal(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                const CVec4 *colour, struct CTexture *texture, float angle)
{
    CONV_STACK_THIS();
    CONV_STACK(colour);
    invSize.y = angle;
    *(CTexture **)&invSize.x = texture;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = FeMedalDraw;
}

// Draw2DTexturedStrip with `origin` as a reference, which must stay.
static __forceinline void ArrowStrip(const CVec4 *colour, const CVec2 &origin, const CVec2 *pts, int count,
                                     const CVec2 *uvs)
{
    Draw2DTexturedStrip(colour, &origin, pts, count, uvs);
}
// The rotation by `angle` (radians), no translation. The order of the stores must stay.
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
// Draw callback of the medal: the textured quad (ctx = the sprite's invSize slot: texture, angle in
// degrees), rotated about its centre.
void FeMedalDraw(CFeSpriteDef *spr, void *ctx)
{
    CVec2 half;
    half = spr->size * 0.5f;
    CMatrix2D m;
    m = ArrowRotation(((float *) ctx)[1] * kDegToRad);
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
// Makes the sprite the band behind the heading, as wide as the screen.
void CFeTitleSprite::SetupFull(const CVec2 *anchor, const CVec2 *pivot)
{
    CVec2 size(krTitleBandTotalWidth, krBandBoxHeight);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    pos = *anchor - *pivot * size;
    this->size = size;
    colour = g_frontEndShared.m_white;
    draw = FeTitleBackDraw;
}

void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // 0x1C7C90
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);   // 0x1C7EC0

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
    band[0].x = s.x * 161.0f + x0;      // krBandLeftEnd and krBandRightEnd, which must stand here as numbers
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
    CVec4 ends = g_frontEndShared.m_panelB * spr->colour;
    cols[0] = ends;
    cols[1] = ends;
    cols[4] = ends;
    cols[5] = ends;
    CVec4 mid = g_frontEndShared.m_panelA * spr->colour;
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
    for (int i = 0; i < 4; i++)         // must be a loop over the uvs just set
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

// FUNCTION: 0x000c7ff0 ?FeTitleBackDraw@@
// The title backdrop: the dark banner strip at the top, two horizontal lines (1 px half-thickness, fading from the
// panel colour B at the ends to A at the screen centre) along its top and bottom edges, then the blue arc texture
// drawn as a 4-point strip and its mirrored 3-point continuation. All in the 2D scratch g_2dCorners
// (colours at +0, line corners at [12], uvs at [18], banner at [22]).
void FeTitleBackDraw(CFeSpriteDef *spr, void *ctx)
{
    CVec4 tint = spr->colour * kTitlePanelColour;
    tint = g_frontEndShared.m_black * tint;
    CVec2 s = spr->size * *(const CVec2 *)ctx;
    DrawTitleBanner(spr, s, tint);
    DrawTitleArc(spr, s);
}

#define g_screenMyBurnout IN_OBJECT(g_screenMgr, 0x2f0, char (*)[])  // 0x00559680
#define g_screenMyBurnoutDevelopment IN_OBJECT(g_screenMgr, 0xf14, char (*)[])  // 0x0055A2A4
#define g_screenMyBurnoutRecords IN_OBJECT(g_screenMgr, 0xff8, char (*)[])  // 0x0055A388
#define g_screenRecordsSelect IN_OBJECT(g_screenMgr, 0x3294, char (*)[])  // 0x0055C624
#define g_screenMyBurnoutProgress IN_OBJECT(g_screenMgr, 0x1004, char (*)[])  // 0x0055A394
#define g_screenMyBurnoutRewards IN_OBJECT(g_screenMgr, 0x1030, char (*)[])  // 0x0055A3C0
#define g_screenMyBurnoutRewardsTrophies IN_OBJECT(g_screenMgr, 0x1068, char (*)[])  // 0x0055A3F8
#define g_screenMyBurnoutRewardsCar IN_OBJECT(g_screenMgr, 0x1078, char (*)[])  // 0x0055A408
#define g_screenMyBurnoutRewardsHeadlines IN_OBJECT(g_screenMgr, 0x1090, char (*)[])  // 0x0055A420
#define g_screenMyBurnoutRewardsStats IN_OBJECT(g_screenMgr, 0x10a0, char (*)[])  // 0x0055A430
#define g_screenMyBurnoutProfile IN_OBJECT(g_screenMgr, 0x17d0, char (*)[])  // 0x0055AB60
#define g_screenMyBurnoutProfileLoad IN_OBJECT(g_screenMgr, 0x17d8, char (*)[])  // 0x0055AB68
#define g_screenMyBurnoutProfileSave IN_OBJECT(g_screenMgr, 0x17e4, char (*)[])  // 0x0055AB74
#define g_screenMyBurnoutProfileRename IN_OBJECT(g_screenMgr, 0x180c, char (*)[])  // 0x0055AB9C
#define g_screenMyBurnoutProfileCreateNew IN_OBJECT(g_screenMgr, 0x1810, char (*)[])  // 0x0055ABA0
#define g_screenMyBurnoutSettings IN_OBJECT(g_screenMgr, 0x1834, char (*)[])  // 0x0055ABC4
#define g_screenMyBurnoutSettingsAudio IN_OBJECT(g_screenMgr, 0x185c, char (*)[])  // 0x0055ABEC
#define g_screenMyBurnoutSettingsGameplay IN_OBJECT(g_screenMgr, 0x18b4, char (*)[])  // 0x0055AC44
#define g_screenMyBurnoutSettingsEATrax IN_OBJECT(g_screenMgr, 0x18f0, char (*)[])  // 0x0055AC80
#define g_screenMyBurnoutSettingsController IN_OBJECT(g_screenMgr, 0x22c0, char (*)[])  // 0x0055B650
#define g_screenMyBurnoutAutoSave IN_OBJECT(g_screenMgr, 0x2320, char (*)[])  // 0x0055B6B0
#define g_screenMyBurnoutTraining IN_OBJECT(g_screenMgr, 0x2324, char (*)[])  // 0x0055B6B4
#define g_screenOnlineLobby IN_OBJECT(g_screenMgr, 0x3810, char (*)[])  // 0x0055CBA0
#define g_screenOnlineMenu IN_OBJECT(g_screenMgr, 0x4bc0, char (*)[])  // 0x0055DF50
#define g_screenOnlineGameCreateOptions IN_OBJECT(g_screenMgr, 0x4bfc, char (*)[])  // 0x0055DF8C
#define g_screenOnlineGameCreate IN_OBJECT(g_screenMgr, 0x4cec, char (*)[])  // 0x0055E07C
#define g_screenOnlineJoinGame IN_OBJECT(g_screenMgr, 0x4d20, char (*)[])  // 0x0055E0B0
#define g_screenOnlineConnecting IN_OBJECT(g_screenMgr, 0x6840, char (*)[])  // 0x0055FBD0
#define g_screenOnlineSignIn IN_OBJECT(g_screenMgr, 0x684c, char (*)[])  // 0x0055FBDC
#define g_screenOnlineFeedback IN_OBJECT(g_screenMgr, 0x6be0, char (*)[])  // 0x0055FF70
#define g_screenOnlineLoginToLobby IN_OBJECT(g_screenMgr, 0x6c3c, char (*)[])  // 0x0055FFCC
#define g_screenOnlineBuddiesMenu IN_OBJECT(g_screenMgr, 0x6c5c, char (*)[])  // 0x0055FFEC
#define g_screenOnlineRankingsMenu IN_OBJECT(g_screenMgr, 0x6dbc, char (*)[])  // 0x0056014C
#define g_screenOnlineReadMailMenu IN_OBJECT(g_screenMgr, 0x6df4, char (*)[])  // 0x00560184
#define g_screenOnlineCrashRecordsMenu IN_OBJECT(g_screenMgr, 0x6e20, char (*)[])  // 0x005601B0
#define g_screenOnlineRecordsDisplayMenu IN_OBJECT(g_screenMgr, 0x6e40, char (*)[])  // 0x005601D0
#define g_screenOnlineLobbySelect IN_OBJECT(g_screenMgr, 0x7d70, char (*)[])  // 0x00561100
#define g_screenOnlineTrackRecordsMenu IN_OBJECT(g_screenMgr, 0x9500, char (*)[])  // 0x00562890
#define g_screenOnlineNewsMenu IN_OBJECT(g_screenMgr, 0x9518, char (*)[])  // 0x005628A8
#define g_screenOnlineOptimatchMenu IN_OBJECT(g_screenMgr, 0x9550, char (*)[])  // 0x005628E0
#define g_screenOnlineOptimatchOptions IN_OBJECT(g_screenMgr, 0xaea0, char (*)[])  // 0x00564230
#define g_screenCreateAccount1Menu IN_OBJECT(g_screenMgr, 0xaef4, char (*)[])  // 0x00564284
#define g_screenOnlineDupNameMenu IN_OBJECT(g_screenMgr, 0xb0a8, char (*)[])  // 0x00564438
#define g_screenOnlineOpenLobby IN_OBJECT(g_screenMgr, 0xb100, char (*)[])  // 0x00564490
#define g_screenOnlineGameOptions IN_OBJECT(g_screenMgr, 0xb570, char (*)[])  // 0x00564900
#define g_screenOnlineWait IN_OBJECT(g_screenMgr, 0xbc78, char (*)[])  // 0x00565008
#define g_screenOnlineWaitingForPlayers IN_OBJECT(g_screenMgr, 0xbc7c, char (*)[])  // 0x0056500C
#define g_screenOnlineCrashResults IN_OBJECT(g_screenMgr, 0xbc80, char (*)[])  // 0x00565010
#define g_screenOnlineUploadResults IN_OBJECT(g_screenMgr, 0xbcd0, char (*)[])  // 0x00565060
#define g_screenOnlinePlayerStats IN_OBJECT(g_screenMgr, 0xbda0, char (*)[])  // 0x00565130
#define g_screenOnlineSelectTrack IN_OBJECT(g_screenMgr, 0xc9c0, char (*)[])  // 0x00565D50
#define g_screenOnlinePlayersMenu IN_OBJECT(g_screenMgr, 0xd020, char (*)[])  // 0x005663B0
#define g_screenSingleEventGameOptions IN_OBJECT(g_screenMgr, 0x2340, char (*)[])  // 0x0055B6D0
#define g_screenGenericVSelect IN_OBJECT(g_screenMgr, 0x214, char (*)[])  // 0x005595A4
#define g_screenCarSelect IN_OBJECT(g_screenMgr, 0x2b8, char (*)[])  // 0x00559648
#define g_screenCrashJunctionSelect IN_OBJECT(g_screenMgr, 0x3304, char (*)[])  // 0x0055C694
#define g_screenCrashNav IN_OBJECT(g_screenMgr, 0xce0, char (*)[])  // 0x0055A070
#define g_screenMultiplayerGameOptions IN_OBJECT(g_screenMgr, 0x2a08, char (*)[])  // 0x0055BD98
#define g_screenMultiplayerModeSelect IN_OBJECT(g_screenMgr, 0x30d0, char (*)[])  // 0x0055C460
#define g_screenMultiplayerNames IN_OBJECT(g_screenMgr, 0x3194, char (*)[])  // 0x0055C524
#define g_screenPartyCrashSetup IN_OBJECT(g_screenMgr, 0xb40, char (*)[])  // 0x00559ED0
#define g_screenGenericVSelect IN_OBJECT(g_screenMgr, 0x214, char (*)[])  // 0x005595A4

// The texts of the second text bank: the names of the menus, for HEADING_MENU. Named after the screens that show them.
enum
{
    CAPTION_ONLINE       = 0,
    CAPTION_CRASH        = 1,
    CAPTION_WORLD_TOUR   = 2,
    CAPTION_MY_BURNOUT   = 3,
    CAPTION_MULTIPLAYER  = 4,
    CAPTION_RACE         = 5,
    CAPTION_ROAD_RAGE    = 6,
    CAPTION_SINGLE_EVENT = 8,
    CAPTION_BURNING_LAP  = 9,
    CAPTION_NONE         = 10
};

// What FeTitleShowWinner writes.
enum
{
    WINNER_PLAYER1 = 0,
    WINNER_PLAYER2 = 1,
    WINNER_DRAW    = 2
};

// FUNCTION: 0x000c8710
// The caption at the left of the heading for the active front-end screen, as a text id in the second text bank
// (CAPTION_). It goes by group of screens; the race-setup screens choose by game mode and sub-mode.
int FeTitleMenuNameId()
{
    void *screen = g_frontEndShared.m_screen;
    int textId = CAPTION_NONE;
    if (
        screen == g_screenMyBurnout ||
        screen == g_screenMyBurnoutDevelopment ||
        screen == g_screenMyBurnoutRecords ||
        screen == g_screenRecordsSelect ||
        screen == g_screenMyBurnoutProgress ||
        screen == g_screenMyBurnoutRewards ||
        screen == g_screenMyBurnoutRewardsTrophies ||
        screen == g_screenMyBurnoutRewardsCar ||
        screen == g_screenMyBurnoutRewardsHeadlines ||
        screen == g_screenMyBurnoutRewardsStats ||
        screen == g_screenMyBurnoutProfile ||
        screen == g_screenMyBurnoutProfileLoad ||
        screen == g_screenMyBurnoutProfileSave ||
        screen == g_screenMyBurnoutProfileRename ||
        screen == g_screenMyBurnoutProfileCreateNew ||
        screen == g_screenMyBurnoutSettings ||
        screen == g_screenMyBurnoutSettingsAudio ||
        screen == g_screenMyBurnoutSettingsGameplay ||
        screen == g_screenMyBurnoutSettingsEATrax ||
        screen == g_screenMyBurnoutSettingsController ||
        screen == g_screenMyBurnoutAutoSave ||
        screen == g_screenMyBurnoutTraining)
        textId = CAPTION_MY_BURNOUT;
    else if (
        screen == g_screenOnlineLobby ||
        screen == g_screenOnlineMenu ||
        screen == g_screenOnlineGameCreateOptions ||
        screen == g_screenOnlineGameCreate ||
        screen == g_screenOnlineJoinGame ||
        screen == g_screenOnlineConnecting ||
        screen == g_screenOnlineSignIn ||
        screen == g_screenOnlineFeedback ||
        screen == g_screenOnlineLoginToLobby ||
        screen == g_screenOnlineBuddiesMenu ||
        screen == g_screenOnlineRankingsMenu ||
        screen == g_screenOnlineReadMailMenu ||
        screen == g_screenOnlineCrashRecordsMenu ||
        screen == g_screenOnlineRecordsDisplayMenu ||
        screen == g_screenOnlineLobbySelect ||
        screen == g_screenOnlineTrackRecordsMenu ||
        screen == g_screenOnlineNewsMenu ||
        screen == g_screenOnlineOptimatchMenu ||
        screen == g_screenOnlineOptimatchOptions ||
        screen == g_screenCreateAccount1Menu ||
        screen == g_screenOnlineDupNameMenu ||
        screen == g_screenOnlineOpenLobby ||
        screen == g_screenOnlineGameOptions ||
        screen == g_screenOnlineWait ||
        screen == g_screenOnlineWaitingForPlayers ||
        screen == g_screenOnlineCrashResults ||
        screen == g_screenOnlineUploadResults ||
        screen == g_screenOnlinePlayerStats ||
        screen == g_screenOnlineSelectTrack ||
        screen == g_screenOnlinePlayersMenu)
        textId = CAPTION_ONLINE;
    else if (
        screen == g_screenSingleEventGameOptions ||
        screen == g_screenGenericVSelect ||
        screen == g_screenCarSelect ||
        screen == g_screenCrashJunctionSelect) {
        switch (g_gameMode) {
        case GAMEMODE_WORLD_TOUR: textId = CAPTION_WORLD_TOUR; break;
        case GAMEMODE_SINGLE_EVENT:
            if (screen == g_screenGenericVSelect)
                textId = CAPTION_SINGLE_EVENT;
            else
                switch (g_gameSubMode) {
                case SINGLE_RACE: textId = CAPTION_RACE; break;
                case SINGLE_BURNING_LAP: textId = CAPTION_BURNING_LAP; break;
                case SINGLE_ROAD_RAGE: textId = CAPTION_ROAD_RAGE; break;
                case SINGLE_CRASH: textId = CAPTION_CRASH; break;
                }
            break;
        case GAMEMODE_MULTIPLAYER: textId = CAPTION_MULTIPLAYER; break;
        case GAMEMODE_ONLINE: textId = CAPTION_ONLINE; break;
        case GAMEMODE_CAR_VIEWER: textId = CAPTION_SINGLE_EVENT; break;
        }
    } else if (screen == g_screenCrashNav)
        textId = CAPTION_WORLD_TOUR;
    else if (
        screen == g_screenMultiplayerGameOptions ||
        screen == g_screenMultiplayerModeSelect ||
        screen == g_screenMultiplayerNames ||
        screen == g_screenPartyCrashSetup)
        textId = CAPTION_MULTIPLAYER;
    return textId;
}

// FUNCTION: 0x000c8a60
// Adds the caption that says who won (HEADING_DRAW ..) to a heading opened with HEADING_WINNER_LATER, and shrinks
// the title if the room beside the caption is too small for it.
void ShowWinnerCaption(int style, CB3HeadingComponent *heading)
{
    if (!heading->m_active) {
        return;
    } else if (!heading->m_active || heading->m_style != HEADING_WINNER_LATER)
        return;
    int winner;
    switch (style) {
    case HEADING_DRAW :
        winner = WINNER_DRAW;
        break;
    case HEADING_PLAYER1_WINS :
        winner = WINNER_PLAYER1;
        break;
    case HEADING_PLAYER2_WINS :
        winner = WINNER_PLAYER2;
        break;
    default :
        return;
    }
    FeTitleApplyStyleW(heading, winner);
    CFeSpriteDef *text = heading->m_text;
    heading->m_style = style;
    if (text) {
        CVec2 size = text->size;
        float maxWidth = krPanelTextRightA - (heading->m_icon->size.x + heading->m_icon->pos.x) - krTextHeadingIndent;
        if (size.x > maxWidth) {
            CFeSpriteDef *title = text;
            // the middle of the right edge stays where it is
            CVec2 toRightMiddle, rightMiddle, scaled, newSize, newToRightMiddle;
            toRightMiddle = CVec2(size.x, size.y * 0.5f);
            CFeSpriteDef *title2 = title;
            rightMiddle = title2->pos + toRightMiddle;
            scaled = size * maxWidth;
            text->size = newSize = scaled * (1.0f / size.x);
            newToRightMiddle = CVec2(newSize.x, newSize.y * 0.5f);
            heading->m_text->pos = rightMiddle - newToRightMiddle;
        }
    }
}

// The sound of a medal. Must stay a wrapper: direct calls from ShowMedal and FeTitleSetStyle change the registers of
// FindSound (0x1C9E50).
static __forceinline void HeadingMedalCue(int medal)
{
    g_sfx.PlayMedal(medal, false);
}

// FUNCTION: 0x000c8bf0
// Shows the medal `medal` (HEADING_GOLD .. HEADING_BRONZE; 3 = none) in a heading opened with HEADING_MEDAL_LATER, and
// changes the title to the text `textId`.
void CB3HeadingComponent::ShowMedal(int medal, int textId)
{
    if (m_active && m_style == HEADING_MEDAL_LATER) {
        if (medal < 0)
            return;
        if (medal > HEADING_BRONZE) {
            if (medal == HEADING_MEDAL_LATER)
                goto store;
            return;
        } else {
            m_medalRolling = true;
            m_icon = g_frontEndShared.m_spritePool.Alloc(g_frontEndShared.m_spritePool.m_rootNode, m_layer + 2);
            CVec2 size(krMedalSize, krMedalSize);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(krMenuTotalWidth, krMedalY);
            ((CFeTitleSprite *)m_icon)->SetupMedal(&anchor, &pivot, &size, &g_frontEndShared.m_white,
                                                 g_medalTextures[medal], 0.0f);
            HeadingMedalCue(medal);
        }
    store:
        m_style = (signed char)medal;
        m_newTextId = (short)textId;
    }
}

// The same with plain stores.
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
    CVec2 *sz = &n->size;               // must go through a pointer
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

// CNetSession::FindResult (0xFE590), inline.
static __forceinline SNetPlayerResult *FeTitleFindSlot(int id)
{
    for (int i = 0; i < g_netSession.m_numResults; i++) {
        if (id == g_netSession.m_results[i].id)
            return &g_netSession.m_results[i];
    }
    return 0;
}

// FUNCTION: 0x000c8cd0
// Builds the caption at the left that says who won, by `style` (WINNER_): "%1 WINS!" with the name of player 1 / 2
// (online: the local player / the last one in the session's list), else "DRAW".
void __stdcall FeTitleShowWinner(CB3HeadingComponent *w, int style)
{
    // ONLY-MATCHING: a copy of w, not w itself
    CB3HeadingComponent *self = w;
    CONV_STACK(self);
    UTF16 *shownText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    UTF16 buf[0x40];
    struct { UTF16 empty[0x1E]; const UTF16 *name; } s;
    if (g_onlineStage) {
        if (style == WINNER_PLAYER1) {
            const UTF16 *fmt = g_textBank->strings[TEXT_WINS];
            s.empty[0] = 0;
            s.name = g_raceState.racerPool[0].progress.name;
            WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
        } else if (style == WINNER_PLAYER2) {
            int id = -1;
            for (int i = 0; i < g_netSession.m_numPlayers; i++)
                if (g_netSession.m_players[i])
                    id = g_netSession.m_players[i]->id;
            SNetPlayerResult *slot = FeTitleFindSlot(id);
            const UTF16 *fmt = g_textBank->strings[TEXT_WINS];
            s.name = 0;
            Utf8ToUnicode(slot->name, s.empty, 30);
            WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
        } else {
            WStrCopy(buf, g_textBank->strings[TEXT_DRAW]);
        }
    } else if (style < WINNER_DRAW) {
        const UTF16 *fmt = g_textBank->strings[TEXT_WINS];
        s.empty[0] = 0;
        s.name = g_raceState.racerPool[style].progress.name;
        WStrFormat1(buf, fmt, s.name ? s.name : s.empty);
    } else {
        const UTF16 *src = g_textBank->strings[TEXT_DRAW];
        UTF16 *dst = buf;
        *dst = *src;
        while (*src) {
            src++;
            dst++;
            *dst = *src;
        }
    }
    FormatTitleText(shownText, buf, 0x40, true);
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, w->m_layer + 2);
    CVec2 pivot;
    pivot.x = 0.0f;
    pivot.y = 0.5f;
    w->m_icon = spr;
    ((CHudSprite *)spr)->SetPromptText(g_graphicsManager.m_font, &CVec2(30.0f, krHeadingTextInsetY), &pivot, &g_frontEndShared.m_white, 1, 1, 0, 44.0f, shownText, 0, FLT_MAX);
}

// FUNCTION: 0x000c8f10 ?FeTitleSetStyle@@YG_NPAVCB3HeadingComponent@@H@Z
// Opens the heading in `style` (HEADING_, widgetmgr.h): the band always, then what stands at its left.
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *w, int style)
{
    CONV_STACK_ASM(w);
    CONV_STACK_ASM(style);
    w->m_active = true;
    w->m_0B = false;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    w->m_style = (signed char)style;
    int layer = w->m_layer;
    w->m_newTextId = TEXT_NONE;
    w->m_newText = 0;
    w->m_slideTime = -1.0f;
    w->m_medalToPlace = false;
    w->m_medalRolling = false;
    w->m_text = 0;
    w->m_backdrop = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    // On the first screen the band and the wide picture come down from above the edge (UpdateFrame); later they stand in
    // their place at once. The menu's name is put above the edge too, but nothing moves it down.
    float extra = 0.0f;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_START)
        extra = krBarTitleSlidePixels;
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(0.0f, krBarTitleOutY + extra);
    FeTitleSetupFullW(w->m_backdrop, &anchor, &pivot);
    switch (style) {
    case HEADING_DRAW:
        FeTitleApplyStyleW(w, WINNER_DRAW);
        break;
    case HEADING_PLAYER1_WINS:
        FeTitleApplyStyleW(w, WINNER_PLAYER1);
        break;
    case HEADING_PLAYER2_WINS:
        FeTitleApplyStyleW(w, WINNER_PLAYER2);
        break;
    case HEADING_WIDE_PICTURE: {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, w->m_layer + 2);
        CVec2 size(krWidePictureWidth, krWidePictureHeight);
        CVec2 iconPivot(0.0f, 0.0f);
        w->m_icon = spr;
        CVec2 at(krWidePictureX, krOutNameTopY + extra);
        ((CFeSprite *)spr)->SetImage(&at, &iconPivot, &size, &g_frontEndShared.m_white, g_feSharedIconTextures[2],
                                     &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
        break;
    }
    // the medal, with its sound; it rolls in from the right (UpdateFrame)
    case HEADING_GOLD:
    case HEADING_SILVER:
    case HEADING_BRONZE: {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, w->m_layer + 2);
        w->m_icon = spr;
        CVec2 size(krMedalSize, krMedalSize);
        CVec2 iconPivot(0.0f, 0.0f);
        CVec2 at(krMenuTotalWidth, krMedalY);
        ((CFeTitleSprite *)spr)->SetupMedal(&at, &iconPivot, &size, &g_frontEndShared.m_white,
                                            g_medalTextures[w->m_style], 0.0f);
        int medal = w->m_style;
        w->m_medalToPlace = true;
        HeadingMedalCue(medal);
        break;
    }
    case HEADING_MENU: {
        int id = FeTitleMenuNameId();
        if (id != CAPTION_NONE) {
            CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, w->m_layer + 2);
            w->m_icon = spr;
            const unsigned short *text = g_textBank2->strings[id];
            CVec2 iconPivot(0.0f, 0.0f);
            CVec2 at(30.0f, krHiddenArrowTop + extra);
            FeTitleSetupTextW((CTextSprite *)spr, &at, &iconPivot, krMenuNameTextSize, text, krMenuNameMaxWidth);
        }
        break;
    }
    case HEADING_ICON_1:
    case HEADING_ICON_2:
    case HEADING_ICON_3:
    case HEADING_ICON_4: {
        int icon = g_feTitleIconIdx[style - HEADING_ICON_1];
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, w->m_layer + 2);
        w->m_icon = spr;
        CVec2 size(krMedalSize, krMedalSize);
        CVec2 iconPivot(0.0f, 0.0f);
        CVec2 at(krHeadingSmallArrowSpanX, krSecondArrowOriginYA);
        ((CFeSprite *)spr)->SetImage(&at, &iconPivot, &size, &g_frontEndShared.m_white,
                                     g_feSharedIconTextures[icon], &g_iconRects[0].uv0,
                                     &g_iconRects[0].uv1, 0);
        break;
    }
    }
    return true;
}

// FUNCTION: 0x000c9240
// Opens the heading in `style` with the title `text`. The title stands still; the node m_textNode, whose rectangle cuts its
// layer off, begins right of it (krPanelX) and moves to the left, so that the title is uncovered from the right.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    FeTitleSetStyle(this, style);
    int textLayer = m_layer + 1;
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_textNode = (CFeSpriteDef *)FeAddChildParentFirst(root);
    FeResetRect(m_textNode);
    FeSetPos(m_textNode, krPanelX, 0.0f);
    FeSetSize(m_textNode, krTitleBackExtent, krPageSizeY);
    g_frontEndShared.m_spritePool.m_layers[textLayer].m_clipNode = (CGt2dFrame *)m_textNode;
    m_text = g_frontEndShared.m_spritePool.Alloc((int)root, textLayer);
    FeTitleLayoutText(this, text);
    return true;
}

// FUNCTION: 0x000c9370
// Lays the title out right-aligned in the room beside the medal, icon or caption, shrinking it to fit.
void __stdcall FeTitleLayoutText(CB3HeadingComponent *w, const unsigned short *text)
{
    CONV_STACK(text);
    float scale = krHeadingTextSize;
    float width = HudFontTextWidth(g_graphicsManager.m_font, text);
    float right = krPanelTextRightA;
    float room = right;
    if (w->m_style < HEADING_MEDAL_LATER) {     // with a medal
        room = right - krPanelHeight;
    } else if (w->m_icon) {
        room = right - (w->m_icon->size.x + w->m_icon->pos.x) - krTextHeadingIndent;
    } else {
        room = right - (krPanelX - krNameInnerFarX);
    }
    if (width * krHeadingTextSize > room)
        scale = room / width;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(right, krHeadingTextInsetY);
    ((CFeSprite *)w->m_text)->SetText(&pos, &pivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, scale, 1.0f, text, FETEXT_SHADOW | FETEXT_ITALIC, FLT_MAX);
}

// Steps the timer and hands the flag back. Must stay a helper: the flag has to be read before the step.
static __forceinline bool StepTitleTimer(bool flag, float &timer, float dt)
{
    timer += dt;
    return flag;
}

// FUNCTION: 0x000c9460 ?UpdateFrame@CB3HeadingComponent@@UAEXH@Z
// Slot 0, the per-frame update. Moves the band (and the wide picture) down on the first screen and up on the last, uncovers
// the title from the right and covers it again with the screen (`shown`, see SetText) and rolls the medal in (`slide`). For a new
// title (m_newTextId or m_newText) the old one is covered within 0.4 s and the new one uncovered; krInvFontScaleX, 2.5, serves as 1 / 0.4 s there.
// The order of the cases and the gotos must stay.
void CB3HeadingComponent::UpdateFrame(int arg)
{
    float shown = 1.0f;
    float slide = -1.0f;
    float dt = *(float *) & arg;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN :
        if (m_style < HEADING_MEDAL_LATER) {
            slide = g_frontEndShared.m_progress;
        }
        shown = g_frontEndShared.m_progress;
        goto apply;
    case CFrontEndShared::PHASE_FORWARD :
    case CFrontEndShared::PHASE_BACK :
        shown = g_frontEndShared.m_progress;
        if (m_style < HEADING_MEDAL_LATER) {
            CVec4 colour = m_icon->colour;
            colour.w = shown;
            m_icon->colour = colour;
        }
        goto place;
    case CFrontEndShared::PHASE_SHOWN :
        // the medal has come to rest: a plain picture from now on
        if (m_medalToPlace) {
            CVec2 size(krMedalSize, krMedalSize);
            CVec2 iconPivot(0.0f, 0.0f);
            CVec2 at(krMedalRestX, krMedalY);
            const CFeUVRect *uv = &g_iconRects[0];
            CTexture *tex = g_medalTextures[m_style];
            ((CFeSprite *) m_icon)->SetImage(&at, &iconPivot, &size, &g_frontEndShared.m_white, tex, &uv->uv0, &uv->uv1, 0);
            m_medalToPlace = false;
        }
        if (!m_textNode) {
            return;
        }
        // a new title: the old one is covered, then the new one is laid out and uncovered
        if (m_slideTime < 0.0f) {
            if (m_newTextId < TEXT_NONE || m_newText != 0) {
                m_slideTime = 0.4f;
            }
        }
        {
            float slideTime = m_slideTime;
            if (!(slideTime >= 0.0f)) {
                goto place;
            }
            if (m_newTextId >= TEXT_NONE && m_newText == 0) {
                float &timer = m_slideTime;    // must be a reference
                if (StepTitleTimer(m_medalRolling, timer, dt)) {
                    slide = m_slideTime * krInvFontScaleX;
                }
                if (timer > 0.4f) {
                    m_slideTime = -1.0f;
                    m_medalRolling = false;
                    goto apply;
                }
            } else {
                float t = m_slideTime - dt;
                m_slideTime = t;
                if (t < 0.0f) {
                    short id = m_newTextId;
                    if (id < TEXT_NONE) {
                        FeTitleLayoutText(this, (const unsigned short *) g_textBank->strings[id]);
                    } else {
                        FeTitleLayoutText(this, m_newText);
                    }
                    m_newTextId = TEXT_NONE;
                    m_newText = 0;
                    m_slideTime = 0.0f;
                }
            }
        }
        shown = krInvFontScaleX * m_slideTime;
        goto apply;
    case CFrontEndShared::PHASE_START :
    case CFrontEndShared::PHASE_END :
        goto slideOut;
    default :
        return;
    }
apply :
    // the medal rolls to the left and appears
    if (slide >= 0.0f) {
        float moved = krMedalWay * slide;
        m_icon->invSize.y = (krMedalWay - moved) * krArrowRollFactorInPixels;
        m_icon->pos = CVec2(krMedalStartX + moved, krMedalY);
        CVec4 colour = m_icon->colour;
        colour.w = slide;
        m_icon->colour = colour;
    }
place :
    if (m_textNode) {
        float x;
        if (m_icon && !m_medalRolling) {
            x = (krPanelX - (krPanelX - (m_icon->size.x + m_icon->pos.x)) * shown);
        } else {
            x = (krPanelX - krNameInnerFarX * shown);
        }
        m_textNode->pos = CVec2(x, 0.0f);
    }
    return;
slideOut :
    {
        float down = *(MATCH_VOLATILE float *) &g_frontEndShared.m_progress * krBarTitleSlidePixels;  // ONLY-MATCHING: volatile
        m_backdrop->pos = CVec2(0.0f, krBarTitleOutY + down);
        if (m_style == HEADING_WIDE_PICTURE) {
            m_icon->pos = CVec2(30.0f, krOutNameTopY + down);
        }
    }
}

// FUNCTION: 0x000c97f0
void CB3HeadingComponent::Release()
{
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer, m_backdrop);
    m_backdrop = 0;
    if (m_text) {
        int textLayer = m_layer + 1;
        g_frontEndShared.m_spritePool.m_layers[textLayer].m_clipNode = 0;
        FeFreeNode(m_textNode);
        m_textNode = 0;
        g_frontEndShared.m_spritePool.Free(textLayer, m_text);
        m_text = 0;
    }
    if (m_icon) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_icon);
        m_icon = 0;
    }
}

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
// The icons of the styles 6-9, as indices into g_feSharedIconTextures.
signed char g_feTitleIconIdx[4] = { 14, 22, 20, 21 };    // 0x003EBC58
