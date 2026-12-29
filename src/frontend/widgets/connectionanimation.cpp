// CB3ConnectionAnimationComponent (g_widgetMgr+0x4B00): four small blocks that light up one after the other while the game
// connects. No code of the Xbox game opens it, so it is probably never seen.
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
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"
#include "audio/soundmgr.h"
#include "core/maths.h"

// The file's own constants, in the game's order.
const float krStepTime        = 0.2f;
const float krOffShade        = 0.0f;
const float krLitShade        = 0.6f;
const float krDimShade        = 0.29803923f;
const float krPulseShade      = 0.6f;
const float krNodeWidth       = 17.0f;
const float krNodeHeight      = 8.0f;
const float krNodeInnerWidth  = 9.0f;
const float krNodeInnerHeight = 9.0f;
const float krNodeOuterWidth  = 17.0f;
const float krNodeGapX        = 3.0f;
const float krNodeGapY        = 3.0f;

const float krNodeStep = krNodeWidth;                                   // 0x005702D4 17

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants291(float r) { return r * krOffShade + r * krLitShade + r * krDimShade + r * krPulseShade + r * krNodeHeight + r * krNodeInnerWidth + r * krNodeInnerHeight + r * krNodeOuterWidth + r * krNodeGapX + r * krNodeGapY; }

static __forceinline void SetColour(CVec4 &dst, float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    dst = c;
}
static __forceinline CVec4 MakeColour(float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    return c;
}

// FUNCTION: 0x000c2360
// Registers the widget (2 layers), and sets the colours of the seven states (+0x70 on) and the state each block begins with
// (+0x50, and +0x60 to begin again): 0, -1, -2, -3, so that each is one step behind the one before it.
void CB3ConnectionAnimationComponent::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_frontEndShared.m_nextLayer;
    g_frontEndShared.m_nextLayer += 2;
    m_next = g_frontEndShared.m_widgets;
    g_frontEndShared.m_widgets = this;
    m_colours[BLOCK_DARK] = MakeColour(0.0f, 0.0f, 0.0f, 0.5f);
    m_colours[BLOCK_LIT] = MakeColour(0.6f, 0.6f, 0.6f, 1.0f);
    m_colours[BLOCK_DIM_1] = MakeColour(krDimShade, krDimShade, krDimShade, 1.0f);
    m_colours[BLOCK_DIM_2] = MakeColour(krDimShade, krDimShade, krDimShade, 1.0f);
    m_colours[BLOCK_DIM_3] = MakeColour(krDimShade, krDimShade, krDimShade, 1.0f);
    m_colours[BLOCK_FLASH] = MakeColour(0.6f, 0.6f, 0.6f, 1.0f);
    m_colours[BLOCK_FLASH_END] = MakeColour(0.6f, 0.6f, 0.6f, 0.5f);
    m_time = 0.0f;
    m_startState[0] = 0;
    m_startState[1] = -1;
    m_startState[2] = -2;
    m_startState[3] = -3;
    m_blockState[0] = 0;
    m_blockState[1] = -1;
    m_blockState[2] = -2;
    m_blockState[3] = -3;
}

static __forceinline void SetZero4(CVec4 &c)
{
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = 0.0f;
}

static __forceinline CVec4 Zero4()
{
    CVec4 c;
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    c.w = 0.0f;
    return c;
}

#pragma inline_depth(0)             // the game calls Max (0x11510) out of line here
static __forceinline int MaxOutOfLine(int a, const int &b)
{
    return Max(a, b);
}
#pragma inline_depth()
// Must take a reference: with a plain `state == BLOCK_LIT` the compiler works out m_colours[state] below, which the game does not.
static __forceinline bool IsLerpState(const int &state)
{
    return state == CB3ConnectionAnimationComponent::BLOCK_LIT;
}

// FUNCTION: 0x000c24e0 ?UpdateFrame@CB3ConnectionAnimationComponent@@UAEXH@Z
// Slot 0: every 0.2 s each block goes on by one state (BLOCK_; the flash at the end is of all blocks together); in between
// the colours blend. A block is a pair of sprites (+0x10 on), with a second pair over it for the flash
// (+0x30 on). The loops must stay as they are.
#pragma inline_depth(0)
#pragma inline_depth()
void CB3ConnectionAnimationComponent::UpdateFrame(int arg)
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CVec4 zero;
    m_time += g_timeStep;
    // the next step: every block changes its state and takes the state's colour
    if (m_time > krStepTime) {
        int *state = m_blockState;
        CFeSpriteDef **pair = &m_sprites[2];
        for (int n = 4; n != 0; n--, state++, pair += 2) {
            ++*state;
            if (m_blockState[0] == BLOCK_FLASH) {
                m_blockState[1] = BLOCK_FLASH;
                m_blockState[2] = BLOCK_FLASH;
                m_blockState[3] = BLOCK_FLASH;
            }
            if (*state == BLOCK_STATES)
                *state = state[4];              // from the start: m_startState
            switch (MaxOutOfLine(BLOCK_DARK, *state)) {
            case BLOCK_DARK:
                pair[-1]->colour = m_colours[BLOCK_DARK];
                pair[0]->colour = m_colours[BLOCK_DARK];
                SetZero4(zero);
                pair[7]->colour = zero;
                pair[8]->colour = Zero4();
                break;
            case BLOCK_LIT:
                pair[-1]->colour = m_colours[BLOCK_LIT];
                pair[0]->colour = m_colours[BLOCK_LIT];
                break;
            case BLOCK_DIM_1:
                pair[-1]->colour = m_colours[BLOCK_DIM_1];
                pair[0]->colour = m_colours[BLOCK_DIM_1];
                break;
            case BLOCK_DIM_2:
                pair[-1]->colour = m_colours[BLOCK_DIM_2];
                pair[0]->colour = m_colours[BLOCK_DIM_2];
                break;
            case BLOCK_DIM_3:
                pair[-1]->colour = m_colours[BLOCK_DIM_3];
                pair[0]->colour = m_colours[BLOCK_DIM_3];
                break;
            case BLOCK_FLASH:
                pair[-1]->colour = m_colours[BLOCK_DARK];
                pair[0]->colour = m_colours[BLOCK_DARK];
                pair[7]->colour = m_colours[BLOCK_FLASH];
                pair[8]->colour = m_colours[BLOCK_FLASH];
                break;
            case BLOCK_FLASH_END:
                pair[7]->colour = m_colours[BLOCK_FLASH_END];
                pair[8]->colour = m_colours[BLOCK_FLASH_END];
                break;
            }
        }
        m_time = 0.0f;
    } else {
        // between two steps: a lit block and the flash blend into their next colour
        CFeSpriteDef **pair = &m_sprites[2];
        for (int i = 0; i < 4; i++, pair += 2) {
            int state = m_blockState[i];
            if (IsLerpState(m_blockState[i])) {
                CVec4 colour = Lerp(m_colours[state], m_colours[state + 1], m_time * 5.0f);
                pair[-1]->colour = colour;
                pair[0]->colour = colour;
            }
        }
        if (m_blockState[0] == BLOCK_FLASH) {
            pair = &m_sprites[10];
            for (int i = 0; i < 4; i++, pair += 2) {
                CVec4 colour = Lerp(m_colours[m_blockState[i]], m_colours[m_blockState[i] + 1], m_time * 5.0f);
                pair[-1]->colour = colour;
                pair[0]->colour = colour;
            }
        } else if (m_blockState[0] == BLOCK_FLASH_END) {
            for (int i = 0; i < 4; i++) {
                CFeSpriteDef **pair = &m_sprites[10] + i * 2;
                SetZero4(zero);
                CVec4 colour = Lerp(m_colours[m_blockState[i]], zero, m_time * 5.0f);
                pair[-1]->colour = colour;
                pair[0]->colour = colour;
            }
        }
    }
}


// FUNCTION: 0x000c28b0 ?Release@CB3ConnectionAnimationComponent@@UAEXXZ
// Slot 1: frees the sprites, the first nine on the widget's layer, the other eight on the one above. The first must be read
// before m_active is set and freed with Free, not FreeInline.
void CB3ConnectionAnimationComponent::Release()
{
    CFeSpriteDef **spr = m_sprites;
    void *first = spr[0];
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer, first);
    g_frontEndShared.m_spritePool.FreeInline(spr[1], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[2], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[3], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[4], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[5], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[6], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[7], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[8], m_layer);
    g_frontEndShared.m_spritePool.FreeInline(spr[9], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[10], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[11], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[12], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[13], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[14], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[15], m_layer + 1);
    g_frontEndShared.m_spritePool.FreeInline(spr[16], 1 + m_layer);
}
