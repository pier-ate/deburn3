// The bar "TOTAL WINS" of the crash events for two players: the title at the left, then the name of each player with the
// number of rounds won.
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
#include "core/inobject.h"
#include "frontend/totalwins.h"
#include "cg1/wstring.h"
#include "frontend/fecommon.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include <float.h>
#include "core/conv.h"
#include "game/teamcrashtally.h"
#include "frontend/feheaploop.h"        // FreeInLoop
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krPromptIndent  = 24.0f;
const float krNameRaise     = 2.0f;
const float krBarDrop       = 1.0f;
const float krPromptStretch = 1.1f;
const float krNumberHeight  = 1.2f;
const float krNameHeight    = 0.7f;
const float krNumberColumns[2] = { 0.55f, 0.83f }; // shares of the bar's width

const CVec2 kTextStretch(1.2f, 1.2f);                                   // 0x00407880
// The brackets must stay: the game multiplies twice.
extern const CVec2 kBarPos(0.5f * (krMenuTotalWidth * 0.25f), krLayoutSizeY * 0.24f); // 0x00570D40 80 115.2
extern const CVec2 kBarBox(krMenuTotalWidth * 0.75f, 32.0f);            // 0x00407888 480

// The members behind the sprites (m_24): where the bar stands and the texts of the two numbers.
struct CTallyTextView
{
    char            pad00[0x28];
    union {
        struct { float left, top; };    // +0x28 (copied as a pair)
        CVec2f          origin;
    };
    union {
        struct { float width, height; };    // +0x30
        CVec2f          extent;
    };
    unsigned short *numbers[2];         // +0x38 one per player
};


// The address of a vector built in the argument list of a call.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// Makes `spr` a bar with a textured part at each end (DrawSplitBar).
static __forceinline void SetSplitBar(CHudSprite *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour)
{
    spr->u = 0.0f;
    spr->v = 0.0f;
    float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float kx = k * 38.0f;
    float ky = k * 19.0f;
    spr->u = kx / size.x * size.y;
    spr->v = ky / size.x * size.y;
    spr->pos = anchor - pivot * size;
    CVec2 *sprSize = (CVec2 *)&spr->size;   // must go through a pointer
    *sprSize = size;
    spr->colour = colour;
    spr->draw = DrawSplitBar;
}

// FUNCTION: 0x000cd350 ?Setup@CB3MultiplayerWinsComponent@@QAE_NPBUCVec2f@@0@Z
// Opens the bar with its top left corner at `a`, `b` large. The six sprites: the title (text 0x9CD), the two names, the two
// numbers, the bar itself.
bool CB3MultiplayerWinsComponent::Setup(const CVec2f *a, const CVec2f *b)
{
    CTallyTextView *v = (CTallyTextView *)this;
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    int layer = m_layer;
    v->origin = *a;
    v->extent = *b;
    float midY = v->height * 0.5f + v->top;
    CFeSpriteDef **sprites = m_sprites;
    CFeSpriteDef **slot = sprites;
    for (int i = 0; i < 6; i++)
        *slot++ = g_feFade.m_texDict.Alloc(tex, layer);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 16;
    v->numbers[0] = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 16;
    v->numbers[1] = text;

    CHudSprite *bar = (CHudSprite *)m_sprites[5];
    SetSplitBar(bar, CVec2(v->left, v->top + krBarDrop), CVec2(0.0f, 0.0f), *(const CVec2 *)&v->extent,
                g_feFade.m_white);

    {   // the title must be a local, the two vectors must be built in the call
    const wchar_t *title = (const wchar_t *)g_textBank->strings[0x9CD];
    ((CHudSprite *)sprites[0])->SetPromptText(g_graphicsManager.m_font, TempVec2(CVec2(v->left + krPromptIndent, midY)), TempVec2(CVec2(0.0f, 0.5f)), &g_feFade.m_white, 1, 1, 0, v->height * krPromptStretch, title, 0, FLT_MAX);
    }
    LayoutTexts();
    return true;
}

// FUNCTION: 0x000cd560
// Slot 1: takes the bar off the screen. Must use FreeInLoop.
void CB3MultiplayerWinsComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    for (int i = 0; i < 6; i++) {
        FreeInLoop(layer, m_sprites[i]);
        m_sprites[i] = 0;
    }
}

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player
// The two numbers (0x004D4960) must be read as a member of g_game.crashSetup2P through game/teamcrashtally.h, which places
// them at +0x38 of an object at 0x4D4928.
#include "core/vec2init.h"

// Must stay a wrapper: a direct call from LayoutTexts changes the registers of IntToWStr.
static __forceinline UTF16 *IntToWStrFwd(UTF16 *dst, unsigned value)
{
    return IntToWStr(dst, value, 0, 0);
}

// FUNCTION: 0x000cd5e0
// Writes the name of each player over the bar and the number of rounds won into it. `c` must be a local.
void CB3MultiplayerWinsComponent::LayoutTexts()
{
    CONV_STACK_THIS();
    CTallyTextView *v = (CTallyTextView *)this;
    float yB = v->height * 0.5f + v->top;
    CVec2 pivotA(0.5f, 1.0f);
    CVec2 pivotB(0.5f, 0.5f);
    for (int i = 0; i < 2; i++) {
        float c = krNumberColumns[i];
        float x = c * v->width + v->left;
        IntToWStrFwd(v->numbers[i], TeamCrashTally().m_numbers[i]);
        CVec2 posA(x, v->top - krNameRaise);
        CFeSpriteDef *name = m_sprites[1 + i];
        name->SetupFontText(v->height * krNameHeight, g_graphicsManager.m_font, &posA, &pivotA, &g_feFade.m_selected, g_playerNames[i], g_2dTextDraw[2]);
        CVec2 tsA = kTextStretch / name->size;
        name->textScale = *(CFeTextScale *)&tsA;
        CVec2 posB(x, yB);
        CFeSpriteDef *num = m_sprites[3 + i];
        num->SetupFontText(v->height * krNumberHeight, g_graphicsManager.m_font, &posB, &pivotB, &g_feFade.m_caption, v->numbers[i], g_2dTextDraw[2]);
        CVec2 tsB = kTextStretch / num->size;
        num->textScale = *(CFeTextScale *)&tsB;
    }
}

#include "core/vec2init.h"
