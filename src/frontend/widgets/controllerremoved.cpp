// The message for a controller that has been pulled out: while the controller of an active player is missing, the screen is
// darkened and a text on a black field, with the controller's number, stands on it, one for each of the two players.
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
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "game/b3game.h"
#include "game/input.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "score/crashmessage.h"
#include "frontend/online/terms.h"
#include "render/graphicsmgr.h"

// Never called: it only keeps a constant in the file that the game's file has too.
inline float UnplacedConstants292(float r) { return r * krListTop; }      // 0x00396218

// Not used by any code and not in the finished program; without it the compiler changes the Init functions of the widgets.
__declspec(selectany) void *volatile g_linkEscapeFeWidget[] = { &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };

// FUNCTION: 0x000c2d90
// Registers the widget (2 layers).
void CB3ControllerRemovedComponent::Init()
{
    Register(2);
    m_backdrop = 0;
    m_disabled = false;
    for (char i = 0; i < 2; i++) {
        m_label[i] = 0;
        m_textBackground[i] = 0;
        m_texts[i][0] = 0;
    }
}

// FUNCTION: 0x000c2df0
// Slot 0: shows or removes the message of each player as the controller goes or comes back; closes all once every active
// controller is there.
void CB3ControllerRemovedComponent::UpdateFrame(int arg)
{
    if (!m_disabled && !g_game.input.ActivePadsConnected()) {
        if (!m_backdrop)
            MakeBackdrop();
        for (char i = 0; i < 2; i++) {
            CPad *cp = &g_game.input.pads[g_game.input.padOfPlayer[i]];
            // the player's controller, -1 for an inactive player; must be written this way, behind `cp`
            char pad;
            if (g_game.input.padAssigned[i] == 0)
                pad = -1;
            else
                pad = g_game.input.padOfPlayer[i];
            if (pad != -1) {
                bool unplugged = cp->device->port == -1;
                if (!m_label[i]) {
                    if (unplugged)
                        CreateEntry(i, pad);
                } else if (!unplugged) {
                    FreeEntry(i);
                }
            }
        }
        return;
    }
    Reset();
}

// FUNCTION: 0x000c2ed0
// Removes everything. p[-2] is the black field (m_textBackground) that belongs to the text *p; the loop must have this form.
void CB3ControllerRemovedComponent::Reset()
{
    CONV_STACK_THIS();
    m_active = false;
    if (m_backdrop) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_backdrop);
        m_backdrop = 0;
    }
    CFeSprite **p = m_label;
    int n = 2;
    do {
        int layer = m_layer + 1;
        if (*p) {
            g_frontEndShared.m_spritePool.FreeInline(*p, layer);
            *p = 0;
            g_frontEndShared.m_spritePool.FreeInline(p[-2], layer);
            p[-2] = 0;
        }
        p++;
        n--;
    } while (n);
}

#include "core/vec2init.h"
extern SVec2Init g_controllerMessageMarginData;  // 0x00406E10 how far the black field reaches beyond the text (6, 6)
#define g_controllerMessageMargin ((CVec2 &)g_controllerMessageMarginData)

// Must stay a wrapper: a direct call of FormatInt (0x589E0) from CreateEntry changes the registers of WStrFormat (0x1B2FF0).
static __forceinline void EntryFormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(value, dst, fmt);
}

// FUNCTION: 0x000c2fc0
// Makes the message for player `slot`: text 1 of the text bank with the number of the controller `pad`, counted from 1, and
// a black field behind it. The struct SBadgeView and `params` must stay as they are.
void CB3ControllerRemovedComponent::CreateEntry(unsigned char slot, char pad)
{
    int layer = m_layer + 1;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    CVec2 extent;                       // only x is used, but it must be a CVec2
    extent.x = krMenuInnerMaxX - 40.0f;
    CVec2 pos(50.0f, (float)slot * 135.0f + 105.0f);
    m_label[slot] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    m_textBackground[slot] = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, layer);
    // The widget itself, for its text parameters per controller.
    struct SBadgeView { char pad[0x20]; CFeTextBoxParams params[2]; };
#define all (((SBadgeView *)this)->params)
    CFeTextBoxParams *params = &all[slot];
    params->offset.x = 1.1f;
    params->offset.y = 1.1f;
    all[slot].size = 28.8f;
    all[slot].lineGap = 0.0f;
    all[slot].font = g_graphicsManager.m_font;
    all[slot].firstLine = -1;
    all[slot].lastLine = -1;
    int number = pad + 1;
    UTF16 *text = m_texts[slot];
    EntryFormatInt(&number, text, (const UTF16 *)g_textBank->strings[TEXT_RECONNECT_CONTROLLER]);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 pivot(0.0f, 0.0f);
    ((CFeSpriteDef *)m_label[slot])->SetupTextBox(extent.x, &pos, &pivot, (const CFrontEndShared *)&white, text, &all[slot], 0x67, 2);
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = 1.0f;
    const CVec2 &margin = g_controllerMessageMargin;
    // m_label[slot] must be read at each use
    CVec2 size = m_label[slot]->size + margin * 2.0f;
    m_textBackground[slot]->Place(m_label[slot]->pos - margin, CVec2(0.0f, 0.0f), size, black, Draw2DSprite);
#undef all
}

// FUNCTION: 0x000c3260
void CB3ControllerRemovedComponent::FreeEntry(unsigned char slot)
{
    int layer = m_layer + 1;
    if (m_label[slot]) {
        g_frontEndShared.m_spritePool.Free(layer, m_label[slot]);
        m_label[slot] = 0;
        g_frontEndShared.m_spritePool.Free(layer, m_textBackground[slot]);
        m_textBackground[slot] = 0;
    }
}

// FUNCTION: 0x000c32a0
// A half-transparent black rectangle over the whole screen.
void CB3ControllerRemovedComponent::MakeBackdrop()
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;      // must be a local
    CFeSprite *s = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(root, m_layer);
    m_backdrop = s;
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = 0.5f;
    s->Place(CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(640.0f, 480.0f), black, Draw2DSprite);
}

#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_controllerMessageMarginData(6.0f, 6.0f);           // 0x00406E10
