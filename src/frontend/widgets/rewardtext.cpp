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
#include "frontend/fesprite.h"          // g_feFade.m_text
#include "core/textbank.h"
#include <stddef.h>
#include <float.h>
#include "core/conv.h"                  // MATCH_VOLATILE
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)
#include "render/graphicsmgr.h"
#include "cg1/twod.h"                   // g_2dCorners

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
extern const int g_tourCompletedTexts[3] = { 3126, 3127, 3984 };   // 0x00395728 mode 8: Race Tour or Crash Tour completed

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
// Opens the text for reward `mode` (1-11, see BuildTexts); `arg` = which car, event or lap. Sets when each text comes and
// how long it stays: in modes 3, 9, 10 and 11 the first three come 4 s later.
bool CB3AwardTextComponent::Setup(int mode, int arg)
{
    m_mode = mode;
    m_active = true;
    m_0B = false;
    m_time = 0.0f;
    Raw<int>(0x78) = arg;
    for (int i = 0; i < 5; i++)
        m_20[i] = 0;                // must be a loop
    const float *d = krStartTimes;
    float *c = &Raw<float>(0x48);   // five start times, from +0x5C on how long each stays; must go through a pointer
    if (m_mode == 7) {
        const float *e = krCarStartTimes;       // mode 7
        c[0] = e[0];
        c[5] = 2.5f;
        c[1] = e[1];
        c[6] = 2.0f;
        c[2] = e[2];
        c[7] = 2.0f;
        c[3] = e[3];
        c[8] = -1.0f;
        float last = e[4];
        c[9] = -1.0f;
        float t = krTotalWindow;
        c[4] = last;
        Raw<float>(0x74) = t;
        BuildTexts();
        return true;
    }
    c[0] = d[0];
    c[5] = 2.5f;
    c[1] = d[1];
    c[6] = 2.0f;
    c[2] = d[2];
    c[7] = 2.0f;
    c[3] = d[3];
    c[8] = -1.0f;
    c[4] = d[4];
    c[9] = -1.0f;
    Raw<float>(0x74) = krFullLength;
    if (m_mode == 3 || m_mode == 11 || m_mode == 10 || m_mode == 9) {
        c[0] += 4.0f;
        c[1] += 4.0f;
        c[2] += 4.0f;
    }
    BuildTexts();
    return true;
}

// FUNCTION: 0x000b89e0
// Slot 0: moves the texts on, but only once the movie is running (0x4D4244 == 0x17); mode 7 has no movie. `arg` holds the
// frame time as a float.
void CB3AwardTextComponent::UpdateFrame(int arg)
{
    if (m_mode == 7 || g_movieState == 0x17) {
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
            g_feFade.m_texDict.FreeInline(m_sprites[i], m_layer);
            m_sprites[i] = 0;
        }
    }
    if (m_sprites[3]) {
        g_feFade.m_texDict.FreeInline(m_sprites[3], m_layer + 1);
        m_sprites[3] = 0;
    }
    if (m_sprites[4]) {
        g_feFade.m_texDict.FreeInline(m_sprites[4], m_layer + 1);
        m_sprites[4] = 0;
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
                                             const CVec2 &pivot, const CVec4 *colour, int a, int b, int c,
                                             float height, float sizeY, int d, float maxWidth)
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
    size.y = sizeY;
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
    CVec2 offset = pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// The two kinds of text with the vectors as references, so that they need no names; that must stay.
static __forceinline void PromptTextRef(CHudSprite *spr, const wchar_t *text, const CVec2 &pos, const CVec2 &pivot,
                                        int c, float height)
{
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, c, height, text, 0, FLT_MAX);
}
static __forceinline void TitleTextRef(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const unsigned short *text)
{
    spr->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, 26.0f, 1.5f, text, 0x21, FLT_MAX);
}

// FUNCTION: 0x000b8bc0 ?BuildTexts@CB3AwardTextComponent@@QAEXXZ
// Makes the texts, still invisible: "CONGRATULATIONS" (text 0x389), line 1 (v0), line 2 (v1), and for a car its name (v2)
// with "UNLOCKED!" (text 0xB26). 0xF90 stands for no text.
void CB3AwardTextComponent::BuildTexts()
{
    int v2 = 0xF90;
    int v0 = 0xF90;
    int v1 = 0xF90;
    int root = g_feFade.m_texDict.m_textureId;
    switch (m_mode) {
    case 1:                             // a takedown trophy
        v0 = 0xB32;
        break;
    case 2:                             // a photo for the album
        v0 = 0xB33;
        v1 = 0xB34;
        break;
    case 3:                             // a special event
        v0 = g_tourInviteTexts[Raw<int>(0x78)][0];
        v1 = g_tourInviteTexts[Raw<int>(0x78)][1];
        break;
    case 4:                             // a postcard
        v0 = 0xB2F;
        v1 = 0xB30;
        break;
    case 5:                             // a crash headline
        v0 = 0xB31;
        break;
    case 8:                             // a tour completed
        v0 = g_tourCompletedTexts[Raw<int>(0x78)];
        break;
    case 7:                             // a car
        if (Raw<int>(0x78) > -1)
            v2 = g_carTextIds[Raw<int>(0x78)];
        else
            v2 = 0x4EA;
        v0 = 0xB35;
        v1 = 0xB36;
        break;
    case 11:                            // a lap of the Crash Tour
        if (Raw<int>(0x78) == 3)
            v0 = 0xC9F;
        else
            v0 = Raw<int>(0x78) * 2 + 0xC30;
        v1 = v0 + 1;
        break;
    case 9:
    case 10:                            // an event on another continent
        v0 = 0xCA1;
        v1 = 0xCA2;
        break;
    }
    m_sprites[0] = g_feFade.m_texDict.Alloc(root, m_layer);
    m_sprites[1] = g_feFade.m_texDict.Alloc(root, m_layer);
    {
        CFeSpriteDef *spr = m_sprites[0];
        FeInlinePromptText(spr, (CPromptTextView *)((char *)spr + 0x20), g_graphicsManager.m_font,
                           (const wchar_t *)g_textBank->strings[0x389], &kTitlePosition, CVec2(0.5f, 0.5f),
                           &g_feFade.m_white, 1, 1, 1, krTitleTextSize, krTitleTextSize, 0, FLT_MAX);
    }
    PromptTextRef((CHudSprite *)m_sprites[1], (const wchar_t *)g_textBank->strings[v0], kFirstLinePosition, CVec2(0.5f, 0.5f),
                  0, krLineTextSize);
    Raw<CVec2>(0x28) = m_sprites[1]->pos;
    Raw<CVec2>(0x38) = m_sprites[1]->size;
    if (v1 != 0xF90) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer);
        m_sprites[2] = spr;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos;
        pos = kFirstLinePosition + kLineStep;      // the order must stay
        // ONLY-MATCHING: equal arms
        PromptTextRef((CHudSprite *)spr,
                      (const wchar_t *)(root ? g_textBank->strings[v1] : g_textBank->strings[v1]), pos, pivot, 0, krLineTextSize);
        Raw<CVec2>(0x30) = m_sprites[2]->pos;
        Raw<CVec2>(0x40) = m_sprites[2]->size;
    }
    if (v2 != 0xF90) {
        m_sprites[4] = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_sprites[3] = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        TitleTextRef((CFeSprite *)m_sprites[4], kCarNamePosition, CVec2(1.0f, 1.0f), g_textBank->strings[v2]);
        PromptTextRef((CHudSprite *)m_sprites[3], (const wchar_t *)g_textBank->strings[0xB26], kUnlockedPosition,
                      CVec2(0.5f, 0.5f), 1, krUnlockedTextSize);
        CVec2 p = kUnlockedPosition;
        CFeSpriteDef *s = m_sprites[3];
        p.x -= (s->size.x + s->pos.x) - s->pos.x;
        s->pos = p;
    }
    g_feFade.m_texDict.m_layers[m_layer].mode = 1;
    g_feFade.m_texDict.m_layers[m_layer + 1].mode = 1;
    CFeSpriteDef **sp = m_sprites;
    int n = 5;
    do {
        CFeSpriteDef *s = *sp;
        if (s) {
            CVec4 c = s->colour;
            c.w = 0.0f;
            s->colour = c;
        }
        sp++;
        n--;
    } while (n);
}


// s * v; the scalar must stand first.
static inline CVec2 ScaleVec2(float s, const CVec2 &v)
{
    CVec2 r;
    r.x = s * v.x;
    r.y = s * v.y;
    return r;
}

// The members that Layout uses, from `this` on. Texts: 0 "CONGRATULATIONS", 1 and 2 the lines, 3 "UNLOCKED!", 4 the car.
struct SLayout478
{
    char           hdr[0x0C];
    CFeSpriteDef  *spr[5];              // +0x0C
    unsigned char  played[5];           // +0x20 its sound has been played
    char           pad25[3];
    CVec2          pos[2];              // +0x28 base position of elements 1 and 2
    CVec2          size[2];             // +0x38 base size of elements 1 and 2
    float          start[5];            // +0x48 when the element starts fading in
    float          end[5];              // +0x5C how long after that it starts fading out (-1 = never)
    float          time;                // +0x70
};
typedef char CheckLayout478Time[offsetof(SLayout478, time) == 0x70 ? 1 : -1];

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
    SLayout478 *v = (SLayout478 *)this;
    for (int i = 0; i < 5; i++) {
        if (!v->spr[i])
            continue;
        if (v->start[i] > v->time)
            continue;
        g_feFade.m_texDict.m_layers[kLayoutLayer[i] + m_layer].mode = 0;
        float t = ClampF((v->time - v->start[i]) / kLayoutFadeTime[i], 0.0f, 1.0f);
        float inv = 1.0f - t;
        CVec4 c = v->spr[i]->colour;
        c.w = 1.0f;
        if (i == 3)
            c.w = 1.0f - inv;
        v->spr[i]->colour = c;
        switch (i) {
        case 0:
        case 3:
            v->spr[i]->m_2C = krMessageBlinkScale * inv;
            if (!v->played[i]) {
                SfxPlayInline(g_sfx.m_channelB, 0xB9A33E7654300000ui64, 0.7f, 1.0f, false, 0.0f);
                v->played[i] = 1;
            }
            break;
        case 1:
        case 2: {
            // The game multiplies by 360 first, then by pi/180 (0xB930F): the inner parentheses must stay.
            // ONLY-MATCHING: volatile
            float s = (Sin(((v->time - (*(const MATCH_VOLATILE float *)&v->start[i] + kLayoutFadeTime[i])) * 360.0f) *
                           g_k3A1248) * 0.05f + 1.0f) *
                          (1.0f - inv) + 0.001f;
            CVec2 ns = ScaleVec2(s, v->size[i - 1]);
            CVec2 h = (ns - v->size[i - 1]) * 0.5f;
            v->spr[i]->pos = v->pos[i - 1] - h;
            v->spr[i]->size = ns;
            if (!v->played[i]) {
                LayoutCueA();
                v->played[i] = 1;
            }
            break;
        }
        case 4:
            if (!v->played[4]) {
                LayoutCueB();
                v->played[4] = 1;
            }
            *((unsigned char *)v->spr[i] + 0x37) = (unsigned char)(inv * 255.0f + 0.5f);
            break;
        }
        if (v->end[i] != -1.0f) {
            float end = v->end[i] + v->start[i];
            if (v->time > end) {
                float t2 = ClampF((v->time - end) * 2.0f, 0.0f, 1.0f);
                float inv2 = 1.0f - t2;
                if (inv2 == 0.0f) {
                    g_feFade.m_texDict.m_layers[kLayoutLayer[i] + m_layer].mode = 1;
                } else {
                    CVec4 c2 = g_feFade.m_white;
                    c2.w = inv2;
                    v->spr[i]->colour = c2;
                }
            }
        }
    }
}

// FUNCTION: 0x000b95b0
// In truth the Init of the background (CB3BackgroundComponent, background.cpp): 0x60570 calls it for the widget at
// g_widgetMgr+0, and the members are the background's: two rows of five sprites (+0x24, +0x38), the movie's sprite (+0x20),
// m_65 to m_67.
void CB3AwardTextComponent::Init()
{
    Register(6);
    Raw<int>(0x20) = 0;
    Raw<int>(0x4C) = 0;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = 0;
    Raw<int>(0x58) = 0;
    Raw<bool>(0x65) = false;
    Raw<bool>(0x66) = Raw<bool>(0x67) = true;
    for (int i = 0; i < 5; i++) {           // must be a loop
        Raw<int>(0x24 + i * 4) = 0;
        Raw<int>(0x38 + i * 4) = 0;
    }
}

#include "core/startvalue.h"
