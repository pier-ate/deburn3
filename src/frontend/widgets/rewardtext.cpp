// The text over the reward movies (g_widgetMgr+0x6868): "CONGRATULATIONS", one or two lines that say what was won, and for
// a car (mode 7) its name with "UNLOCKED!". Each of the five texts comes in at its own time, with a sound.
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
#include "core/consts/layout.h"
#include "frontend/rewardtext.h"
#include "frontend/femisc.h"
#include "render/trails.h"
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "audio/sfxplayer.h"
#include "frontend/fecommon.h"
#include "frontend/fetally.h"           // CHudSprite
#include "frontend/scrollbar.h"         // CFeSprite::SetText
#include "frontend/fesprite.h"          // g_frontEndShared.m_text
#include "core/textbank.h"
#include <stddef.h>
#include <float.h>
#include "core/conv.h"                  // MATCH_VOLATILE
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
#include "cg1/twod.h"                   // g_2dCorners
#include "frontend/widgetmgr.h"         // CB3BackgroundComponent (Init)
#include "frontend/screenmgr.h"         // CB3MoviePage::KIND_
#include "cg1/xmvmovie.h"               // MOVIESTATE_

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krTitleTextSize    = 40.0f;
const float krLineTextSize     = 24.0f;
const float krLineSpacing      = 26.0f;
const float krUnlockedTextSize = 26.0f;
const float krLateStart        = 4.0f;
const float krFullLength       = 1.0f;
extern const float krStayTimes[5] = { 2.5f, 2.0f, 2.0f, -1.0f, -1.0f }; // how long each text stays (Setup writes the same numbers at +0x5C); -1 = for good
// For each text: how long it takes to appear (0x3956E0), and its layer (0x395708).
static const float kLayoutFadeTime[5] = { 0.3f, 0.3f, 0.3f, 0.25f, 0.6f };
extern const float krCarStayTimes[5] = { 2.5f, 2.0f, 2.0f, -1.0f, -1.0f }; // the same for mode 7
static const unsigned char kLayoutLayer[5] = { 0, 0, 0, 1, 1 };
extern const int g_tourInviteTexts[3][2] = { { 2871, 2872 }, { 2873, 2874 }, { 2875, 2876 } }; // 0x00395710 mode 3: invited to an event in the USA, Europe, the Far East
extern const int g_tourCompletedTexts[3] = { TEXT_RACE_TOUR_COMPLETED, TEXT_CRASH_TOUR_COMPLETED, TEXT_NONE };   // 0x00395728 mode 8: Race Tour or Crash Tour completed

const CVec2 kTitlePosition(320.0f, 180.0f);                             // 0x004065A0
const CVec2 kFirstLinePosition(320.0f, 220.0f);                         // 0x004065A8
const CVec2 kLineStep(0.0f, 26.0f);                                     // 0x004065B0
const CVec2 kUnlockedPosition(krMenuPageRightEdge - 16.0f, 330.0f);     // 0x004065B8 594
const CVec2 kCarNamePosition(krMenuPageRightEdge - 16.0f, 380.0f);      // 0x004065C0 594
const float krMessageBlinkScale = krTwoPi * 0.6f;                       // 0x0056FCA0 3.76991
const float krLateSpan = krFullLength * 7.0f;                           // 0x0056FC58 7
const float krTotalWindow = krLateSpan + 2.0f;                          // 0x0056FCA4 9
const float krCarStartTimes[5] = { 0.5f, 1.0f, 1.0f, krLateSpan + 1.8f, krLateSpan + 1.0f }; // 0x0041919C, mode 7; the last two 8.8 8
const float krStartTimes[5] = { 1.0f, 1.5f, 1.5f, krLateSpan + 1.8f, krLateSpan + 1.0f }; // 0x00419188; the last two 8.8 8

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain numbers
// in the code below and must stay so.
inline float UnplacedConstants283(float r) { return r * krLineSpacing + r * krLateStart + r * krPopupWidth; }

extern const int g_tourInviteTexts[][2];       // 0x395710
extern const int g_tourCompletedTexts[];          // 0x395728
extern const int g_carTextIds[];        // 0x39FFB8 text id per car index


// FUNCTION: 0x000b8850
// Opens the text for reward `mode` (CB3MoviePage::KIND_, see BuildTexts); `arg` = which car, tour or lap, for a special
// event its region (the other kinds don't read it). Sets when each text comes and how long it stays: for a new event or
// tour lap the first three come 4 s later.
bool CB3AwardTextComponent::Setup(int mode, int arg)
{
    m_mode = mode;
    m_active = true;
    m_0B = false;
    m_time = 0.0f;
    m_which = arg;
    for (int i = 0; i < 5; i++)
        m_played[i] = false;        // must be a loop
    const float *starts = krStartTimes;
    float *times = m_startTime;     // times[5] on is m_stayTime; must go through one pointer
    if (m_mode == CB3MoviePage::KIND_CAR) {
        const float *carStarts = krCarStartTimes;
        times[0] = carStarts[0];
        times[5] = 2.5f;
        times[1] = carStarts[1];
        times[6] = 2.0f;
        times[2] = carStarts[2];
        times[7] = 2.0f;
        times[3] = carStarts[3];
        times[8] = -1.0f;
        float last = carStarts[4];
        times[9] = -1.0f;
        float length = krTotalWindow;
        times[4] = last;
        m_length = length;
        BuildTexts();
        return true;
    }
    times[0] = starts[0];
    times[5] = 2.5f;
    times[1] = starts[1];
    times[6] = 2.0f;
    times[2] = starts[2];
    times[7] = 2.0f;
    times[3] = starts[3];
    times[8] = -1.0f;
    times[4] = starts[4];
    times[9] = -1.0f;
    m_length = krFullLength;
    if (m_mode == CB3MoviePage::KIND_SPECIAL_EVENT || m_mode == CB3MoviePage::KIND_CRASH_TOUR ||
        m_mode == CB3MoviePage::KIND_REGION_CRASH || m_mode == CB3MoviePage::KIND_REGION) {
        times[0] += 4.0f;
        times[1] += 4.0f;
        times[2] += 4.0f;
    }
    BuildTexts();
    return true;
}

// FUNCTION: 0x000b89e0
// Slot 0: moves the texts on, but only once the movie is open; a car has no movie. `arg` holds the frame time as a
// float.
void CB3AwardTextComponent::UpdateFrame(int arg)
{
    if (m_mode == CB3MoviePage::KIND_CAR || g_movieState == MOVIESTATE_DONE) {
        m_time += *(float *)&arg;
        Layout();
    }
}

// FUNCTION: 0x000b8a10
// Slot 1: takes the five texts off the screen.
void CB3AwardTextComponent::Release()
{
    m_active = false;
    for (int i = 0; i < 3; i++) {
        if (m_sprites[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_sprites[i], m_layer);
            m_sprites[i] = 0;
        }
    }
    if (m_sprites[3]) {
        g_frontEndShared.m_spritePool.FreeInline(m_sprites[3], m_layer + 1);
        m_sprites[3] = 0;
    }
    if (m_sprites[4]) {
        g_frontEndShared.m_spritePool.FreeInline(m_sprites[4], m_layer + 1);
        m_sprites[4] = 0;
    }
}

#include "hud/prompttext.h"             // CPromptTextView, MeasurePromptText, PromptDrawPlain

// CHudSprite::SetPromptText (0x5AA60), inline: sets up a text with effects, `height` high and at most `maxWidth` wide.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 &pivot, const CVec4 *colour, int colourStyle, int sizeIndex, int type,
                                             float height, float sizeY, int ignoreSizeCodes, float maxWidth)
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
    size.y = sizeY;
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
    CVec2 offset = pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// The two kinds of text with the vectors as references, so that they need no names; that must stay.
static __forceinline void PromptTextRef(CHudSprite *spr, const wchar_t *text, const CVec2 &pos, const CVec2 &pivot,
                                        int type, float height)
{
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_frontEndShared.m_white, 1, 1, type, height, text, 0, FLT_MAX);
}
static __forceinline void TitleTextRef(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const unsigned short *text)
{
    spr->SetText(&pos, &pivot, &g_frontEndShared.m_text, &g_frontEndShared.m_text2, 26.0f, 1.5f, text, FETEXT_OUTLINE | FETEXT_NARROW, FLT_MAX);
}

// FUNCTION: 0x000b8bc0 ?BuildTexts@CB3AwardTextComponent@@QAEXXZ
// Makes the texts, still invisible: "CONGRATULATIONS", the two lines, and for a car its name with "UNLOCKED!".
void CB3AwardTextComponent::BuildTexts()
{
    int carName = TEXT_NONE;
    int line1 = TEXT_NONE;
    int line2 = TEXT_NONE;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    switch (m_mode) {
    case CB3MoviePage::KIND_TAKEDOWN_TARGET:    // a takedown trophy
        line1 = TEXT_YOU_WON_A_TAKEDOWN_TROPHY;
        break;
    case CB3MoviePage::KIND_SIGNATURE:          // a photo for the album
        line1 = TEXT_YOU_GOT_A_NEW_SNAPSHOT;
        line2 = TEXT_FOR_YOUR_PHOTO_ALBUM;
        break;
    case CB3MoviePage::KIND_SPECIAL_EVENT:
        line1 = g_tourInviteTexts[m_which][0];
        line2 = g_tourInviteTexts[m_which][1];
        break;
    case CB3MoviePage::KIND_POSTCARD:
        line1 = TEXT_YOU_COLLECTED_A;
        line2 = TEXT_COLLECTED_POSTCARD;
        break;
    case CB3MoviePage::KIND_HEADLINE:
        line1 = TEXT_CRASH_MADE_HEADLINE_NEWS;
        break;
    case CB3MoviePage::KIND_UNLOCKED_FILM:      // a tour completed
        line1 = g_tourCompletedTexts[m_which];
        break;
    case CB3MoviePage::KIND_CAR:
        if (m_which > -1)
            carName = g_carTextIds[m_which];
        else
            carName = TEXT_UNKNOWN_TRACK_CAPITALS;
        line1 = TEXT_A_NEW_CAR_HAS_BEEN_DELIVERED;
        line2 = TEXT_TO_YOUR_GARAGE;
        break;
    case CB3MoviePage::KIND_CRASH_TOUR:         // a lap of the Crash Tour
        if (m_which == 3)
            line1 = TEXT_FOURTH_CRASH_TOUR_LAP_COMPLETED;
        else
            line1 = m_which * 2 + TEXT_FIRST_CRASH_TOUR_LAP_COMPLETED;
        line2 = line1 + 1;
        break;
    case CB3MoviePage::KIND_REGION:
    case CB3MoviePage::KIND_REGION_CRASH:       // an event on another continent
        line1 = TEXT_UNLOCKED_A_NEW_EVENT;
        line2 = TEXT_ON_ANOTHER_CONTINENT;
        break;
    }
    // "CONGRATULATIONS" and the lines under it; Layout lets the lines grow around the place and size kept here
    m_sprites[LINE_CONGRATULATIONS] = g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    m_sprites[LINE_WHAT_1] = g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    {
        CFeSpriteDef *spr = m_sprites[LINE_CONGRATULATIONS];
        FeInlinePromptText(spr, (CPromptTextView *)&spr->invSize, g_graphicsManager.m_font,
                           (const wchar_t *)g_textBank->strings[TEXT_CONGRATULATIONS], &kTitlePosition, CVec2(0.5f, 0.5f),
                           &g_frontEndShared.m_white, PROMPTSTYLE_GOLD, 1, PROMPTTYPE_TURNING, krTitleTextSize, krTitleTextSize, 0,
                           FLT_MAX);
    }
    PromptTextRef((CHudSprite *)m_sprites[LINE_WHAT_1], (const wchar_t *)g_textBank->strings[line1], kFirstLinePosition, CVec2(0.5f, 0.5f),
                  PROMPTTYPE_STILL, krLineTextSize);
    m_linePosition[0] = m_sprites[LINE_WHAT_1]->pos;
    m_lineSize[0] = m_sprites[LINE_WHAT_1]->size;
    if (line2 != TEXT_NONE) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(root, m_layer);
        m_sprites[LINE_WHAT_2] = spr;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos;
        pos = kFirstLinePosition + kLineStep;      // the order must stay
        // ONLY-MATCHING: equal arms
        PromptTextRef((CHudSprite *)spr,
                      (const wchar_t *)(root ? g_textBank->strings[line2] : g_textBank->strings[line2]), pos, pivot,
                      PROMPTTYPE_STILL, krLineTextSize);
        m_linePosition[1] = m_sprites[LINE_WHAT_2]->pos;
        m_lineSize[1] = m_sprites[LINE_WHAT_2]->size;
    }
    // the car's name at the right, "UNLOCKED!" above it
    if (carName != TEXT_NONE) {
        m_sprites[LINE_CAR_NAME] = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        m_sprites[LINE_UNLOCKED] = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
        TitleTextRef((CFeSprite *)m_sprites[LINE_CAR_NAME], kCarNamePosition, CVec2(1.0f, 1.0f), g_textBank->strings[carName]);
        PromptTextRef((CHudSprite *)m_sprites[LINE_UNLOCKED], (const wchar_t *)g_textBank->strings[TEXT_UNLOCKED], kUnlockedPosition,
                      CVec2(0.5f, 0.5f), PROMPTTYPE_TURNING, krUnlockedTextSize);
        CVec2 pos = kUnlockedPosition;
        CFeSpriteDef *unlocked = m_sprites[LINE_UNLOCKED];
        pos.x -= (unlocked->size.x + unlocked->pos.x) - unlocked->pos.x;
        unlocked->pos = pos;
    }
    // nothing shows until Layout says so
    g_frontEndShared.m_spritePool.m_layers[m_layer].mode = 1;
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].mode = 1;
    CFeSpriteDef **slot = m_sprites;
    int left = 5;
    do {
        CFeSpriteDef *spr = *slot;
        if (spr) {
            CVec4 colour = spr->colour;
            colour.w = 0.0f;
            spr->colour = colour;
        }
        slot++;
        left--;
    } while (left);
}


// s * v; the scalar must stand first.
static inline CVec2 ScaleVec2(float s, const CVec2 &v)
{
    CVec2 r;
    r.x = s * v.x;
    r.y = s * v.y;
    return r;
}

// The sounds of a line and of the car's name. Must stay wrappers: direct calls from Layout change the registers of
// FindSound (0x1C9E50).
static __forceinline void LayoutCueA()
{
    g_sfx.PlayTrophy();
}
static __forceinline void LayoutCueB()
{
    g_sfx.PlayDing();
}

// FUNCTION: 0x000b9180 ?Layout@CB3AwardTextComponent@@QAEXXZ
// Moves the texts: each appears at its time with a sound ("CONGRATULATIONS" and "UNLOCKED!" with a flash; the two lines
// grow and then pulse slightly, once a second) and fades out within half a second when its time is over. The sprites must
// be read anew at every use.
void CB3AwardTextComponent::Layout()
{
    for (int i = 0; i < 5; i++) {
        if (!m_sprites[i])
            continue;
        if (m_startTime[i] > m_time)
            continue;
        g_frontEndShared.m_spritePool.m_layers[kLayoutLayer[i] + m_layer].mode = 0;
        // it appears
        float shown = ClampF((m_time - m_startTime[i]) / kLayoutFadeTime[i], 0.0f, 1.0f);
        float inv = 1.0f - shown;
        CVec4 colour = m_sprites[i]->colour;
        colour.w = 1.0f;
        if (i == LINE_UNLOCKED)
            colour.w = 1.0f - inv;
        m_sprites[i]->colour = colour;
        switch (i) {
        case LINE_CONGRATULATIONS:
        case LINE_UNLOCKED:
            m_sprites[i]->drawParam = krMessageBlinkScale * inv;
            if (!m_played[i]) {
                SfxPlayInline(g_sfx.m_frontEndBank, SOUND_SWOOSH, 0.7f, 1.0f, false, 0.0f);
                m_played[i] = true;
            }
            break;
        case LINE_WHAT_1:
        case LINE_WHAT_2: {
            // The game multiplies by 360 first, then by pi/180 (0xB930F): the inner parentheses must stay.
            // ONLY-MATCHING: volatile
            float scale = (Sin(((m_time - (*(const MATCH_VOLATILE float *)&m_startTime[i] + kLayoutFadeTime[i])) * 360.0f) *
                           kDegToRad) * 0.05f + 1.0f) *
                          (1.0f - inv) + 0.001f;
            CB3AwardTextComponent *self = this;     // must stay: with the member itself the product is turned round
            CVec2 size = ScaleVec2(scale, self->m_lineSize[i - 1]);
            CVec2 half = (size - self->m_lineSize[i - 1]) * 0.5f;
            m_sprites[i]->pos = m_linePosition[i - 1] - half;
            m_sprites[i]->size = size;
            if (!m_played[i]) {
                LayoutCueA();
                m_played[i] = true;
            }
            break;
        }
        case LINE_CAR_NAME:
            if (!m_played[LINE_CAR_NAME]) {
                LayoutCueB();
                m_played[LINE_CAR_NAME] = true;
            }
            ((SFeTextTail *)((CFeSprite *)m_sprites[i])->context)->glow = (unsigned char)(inv * 255.0f + 0.5f);
            break;
        }
        // its time is over: it fades out
        if (m_stayTime[i] != -1.0f) {
            float end = m_stayTime[i] + m_startTime[i];
            if (m_time > end) {
                float gone = ClampF((m_time - end) * 2.0f, 0.0f, 1.0f);
                float left = 1.0f - gone;
                if (left == 0.0f) {
                    g_frontEndShared.m_spritePool.m_layers[kLayoutLayer[i] + m_layer].mode = 1;
                } else {
                    CVec4 fading = g_frontEndShared.m_white;
                    fading.w = left;
                    m_sprites[i]->colour = fading;
                }
            }
        }
    }
}

// FUNCTION: 0x000b95b0
// The Init of the background, whose other functions are in background.cpp: InitFrontEndWidgets 0x60570 calls it.
void CB3BackgroundComponent::Init()
{
    Register(6);
    m_picture = 0;
    m_extraSprites[0] = 0;
    m_extraSprites[1] = 0;
    m_extraSprites[2] = 0;
    m_extraSprites[3] = 0;
    m_movieBoxPending = false;
    m_movieLoaded = m_movieStarted = true;
    for (int i = 0; i < 5; i++) {           // must be a loop
        m_borders[i] = 0;
        m_pattern[i] = 0;
    }
}

#include "core/startvalue.h"
