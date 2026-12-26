// Stand-in callees for src/hud/C_vt_003AB374.cpp (shared definitions in hud_standins.h).
#define HUD_OWN_FTOL2                       // C_vt_003AB374.ftol2.nogl.cpp
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY
#include "hud_text_standins.h"
#include "hud/letterboxwidget.h"

extern const int g_messageTextIds[20] = { 0x697, 0x699, 0x69B };        // camera/camera_001.cpp (q7x)

// The matched front-end copy of 0xB52A0 (CFeBarSprite::Setup).
#include "../../src/frontend/widgets/widgets_001.cpp"

void Draw2DSprite(CFeSprite *spr, void *ctx) { spr->time = 5.0f; }   // esc491: the real (CFeSprite *) name

// ---- 0x4E300 CB3HUDComponent::SetVisible (this=EDI, show on the stack, ret 4): the body of hudsigns.cpp.
void CB3HUDComponent::SetVisible(bool show)
{
    // esc431: C_vt_003AB32C.standins.cpp's copy (conv SAME there: this=EDI; this for-loop copy came out ESI).
    CHudView *view = &m_owner->players[m_player].view;
    {
        int i = m_poolId;
        if (i < m_nPools + m_poolId) {
            do {
                unsigned int f = (view->pools[i]).flags;
                if (show) {
                    view->pools[i].flags = f = (f & ~1);
                } else {
                    view->pools[i].flags = f = (1 | f);
                }
                ++i;
            } while (i < m_poolId + m_nPools);
        }
    }
}

// j1p: the real CHudSprite::SetPromptText (0x5AA60) with its helpers. The stand-in of hud_prompt_standins.h pins its colour
// pointer, which made Rebuild's colour locals escape. What game_010.cpp needs beyond these stays unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/game/game_010.cpp"
extern const float krPromptSizeTable[3];  // game_010.cpp
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_promptEsc[] = { (void *)krPromptSizeTable, g_uiFadeTable, (void *)&PromptDrawA };

// ---- the 2D library's quad queue, called by DrawFeBar (0xB53F0, included above)
static void (*volatile g_quadClob)();
static volatile int g_quadSink2, g_quadSink3;
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(colours);
    g_quadSink2 = (int)corners; g_quadClob(); g_quadSink2 = (int)origin; g_quadSink3 = (int)colours + count;
}
// esc100: 0x1C7C90 in the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_flatColourShift;
void DrawFeSolidQuad(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count)
{
    CONV_STACK(origin); CONV_STACK(count);
    g_quadSink2 = (int)corners; g_flatColourShift <<= (int)colour; g_quadClob(); g_quadSink3 = (int)origin + count;
}
