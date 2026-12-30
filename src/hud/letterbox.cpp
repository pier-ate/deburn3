// Letterbox widget (vtable 0x3AB374): the bars above and below the picture, the glowing line along each, and a text at the
// lower one.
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
#include "hud/letterboxwidget.h"
#include "core/conv.h"

#include <float.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
const float krPromptTextHeight = 36.0f;

const CVec2 kTopBarPosition(0.0f, 0.0f);                                // 0x004A2570
const CVec2 kTopPanelSize(krScreenWidth, krGameScreenHeightInLines * krTopBarShare); // 0x0054F7C8 640 60
const CVec2 kBarLineSize(krScreenWidth, 2.0f);                          // 0x003FD170 640
const CVec2 kUnknown4A2578(0.0f, 0.0f);                                 // 0x004A2578 no reader found; stands between the two positions
const CVec2 kBottomBarPosition(0.0f, krGameScreenHeightInLines * krBottomBarShare); // 0x004A2580 (0, 420): only y is computed
const CVec2 kBottomBarWidthAndHeight(krScreenWidth, krGameScreenHeightInLines * krTopBarShare); // 0x0054F7B0 640 60
const CVec2 kInverseBarSize(1.0f / krScreenWidth, 1.0f / (krGameScreenHeightInLines * krTopBarShare)); // 0x0054F798 0.0015625 0.0166667
// Not a left edge: the lower right corner of the text, which ends here (UpdateTransition takes the text's size off it).
const CVec2 kTextLeftEdge(krScreenRight, krGameScreenHeightInLines * krBottomBarShare - 16.0f); // 0x0054F7A0 610 404

// FUNCTION: 0x000509b0
// Makes the sprites. They hang from the screen's root and not from m_root, so their places are places on the screen; the
// text has a pool of its own, because it is hidden and shown by itself.
bool CLetterboxWidget::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(3, player, 6, 0, anchor, flags);
    CHudView *view = &m_owner->players[m_player].view;
    CHudSprite *parent = (CHudSprite *)view->root;
    int pool = m_poolId;
    // ONLY-MATCHING: volatile, so that the sum is worked out here and kept on the stack
    MATCH_VOLATILE int promptPool = pool + 2;
    m_progress = &g_raceState.racerPool[player].progress;
    view->pools[pool].flags = 8;            // textures without a filter
    m_topBar = view->AllocSprite(pool, parent);
    m_topLine = view->AllocSprite(pool, parent);
    m_bottomBar = view->AllocSprite(pool, parent);
    m_bottomLine = view->AllocSprite(pool, parent);
    m_prompt = view->AllocSprite(promptPool, parent);
    Rebuild(HUDSTATE_CRASH);
    m_owner->letterbox = true;
    return true;
}

static __forceinline const CVec4 &SetColour(CVec4 &colour, float red, float green, float blue, float alpha)
{
    colour.x = red;
    colour.y = green;
    colour.z = blue;
    colour.w = alpha;
    return colour;
}

// An untextured sprite whose top left corner is at `at`.
static __forceinline void SetPlainSprite(CHudSprite *spr, const CVec2 &at, const CVec2 &size, const CVec4 &colour)
{
    spr->pos = at - size * CVec2(0.0f, 0.0f);
    spr->size = size;
    spr->colour = colour;
    spr->draw = (HudDrawFn)Draw2DSprite;
}

// FUNCTION: 0x00050a70
// Sets the sprites up for a HUD state: in a takedown the bars show a texture and the text is the name of the
// signature takedown, if it was one, else they are black and there is no text.
// Which colours share one variable, and the blocks they stand in, must stay.
void CLetterboxWidget::Rebuild(int mode)
{
    CONV_STACK_THIS();
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 2;
    const wchar_t *text = 0;

    if (mode == HUDSTATE_TAKEDOWN) {
        CVec4 white;                        // one variable for both bars
        {
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            CVec2 pivot(0.0f, 0.0f);
            m_topBar->SetImage(&kTopBarPosition, &pivot, &kTopPanelSize, &white, g_backdropTexture, &kTitleRect.uv0,
                               &kTitleRect.uv1, 0);
        }
        {
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            CVec2 pivot(0.0f, 0.0f);
            m_bottomBar->SetImage(&kBottomBarPosition, &pivot, &kBottomBarWidthAndHeight, &white, g_backdropTexture,
                                  &kTitleRect.uv0, &kTitleRect.uv1, 0);
        }
        int id = m_progress->combo.m_signature;
        if (id != -1)
            text = g_textBank->strings[g_signatureTextIds[id]];
    } else {
        CVec4 black;                        // one variable for both bars
        CHudSprite *top = m_topBar;
        SetPlainSprite(top, kTopBarPosition, kTopPanelSize, SetColour(black, 0.0f, 0.0f, 0.0f, 1.0f));
        CHudSprite *bottom = m_bottomBar;
        SetPlainSprite(bottom, kBottomBarPosition, kBottomBarWidthAndHeight, SetColour(black, 0.0f, 0.0f, 0.0f, 1.0f));
    }

    {   // ONLY-MATCHING: a block round the lines and the prompt, for their places on the stack
    // The glowing edge lines: a blue-white centre fading to black at the outer quarters.
    CVec4 edge;     // the top line's centre, then the bottom line's outer colour
    {
        CVec4 outer;
        CVec2 anchor;
        anchor = CVec2(kTopBarPosition.x, kTopPanelSize.y + kTopBarPosition.y);
        outer.x = 0.0f;
        outer.y = 0.0f;
        outer.z = 0.0f;
        outer.w = 1.0f;
        edge.x = 0.47f;
        edge.y = 0.72f;
        edge.z = 1.0f;
        edge.w = 1.0f;
        CVec2 pivot(0.0f, 0.0f);
        ((CFeBarSprite *)m_topLine)->Setup(&anchor, &pivot, &kBarLineSize, &edge, 0.0f, &outer);
    }
    {
        CVec4 centre;
        CVec2 anchor;
        anchor = CVec2(kBottomBarPosition.x, kBottomBarWidthAndHeight.y + kBottomBarPosition.y);
        edge.x = 0.0f;
        edge.y = 0.0f;
        edge.z = 0.0f;
        edge.w = 1.0f;
        centre.x = 0.47f;
        centre.y = 0.72f;
        centre.z = 1.0f;
        centre.w = 1.0f;
        CVec2 pivot(0.0f, 1.0f);
        ((CFeBarSprite *)m_bottomLine)->Setup(&anchor, &pivot, &kBarLineSize, &centre, 0.0f, &edge);
    }

    // The prompt starts transparent: laid out when there is a message, an empty sprite otherwise.
    {
        CVec4 clear;
        clear.x = clear.y = clear.z = clear.w = 0.0f;
        if (text) {
            CVec2 one(1.0f, 1.0f);
            m_prompt->SetPromptText(g_graphicsManager.m_font, &kTextLeftEdge, &one, &clear, PROMPTSTYLE_GOLD, 1,
                                    PROMPTTYPE_STILL, krPromptTextHeight, text, 1, FLT_MAX);
            view->pools[pool].flags = 0;    // shown; 1 below = hidden
            return;
        }
        SetPlainSprite(m_prompt, kTextLeftEdge, CVec2(1.0f, 1.0f), clear);
        view->pools[pool].flags = 1;
    }
    }
}

// A line's position: the x of its bar's anchor, `dy` below the bar.
static __forceinline CVec2 LineAt(const CVec2 &anchor, const CVec2 &bar, float dy)
{
    return CVec2(anchor.x, bar.y + dy);
}

// FUNCTION: 0x00050f60
// Moves the bars in from the edges of the screen (or out), with their lines and the text, which also fades. Before
// they come in and after they have gone out it sets the sprites up for the new state. m_bottomBar's position is set twice; the
// second counts (so in the game), which moves that bar twice as far as its line.
void CLetterboxWidget::UpdateTransition(float t, bool fadeIn, int state, int prevState)
{
    float one = 1.0f;
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId + 2;
    if ((t == 1.0f && !fadeIn) || (t == 0.0f && fadeIn)) {
        if (state != prevState)
            Rebuild(state);
        SetVisible(fadeIn);
    }
    if (fadeIn)
        t = 1.0f - t;
    float k = t * one;      // ONLY-MATCHING: a new variable, for the choice of registers

    CVec2 topMove(k * 0.0f, kTopPanelSize.y * k);
    CVec2 at = kTopBarPosition;
    at -= topMove;
    m_topBar->pos = at;
    m_topLine->pos = LineAt(kTopBarPosition, at, kTopPanelSize.y);

    CVec2 bottomMove;
    bottomMove.y = kBottomBarWidthAndHeight.y;
    bottomMove.x = k * 0.0f;
    bottomMove.y *= k;
    at = kBottomBarPosition;
    at += bottomMove;
    m_bottomBar->pos = at;
    m_bottomLine->pos = LineAt(kBottomBarPosition, at, -2.0f);
    m_bottomBar->pos = at + bottomMove;

    if (!(view->pools[pool].flags & 1)) {
        CVec2 pos = kTextLeftEdge;
        pos += CVec2(k * 0.0f, (krGameScreenHeightInLines - kTextLeftEdge.y) * k);
        pos -= m_prompt->size;
        CHudSprite *prompt = m_prompt;
        prompt->pos = pos;
        CVec4 colour;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        colour.w = 1.0f - k;
        m_prompt->colour = colour;
    }
}
