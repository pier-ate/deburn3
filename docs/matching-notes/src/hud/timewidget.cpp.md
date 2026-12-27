# Matching notes: src/hud/timewidget.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x00051C70 CTimeWidget::Init

FUNCTION: 0x00051c70 ?Init@CTimeWidget@@QAE_NHHH_N0@Z
esc373 (204 -> MATCH): each bar is placed with the header CHudSprite::Place in hud/escapedistance/hud/laptimer's form
(size/pos/pivot CVec2 locals by reference, `uv[1] = k19 / (grid * 32) * (27.0f / 200.0f)`): Place's by-ref
size goes through memory, so 200/27 are no longer hoisted into XMM6; 19.0 stays a local (a literal folds the
0.135 multiply away); the icon table loop is `int i = 0; do ... while (++i < 3);` (a for loop is unrolled and
the table folded; a pointer loop compares unsigned, jb vs the game's jl); the t/60 block is Update 0x51FE0's
(tmp2 copy, separate result local, `else t = raw`).
Creates the race-time widget: the time text, and with hasBar a label, an icon and the bar behind them.

## 0x00051FE0 CTimeWidget::Update

FUNCTION: 0x00051fe0 ?Update@CTimeWidget@@UAEXM@Z (esc674 MATCH 26 -> 0, harness only: the driver called this vtable-only function directly; reached through a volatile object pointer (virtual dispatch) EDI is saved around the idiv as in the game; history: esc599: the tight EDI push/pop around the idiv did not follow a forceinline Round/Centi helper (local struct), a block around the % 100 or FormatRaceTime's mins-first form (all 26); same un-CSE'd t/60 conversion as 0x52620 (game recomputes it; constants held in XMM3/XMM4); field layout and tail jmp match; tried: the 0x52620 variants only; esc371: 82 -> 49 with FormatRaceTime's `float tmp2 = t` copy for the second (int)(t/60) (un-CSEs it, 1/60 and 60 hoisted into XMM3/XMM4), 49 -> 26 with a separate result `t` (raw stays in XMM1, `else t = raw;` = the game's jmp over movaps xmm0,xmm1); left: EDI saved at entry for the whole function where the game pushes/pops it around the idiv only (as FormatRaceTime does); `||` test with the arms swapped: no change)

## 0x000520D0 ShowRaceTime

esc683: the two cues through inline candidates. UpdateRaceTimeView is an aligned frame; its direct calls took
FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.

## 0x000521F0 UpdateRaceTimeView

FUNCTION: 0x000521f0 (NONMATCHING h5h 144 -> 14: `mins` is an int local and the time is rebuilt in steps (`lap = mins; lap *= 60; lap += secs;
lap += cs * 0.01`), which also ends a scratch-register rotation through three later calls; `uv0` declared right after `uv1`
(the 0.5 / 1.0 loads), pos.y between two statements. 0 in a scratch build with the SetText 0xF68E0 parameter order of
docs/research/batches/h5h (merge item). Older: best-effort reconstruction: the control flow (countdown mark search, sound cue, best-time lookup, time formatting, text/icon set-up) follows the original, but the argument slots of the two SetText calls and the SetImage call are approximated; compiles and links, harness differs; tried: one draft only; esc520 266 -> 191: m_d4 stores the marks POINTER (behaviour fix), `int i = 3; while (i--)` mark loop, busy test flattened to `if (state < busy || ..) {..} if (state == 4) state = 0;`, the CgsID read as one 64-bit field, FormatRaceTime's tmp2 form; entry to +0x101 matches. Left: frame 0x74 vs 0x54 (the SetText/SetImage locals share slots in the game), the lap sum order (source order of the final add made no difference), `pos.x - 2.0f` for x: 208; f13c 191 -> 144: the tail re-read from the game (BEHAVIOUR FIXES: the label's pos is (0, y) with the time text's y, not (0, 0); the icon's pos is (0, 13.5) and its pivot (0, 0.5), not (0, 0) / (0.5, 0.5)); colour/pivot/pos in blocks so the SetImage arm's locals share their slots (frame 0x54 as the game: uv1 on pos, size on pivot, the icon pivot on colour, white on the Lerp temporary), y kept in a local (the game spills it at +0x30 and re-stores pos.y from it), white stored x..w. Left: (a) the lap sum: the game truncates the minutes (`mulss xmm1,xmm3; cvttss2si edx`) and converts them back BEFORE the idiv and accumulates in XMM1; ours after it via XMM0; six forms all compile to the same code (int mins / float mins / `whole` local before or after cs, `lap = ..; lap += cs * 0.01f`, the tmp2 copy on the other conversion, cs inline); (b) one EAX/ECX/EDX rotation through all three calls (game: lea -> EAX, sprite -> EDX, state -> ECX; ours ECX / EAX / EDX), unchanged by direct ((CFeSprite *)spr) calls; (c) store order of y / pos.x and of the SetImage arm's zeros (game: one XMM1 zero stored last). Argument-list temporaries (TempVec2, esc535) 196: the frame grows again)
Refreshes the time widget: plays the countdown cues as the shown time passes its marks and
formats the best time next to the label (a clock icon when no time is shown).

f0c/f10 are the track's CgsID, read as one 64-bit value (pushed hi, lo).

## 0x00052620 FormatRaceTime

`extern char  g_hudViewBlock0[0x1880], g_hudViewBlock1[0x1880];`
(b7x) defined at the end of this file

g21 (esc44 wrapper): Construct holds CVec4 locals (`and esp,-16`, as the game), which takes EBX away as a
parameter register from everything it calls directly; the game's CPool::Init 0x1BEF30 below InitSpriteView
keeps EBX, so the call was not made from the aligned body itself.

## 0x000526C0 CB3HUDManager::Construct

FUNCTION: 0x000526c0 ?Construct@CB3HUDManager@@QAEXXZ
h17d: 12 in the whole-program link (`xor eax,eax; push esi` before the +0x170 / +0x174 stores), cause open: not
reproduced by ~19 stand-in variants nor by the real InitSpriteView / InitPoolView2D / CPool::Init bodies.
(h14d 16 -> MATCH: every colour through an inlined by-value colour function. Before: esc420 191 -> 31: the game keeps BOTH rectMin store pairs; two identical member pairs folded into one, which freed a register and moved this/zero/counter homes; one pair through a CVec2 pointer keeps both (this=EDI, zero EBX, counter spilled, as the game). Left: the loop pointer is based at this+0x10 (player) where the game bases it at +0x4C (rectMin.y); r declared at the loop top, pairs swapped, a float* to .y, widgets/m_64 order: all 31; and the s=1/255 slot store scheduled before v.z in the white/colourMid blocks. tried before: layoutMode/m_174 order, CVec2 temp vs per-float rect stores x2, volatile counter; f5c 31 -> 16: the two pairs are two `rectMin.Set(0, 0)` calls (CVec2::Set keeps both pairs AND bases the loop pointer at rectMin.y; two CVec2* locals to rectMin do the same; `= CVec2(0, 0)` twice 173, i++ between the pairs 196). Left (16): only the operator* scale slot store in the white / colourMid blocks, scheduled before v.z / v.w in the game; insensitive to source order: s before v, s between y and z, `v * (1.0f / 255.0f)` all 16; `v *= s; white = v` 36, `white = v; white *= s` 33, w..x store order 17; f38j: only the white and colourMid blocks differ, colourLo already has the game's w, s, x, y, z order; s assigned once / dropped per block / before the vector, and a Colour255(r, g, b, a) inline helper: all 16; all 23 other component orders of each of the two blocks 15-18+ (white with w first or second 15), w first in all six 33)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
