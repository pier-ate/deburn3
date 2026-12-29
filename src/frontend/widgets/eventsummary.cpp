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
#include "frontend/screenmgr.h"         // g_frontEndShared.m_phase
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "hud/timerwidget.h"            // FormatTitleText
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"                // Draw2DImage
#include "frontend/scrollbar.h"           // g_iconRects, g_feSharedIconTextures
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText, g_hudGridBottom/Left
#include "core/textbank.h"
#include "frontend/online/lobbypage.h"                  // g_frontEndShared.m_selected
#include <float.h>
#include "frontend/fetext.h"              // FormatMoney, g_frontEndShared.m_strings
#include "score/crashmessage.h"           // FormatInt
#include "world/eventmarkers.h"           // g_eventMarkers
#include "vehicle/snapshotbuffer.h"       // g_session
#include "gamemodes/gamemode.h"           // CB3StageLogic::IsCooperative
#include "game/racers.h"                  // g_raceState
#include "game/b3game.h"                  // g_game
#include "app/racetask.h"                 // g_currentEvent, g_onlineStage
#include "track/racetasks.h"              // g_turnBasedChallenge
#include "render/graphicsmgr.h"
#include "cg1/twod.h"                     // g_2dCorners

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory (tried: with
// other names for krRowsX and krNameX the two change places in the full link, i81).
const float krTargetTextSize  = 40.0f;
const float krFirstLineY     = 140.0f;
const float krLowerPromptY   = 400.0f;
const float krUpperPromptY   = 360.0f;
const float krSummaryLeft    = 170.0f;
const float krLabelGap       = 5.0f;
const float krFirstRowY      = 210.0f;
const float krPromptWidth    = 330.0f;
const float krTwoRowsHeight = 120.0f;
const float krBarOverhang    = 60.0f;
const float krIconGap        = 5.0f;
const float krLineTextSize = 36.0f;
const float krIconSize       = 32.0f;
const float krIconRowHeight  = 40.0f;
const float krRowTextSize    = 28.0f;
const float krBarHeight      = 30.0f;
const float krMedalSize      = 50.0f;

const float krTitleX = krMenuTotalWidth * 0.5f;                         // 0x005705D8 320
const float krPromptX = krMenuTotalWidth * 0.5f;                        // 0x005705AC 320: middle of the line under the rows
const float krRowTrackNameCentreX = krTitleX;                           // 0x00570640 320
const float krLineAnchorY = krFirstLineY;                               // 0x00570568 140
const float krCarX = krTitleX;                                          // 0x00570598 320
const float krRowCarRowY = krLineAnchorY + krTargetTextSize * 2.0f;      // 0x005705E8 220
const float krTitleTargetX = krTitleX;                                  // 0x00570574 320
const float krGoalPosY = krRowCarRowY + krTargetTextSize;                // 0x00570570 260
const float krRowX = krMenuTotalWidth * 0.5f;                           // 0x005705A0 320
const float krRowGroupHeight = krTwoRowsHeight;                        // 0x00570600 120
const float krTitleEntryStepYPixels = krRowGroupHeight * 0.5f;          // 0x005705F8 60: from one row to the next
const float krRowsX = krSummaryLeft + krMedalSize;                      // 0x00570604 220: right edge of the medal's name
const float krNameX = krRowsX;                                          // 0x005705B8 220: middle of the medal (not of its name)
const float krLinePosX = krNameX;                                       // 0x00570638 220: left end of the bar
const float krTextX = krLinePosX + krTargetTextSize * 2.0f;              // 0x005705CC 300: left edge of the target

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants295(float r) { return r * krPromptWidth + r * krIconGap + r * krIconSize + r * krIconRowHeight + r * krPopupWidth; }


// FUNCTION: 0x000c4620
void CB3EventSummaryComponent::Init()
{
    Register(3);
    for (int i = 0; i < 3; i++) {
        // must go through a pointer
        CEventSummaryRow *it = &m_items[i];
        it->medalName = 0;
        it->medal = 0;
        memset(&it->pair, 0, sizeof(it->pair));
        it->bar = 0;
    }
    // m_texts[0..1] is probably a CEventSummaryTexts of its own; it must be cleared as one
    ((CEventSummaryTexts *)m_texts)->Clear();
    m_texts[2] = 0;
    m_texts[3] = 0;
    m_texts[4] = 0;
    m_texts[5] = 0;
    m_root = 0;
}

#include "core/vec2init.h"
extern SVec2Init g_summaryTextScaleData;  // 0x00407010 (1.2, 1.2): for the scale of the row texts
#define g_summaryTextScale ((CVec2 &)g_summaryTextScaleData)
// The tables of the three rows: gold, silver, bronze. The targets themselves are stored bronze first (kTargetOrder).
static const signed char kRowIcon[4] = { 14, 15, 16, 0 };          // 0x396668
static const signed char kTargetOrder[4] = { 2, 1, 0, 0 };          // 0x39666C
static const signed char kRowPrompt[4] = { 1, 2, 3, 0 };           // 0x396670
static const int kRowString[6] = { TEXT_TARGET_GOLD, TEXT_TARGET_SILVER, TEXT_TARGET_BRONZE, TEXT_TARGET_1ST_PLACE, TEXT_TARGET_2ND_PLACE, TEXT_TARGET_3RD_PLACE };   // 0x396674 "GOLD!", "SILVER!", "BRONZE!"; from 0x396680 "st PLACE", "nd PLACE", "rd PLACE"
extern const wchar_t kRowBlanks[] = L"            ";                // 0x0039668C
extern const wchar_t kRowBlank[] = L" ";                            // 0x003966A8

// Places the bar behind a row: how wide its two textured ends are (38 and 19 pixels of a texture that is 32 high, as in
// totalwins.cpp) for the current HUD grid, then position, size and colour.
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
    CEventSummaryRow *item = &m_items[index];
    float y = (float)index * krTitleEntryStepYPixels + krFirstRowY;
    item->bar = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
    item->medal = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer1);
    int *pair = &item->pair.a;
    for (int k = 2; k != 0; k--, pair++)
        *pair = (int)g_frontEndShared.m_spritePool.Alloc((int)m_root, layer2);
    item->medalName = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer2);

    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 anchor(krTextX, y);
        CFeSpriteDef *s = (CFeSpriteDef *)item->pair.a;
        s->SetupFontText(krTargetTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_caption, caption, g_2dTextDraw[2]);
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
        t->SetupFontText(krRowTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_selected, value, g_2dTextDraw[2]);
        *(CVec2 *)&t->textScale = g_summaryTextScale / t->size;
    }

    // the bar behind both texts
    CFeSpriteDef *r = (CFeSpriteDef *)item->pair.b;
    float w = r->size.x + r->pos.x - krLinePosX + krBarOverhang;
    SetSplitBar((CFeSpriteDef *)item->bar, CVec2(krLinePosX, y), CVec2(0.0f, 0.5f), CVec2(w, krBarHeight),
                g_frontEndShared.m_white);

    // the medal
    CFeSpriteDef *icon = (CFeSpriteDef *)item->medal;
    ((struct CTexture **)icon)[0x30 / 4] = g_feSharedIconTextures[kRowIcon[index]];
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
    icon->colour = g_frontEndShared.m_white;
    icon->draw = (PFN_FeSpriteDraw)Draw2DImage;

    // the name of the medal, right-aligned
    {
        const wchar_t **label = (const wchar_t **)&g_textBank->strings[kRowString[index]];
        ((CHudSprite *)item->medalName)->SetPromptText(g_graphicsManager.m_font, TempVec2(CVec2(krRowsX, y)), TempVec2(CVec2(1.0f, 0.5f)), &g_frontEndShared.m_white, kRowPrompt[index], 2, 0, 32.0f, *label, 0, 3.4028235e38f);
    }
}

#include "hud/prompttext.h"             // CPromptTextView, MeasurePromptText, PromptDrawPlain

// CHudSprite::SetPromptText (0x5AA60), inline: sets up a text with effects, `height` high and at most `maxWidth` wide.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 *pivot, const CVec4 *colour, int colourStyle, int sizeIndex, int type,
                                             float height, int ignoreSizeCodes, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->progress = 0.0f;
    view->colourStyle = (unsigned char)colourStyle;
    view->type = (char)type;
    view->whiteness = 0;
    view->ignoreSizeCodes = (unsigned char)ignoreSizeCodes;
    view->letterWidth = krPromptSizeTable[sizeIndex];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int corners = MeasurePromptText(&unit, view);
    float widthFactor;
    if (corners > 0) {
        widthFactor = g_2dCorners[corners - 1].x - (0.5f - g_2dCorners[corners - 1].y) * 0.4f;  // from the text's last corner
        if (widthFactor <= 0.0f)
            widthFactor = 1.0f;
    } else
        widthFactor = 1.0f;
    size.x = widthFactor * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->letterWidth *= ratio;
        widthFactor = ratio * widthFactor;
        size.x = maxWidth;
    }
    view->scale = 1.0f / widthFactor;
    PFN_FeSpriteDraw fn = 0;
    switch (type) {
    case PROMPTTYPE_STILL:
    case PROMPTTYPE_TURNING: fn = (PFN_FeSpriteDraw)PromptDrawPlain; break;
    }
    CVec2 offset = *pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// CFeSpritePool::Alloc (0x1C6850) and CGt2dFrame::AddChild (0x1C1530), inline: a new sprite and a new node.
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
    CFeBlock *block = FeTakeBlock(&g_frontEndShared.m_spritePool.m_layers[layer].blocks);
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    spr->node = (CGt2dFrame *)parent;
    return spr;
}

#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// Writes `number` at dst, with a minus sign when it is negative.
static __forceinline void FeWriteSigned(unsigned short *dst, int number)
{
    if (number < 0) {
        number = -number;
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, number, 0, 0);
}

// One title line of Show: in the middle of the screen, shrunk if it is too wide. Must stay a helper, as FeFooterLine.
static __forceinline void FeTitleLine(CFeSpriteDef **slot, const unsigned short *text, float y)
{
    // Pivot and position must be built again for the shrink.
    {
        CVec2 pivot(0.5f, 1.0f);
        CVec2 pos(krTitleX, y);
        ((CHudSprite *)*slot)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_frontEndShared.m_white, 1, 1, 0, krLineTextSize, (const wchar_t *)text, 0, FLT_MAX);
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
// The line under the rows, 40 pixels higher when there are none (`noRows`). pos.y must be set in both arms.
static __forceinline void FeFooterLine(CFeSpriteDef *spr, const unsigned short *text, bool noRows)
{
    CVec2 pivot(0.5f, 1.0f);
    CVec2 pos;
    pos.x = krPromptX;
    if (noRows)
        pos.y = krUpperPromptY;
    else
        pos.y = krLowerPromptY;
    FeInlinePromptText(spr, (CPromptTextView *)&spr->invSize, g_graphicsManager.m_font, (const wchar_t *)text, &pos, &pivot,
                       &g_frontEndShared.m_white, 1, 1, 0, krLineTextSize, 0, FLT_MAX);
}

// Must stay a wrapper: a direct call from Show changes the registers of WStrFormat.
static __forceinline void FeFormatByteTextW(const unsigned char *value, unsigned short *dst, const unsigned short *fmt)
{
    FeFormatByteText(value, dst, fmt);
}

// FUNCTION: 0x000c4ac0 ?Show@CB3EventSummaryComponent@@QAE_NH@Z
// Opens the briefing for a kind of event (`mode`: EVENTTITLE_, from the game mode's GetTitleType): the rows, the two lines of text and, where
// there is one, the line under them. The order of the statements in each case must stay.
bool CB3EventSummaryComponent::Show(int mode)
{
    const unsigned short *text[2];
    unsigned short *extra;              // the line under the rows; every case must set it
    int count;
    int i;                              // the row loops' counter (the title loop has its own)
    int stats[3];
    bool footerHigher = false;          // the line under the rows stands higher, as there are none
    CB3StageLogic *gm;
    m_active = true;
    m_0B = false;
    int layer2 = m_layer + 2;
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_singleMedal = false;
    m_root = (CFeSpriteDef *)FeAddChildInline(root);
    FeResetRect(m_root);

    // Each kind of event makes its rows and names its goal in two lines.
    switch (mode) {
    case EVENTTITLE_FACE_OFF:           // beat the rival, win the car
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_BEAT_YOUR_RIVAL];
        text[1] = g_textBank->strings[TEXT_GOAL_BLANK];
        extra = 0;
        break;
    case EVENTTITLE_ELIMINATOR:         // the last one of each lap is out
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        text[0] = g_textBank->strings[TEXT_GOAL_ELIMINATOR_1];
        text[1] = g_textBank->strings[TEXT_GOAL_ELIMINATOR_2];
        extra = 0;
        break;
    case EVENTTITLE_GRAND_PRIX:         // race series
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        text[0] = g_textBank->strings[TEXT_GOAL_GRAND_PRIX_1];
        text[1] = g_textBank->strings[TEXT_GOAL_GRAND_PRIX_2];
        extra = 0;
        break;
    case EVENTTITLE_ROAD_RAGE:          // takedowns
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 10;
            int target = g_raceState.racerPool[0].progress.takedownTargets[kTargetOrder[i]];
            FeWriteSigned(buf, target);
            BuildRow(i, buf, g_textBank->strings[TEXT_TARGET_TAKEDOWNS], true);
        }
        FeSplitTitleText(g_textBank->strings[TEXT_GOAL_WIN_TAKEDOWNS], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    case EVENTTITLE_BURNING_LAP:        // medal time on a single lap
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            g_frontEndShared.m_strings.m_next += 10;
            float medalTime = g_raceState.racerPool[0].progress.lapTimeTargets[kTargetOrder[i]];
            unsigned short *timeText = g_frontEndShared.m_strings.AddTime(medalTime);
            BuildRow(i, timeText, kRowBlanks, false);
        }
        FeSplitTitleText(g_textBank->strings[TEXT_GOAL_BEAT_MEDAL_TIME], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        break;
    case EVENTTITLE_CRASH:              // crash event: three amounts of money, "CRASHBREAKER IN %1 WRECKS"
        g_eventMarkers.GetMedalLimits(&stats[2], &stats[1], &stats[0]);
        gm = g_game.current->mode;
        if (gm->IsCooperative())
            count = g_currentEvent->m_crashBreakerCars;
        else
            count = g_currentEvent->m_crashBreakerCars;
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 10;
            FormatMoney(buf, stats[i]);
            BuildRow(i, buf, kRowBlank, false);
        }
        text[0] = g_textBank->strings[TEXT_GOAL_CRASH_1];
        text[1] = g_textBank->strings[TEXT_GOAL_CRASH_2];
        extra = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[TEXT_CRASHBREAKER_IN_WRECKS]);
        break;
    case EVENTTITLE_SINGLE_RACE:
    case EVENTTITLE_SPLIT_RACE:
    case EVENTTITLE_ONLINE_RACE:        // race through traffic
        FeSplitTitleText(g_textBank->strings[TEXT_GOAL_WIN_THE_RACE], (unsigned short **)&text[0], (unsigned short **)&text[1]);
        extra = 0;
        m_rows = 0;
        break;
    case EVENTTITLE_SINGLE_ROAD_RAGE:   // the track's takedown record
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_TAKEDOWN_RECORD_1];
        text[1] = g_textBank->strings[TEXT_GOAL_TAKEDOWN_RECORD_2];
        extra = 0;
        break;
    case EVENTTITLE_SPLIT_ROAD_RAGE: {  // the last one left, or the first with g_takedownTarget takedowns
        const unsigned short *fmt = g_textBank->strings[TEXT_LAST_STANDING_OR_TAKEDOWNS];
        int len = 0;
        while (fmt[len])
            len++;
        unsigned short *dst = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += len + 4;
        extra = 0;
        m_rows = 0;
        FeFormatByteTextW(&g_takedownTarget, dst, fmt);
        FeSplitTitleText(dst, (unsigned short **)&text[0], (unsigned short **)&text[1]);
        break;
    }
    case EVENTTITLE_ONLINE_ROAD_RAGE:   // team takedowns: blue races, red chases
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_ONLINE_ROAD_RAGE_1];
        text[1] = g_textBank->strings[TEXT_GOAL_ONLINE_ROAD_RAGE_2];
        extra = 0;
        break;
    case EVENTTITLE_TIME_ATTACK:        // the track's lap record
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_LAP_RECORD_1];
        text[1] = g_textBank->strings[TEXT_GOAL_LAP_RECORD_2];
        extra = 0;
        break;
    case EVENTTITLE_SINGLE_CRASH:       // the junction's record in crash money
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_CRASH_RECORD_1];
        text[1] = g_textBank->strings[TEXT_GOAL_CRASH_RECORD_2];
        count = g_currentEvent->m_crashBreakerCars;
        extra = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[TEXT_CRASHBREAKER_IN_WRECKS]);
        footerHigher = true;
        break;
    case EVENTTITLE_TEAM_CRUSH:
    case EVENTTITLE_ONLINE_TEAM_CRUSH:  // crash event as a team
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_TEAM_CRUSH_1];
        text[1] = g_textBank->strings[TEXT_GOAL_TEAM_CRUSH_2];
        count = g_currentEvent->m_crashBreakerCars;
        extra = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[TEXT_CRASHBREAKER_IN_WRECKS]);
        footerHigher = true;
        break;
    case EVENTTITLE_DOUBLE_IMPACT:
    case EVENTTITLE_ONLINE_DOUBLE_IMPACT:   // crash event against each other
        m_rows = 0;
        text[0] = g_textBank->strings[TEXT_GOAL_DOUBLE_IMPACT_1];
        text[1] = g_textBank->strings[TEXT_GOAL_DOUBLE_IMPACT_2];
        count = g_currentEvent->m_crashBreakerCars;
        extra = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[TEXT_CRASHBREAKER_IN_WRECKS]);
        footerHigher = true;
        break;
    case EVENTTITLE_CRASH_PARTY:
    case EVENTTITLE_ONLINE_CRASH_PARTY: {   // whose turn it is, "Get Ready!"
        m_rows = 0;
        int player = g_turnBasedChallenge.m_player;
        if (g_onlineStage) {
            if (g_game.current->mode->IsCooperative())
                count = g_currentEvent->m_crashBreakerCars;
            else
                count = g_currentEvent->m_crashBreakerCars;
            text[0] = g_raceState.racerPool[0].progress.name;
        } else {
            int id;
            if (g_game.current->mode->IsCooperative()) {
                count = g_currentEvent->m_crashBreakerCars;
                id = player + TEXT_TEAM_1;
            } else {
                count = g_currentEvent->m_crashBreakerCars;
                id = player + TEXT_PLAYER1;
            }
            text[0] = g_textBank->strings[id];
        }
        text[1] = g_textBank->strings[TEXT_GET_READY];
        extra = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 20;
        FormatInt(&count, extra, g_textBank->strings[TEXT_CRASHBREAKER_IN_WRECKS]);
        footerHigher = true;
        break;
    }
    default:                            // EVENTTITLE_RACE: a medal for each of the first three places
        m_rows = 3;
        for (i = 0; i < m_rows; i++) {
            unsigned short *buf = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 10;
            FeWriteSigned(buf, i + 1);
            BuildRow(i, buf, g_textBank->strings[kRowString[3 + i]], false);
        }
        FeSplitTitleText(g_textBank->strings[TEXT_GOAL_WIN_THE_RACE], (unsigned short **)&text[0], (unsigned short **)&text[1]);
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
                    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer2);
                    *slot = spr;
                    float y;            // must be set whole in each arm
                    if (m_rows > 0)
                        y = (float)i * krLineTextSize + krFirstLineY;
                    else
                        y = (float)i * krLineTextSize + 220.0f;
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
        FeFooterLine(spr, extra, footerHigher);
    }
    return true;
}

// FUNCTION: 0x000c5610
// Slot 0: fades the briefing with the menu while it opens or closes.
void CB3EventSummaryComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase >= CFrontEndShared::PHASE_FADE_IN && g_frontEndShared.m_phase <= CFrontEndShared::PHASE_BACK) {
        CVec4 colour = m_root->colour;
        colour.w = g_frontEndShared.m_progress;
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
        if (m_texts[3]) g_frontEndShared.m_spritePool.Free(layerA, m_texts[3]);
        if (m_texts[4]) g_frontEndShared.m_spritePool.Free(layerA, m_texts[4]);
        if (m_texts[5]) g_frontEndShared.m_spritePool.Free(layerA, m_texts[5]);
        if (m_texts[0]) { g_frontEndShared.m_spritePool.Free(layerA, m_texts[0]); m_texts[0] = 0; }
        if (m_texts[2]) { g_frontEndShared.m_spritePool.Free(layerA, m_texts[2]); m_texts[2] = 0; }
        if (m_items[0].medal) g_frontEndShared.m_spritePool.Free(layerB, m_items[0].medal);
        m_texts[4] = m_texts[3] = 0;
        m_texts[5] = 0;
        m_texts[0] = 0;
        m_texts[2] = 0;
        m_items[0].medal = 0;
    } else {
        CEventSummaryRow *item = m_items;
        for (int n = 3; n != 0; n--, item++) {
            if (item->medalName) {
                g_frontEndShared.m_spritePool.Free(layerA, item->medalName);
                item->medalName = 0;
            }
            int *pair = &item->pair.a;
            for (int k = 2; k != 0; k--, pair++) {
                if (*pair) {
                    g_frontEndShared.m_spritePool.FreeInline((void *)*pair, layerA);
                    *pair = 0;
                }
            }
            if (item->medal) {
                g_frontEndShared.m_spritePool.FreeInline(item->medal, layerB);
                item->medal = 0;
            }
            if (item->bar) {
                g_frontEndShared.m_spritePool.FreeInline(item->bar, layer);
                item->bar = 0;
            }
        }
        if (m_texts[0]) { g_frontEndShared.m_spritePool.FreeInline(m_texts[0], layerA); m_texts[0] = 0; }
        if (m_texts[1]) { g_frontEndShared.m_spritePool.FreeInline(m_texts[1], layerA); m_texts[1] = 0; }
        if (m_texts[2]) { g_frontEndShared.m_spritePool.FreeInline(m_texts[2], layerA); m_texts[2] = 0; }
    }
    FreeRootInline(m_root);
    m_root = 0;
}

// FUNCTION: 0x000c5a20
// Puts the font codes into a text and splits it in two lines: at the last space of its first `len` characters, where `len` is
// the length without the codes. Without a space there it is cut after them if a space follows somewhere (the character at the
// cut is lost), else not at all.
void __stdcall FeSplitTitleText(const unsigned short *text, unsigned short **line1, unsigned short **line2)
{
    int len = 0;
    while (text[len])
        len++;
    int size = len * 2;
    unsigned short *dst = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += size;
    FormatTitleText(dst, text, size, false);
    unsigned short *cut = dst + size / 2;
    while (*cut != ' ' && cut != dst)
        cut--;
    if (cut == dst) {
        cut = dst + size / 2;
        while (*cut != ' ' && *cut != 0)
            cut++;
        if (*cut != 0)
            cut = dst + size / 2;
    }
    *cut = 0;
    *line1 = dst;
    *line2 = cut + 1;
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
