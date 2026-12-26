// Button-prompt widget (provisional; config/tu_split.csv tu 99, 0x511C0-0x51650, .CRT$XCU seg 93).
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

const float krBoostRecentTime = 0.9f;

#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "hud/buttonwidget.h"

#include <float.h>

// The file's own constants, in the game's order (row 106 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLapIconRowY        = 19.0f;
const float krLapIconGap         = 4.0f;
const float krLapLabelRowY       = 20.0f;
const float krLapButtonWidth     = 30.0f;
const float krLapButtonHeight    = 30.0f;
const float krLapBonusTextHeight = 22.0f;

const float krLapTextLineHeight = krSafeMarginHeight;                   // 0x0054F838 27
const CVec2 kLapIconSize(54.0f, 36.0f);                                 // 0x003FD220
const CVec2 kLapButtonSize(krLapButtonWidth, krLapButtonHeight);        // 0x003FD228

// The button graphic: texels (1,1)-(31,31) of a 32x32 texture (seg 93's constructor, 0x266790).
// q4x: the call itself, as in seg 93 (0x4D990 gets this object's address); a constructor around it was a function of its own.
static CUVRect s_buttonUV = MakeUVRect(CVec2(1.0f, 1.0f), CVec2(31.0f, 31.0f), CVec2(32.0f, 32.0f)); // 0x0054F800


// esc535: SetText's pos/pivot are temporaries built inside the argument list (the original's `&CVec2(..)`), so
// the scheduler places their stores among the argument pushes, as the game does; named locals are stored first.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000511c0
bool CB3HUDLap::Init(int player, int anchor, int flags)
{
    CB3HUDComponent::Init(1, player, 3, 0, anchor, flags);
    m_sprites[ICON] = 0;
    m_sprites[LABEL] = 0;
    m_sprites[BONUS] = 0;
    m_button = g_hudTextures->Find("A_Button");
    m_bonusEvent = false;
    if (g_game.current && g_game.current->owner == reinterpret_cast<CTask *>(&g_game.series) && g_game.series.event)
        m_bonusEvent = IsBonusEvent(g_game.series.event->id);
    return true;
}

// FUNCTION: 0x00051230  (NONMATCHING h5h: 0 in a scratch build once CFeSprite::SetText 0xF68E0 is declared (pos, pivot, colour, colour2,
// height, scale, text, flags, maxWidth); shared header, so a merge item, docs/research/batches/h5h. Older: esc427 259 -> 88: SetText stand-in with the game's convention (HUD_SETTEXT_OWN in hud_006.standins.cpp: conv DIFF(regs+ret) -> SAME, 225), the boost icon placed with the inline CHudSprite::Place (pivot (1, 0.5): frame 0x34 -> the game's 0x44, 145), white stored x..w as four statements (the chained `=` stores w first) and after pos.x with pos.y last (94), `recent` declared before `pad` (88); esc535 88 -> 24: SetText's pos/pivot as argument-list temporaries (TempVec2, 69), &g_textBank escaped in the driver (LoadTextBank's out, esc506) plus the text pointer read into a local after the second alloc (24; the LABEL call now agrees); left: in the BONUS call the game stores m_sprites[BONUS] and loads the text after the four constant pushes, ours right after the alloc; tried: text inline in the call (worse), a spr local, the kScreenRight - 30 width as a local (all 24); f5c: the game's store + two text loads sit after the width's `push ecx / movss [esp]` and the three constant pushes, i.e. where the LABEL call (which matches) has them; all 24 again: spr local with the width read before the store, a `CHudSprite **slot`, the width local after the text, the direct CFeSprite::SetText call; worse: `(m_sprites[BONUS] = Alloc())->SetText(.., g_textBank->strings[..])` (36-39; the store stays early), named pos/pivot locals (40))
// f18a (24, nothing moved): what pins the store early is the width's `push ecx / movss [esp]` set-up: with a literal
// width the store and the two text loads sink to the game's place (after `push 22.0`); kLabelHeight or a TU static in
// place of kScreenRight change nothing (not an alias question). Lead, not proven: SetText's two register parameters
// (pivot=ECX, text=EAX) are free to sit anywhere in the parameter list, and a test callee declared
// (pos, colour, colour2, pivot, text, height, scale, flags, maxWidth) with the text read in the argument list puts
// the BONUS store and text loads exactly where the game has them (30: left only one `push white` and the three
// pos.x / pivot stores, emitted between the two text loads instead of last); pivot's position does not matter, text
// before pivot swaps the registers. The LABEL call does not agree with that order when its text is read in the
// argument list (124-138), and a text accessor helper is evaluated as a statement of its own (37). Also 24: a spr
// local stored before the text, a strings local, a slot reference; 36-42: text in the argument list, a bank local.
void CB3HUDLap::Update(float dt)
{
    CHudSprite *root = m_root;
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    bool recent = false;
    CPlayerInput *pad = *g_playerInputs;

    if (g_game.IsShowingReplay()) {
        CPlayerCar *car = GetPlayerCar(0);
        float since = g_worldTime - car->lastBoostTime;
        if (since >= 0.0f && since <= krBoostRecentTime)
            recent = true;
        else
            recent = false;
        if (car->boost > 2.0f && !recent) {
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
        const unsigned short *text = g_textBank->strings[TEXT_BUTTON_PROMPT];
        m_sprites[LABEL]->SetText(TempVec2(CVec2(0.0f, krLapLabelRowY)), TempVec2(CVec2(1.0f, 0.5f)), &g_hudManager.white, &g_hudManager.white, krLapTextLineHeight, 1.0f, text, 0xB, 124.0f);
    }

    float stick = pad->Button16();

    if (stick == 0.0f && !recent && !(g_hudShowIcon && g_game.IsShowingReplay())) {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos;
        pos.x = m_sprites[LABEL]->pos.x - krLapIconGap - 15.0f;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        pos.y = krLapLabelRowY;
        m_sprites[ICON]->SetImage(&pos, &pivot, &kLapButtonSize, &white, m_button, &s_buttonUV.uv0,
                                  &s_buttonUV.uv1, 0);
    } else {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        m_sprites[ICON]->Place(CVec2(m_sprites[LABEL]->pos.x - krLapIconGap, krLapIconRowY), CVec2(1.0f, 0.5f), kLapIconSize,
                               white, HudDrawBoostIcon);
    }

    if (m_bonusEvent && g_raceState.numHumanRacers > 1) {
        if (!m_sprites[BONUS]) {
            m_sprites[BONUS] = view->AllocSprite(pool, root);
            const unsigned short *text = g_textBank->strings[TEXT_BONUS_EVENT];
            m_sprites[BONUS]->SetText(TempVec2(CVec2(0.0f, 404.0f)), TempVec2(CVec2(1.0f, 0.0f)), &g_hudManager.white, &g_hudManager.white, krLapBonusTextHeight, 1.0f, text, 0xB, kScreenRight - 30.0f);
        }
    } else if (m_sprites[BONUS]) {
        view->FreeSprite(pool, m_sprites[BONUS]);
        m_sprites[BONUS] = 0;
    }
}
