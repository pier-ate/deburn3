// CB3HUDImpactTime: the IMPACT TIME prompt after a crash, and in an event for beginners (m_beginnerEvent: IsBeginnerEvent) the line that says what scores.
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

const float krImpactRecentTime = 0.9f;

#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "hud/buttonwidget.h"
#include "hud/playercars.h"             // GetPlayerCar

#include <float.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone.
const float krImpactIconRowY        = 19.0f;
const float krImpactIconGap         = 4.0f;
const float krImpactLabelRowY       = 20.0f;
const float krImpactButtonWidth     = 30.0f;
const float krImpactButtonHeight    = 30.0f;
const float krImpactBonusTextHeight = 22.0f;

const float krImpactTextLineHeight = krSafeMarginHeight;                   // 0x0054F838 27
const CVec2 kImpactIconSize(54.0f, 36.0f);                                 // 0x003FD220
const CVec2 kImpactButtonSize(krImpactButtonWidth, krImpactButtonHeight);        // 0x003FD228

// The button graphic: 31 x 31 texels from (1,1) on, up to the edge of the 32x32 texture.
static CUVRect s_buttonUV = MakeUVRect(CVec2(1.0f, 1.0f), CVec2(31.0f, 31.0f), CVec2(32.0f, 32.0f)); // 0x0054F800


// Must stay: SetText's position and pivot are temporaries in the argument list (`&CVec2(..)`), not locals.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000511c0
bool CB3HUDImpactTime::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(1, player, 3, 0, anchor, flags);
    m_sprites[ICON] = 0;
    m_sprites[LABEL] = 0;
    m_sprites[BONUS] = 0;
    m_button = g_hudTextures->Find("A_Button");
    m_beginnerEvent = false;
    if (g_game.current && g_game.current->owner == reinterpret_cast<CChallenge *>(&g_game.series) && g_game.series.event)
        m_beginnerEvent = IsBeginnerEvent(g_game.series.event->id);
    return true;
}

// FUNCTION: 0x00051230
// "IMPACT TIME" with the A button; in place of the button the aftertouch arrows (HudDrawAftertouchDPad) while A is held. In crash
// mode the arrows also stand there for 0.9 s after the last explosion the player's wreck set off, and always when impact time is
// set to automatic (g_autoImpactTime); and all goes away two seconds after the crash (m_crashTime counts them), except after such an
// explosion. The bonus line ("STEER INTO RIVALS TO SCORE AFTERTOUCH TAKEDOWNS") is there only while there is a rival.
void CB3HUDImpactTime::Update(float dt)
{
    CHudSprite *root = m_root;
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    bool recent = false;
    CPad *pad = *g_playerInputs;

    if (g_game.IsCrashMode()) {
        CVehicle *car = GetPlayerCar(0);
        float since = g_worldTime - car->m_lastExplosionTime;
        if (since >= 0.0f && since <= krImpactRecentTime)
            recent = true;
        else
            recent = false;
        if (car->m_crashTime > 2.0f && !recent) {
            for (int i = 0; i < NUM_SPRITES; i++) {
                if (m_sprites[i]) {
                    m_owner->players[m_player].view.FreeSprite(pool, m_sprites[i]);
                    m_sprites[i] = 0;
                }
            }
            return;
        }
    }

    if (!m_sprites[LABEL]) {
        m_sprites[LABEL] = view->AllocSprite(pool, root);
        m_sprites[ICON] = view->AllocSprite(pool, root);
        const unsigned short *text = g_textBank->strings[TEXT_IMPACT_TIME];
        m_sprites[LABEL]->SetText(TempVec2(CVec2(0.0f, krImpactLabelRowY)), TempVec2(CVec2(1.0f, 0.5f)), &g_hudManager.lightBlue, &g_hudManager.lightBlue, krImpactTextLineHeight, 1.0f, text,
                                  FETEXT_OUTLINE | FETEXT_SHADOW | FETEXT_ONE_COLOUR, 124.0f);
    }

    float buttonA = pad->ButtonA();

    if (buttonA == 0.0f && !recent && !(g_autoImpactTime && g_game.IsCrashMode())) {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos;
        pos.x = m_sprites[LABEL]->pos.x - krImpactIconGap - 15.0f;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        pos.y = krImpactLabelRowY;
        m_sprites[ICON]->SetImage(&pos, &pivot, &kImpactButtonSize, &white, m_button, &s_buttonUV.uv0,
                                  &s_buttonUV.uv1, 0);
    } else {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        m_sprites[ICON]->Place(CVec2(m_sprites[LABEL]->pos.x - krImpactIconGap, krImpactIconRowY), CVec2(1.0f, 0.5f), kImpactIconSize,
                               white, HudDrawAftertouchDPad);
    }

    if (m_beginnerEvent && g_raceState.numActiveRacers > 1) {
        if (!m_sprites[BONUS]) {
            m_sprites[BONUS] = view->AllocSprite(pool, root);
            const unsigned short *text = g_textBank->strings[TEXT_STEER_INTO_RIVALS];
            m_sprites[BONUS]->SetText(TempVec2(CVec2(0.0f, 404.0f)), TempVec2(CVec2(1.0f, 0.0f)), &g_hudManager.lightBlue, &g_hudManager.lightBlue, krImpactBonusTextHeight, 1.0f, text,
                                      FETEXT_OUTLINE | FETEXT_SHADOW | FETEXT_ONE_COLOUR, krScreenRight - 30.0f);
        }
    } else if (m_sprites[BONUS]) {
        view->FreeSprite(pool, m_sprites[BONUS]);
        m_sprites[BONUS] = 0;
    }
}
