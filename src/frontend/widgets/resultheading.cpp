// The large heading on the first screen after the finish line, with a smaller line below it. The heading grows a little
// too large while it appears and shrinks back to its size, then the line below appears.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/resultheading.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_frontEndShared.m_phase
#include "frontend/widgetmgr.h"         // g_widgetMgr (the table of results at +0x6620)
#include "frontend/loadscreen.h"        // g_frontEndRequest
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next
#include "hud/hudwidget.h"              // CHudSprite::SetPromptText
#include "hud/timerwidget.h"            // FormatTitleText
#include <float.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// The derived ones from krTextFadeInFinish on are times, in seconds.
const float krBannerY          = 120.0f;
const float krSubtitleDrop     = 22.0f;
const float krTitleTextSize    = 42.0f;
const float krSubtitleTextSize = 28.0f;
const float krFadeInTime       = 0.2f;
const float krShrinkTime       = 0.5f;
const float krSubtitleDelay    = 0.2f;
const float krSubtitleFadeTime = 0.2f;
const float krNormalScale      = 1.0f;
const float krLargestScale       = 1.2f;

const float krTitleBannerPivotX = krMenuTotalWidth * 0.5f;              // 0x00570510 320
const float krFadeRate = 1.0f / krFadeInTime;                           // 0x005704D8 5
const float krMessageShrinkSpeed = 1.0f / krShrinkTime;                 // 0x005704E4 2
const float krDelayRatePixels = 1.0f / krSubtitleDelay;                 // 0x00570498 5
const float krTextFadeSpeed = 1.0f / krSubtitleFadeTime;                // 0x005704B8 5
const float krTextFadeInFinish = krFadeInTime;                          // 0x0057049C 0.2
const float krMessageShrinkEndInPixels = krTextFadeInFinish + krShrinkTime; // 0x00570540 0.7
const float krTitleSecondFadeStart = krMessageShrinkEndInPixels + krSubtitleDelay; // 0x00570524 0.9
const float krTextFadeDone = krTitleSecondFadeStart + krSubtitleFadeTime; // 0x005704C0 1.1
const float krBannerTime = krTextFadeDone;                              // 0x005704D4 1.1

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants294(float r) { return r * krNormalScale + r * krPopupWidth; }

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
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
    CVec2 *sz = &n->size;                       // must go through a pointer
    sz->x = 1.0f;
    sz->y = 1.0f;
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
    CVec2 *sz = &n->size;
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

#include "core/vec4init.h"
extern CVec4F g_resultHeadingStartColour;              // 0x004A32C0 invisible, the colour at the start

// FUNCTION: 0x000c4170 ?Prepare@CB3EventFinishedComponent@@QAE_NXZ
// Opens the heading with the texts of g_frontEndRequest: m_heading and, below it, m_caption (either may be missing).
bool CB3EventFinishedComponent::Prepare()
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_time = 0.0f;
    int layer = m_layer;
    m_root = (CFeSpriteDef *)FeAddChildInline(parent);
    FeResetRect(m_root);
    FeSetPos(m_root, krTitleBannerPivotX, krBannerY);
    m_root->colour = g_resultHeadingStartColour;
    const unsigned short *text = g_frontEndRequest.m_heading;
    if (text) {
        int len = 0;
        while (text[len])
            len++;
        unsigned short *dst = g_frontEndShared.m_strings.m_next;
        int n = len * 4;
        g_frontEndShared.m_strings.m_next = dst + n;
        FormatTitleText((wchar_t *)dst, (const wchar_t *)text, n, false);
        m_headingText = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(0.0f, 0.0f);
        ((CHudSprite *)m_headingText)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_frontEndShared.m_white, g_frontEndRequest.m_headingStyle, 1, 0, krTitleTextSize, (const wchar_t *)dst, 0, FLT_MAX);
    }
    text = g_frontEndRequest.m_caption;
    if (text) {
        int len = 0;
        while (text[len])
            len++;
        unsigned short *dst = g_frontEndShared.m_strings.m_next;
        int n = len * 4;
        g_frontEndShared.m_strings.m_next = dst + n;
        FormatTitleText((wchar_t *)dst, (const wchar_t *)text, n, false);
        m_captionText = g_frontEndShared.m_spritePool.Alloc((int)m_root, layer);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(0.0f, krSubtitleDrop);
        ((CHudSprite *)m_captionText)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, (const CVec4 *)&g_resultHeadingStartColour, g_frontEndRequest.m_headingStyle, 1, 0, krSubtitleTextSize, (const wchar_t *)dst, 0, FLT_MAX);
    }
    return true;
}

// FUNCTION: 0x000c43c0
// Slot 0: moves the heading while the screen opens or is open, and lets it fade while the screen closes.
void CB3EventFinishedComponent::UpdateFrame(int arg)
{
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN:
    case CFrontEndShared::PHASE_SHOWN:
        Animate(arg);
        break;
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK: {
        CVec4 colour = g_frontEndShared.m_white;
        colour.w = g_frontEndShared.m_progress;
        m_root->colour = colour;
        break;
    }
    }
}


// FUNCTION: 0x000c4450 ?Animate@CB3EventFinishedComponent@@QAEXH@Z
// Moves the heading on by `dt` (it holds a float): it appears within 0.2 s and grows to 1.2 times its size, shrinks to its
// size within 0.5 s, and 0.2 s later the line below appears. Jumps to the end once the table of results
// is complete (m_finished), which the player can bring about with A.
void CB3EventFinishedComponent::Animate(int dt)
{
    if (m_time >= krBannerTime)
        return;
    {
        CVec4 colour = g_frontEndShared.m_white;
        float scale = 1.0f;
        if (g_widgetMgr.m_postEvent.m_active && g_widgetMgr.m_postEvent.m_finished)
            m_time = krBannerTime;
        else
            m_time = *(float *)&dt + m_time;
        if (m_time < krTextFadeInFinish) {
            float k = krFadeRate * m_time;
            scale = LerpF(scale, krLargestScale, k);
            colour.w = k;
        } else if (m_time < krMessageShrinkEndInPixels) {
            scale = LerpF(krLargestScale, 1.0f, (m_time - krTextFadeInFinish) * krMessageShrinkSpeed);
        } else if (!(krTitleSecondFadeStart > m_time)) {
            if (m_time < krTextFadeDone) {
                if (m_captionText) {
                    CVec4 v = g_frontEndShared.m_white;
                    v.w = (m_time - krTitleSecondFadeStart) * krTextFadeSpeed;
                    m_captionText->colour.v = v.v;
                }
            } else if (m_captionText) {
                m_captionText->colour.v = g_frontEndShared.m_white.v;
            }
        }
        m_root->size = CVec2(scale, scale);
        m_root->colour = colour;
    }
}

// FUNCTION: 0x000c45d0
// Slot 1: closes the heading.
void CB3EventFinishedComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    if (m_headingText) {
        g_frontEndShared.m_spritePool.Free(layer, m_headingText);
        m_headingText = 0;
    }
    FeFreeRootSprite(m_root);
    m_root = 0;
    if (m_captionText) {
        g_frontEndShared.m_spritePool.Free(layer, m_captionText);
        m_captionText = 0;
    }
}

#include "core/startvalue.h"
CVec4F g_resultHeadingStartColour(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A32C0 the constructor must stay
