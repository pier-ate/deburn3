// C_vt_003AB38C: the game's source file of row 111 of config/xcu/header_profiles.csv. Part of strikeout.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include <xmmintrin.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/strikeout.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "cg1/twodtext.h"   // esc176: DrawRectsRef / Vec2 (StrikeScoreDraw's ring draws)
#include "core/maths.h"
#include "hud/barwidget.h"
#include "cg1/fenode.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "hud/timerwidget.h"
#include "hud/awardswidget.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The progress record's first two fields as the widget reads them (the CRaceProgress is not fully typed).
static inline float ProgressTimer(CStrikeProgress *p) { return *(float *)((char *)p + 0xC); }
static inline int   ProgressBusy(CStrikeProgress *p)  { return *(int *)((char *)p + 0x8); }
static inline int   ProgressExtra(CStrikeProgress *p) { return *(int *)((char *)p + 0x260); }

// esc683: the award cue through an inline candidate. Refresh is an aligned frame; its direct call took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void AwardCue(int kind, int award, int extra)
{
    g_sfx.PlayAward(kind, award, extra);
}

// FUNCTION: 0x00054610
int CB3HUDPrimaryMessageHandler::IsDone()
{
    if (duration <= time)
        return 1;
    return 0;
}

// FUNCTION: 0x00054630 ?Init@CB3HUDPrimaryMessage@@QAE_NHHHH@Z
// esc605: the icon set-up is the handler's inline Init(dict, layerA, layerB) (strikeout.h): its arguments are
// evaluated first and its body stores the zeros before the three arguments (49 -> MATCH).
bool CB3HUDPrimaryMessage::Init(int player, int anchor, int flags, int arg)
{
    CB3HUDComponent::Init(2, player, 3, 0, anchor, flags);
    if (m_owner->layoutMode == 2)
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    m_player = player;
    m_arg = arg;
    m_progress = (CStrikeProgress *)&g_raceState.racerPool[player].progress;
    m_2c = 0;
    m_award = 0;
    m_30 = -1;
    m_timer = 0.0f;
    m_icon.Init((CFeTexDict *)&m_owner->players[CB3HUDComponent::m_player].view, m_poolId + 1, m_poolId);
    return true;
}

// FUNCTION: 0x00054700 ?Refresh@CB3HUDPrimaryMessage@@QAEXXZ (MATCH s1x 13 -> 0: Free written in both arms, tools/slotorder.py. Older: m10h 13 unchanged, 20 forms: pivot / share as own locals 13-37, flagA set in each arm or later 21-61, `row` through a reference 13. m9h 13 unchanged, 26 forms: equal arms on arg / extra / pos / kind with `row` in the condition 17-183, `row` stays at slot 0x20. m8h 13 unchanged, 56 forms: one more reference to `row` puts every slot right, but every form without its extra load goes back to 13. m4c 13 unchanged, 51 forms: a volatile store of `row` puts every stack slot right (score 54, one extra reload), so `row` needs one more reference; i3p 171 -> 13: flagB is set by the first if and tested by a second one that
// places the icon; VC threads the jumps, which puts the kind 4 / 3 arm after the layout arm's kind 3 case, as in the game. Left: only
// row's stack slot (game [esp+0x10], ours the hole at [esp+0x20]; extra and replay 4 bytes higher); no gain from ~150 forms and 499 climbed.
// h18d 171: the icon in a local, the owner read again in the layout arm (~600 forms). h8d 270 -> 171: the harness's prompt-text and icon
// stand-ins kept &pos (-> 246 with the real game_010 bodies); one vector for pivot, result and final position, the owner in a
// local, flag and state read together before the test. Left: the kind 4/3 arm stands after the layout arm in the game,
// own / m_progress in ESI / EBX (ours swapped). w51l 270 unchanged; found: the game has ONE PivotPos call site (both pivot arms jump to a shared `lea edx,[pivot]; movss [pivot.y],xmm0; call 0x53C90`, the 0.5 x store in each arm, A1 the layout-2 kind-3 GetAlignPos arm bypasses it) where ours has two; one `CVec2 at;` declared before the layoutMode test with `at = PivotPos(CVec2(0.5f, y))` in both arms (and the GetAlignPos arms into the same `at`) gives the shared call and the game's 262 insns but scores 295 (frame 0x30: the named 8-byte local takes the low slot [esp+0x18] shared with `arg` and the return temporaries go to +0x30, the game has the temporaries at +0x18 (sharing with arg) and the named local at +0x28); with pivot AND at shared 323, pivot/at in `pivot = CVec2(..)` form 323; the old two-local form kept; the game's frame also has the kind 4/3 arm A1 after the outer else (still ours directly after B); w49i 320 -> 270 + BEHAVIOUR FIX: the game's layoutMode test is `== 2 ? (kind == 3 ? GetAlignPos +64 : PivotPos(0.5, 0.15)) : PivotPos(0.5, 0.23)` (`cmp [eax+0x170],2; jne` to the 0.23 arm, the kind-3 test falls through), the draft had the arms swapped (`== 2` -> 0.23, else kind-3 / 0.15): wrong pivot constants in one of the two layouts; nested `if (kind == 3)` inside `layoutMode == 2` also gives the game's block order for that half; left: the kind 4/3 GetAlignPos arm (A) sits right after the kind-else arm (B) in ours but after the outer else arm in the game (order B, outer else, A; a switch with the default first gave the same order plus a range test `cmp 3; jb; cmp 4; ja`: 322 with the old C arms, 278 with the fixed ones; the if/else is 270), frame 0x30 vs 0x28, px/py XMM1/XMM2 swapped (game px=XMM2, py=XMM1 at the join: `divss xmm2,[eax+8]; divss xmm1,[eax+0xc]`), the StrikeIconStart pos stored after the pushes in the game; w26a 354 -> 320: the position is two scalars px/py (the game keeps x, y in XMM2/XMM1 from each arm to the join, no `pos` stores in the arms) and `CVec2 pos(px / size.x, py / size.y)` is built at the join; `pos` as the CVec2 written by `pos = GetAlignPos(1); pos.x += 64` instead: 361; left: x/y in XMM1/XMM2 (game XMM2/XMM1: unaffected by declaration order), frame 0x30 vs 0x28, the game copies each GetAlignPos/PivotPos result via ints into pos's own slot [esp+0x28] and the kind-3 test is hoisted above the PivotPos arm's lea; older: frame and register homes differ: the game has `and esp,-8` (aligned, GetAlignPos 0x53BE0 is 8-aligned) and the award row in EBX/[esp+0x10] while ours has no `and esp`; return reads now copy through `a = GetAlignPos(1)` into a scoped CVec2 (armscoped, 420 -> 415: the copy-from-temp form moved the read off the slot); tried: hp named local (this=EBX), m_owner->players expressions, const-ref bind to the temp (420, no change), outer-scope CVec2 a (415), ALIGN_NEED in the GetAlignPos/PivotPos stand-ins (no change, reverted); suspect: the CVec2 pivot/pos alignment frame, needs an aligned provider; best score 415)
// Called every update: when a new award is posted (the score combo's row), picks the icon animation for its kind
// and places it (above the player's anchor, or at the pivot in split screen), then clears the posted award.
// esc513 415 (note) / 413 -> 354: the `and esp,-8` frame is back once the driver stops calling Refresh and Update
// directly from HarnessEntry (the game reaches Update only through the vtable): a virtual call through a volatile
// pointer. Left: frame 0x30 vs the game's 0x28, slot offsets, the kind 4/3 arm layout (inverting the test: no change).
void CB3HUDPrimaryMessage::Refresh()
{
    int extra = 0;
    bool replay = g_game.IsShowingReplay();
    bool flagA = false;
    CStrikeProgress *pr = m_progress;
    if (0.01f > ProgressTimer(pr))
        return;
    if (ProgressBusy(pr) != 0)
        return;
    CB3HUDManager *own = m_owner;
    if (!(own->players[m_player].fade == -1.0f))
        return;
    const SAwardRow *row = FindAward();
    if (!row)
        return;
    CVec2 pos;                          // the pivot, then the screen position, then its share of the root sprite
    bool flagB;
    bool special = *((char *)own + 0xE0) != 0;
    int state = own->players[m_player].state;
    if (special && !replay && (state == 2 || state == 3)) {
        unsigned char kind = row->kind;
        if (kind != 4 && kind != 3 && kind != 10 && kind != 11 && kind != 12)
            return;
        flagB = false;
    } else {
        if (m_icon.tex0) {
            CB3HUDPrimaryMessageHandler *icon = &m_icon;
            // s1x: matching: Free is written in both arms; the compiler merges them, but the row counts one use more,
            // which gives the game's stack slots
            if (replay)
                icon->Free();
            else if ((char)icon->IsDone())          // the game tests AL
                icon->Free();
            else
                return;
        }
        flagB = true;
    }
    if (!flagB) {                       // i3p: tested again; VC threads the jumps and puts the 4 / 3 arm where the game has it
        if (row->kind == 4 || row->kind == 3) {
            pos = own->players[m_player].GetAlignPos(1);
            pos.x += 64.0f;
            pos.y -= 4.0f;
        } else {
            pos = own->players[m_player].GetAlignPos(1);
            pos.x += 48.0f;
            pos.y -= 4.0f;
            flagA = true;
        }
    } else {
        if (m_owner->layoutMode == 2) {
            if (row->kind == 3) {
                pos = m_owner->players[m_player].GetAlignPos(1);
                pos.x += 64.0f;
                pos.y -= 4.0f;
                flagB = false;
            } else {
                pos.x = 0.5f;
                pos.y = 0.15f;
                pos = m_owner->players[m_player].PivotPos(pos);
            }
        } else {
            pos.x = 0.5f;
            pos.y = 0.23f;
            pos = m_owner->players[m_player].PivotPos(pos);
        }
    }
    int arg = *(unsigned short *)&row->m_02;
    int mode;
    switch (row->kind) {
    case 4:  mode = 6; break;
    case 3:  mode = 7; break;
    case 9:  mode = 1; break;
    case 12: mode = 3; break;
    case 11: mode = 4; break;
    case 10: mode = 5; break;
    case 15: mode = 9; break;
    case 16: mode = 10; break;
    case 17: mode = 11; break;
    case 18: mode = 12; break;
    case 19: mode = 13; break;
    case 20: mode = 8; break;
    case 21: mode = 14; break;
    case 22: mode = 15; break;
    case 23: mode = 16; break;
    case 13:
        extra = ProgressExtra(m_progress);
        mode = 2;
        if (row->award == 0x75) {
            arg += extra;
            extra++;
        }
        break;
    default:
        mode = 0;
        break;
    }
    int slot = m_progress->Combo()->m_awardValue;
    if (m_arg && slot) {
        SetBarSlot(1, slot, (CB3HUDScore *)m_arg);
        SetBarSlot(1, 0, (CB3HUDScore *)m_arg);
    } else
        slot = 0;
    CHudSprite *root = m_root;
    pos.x = pos.x / root->size.x;
    pos.y = pos.y / root->size.y;
    StrikeIconStart(mode, &m_icon, &pos, root, g_textBank->strings[arg], slot, extra, flagB, 0, flagA);
    AwardCue(row->kind, row->award, extra);
    CScoreCombo *cb = m_progress->Combo();
    cb->m_award = 0;
    cb->m_awardValue = 0;
    cb->m_awardTime = 0.0f;
    cb->m_showAward = false;
}

// FUNCTION: 0x00054b20 ?Update@CB3HUDPrimaryMessage@@UAEXM@Z
void CB3HUDPrimaryMessage::Update(float dt)
{
    Tick(dt);
    Refresh();
    m_icon.Advance(dt);
}

// The game calls the header inline CScoreCombo::Post (0x199350) out of line from here.
#pragma inline_depth(0)
// FUNCTION: 0x00054b50 ?Tick@CB3HUDPrimaryMessage@@QAEXM@Z
void CB3HUDPrimaryMessage::Tick(float dt)
{
    CStrikeProgress *p = m_progress;
    if (p->car->m_18fa && m_owner->players[m_player].state == 2) {
        m_timer = m_timer - dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            int msg;
            if (p->m_5bf)
                msg = 0x81;
            else
                msg = (p->m_506 ? 1 : 0) + 0x7F;
            if (msg > m_award && !g_game.IsShowingReplay()) {
                m_award = msg;
                ((CScoreCombo *)m_progress->combo)->Post(msg, 0, -1, false);
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00054bf0 ?FindAward@CB3HUDPrimaryMessage@@QAEPBUSAwardRow@@XZ
const SAwardRow *CB3HUDPrimaryMessage::FindAward()
{
    CStrikeProgress *p = m_progress;
    if (p->Combo()->m_showAward) {
        unsigned award = p->Combo()->m_award;
        if (award) {
            // `while (i--)` with the +1 inside: the game decrements before the compare (M39).
            int i = NUM_AWARD_ROWS;
            while (i--) {
                if (g_awardRows[i + 1].award == award)
                    return &g_awardRows[i + 1];
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00054c30 ?UpdateTransition@CB3HUDPrimaryMessage@@UAEXM_NHH@Z
void CB3HUDPrimaryMessage::UpdateTransition(float t, bool fadeIn, int a, int b)
{
    if (t == 1.0f && m_icon.tex0)
        m_icon.Free();
}

// FUNCTION: 0x00054c60 ?Slot2@CB3HUDPrimaryMessage@@UAEX_NHH@Z
void CB3HUDPrimaryMessage::Slot2(bool on, int state, int prevState)
{
    if (m_icon.tex0 && m_icon.duration > m_icon.time)
        m_icon.time = m_icon.duration;
    if (state == 2) {
        m_timer = 0.5f;
        m_award = 0;
    }
}
