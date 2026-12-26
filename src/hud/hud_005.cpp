// Message widget (provisional; config/tu_split.csv tu 97, 0x50790-0x509B0, .CRT$XCU seg 91).
// 0x508B0 really ends at 0x509B0 (the next TU starts there).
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
#include "core/consts/oldnames.h"
#include "hud/messagewidget.h"
#include "core/conv.h"

#include <float.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 104 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMessageTextHeight = 64.0f;
const float krMessageDelay      = 0.5f;

// f38o, Update 0x50790 (22 holds, 29 variants; docs/research/batches/f38o.md): SetPromptText's parameter order is
// not the cause: eight orders of font / text / pos / pivot / colour (scratch hudwidget.h + stand-in + call) give the
// identical code. Also 22: anchor / style / flag / text / font locals, a HudAnchor accessor (by value, named result
// or reference), pos assigned after its declaration or with Set(); 50-52: field-wise pivot copies in either order
// (movss, not the game's two integer registers); `(m_sprite = Alloc())->SetPromptText` 53-82 (no reload, the store
// sinks to the end), temporaries in the argument list 47-66. Left: the game evicts EDX (pivot.y) for the m_style
// load and stores pivot.x only when ECX is needed for the text; ours the reverse.
// FUNCTION: 0x00050790  (MATCH; k1p: without its volatile read of m_sprite, which `slot` replaces. Older: h5h: 0 in a scratch build once SetPromptText 0x5AA60 is declared (font, pos, pivot, colour, a, b, c,
// height, text, d, maxWidth): the position of the register parameters schedules this store; shared header, so a merge item,
// docs/research/batches/h5h. Without it: slots are = game; only the pivot store schedule differs, game stores pivot.y early and pivot.x after lea of pivot, with x/y in ECX/EDX swapped vs ours; tried: pivot/pos declaration order, local sprite pointer, volatile reload of m_sprite (47 -> 22), pivot assigned after decl, y-then-x field copies, anchor pointer, pos assigned later; suspect: SetPromptText stand-in shape or a CVec2 helper in the original; best score 22; f7b: AssignRef(m_sprite, ..) gives the game's m_sprite reload without volatile but keeps the store ahead of `push FLT_MAX` (30), a `CHudSprite **slot` (35), `(m_sprite = Alloc())->SetPromptText` (82), AssignRef / a CVec2 pointer for the pivot copy, pivot declared first, temporaries in the argument list (all 22); CVec2 cannot be passed by value (C2719), so no by-value wrapper)
void CMessageWidget::Update(float dt)
{
    CHudView *view = &m_owner->players[m_player].view;
    int pool = m_poolId;
    if (ProgressField08(m_racer) != 0) {
        if (m_timer == -1.0f)
            m_timer = krMessageDelay;
        if (m_timer > 0.0f) {
            m_timer -= g_timeStep;
            if (m_timer <= 0.0f) {
                if (ChooseMessage()) {
                    m_timer = 0.0f;
                    CHudSprite **slot = &m_sprite;          // read back through it for the call: the game's reload
                    m_sprite = view->AllocSprite(pool, m_root);
                    CVec2 pos(0.0f, 0.0f);
                    CVec2 pivot = g_hudAnchors[m_anchor];
                    (*slot)->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_hudManager.barColour, m_style, m_flag, 0, krMessageTextHeight, m_text, 0, FLT_MAX);
                    return;
                }
                m_timer += g_timeStep;
            }
        }
    }
}

// FUNCTION: 0x000508b0  (ends in a backward jmp; harness.py now ends a function there by default)
bool CMessageWidget::ChooseMessage()
{
    const wchar_t *text;
    switch (m_owner->m_174) {
    case 2: {
        text = g_textBank->strings[m_info->kind + 0x318];
        m_flag = 1;
        switch (m_info->kind) {
        case 1:
            m_style = 1;
            break;
        case 2:
            m_style = 2;
            break;
        case 3:
            m_style = 3;
            break;
        default:
            m_style = 4;
            break;
        }
        break;
    }
    case 8: {
        int player = m_racer->progress.playerIndex;
        CRacer *other = &g_raceState.racerPool[1 - player];
        if (ProgressField08(other) == 0)
            return false;
        bool mine = m_info->mode == 5;
        bool theirs = ProgressField608(other) == 5;
        if (mine == theirs) {
            text = g_textBank->strings[0x259];
            m_style = 1;
        } else if (mine) {
            text = g_textBank->strings[0x357];
            m_style = 1;
        } else {
            text = g_textBank->strings[0x358];
            m_style = 4;
        }
        break;
    }
    default:
        return false;
    }
    FormatTitleText(m_text, text, 0x80, true);
    return true;
}
