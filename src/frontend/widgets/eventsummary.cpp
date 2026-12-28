// The briefing before an event: two lines that say what to do ("BEAT THE MEDAL TIME ON A SINGLE LAP!"), up to three rows
// with what gold, silver and bronze ask for, and for some events a line under them (takedowns to win, Crashbreaker).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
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
#include "frontend/eventsummary.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feFade.m_phase
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "hud/timerwidget.h"            // FormatTitleText
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"                // Draw2DImage
#include "frontend/scrollbar.h"           // g_iconRects, g_feArrowTexture
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText, g_hudGridBottom/Left
#include "core/textbank.h"
#include "frontend/online/lobbypage.h"                  // g_feFade.m_selected
#include <float.h>
#include "frontend/fetext.h"              // FormatMoney, g_feFade.m_strings
#include "score/scoremessage.h"           // FormatInt
#include "vehicle/vehiclemodelset.h"      // g_vehicleModelSet
#include "vehicle/netsnapshot.h"          // g_session
#include "gamemodes/gamemode.h"           // CB3StageLogic::IsCooperative
#include "game/racers.h"                  // g_raceState
#include "game/raceobj.h"                 // g_game
#include "app/racetask.h"                 // g_currentEvent, g_onlineStage
#include "track/racetasks.h"              // g_turnBasedChallenge
#include "render/graphicsmgr.h"
#include "cg1/twod.h"                     // g_2dCorners

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krTitleTextSize  = 40.0f;
const float krFirstLineY     = 140.0f;
const float krLowerPromptY   = 400.0f;
const float krUpperPromptY   = 360.0f;
const float krSummaryLeft    = 170.0f;
const float krLabelGap       = 5.0f;
const float krFirstRowY      = 210.0f;
const float krPromptWidth    = 330.0f;
const float krRowBlockHeight = 120.0f;
const float krBarOverhang    = 60.0f;
const float krIconGap        = 5.0f;
const float krPromptTextSize = 36.0f;
const float krIconSize       = 32.0f;
const float krIconRowHeight  = 40.0f;
const float krRowTextSize    = 28.0f;
const float krBarHeight      = 30.0f;
const float krMedalSize      = 50.0f;

const float krTitleX = krMenuTotalWidth * 0.5f;                         // 0x005705D8 320
const float krPromptX = krMenuTotalWidth * 0.5f;                        // 0x005705AC 320
const float krRowTrackNameCentreX = krTitleX;                           // 0x00570640 320
const float krLineAnchorY = krFirstLineY;                               // 0x00570568 140
const float krCarX = krTitleX;                                          // 0x00570598 320
const float krRowCarRowY = krLineAnchorY + krTitleTextSize * 2.0f;      // 0x005705E8 220
const float krTitleTargetX = krTitleX;                                  // 0x00570574 320
const float krGoalPosY = krRowCarRowY + krTitleTextSize;                // 0x00570570 260
const float krRowX = krMenuTotalWidth * 0.5f;                           // 0x005705A0 320
const float krRowGroupHeight = krRowBlockHeight;                        // 0x00570600 120
const float krTitleEntryStepYPixels = krRowGroupHeight * 0.5f;          // 0x005705F8 60
const float krRowsX = krSummaryLeft + krMedalSize;                      // 0x00570604 220
const float krNameX = krRowsX;                                          // 0x005705B8 220
const float krLinePosX = krNameX;                                       // 0x00570638 220
const float krTextX = krLinePosX + krTitleTextSize * 2.0f;              // 0x005705CC 300

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants295(float r) { return r * krPromptWidth + r * krIconGap + r * krIconSize + r * krIconRowHeight + r * krPopupWidth; }


// FUNCTION: 0x000c4620
void CB3EventSummaryComponent::Init()
{
    Register(3);
    for (int i = 0; i < 3; i++) {
        // must go through a pointer
        CFeItem480 *it = &m_items[i];
        it->sprite = 0;
        it->medal = 0;
        memset(&it->pair, 0, sizeof(it->pair));
        it->bar = 0;
    }
    // m_texts[0..1] is probably a CFePair480 of its own; it must be cleared as one
    ((CFePair480 *)m_texts)->Clear();
    m_texts[2] = 0;
    m_texts[3] = 0;
    m_texts[4] = 0;
    m_texts[5] = 0;
    m_root = 0;
}

#include "core/vec2init.h"
extern SVec2Init g_summaryTextScaleData;  // 0x00407010 (1.2, 1.2): for the scale of the row texts
#define g_summaryTextScale ((CVec2 &)g_summaryTextScaleData)
// The tables of the three rows: gold, silver, bronze. The targets themselves are stored bronze first (kRacerOrder).
static const signed char kRowIcon[4] = { 14, 15, 16, 0 };          // 0x396668
static const signed char kRacerOrder[4] = { 2, 1, 0, 0 };          // 0x39666C
static const signed char kRowPrompt[4] = { 1, 2, 3, 0 };           // 0x396670
static const int kRowString[6] = { 0x2e4, 0x2e5, 0x2e6, 0xc1c, 0xc1d, 0xc1e };   // 0x396674 "GOLD!", "SILVER!", "BRONZE!"; from 0x396680 "st PLACE", "nd PLACE", "rd PLACE"
extern const wchar_t kRowBlanks[] = L"            ";                // 0x0039668C
extern const wchar_t kRowBlank[] = L" ";                            // 0x003966A8

// Places the bar behind a row: its texture scale for the current HUD grid, then position, size and colour.
static __forceinline void SetSplitBar(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour)
{
    float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float inv = 1.0f / size.x;
    float kx = k * 38.0f;
    float ky = k * 19.0f;
    CVec2 *invSize = &spr->invSize;
    invSize->x = (kx * inv) * size.y;   // the parentheses must stay
    invSize->y = (ky * inv) * size.y;
    spr->pos = anchor - pivot * size;
    spr->size = size;
    spr->colour = colour;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
}

// A CVec2 temporary built in a call's argument list.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000c4690 ?BuildRow@CB3EventSummaryComponent@@QAEXHPBG0_N@Z
// Builds one row: left the medal's name and picture, then on a bar the target `caption` and after it `value` ("st PLACE",
// "TAKEDOWNS"). `wide` leaves a gap between the two.
void CB3EventSummaryComponent::BuildRow(int index, const unsigned short *caption, const unsigned short *value, bool wide)
{
    CONV_STACK(index);
    int layer = m_layer;
    int layer1 = m_layer + 1;
    int layer2 = m_layer + 2;
    CFeItem480 *item = &m_items[index];
    float y = (float)index * krTitleEntryStepYPixels + krFirstRowY;
    item->bar = g_feFade.m_texDict.Alloc((int)m_root, layer);
    item->medal = g_feFade.m_texDict.Alloc((int)m_root, layer1);
    int *pair = &item->pair.a;
    for (int k = 2; k != 0; k--, pair++)
        *pair = (int)g_feFade.m_texDict.Alloc((int)m_root, layer2);
    item->sprite = g_feFade.m_texDict.Alloc((int)m_root, layer2);

    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(krTextX, y);
        CFeSpriteDef *s = (CFeSpriteDef *)item->pair.a;
        s->SetupFontText(krTitleTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, caption, g_2dTextDraw[2]);
        *(CVec2 *)&s->textScale = g_summaryTextScale / s->size;
    }
    float gap = 8.0f;
    if (!wide)
        gap = 0.0f;

    {
        const CFeSpriteDef *s = (const CFeSpriteDef *)item->pair.a;
        CFeSpriteDef *t = (CFeSpriteDef *)item->pair.b;
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(s->size.x + s->pos.x + gap + krLabelGap, y);
        t->SetupFontText(krRowTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_selected, value, g_2dTextDraw[2]);
        *(CVec2 *)&t->textScale = g_summaryTextScale / t->size;
    }

    // the bar behind both texts
    CFeSpriteDef *r = (CFeSpriteDef *)item->pair.b;
    float w = r->size.x + r->pos.x - krLinePosX + krBarOverhang;
    SetSplitBar((CFeSpriteDef *)item->bar, CVec2(krLinePosX, y), CVec2(0.0f, 0.5f), CVec2(w, krBarHeight),
                g_feFade.m_white);

    // the medal
    CFeSpriteDef *icon = (CFeSpriteDef *)item->medal;
    ((struct CTexture **)icon)[0x30 / 4] = g_feArrowTexture[kRowIcon[index]];
    ((int *)icon)[0x34 / 4] = 0;
    icon->invSize = g_iconRects[0].uv0;
    *(CVec2 *)&icon->drawData = g_iconRects[0].uv1;
    {
        CVec2 iconSize(krMedalSize, krMedalSize);
        CVec2 iconPivot(0.5f, 0.5f);
        CVec2 iconAnchor(krNameX, y);
        CVec2 *size = (CVec2 *)&icon->size;     // ONLY-MATCHING: size[-1] is icon->pos
        size[-1] = iconAnchor - iconPivot * iconSize;
        size[0] = iconSize;
    }
    icon->colour = g_feFade.m_white;
    icon->draw = (PFN_FeSpriteDraw)Draw2DImage;

    // the name of the medal, right-aligned
    {
        const wchar_t **label = (const wchar_t **)&g_textBank->strings[kRowString[index]];
        ((CHudSprite *)item->sprite)->SetPromptText(g_graphicsManager.m_font, TempVec2(CVec2(krRowsX, y)), TempVec2(CVec2(1.0f, 0.5f)), &g_feFade.m_white, kRowPrompt[index], 2, 0, 32.0f, *label, 0, 3.4028235e38f);
    }
}

// The text part of a HUD sprite (CHudSprite +0x20).
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          progress;                // +0x0C
    unsigned char  colourStyle;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  whiteness;                // +0x12
    unsigned char  ignoreSizeCodes;                // +0x13
    float          tableValue;          // +0x14 krPromptSizeTable[index]
};
extern const float krPromptSizeTable[3];  // 0x0054FE20
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);      // 0x5DFD0
void PromptDrawA(CHudSprite *spr, void *ctx);                           // 0x5AC20

// CHudSprite::SetPromptText (0x5AA60), inline: sets up a text with effects, `height` high and at most `maxWidth` wide.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 *pivot, const CVec4 *colour, int a, int b, int c,
                                             float height, int d, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->progress = 0.0f;
    view->colourStyle = (unsigned char)a;
    view->type = (char)c;
    view->whiteness = 0;
    view->ignoreSizeCodes = (unsigned char)d;
    view->tableValue = krPromptSizeTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;     // from the text's last corner
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    PFN_FeSpriteDraw fn = 0;
    switch (c) {
    case 0:
    case 1: fn = (PFN_FeSpriteDraw)PromptDrawA; break;
    }
    CVec2 offset = *pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// CFeTexDict::Alloc (0x1C6850) and CGt2dFrame::AddChild (0x1C1530), inline: a new sprite and a new node.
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
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(&parent->kids);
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
static __forceinline CFeSpriteDef *FeAllocInline(int parent, int layer)
{
    CFeBlock *block = FeTakeBlock(&g_feFade.m_texDict.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// Writes v at dst, with a minus sign when it is negative.
static __forceinline void FeWriteSigned(unsigned short *dst, int v)
{
    if (v < 0) {
        v = -v;
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, v, 0, 0);
}

// One title line of Show: in the middle of the screen, shrunk if it is too wide. Must stay a helper, as FeFooterLine.
static __forceinline void FeTitleLine(CFeSpriteDef **slot, const unsigned short *text, float y)
{
    // Pivot and position must be built again for the shrink.
    {
        CVec2 pivot(0.5f, 1.0f);
        CVec2 pos(krTitleX, y);
        ((CHudSprite *)*slot)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 0, krPromptTextSize, (const wchar_t *)text, 0, FLT_MAX);
    }
    static float limit = krMenuTotalWidth - krBarOverhang;
    CVec2 size = (*slot)->size;
    if (size.x > limit) {
        float ratio = limit / size.x;
        size.x = ratio * size.x;
        size.y = size.y * ratio;
        (*slot)->size = size;
        CVec2 pivot(0.5f, 1.0f);
        CVec2 offset = pivot * size;
        CVec2 pos(krTitleX, y);
        (*slot)->pos = pos - offset;
    }
}
// The line under the rows, higher up when `big`. pos.y must be set in both arms.
static __forceinline void FeFooterLine(CFeSpriteDef *spr, const unsigned short *text, bool big)
{
    CVec2 pivot(0.5f, 1.0f);
    CVec2 pos;
    pos.x = krPromptX;
    if (big)
        pos.y = krUpperPromptY;
    else
        pos.y = krLowerPromptY;
    FeInlinePromptText(spr, (CPromptTextView *)&spr->invSize, g_graphicsManager.m_font, (const wchar_t *)text, &pos, &pivot,
                       &g_feFade.m_white, 1, 1, 0, krPromptTextSize, 0, FLT_MAX);
}

// Must stay a wrapper: a direct call from Show changes the registers of WStrFormat.
static __forceinline void FeFormatByteTextW(const unsigned char *value, unsigned short *dst, const unsigned short *fmt)
{
    FeFormatByteText(value, dst, fmt);
}

// FUNCTION: 0x000c4ac0 ?Show@CB3EventSummaryComponent@@QAE_NH@Z
// Opens the briefing for a kind of event (`mode`, 1-20, from the game mode): the rows, the two lines of text and, where
// there is one, the line under them. The order of the statements in each case must stay.
bool CB3EventSummaryComponent::Show(int mode)
{
    const unsigned short *text[2];
    unsigned short *extra;              // the line under the rows; every case must set it
    int count;
    int i;                              // the row loops' counter (the title loop has its own)
    int stats[3];
    bool big = false;
    CB3StageLogic *gm;
    m_active = true;
    m_0B = false;
    int layer2 = m_layer + 2;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_singleMedal = false;
    m_root = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_root);

    switch (mode) {
    case 3:                             // beat the rival, win the car
        m_rows = 0;
        text[0] = g_textBank->strings[0x2590 / 4];
        text[1] = g_textBank->strings[0x2594 / 4];
        extra = 0;
        break;
    case 4:                             // the last one of each lap is out
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        text[0] = g_textBank->strings[0x25a0 / 4];
        text[1] = g_textBank->strings[0x25a4 / 4];
        extra = 0;
        break;
    case 5:                             // race series
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        text[0] = g_textBank->strings[0x25a8 / 4];
        text[1] = g_textBank->strings[0x25ac / 4];
        extra = 0;
        break;
    case 2:                             // takedowns
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            int v = g_raceState.racerPool[0].progress.takedownTargets[kRacerOrder[i]];
            FeWriteSigned(buf, v);
            BuildRow(i, buf, g_textBank->strings[0x3090 / 4], true);
        }
        FeSplitTitleText(g_textBank->strings[0x258c / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    case 1:                             // medal time on a single lap
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            g_feFade.m_strings.m_next += 10;
            float t = g_raceState.racerPool[0].progress.lapTimeTargets[kRacerOrder[i]];
            unsigned short *s = g_feFade.m_strings.AddTime(t);
            BuildRow(i, s, kRowBlanks, false);
        }
        FeSplitTitleText(g_textBank->strings[0x2588 / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    case 6:                             // crash event: three amounts of money, "CRASHBREAKER IN %1 WRECKS"
        g_vehicleModelSet.GetStats(&stats[2], &stats[1], &stats[0]);
        gm = g_game.current->mode;
        if (gm->IsCooperative())
            count = g_currentEvent->crashBreakerCars;
        else
            count = g_currentEvent->crashBreakerCars;
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FormatMoney(buf, stats[i]);
            BuildRow(i, buf, kRowBlank, false);
        }
        text[0] = g_textBank->strings[0x25b0 / 4];
        text[1] = g_textBank->strings[0x25b4 / 4];
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        break;
    case 7:
    case 11:
    case 16:                            // race through traffic
        FeSplitTitleText(g_textBank->strings[0x2584 / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        m_rows = 0;
        break;
    case 9:                             // the track's takedown record
        m_rows = 0;
        text[0] = g_textBank->strings[0x25c0 / 4];
        text[1] = g_textBank->strings[0x25c4 / 4];
        extra = 0;
        break;
    case 12: {                          // the last one left, or the first with g_takedownTarget takedowns
        const unsigned short *s = g_textBank->strings[0x306c / 4];
        int len = 0;
        while (s[len])
            len++;
        unsigned short *dst = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += len + 4;
        extra = 0;
        m_rows = 0;
        FeFormatByteTextW(&g_takedownTarget, dst, s);
        FeSplitTitleText(dst, (unsigned short **)&text[0], (unsigned short **)&text[1]);
        break;
    }
    case 17:                            // team takedowns: blue races, red chases
        m_rows = 0;
        text[0] = g_textBank->strings[0x25e8 / 4];
        text[1] = g_textBank->strings[0x25ec / 4];
        extra = 0;
        break;
    case 8:                             // the track's lap record
        m_rows = 0;
        text[0] = g_textBank->strings[0x25b8 / 4];
        text[1] = g_textBank->strings[0x25bc / 4];
        extra = 0;
        break;
    case 10:                            // the junction's record in crash money
        m_rows = 0;
        text[0] = g_textBank->strings[0x25c8 / 4];
        text[1] = g_textBank->strings[0x25cc / 4];
        count = g_currentEvent->crashBreakerCars;
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    case 13:
    case 18:                            // crash event as a team
        m_rows = 0;
        text[0] = g_textBank->strings[0x25d0 / 4];
        text[1] = g_textBank->strings[0x25d4 / 4];
        count = g_currentEvent->crashBreakerCars;
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    case 14:
    case 19:                            // crash event against each other
        m_rows = 0;
        text[0] = g_textBank->strings[0x25d8 / 4];
        text[1] = g_textBank->strings[0x25dc / 4];
        count = g_currentEvent->crashBreakerCars;
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    case 15:
    case 20: {                          // Crash Party: whose turn it is, "Get Ready!"
        m_rows = 0;
        int kind = g_turnBasedChallenge.m_race;
        if (g_onlineStage) {
            if (g_game.current->mode->IsCooperative())
                count = g_currentEvent->crashBreakerCars;
            else
                count = g_currentEvent->crashBreakerCars;
            text[0] = g_raceState.racerPool[0].progress.name;
        } else {
            int id;
            if (g_game.current->mode->IsCooperative()) {
                count = g_currentEvent->crashBreakerCars;
                id = kind + 0x242;
            } else {
                count = g_currentEvent->crashBreakerCars;
                id = kind + 0x2f4;
            }
            text[0] = g_textBank->strings[id];
        }
        text[1] = g_textBank->strings[0x1294 / 4];
        extra = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[0x308c / 4]);
        big = true;
        break;
    }
    default:
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        FeSplitTitleText(g_textBank->strings[0x2584 / 4], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    }

    // the two title lines (ONLY-MATCHING: the volatile read and the expressions with equal arms change no value)
    {
        int i = 0;
        CFeSpriteDef **slot = (CFeSpriteDef **)&m_texts[0];
        for (; i < 2; i++, slot++) {
            if (text[i]) {
                const unsigned short *line = *(const unsigned short *MATCH_VOLATILE *)&text[i ? i : i];
                if (*(line ? line : line)) {
                    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc((int)m_root, layer2);
                    *slot = spr;
                    float y;            // must be set whole in each arm
                    if (m_rows > 0)
                        y = (float)i * krPromptTextSize + krFirstLineY;
                    else
                        y = (float)i * krPromptTextSize + 220.0f;
                    const int k = i ? i : i;
                    FeTitleLine(slot, text[k], y);
                }
            }
        }
    }

    // the line under the rows
    if (extra) {
        CFeSpriteDef *spr = FeAllocInline((int)m_root, layer2);
        m_texts[2] = spr;
        FeFooterLine(spr, extra, big);
    }
    return true;
}

// FUNCTION: 0x000c5610
// Slot 0: fades the briefing with the menu while it opens or closes.
void CB3EventSummaryComponent::UpdateFrame(int arg)
{
    if (g_feFade.m_phase >= 2 && g_feFade.m_phase <= 4) {
        CVec4 colour = m_root->colour;
        colour.w = g_feFade.m_progress;
        m_root->colour = colour;
    }
}

#include "frontend/freeroot.h"             // FreeRootInline (0xC5670)

// FUNCTION: 0x000c5670 ?Release@CB3EventSummaryComponent@@UAEXXZ
// Slot 1: closes the briefing: frees its sprites and its node. m_singleMedal stands for another layout (three sprites from m_texts[3]
// on, one title line and one medal), which Show never makes: it sets m_singleMedal to false.
void CB3EventSummaryComponent::Release()
{
    int layer = m_layer;
    int layerB = 1 + layer;
    int layerA = layer + 2;
    m_active = false;
    if (m_singleMedal) {
        if (m_texts[3]) g_feFade.m_texDict.Free(layerA, m_texts[3]);
        if (m_texts[4]) g_feFade.m_texDict.Free(layerA, m_texts[4]);
        if (m_texts[5]) g_feFade.m_texDict.Free(layerA, m_texts[5]);
        if (m_texts[0]) { g_feFade.m_texDict.Free(layerA, m_texts[0]); m_texts[0] = 0; }
        if (m_texts[2]) { g_feFade.m_texDict.Free(layerA, m_texts[2]); m_texts[2] = 0; }
        if (m_items[0].medal) g_feFade.m_texDict.Free(layerB, m_items[0].medal);
        m_texts[4] = m_texts[3] = 0;
        m_texts[5] = 0;
        m_texts[0] = 0;
        m_texts[2] = 0;
        m_items[0].medal = 0;
    } else {
        CFeItem480 *item = m_items;
        for (int n = 3; n != 0; n--, item++) {
            if (item->sprite) {
                g_feFade.m_texDict.Free(layerA, item->sprite);
                item->sprite = 0;
            }
            int *pair = &item->pair.a;
            for (int k = 2; k != 0; k--, pair++) {
                if (*pair) {
                    g_feFade.m_texDict.FreeInline((void *)*pair, layerA);
                    *pair = 0;
                }
            }
            if (item->medal) {
                g_feFade.m_texDict.FreeInline(item->medal, layerB);
                item->medal = 0;
            }
            if (item->bar) {
                g_feFade.m_texDict.FreeInline(item->bar, layer);
                item->bar = 0;
            }
        }
        if (m_texts[0]) { g_feFade.m_texDict.FreeInline(m_texts[0], layerA); m_texts[0] = 0; }
        if (m_texts[1]) { g_feFade.m_texDict.FreeInline(m_texts[1], layerA); m_texts[1] = 0; }
        if (m_texts[2]) { g_feFade.m_texDict.FreeInline(m_texts[2], layerA); m_texts[2] = 0; }
    }
    FreeRootInline(m_root);
    m_root = 0;
}

// FUNCTION: 0x000c5a20
// Puts the font codes into a text and splits it in two lines: at the last space of its first `len` characters, or else at
// the next space after them.
void __stdcall FeSplitTitleText(const unsigned short *text, unsigned short **start, unsigned short **end)
{
    int len = 0;
    while (text[len])
        len++;
    int size = len * 2;
    unsigned short *dst = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += size;
    FormatTitleText(dst, text, size, false);
    unsigned short *p = dst + size / 2;
    while (*p != ' ' && p != dst)
        p--;
    if (p == dst) {
        p = dst + size / 2;
        while (*p != ' ' && *p != 0)
            p++;
        if (*p != 0)
            p = dst + size / 2;
    }
    *p = 0;
    *start = dst;
    *end = p + 1;
}

// FUNCTION: 0x000c5ac0
// Writes `fmt` at `dst` with the number `value` in the place of %1.
void FeFormatByteText(const unsigned char *value, unsigned short *dst, const unsigned short *fmt)
{
    char number[32];
    struct { UTF16 wide[30]; const UTF16 *extra; } t;
    t.extra = 0;
    sprintf(number, "%d", *value);
    Utf8ToUnicode(number, t.wide, 30);
    const UTF16 *arg = t.extra;
    if (!arg)
        arg = t.wide;
    WStrFormat(dst, fmt, arg, 0, 0, 0);
}

#include "core/vec2init.h"
SVec2Init g_summaryTextScaleData(1.2f, 1.2f);           // 0x00407010
