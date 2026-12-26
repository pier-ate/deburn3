// C_vt_003AB38C: the game's source file of row 111 of config/xcu/header_profiles.csv. Part of strikeout.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/screen.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include <xmmintrin.h>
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

// The file's own constants, in the game's order (row 111 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMessageCentreX = 0.5f;

// The awards: award number, kind and the two bytes of its text id (FindAward).
extern const SAwardRow g_awardRowTab[206] = {            // 0x00389160
    { 118, 1, 240, 7 }, { 119, 1, 239, 7 }, { 120, 1, 238, 7 }, { 121, 1, 66, 8 }, { 122, 1, 236, 7 },
    { 123, 1, 235, 7 }, { 124, 1, 234, 7 }, { 125, 1, 233, 7 }, { 126, 1, 232, 7 }, { 1, 6, 69, 8 }, { 2, 6, 70, 8 },
    { 3, 6, 71, 8 }, { 4, 6, 72, 8 }, { 5, 6, 73, 8 }, { 6, 6, 74, 8 }, { 7, 6, 75, 8 }, { 8, 6, 76, 8 },
    { 9, 6, 77, 8 }, { 10, 6, 78, 8 }, { 11, 6, 79, 8 }, { 12, 6, 80, 8 }, { 13, 6, 81, 8 }, { 14, 6, 82, 8 },
    { 15, 6, 83, 8 }, { 16, 6, 84, 8 }, { 17, 6, 85, 8 }, { 18, 6, 86, 8 }, { 19, 6, 87, 8 }, { 20, 6, 88, 8 },
    { 21, 6, 89, 8 }, { 22, 6, 90, 8 }, { 23, 6, 91, 8 }, { 24, 6, 92, 8 }, { 25, 6, 93, 8 }, { 26, 6, 94, 8 },
    { 27, 6, 95, 8 }, { 28, 6, 96, 8 }, { 29, 6, 97, 8 }, { 30, 6, 98, 8 }, { 31, 6, 99, 8 }, { 32, 6, 100, 8 },
    { 33, 6, 101, 8 }, { 34, 6, 102, 8 }, { 35, 6, 103, 8 }, { 36, 6, 104, 8 }, { 37, 6, 105, 8 }, { 38, 6, 106, 8 },
    { 127, 3, 55, 8 }, { 128, 3, 56, 8 }, { 129, 3, 57, 8 }, { 39, 5, 107, 8 }, { 40, 5, 108, 8 }, { 41, 5, 109, 8 },
    { 42, 5, 110, 8 }, { 43, 5, 111, 8 }, { 44, 5, 112, 8 }, { 45, 5, 113, 8 }, { 46, 5, 114, 8 }, { 47, 5, 115, 8 },
    { 48, 5, 116, 8 }, { 49, 5, 118, 8 }, { 50, 5, 117, 8 }, { 51, 5, 119, 8 }, { 52, 5, 120, 8 }, { 53, 1, 52, 8 },
    { 54, 1, 53, 8 }, { 55, 8, 10, 8 }, { 56, 8, 11, 8 }, { 57, 8, 12, 8 }, { 58, 8, 13, 8 }, { 59, 8, 14, 8 },
    { 60, 8, 15, 8 }, { 61, 8, 16, 8 }, { 62, 8, 17, 8 }, { 63, 8, 18, 8 }, { 68, 8, 19, 8 }, { 64, 8, 20, 8 },
    { 65, 8, 21, 8 }, { 66, 9, 20, 8 }, { 67, 9, 21, 8 }, { 69, 7, 242, 7 }, { 70, 7, 243, 7 }, { 71, 7, 244, 7 },
    { 72, 7, 245, 7 }, { 73, 9, 242, 7 }, { 74, 9, 243, 7 }, { 75, 9, 244, 7 }, { 76, 9, 245, 7 }, { 77, 7, 246, 7 },
    { 78, 7, 247, 7 }, { 79, 7, 248, 7 }, { 80, 7, 249, 7 }, { 81, 9, 246, 7 }, { 82, 9, 247, 7 }, { 83, 9, 248, 7 },
    { 84, 9, 249, 7 }, { 85, 7, 250, 7 }, { 86, 7, 251, 7 }, { 87, 7, 252, 7 }, { 88, 7, 253, 7 }, { 89, 9, 250, 7 },
    { 90, 9, 251, 7 }, { 91, 9, 252, 7 }, { 92, 9, 253, 7 }, { 93, 7, 254, 7 }, { 94, 7, 255, 7 }, { 95, 7, 0, 8 },
    { 96, 7, 1, 8 }, { 97, 9, 254, 7 }, { 98, 9, 255, 7 }, { 99, 9, 0, 8 }, { 100, 9, 1, 8 }, { 101, 7, 22, 8 },
    { 102, 7, 23, 8 }, { 103, 7, 24, 8 }, { 104, 7, 25, 8 }, { 105, 7, 2, 8 }, { 106, 9, 8, 8 }, { 107, 7, 3, 8 },
    { 108, 9, 9, 8 }, { 109, 7, 4, 8 }, { 110, 7, 5, 8 }, { 111, 7, 6, 8 }, { 112, 7, 7, 8 }, { 147, 4, 26, 8 },
    { 163, 4, 27, 8 }, { 164, 4, 28, 8 }, { 165, 4, 29, 8 }, { 166, 4, 30, 8 }, { 148, 4, 31, 8 }, { 149, 4, 32, 8 },
    { 150, 4, 33, 8 }, { 151, 4, 34, 8 }, { 152, 4, 35, 8 }, { 153, 4, 36, 8 }, { 154, 4, 38, 8 }, { 155, 4, 37, 8 },
    { 156, 4, 39, 8 }, { 157, 4, 41, 8 }, { 158, 4, 40, 8 }, { 167, 4, 46, 8 }, { 168, 4, 47, 8 }, { 159, 4, 48, 8 },
    { 160, 4, 49, 8 }, { 161, 4, 50, 8 }, { 162, 4, 51, 8 }, { 169, 4, 45, 8 }, { 170, 4, 54, 8 }, { 171, 4, 27, 8 },
    { 172, 4, 28, 8 }, { 173, 4, 29, 8 }, { 174, 4, 30, 8 }, { 195, 4, 67, 8 }, { 196, 4, 141, 8 }, { 175, 4, 42, 8 },
    { 176, 4, 42, 8 }, { 177, 4, 42, 8 }, { 178, 4, 42, 8 }, { 179, 4, 42, 8 }, { 180, 4, 42, 8 }, { 181, 4, 42, 8 },
    { 182, 4, 42, 8 }, { 183, 4, 42, 8 }, { 184, 4, 42, 8 }, { 185, 4, 42, 8 }, { 186, 4, 42, 8 }, { 187, 4, 42, 8 },
    { 188, 4, 42, 8 }, { 189, 4, 42, 8 }, { 190, 4, 42, 8 }, { 191, 4, 42, 8 }, { 192, 4, 42, 8 }, { 193, 4, 42, 8 },
    { 194, 4, 42, 8 }, { 145, 14, 212, 6 }, { 146, 14, 213, 6 }, { 197, 10, 127, 8 }, { 198, 11, 128, 8 },
    { 199, 12, 129, 8 }, { 132, 1, 144, 8 }, { 133, 4, 144, 8 }, { 131, 9, 142, 8 }, { 135, 4, 146, 8 },
    { 134, 9, 58, 8 }, { 137, 4, 170, 12 }, { 138, 4, 171, 12 }, { 139, 4, 172, 12 }, { 140, 4, 173, 12 },
    { 141, 9, 174, 12 }, { 142, 1, 175, 12 }, { 143, 9, 176, 12 }, { 144, 9, 177, 12 }, { 113, 13, 61, 8 },
    { 114, 13, 59, 8 }, { 115, 13, 60, 8 }, { 116, 13, 62, 8 }, { 117, 13, 172, 9 }, { 200, 20, 166, 8 },
    { 201, 15, 167, 8 }, { 202, 16, 167, 8 }, { 203, 17, 167, 8 }, { 204, 22, 169, 8 }, { 205, 18, 168, 8 },
    { 206, 19, 168, 8 }, { 207, 21, 171, 8 }, { 208, 23, 135, 9 },
};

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
                pos.x = krMessageCentreX;
                pos.y = 0.15f;
                pos = m_owner->players[m_player].PivotPos(pos);
            }
        } else {
            pos.x = krMessageCentreX;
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
