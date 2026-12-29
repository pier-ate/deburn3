# Matching notes: src/hud/primarymessage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AB38C: the game's source file of row 111 of config/xcu/header_profiles.csv. Part of awardmessage.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "cg1/twodtext.h"`
esc176: DrawRectsRef / Vec2 (StrikeScoreDraw's ring draws)

esc683: the award cue through an inline candidate. Refresh is an aligned frame; its direct call took FindSound
0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.

## 0x00054630 CB3HUDPrimaryMessage::Init

FUNCTION: 0x00054630 ?Init@CB3HUDPrimaryMessage@@QAE_NHHHH@Z
esc605: the icon set-up is the handler's inline Init(dict, layerA, layerB) (awardmessage.h): its arguments are
evaluated first and its body stores the zeros before the three arguments (49 -> MATCH).

## 0x00054700 CB3HUDPrimaryMessage::Refresh

FUNCTION: 0x00054700 ?Refresh@CB3HUDPrimaryMessage@@QAEXXZ (MATCH s1x 13 -> 0: Free written in both arms, tools/slotorder.py. Older: m10h 13 unchanged, 20 forms: pivot / share as own locals 13-37, flagA set in each arm or later 21-61, `row` through a reference 13. m9h 13 unchanged, 26 forms: equal arms on arg / extra / pos / kind with `row` in the condition 17-183, `row` stays at slot 0x20. m8h 13 unchanged, 56 forms: one more reference to `row` puts every slot right, but every form without its extra load goes back to 13. m4c 13 unchanged, 51 forms: a volatile store of `row` puts every stack slot right (score 54, one extra reload), so `row` needs one more reference; i3p 171 -> 13: flagB is set by the first if and tested by a second one that
places the icon; VC threads the jumps, which puts the kind 4 / 3 arm after the layout arm's kind 3 case, as in the game. Left: only
row's stack slot (game [esp+0x10], ours the hole at [esp+0x20]; extra and replay 4 bytes higher); no gain from ~150 forms and 499 climbed.
h18d 171: the icon in a local, the owner read again in the layout arm (~600 forms). h8d 270 -> 171: the harness's prompt-text and icon
stand-ins kept &pos (-> 246 with the real hud/stylisedtext2d bodies); one vector for pivot, result and final position, the owner in a
local, flag and state read together before the test. Left: the kind 4/3 arm stands after the layout arm in the game,
own / m_progress in ESI / EBX (ours swapped). w51l 270 unchanged; found: the game has ONE PivotPos call site (both pivot arms jump to a shared `lea edx,[pivot]; movss [pivot.y],xmm0; call 0x53C90`, the 0.5 x store in each arm, A1 the layout-2 kind-3 GetAlignPos arm bypasses it) where ours has two; one `CVec2 at;` declared before the layoutMode test with `at = PivotPos(CVec2(0.5f, y))` in both arms (and the GetAlignPos arms into the same `at`) gives the shared call and the game's 262 insns but scores 295 (frame 0x30: the named 8-byte local takes the low slot [esp+0x18] shared with `arg` and the return temporaries go to +0x30, the game has the temporaries at +0x18 (sharing with arg) and the named local at +0x28); with pivot AND at shared 323, pivot/at in `pivot = CVec2(..)` form 323; the old two-local form kept; the game's frame also has the kind 4/3 arm A1 after the outer else (still ours directly after B); w49i 320 -> 270 + BEHAVIOUR FIX: the game's layoutMode test is `== 2 ? (kind == 3 ? GetAlignPos +64 : PivotPos(0.5, 0.15)) : PivotPos(0.5, 0.23)` (`cmp [eax+0x170],2; jne` to the 0.23 arm, the kind-3 test falls through), the draft had the arms swapped (`== 2` -> 0.23, else kind-3 / 0.15): wrong pivot constants in one of the two layouts; nested `if (kind == 3)` inside `layoutMode == 2` also gives the game's block order for that half; left: the kind 4/3 GetAlignPos arm (A) sits right after the kind-else arm (B) in ours but after the outer else arm in the game (order B, outer else, A; a switch with the default first gave the same order plus a range test `cmp 3; jb; cmp 4; ja`: 322 with the old C arms, 278 with the fixed ones; the if/else is 270), frame 0x30 vs 0x28, px/py XMM1/XMM2 swapped (game px=XMM2, py=XMM1 at the join: `divss xmm2,[eax+8]; divss xmm1,[eax+0xc]`), the StrikeIconStart pos stored after the pushes in the game; w26a 354 -> 320: the position is two scalars px/py (the game keeps x, y in XMM2/XMM1 from each arm to the join, no `pos` stores in the arms) and `CVec2 pos(px / size.x, py / size.y)` is built at the join; `pos` as the CVec2 written by `pos = GetAlignPos(1); pos.x += 64` instead: 361; left: x/y in XMM1/XMM2 (game XMM2/XMM1: unaffected by declaration order), frame 0x30 vs 0x28, the game copies each GetAlignPos/PivotPos result via ints into pos's own slot [esp+0x28] and the kind-3 test is hoisted above the PivotPos arm's lea; older: frame and register homes differ: the game has `and esp,-8` (aligned, GetAlignPos 0x53BE0 is 8-aligned) and the award row in EBX/[esp+0x10] while ours has no `and esp`; return reads now copy through `a = GetAlignPos(1)` into a scoped CVec2 (armscoped, 420 -> 415: the copy-from-temp form moved the read off the slot); tried: hp named local (this=EBX), m_owner->players expressions, const-ref bind to the temp (420, no change), outer-scope CVec2 a (415), ALIGN_NEED in the GetAlignPos/PivotPos stand-ins (no change, reverted); suspect: the CVec2 pivot/pos alignment frame, needs an aligned provider; best score 415)
Called every update: when a new award is posted (the score combo's row), picks the icon animation for its kind
and places it (above the player's anchor, or at the pivot in split screen), then clears the posted award.
esc513 415 (note) / 413 -> 354: the `and esp,-8` frame is back once the driver stops calling Refresh and Update
directly from HarnessEntry (the game reaches Update only through the vtable): a virtual call through a volatile
pointer. Left: frame 0x30 vs the game's 0x28, slot offsets, the kind 4/3 arm layout (inverting the test: no change).

s1x: matching: Free is written in both arms; the compiler merges them, but the row counts one use more,
which gives the game's stack slots

`if (!flagB) {`
i3p: tested again; VC threads the jumps and puts the 4 / 3 arm where the game has it
