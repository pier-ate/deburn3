# Matching notes: src/gamemodes/onlineroadrage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AA240: the game's source file of row 48 of config/xcu/header_profiles.csv. Part of onlinemode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
gamemodes/onlinecompcrash (0x3A9280), gamemodes/onlinecrash (0x3A9EA0).

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

`#include "game/snapshotin.h"`
k2x: g_snapshotIn (0x004D5144, was two globals)

CBoostBar::Add (0x17A530) as the game expands it in ResetForRace 0x29140: the same steps with the scaled
amount in a local of its own (the game's frame has a slot for the argument and one for the scaled amount).
f38a: the two sums as `bar.m_earned += scaled; bar.m_fill += scaled` (Add's own lines) or as
`fill = scaled + bar.m_fill` cost 0x29140 10 / 6 and flip the m_minFill mulss operands of BOTH V20 functions
below (this body is expanded there and removed late); keep the copies.
i4v: BarCopy reads a value the way a by-value getter does (a copy of the scaled amount for each sum, the bar size read
before the compare); with plain reads ResetForRace scores 18.

Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size. The test reads
the stored flag back (ResetForRace: DL stored, copied to AL, tested). With a constant false the branch is
dead, but VC removes it late: the bar pointer keeps a second use until then, which is why the game's
0x29D30 has `add eax,0x119c; mov byte [eax+0x50],0` instead of a folded `[eax+0x11ec]` (f38a).

## 0x00029140 C_vt_003AA240::ResetForRace

FUNCTION: 0x00029140 ?ResetForRace@C_vt_003AA240@@UAEXXZ
(i4v: MATCH, 18 -> 0: the scaled amount and the bar size read through a by-value copy (BarCopy) in BarTopUp, earned stored
before fill is summed; the start-timer factor through g_game.current. Superseded history, was NONMATCHING: h10c: the two sums through five inlines with a local, 160 forms: 18 at best; f4b: 18 holds after 11 more Add-tail forms: `float e = bar.m_earned; float f = bar.m_fill;` then both stores, or `earned = amount; earned += bar.m_earned; amount += bar.m_fill;` 19 (everything as the game except earned = `movss xmm1,[earned]; addss xmm1,xmm0` for the game's `movaps xmm1,xmm0; addss xmm1,[earned]`); that form with earned through a racer offset, a `float *`, a second bar pointer or the full member path 23; sums field-first into locals 24; `fill = amount + m_fill` first 24; TU-local __forceinline tail / whole-Add helpers taking a bar pointer 28 / 32. esc671: 18 holds, Add tail only. The game: `movaps xmm1,xmm0` (earned = amount), `addss xmm0,[fill]` in place, `comiss`, `addss xmm1,[earned]`, earned stored before fill. Swapping the two stores of the kept form gives the game's store order at the same 18 (not kept: no gain). Through a `float *raw = (float *)&bar` the fill add is in place as in the game, but earned becomes `movss xmm1,[earned]; addss xmm1,xmm0` (19: `raw[15] += amount; raw[14] += amount`, also with `amount + raw[15]`, an inline by-value AddF helper, both sums amount-first, two locals); `float e = amount; e += raw[15]; raw[15] = e;` gives the game's copy + memory add but then the fill add loads the field (23; with the stores after both sums 24); a reference-returning RawAt template on bar or racer 28-32; member forms (real Add order 28, bar pointer 28, e/amount in place 19-24). esc306: 24 -> 18 with `fill = amount; earned = amount; fill += m_fill; earned += m_earned` (one load less: earned now adds the field to amount's own register; the game gives amount's register to fill and copies it for earned); declaration/add/store orders of the two, in-place `amount += m_fill`, and the clamp before the stores (29) all 18-29; esc114: 38 -> 24 with `bar.m_full = g_fe_463C65; if (bar.m_full)` (the test reads the stored flag back: forwarded, so DL is stored and copied to AL; this also gave the vcall's EAX); esc114 Add-tail forms all 24-40: Add's own `m_earned += a; m_fill += a` (28), an amount copy, earned/fill locals, in-place amount; the game keeps amount in XMM0 at the join after the vcall arm (ours reloads it from [esp+0x10]); left: the Add tail (game `movaps xmm1,xmm0` + `addss xmm0,[fill]`, ours loads fill/earned into xmm1/xmm2); tried: signed/unsigned switch, ranked local, mode local, fill-first, forceinline Add helper, real bar.Add call (not inlined, 299), amount+field operand order (neutral); kept: &g_fe_463C65 escaped in driver (54->42), bool full local (-> 42), fill temp computed before earned (-> 38); suspect: XMM reference-weight tie in the Add tail; best score 38)
(h18c) 18 holds: the two sums in array elements or struct fields, 14 forms.
(f38a) 18 holds. The flag store + Add expansion now come from BarSetFull / BarTopUp above (same code as the old in-line block). Everything up to the tail is identical; the tail differs in 6 rows: game `movaps xmm1,xmm0; addss xmm0,[fill]; comiss xmm0,[size]; addss xmm1,[earned]; store earned; store fill`, ours `movss xmm1,[fill]; addss xmm1,xmm0; comiss; addss xmm0,[earned]; store fill; store earned`. `float fill = scaled + bar.m_fill; float earned = scaled + bar.m_earned;` then earned, fill stored gives the game's row ORDER with both adds field-first (`movss xmm1,[fill]; movss xmm2,[earned]; addss xmm1,xmm0; ..`, 24) and flips both V20s' mulss; `earned = scaled; earned += m_earned; scaled += m_fill` 19; Add's own `+=` lines 28. The real CBoostBar::Add called from BarSetFull is not expanded at any -inlT (273; the driver already links score_001.cpp). The game's own Add 0x17A530 has the field-first rows, so the expansion here is not Add's body compiled in place.
Slot 27: picks the start-timer length from the track id (a 64-bit CgsID switch), applies it to every
network player's racer, keeps the boost bars topped up in ranked games, then the base reset.
