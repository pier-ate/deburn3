# Matching notes: src/score/score_004.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00199350 HEADER_INLINE

The combo tables ScoreComboStep reads (.rdata messages, .data points; indexed from Min(count, 2) + kind * 2,
kind 2..4, so the bases sit before the first used entry).
(q15x) Two entries per kind, kinds 0 and 1 are empty: the .rdata has the zero bytes at 0x3A4AEC and 0x3A4AF8.

`#define COMBO_REPEAT(level, kind) ((level) + (kind) * 2 - 5)`
(b6x) level 1-2, kind 2-4: entry 0-5 behind the four empty ones

`extern const unsigned char g_comboEventMsg[15] = { 55, 56, 57, 58, 59, 60, 61, 62, 63, 68, 68, 68, 64, 64, 64 };`
0x003A4B04 (b6x: event + kind * 3, kind 0-4)

Post the message on a combo and, in a scoring mode, add the points to its racer's totals.
esc246 (ddc): forceinline, racer by const reference, the stats block (+0x10D0) as a pointer.

(q18x) from core/gamedata.cpp; include/score/combo.h has the declaration.

`#define RAWF(T, base, off) (*(T *)((char *)(base) + (off)))`
esc449: RawAt is a call under inline_depth(0)

## 0x00199460 ScoreTailgateAward

`combo->Post(g_comboEventMsg[2 * 3 + step], points, 1, false);`
(q18x) 0x003A4B0A = the entries of kind 2

## 0x001994D0 CAwardTracker::Credit

FUNCTION: 0x001994d0 (h4e 116 -> MATCH: Min / Max called directly instead of through __forceinline wrappers: a wrapper's
argument temp takes a scratch register turn, which had rotated EAX / ECX / EDX from the first call on (87 -> 10 -> 0);
`m_08` read again for `driver` instead of a shared local (87: the game reads +0x173 twice).
History: h3e 340 -> 116, about 60 forms: the revenge award through PostHere, whose
parameters give the game's esi = points / edi = 0xA7 copies (315, and combo lands in EBP); `Min(n - 1, 4) - 1` in
the long chain; one `signature` local for the bit; +0xAC through a named pointer; `driver` as its own copy and the
two variant arms each setting the message (206 -> 170); the model id as one CgsID local (123) and both table ids
compared as CgsIDs, which puts the loop pointers on sectionMin / variant like the game; `points` loaded after
`msg` (the game's prologue row for row; 107 with it at the top, but then the prologue differs).
Left: the switch and the `== 4` test share one byte load in ours (the game reads +0x173 twice) and the variant is
compared in memory; a volatile read, or the variant in a local, moves `single` into EBX (303-313). From the slam
arm on the scratch registers are one step rotated (game ECX, ours EAX): that is most of the remaining rows.
Superseded notes: w59e 375 -> 340: the zone and car loops index the tables at every use (`g_takedownCars[i].msg` after the break; the game re-indexes `shl eax,4; movzx eax,[eax+0x3a4bc8]` / `lea edx,[edi+edi*2]; [edx*8+0x3a5000]` while the compares walk an induction pointer, so `i` stays live) instead of a `const STakedownCar &e` / `const STakedownZone &z` reference (375 -> 346), and `points` is declared right after `now` before `single` (340); left: the game's IV pointers sit on other fields (zones: sectionMin, ours trackB; cars: variant, ours idA), the game keeps `points` in EBX on the non-slam path (cached copy of its slot) and `single` / the zone loop's `i` in stack slots, ours gives EBX to `single` / `i`, the points load sits after the slam test in the game (ours at the top); w49c 436 -> 375: the harness stand-in CWorldStream::SectionOfB (harness/score/score.credit.cpp) takes this=ECX, slot=ESI like the game (the esc356 two-call body; conv line DIFF(regs) before; 0x198E60 stays 14); FindTrackIndex's stand-in now reads both CgsID dwords (conv probe said stack[+4] only, cosmetic); then: MVP draft from the disassembly, mvploop82; w23a (436, no change): the allocation differs function-wide, not one block: the game homes combo in EBP, `points` in EBX (loaded at +0x7F) and keeps `single` (the `sete` at +0x1F), `special` and `victim` in stack slots (victim reloaded into EDX per stretch), ours homes combo in ESI, `single` in EBX and `points` in a slot. Tried: `single` as a direct g_raceState.numLocal == 1 at both uses (478), CONV_EXPOSE(victim) (puts victim in its slot like the game, 435, `single` still takes EBX: dropped, adds an __asm for 1 point); esc550 479 -> 428: out of the function-wide inline_depth(0), Min/Max through the ScMin/ScMax wrappers (lifted without them: 479); left: the game takes combo from the stack into EBP (ours ESI), `single` kept in a stack byte, the 0x128 counter re-read after the Min call; esc449: RawAt/RacerNoAwards written as the RAWF macro (they were 34 out-of-line calls under the function's inline_depth(0); the game makes 16, the Min/Max/Post/table/vcall ones); esc646: score 436 since esc583 pinned this to its declared thiscall in score.drv.cpp (the game's convention; 0x198E60 22 -> 14): the 428 was measured under LTCG's custom convention, so 436 is the faithful number, kept)
Credits `combo`'s racer with a takedown of `victim`: picks the message (standard 0x93, the traffic kind 0x94..0x9C,
a racer 0x9D, a signature zone/car from the tables, aftertouch 0xA9, or the flagB kind), posts it with the
points, counts the kind (racer +0x118C flagB, +0x1190 signature, +0x1194 standard: the TAKEDOWN BREAKDOWN rows),
pays the quick/long chain and the revenge bonus, and adds the points to the racer's totals (+0x4C, +0xAC).

## 0x00199EB0 CScoreCombo::PostAward

---- score_005.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x00199eb0
Award 0xC5 + type (types 0..2) with a value; CScoreCombo::Post inlined three times and
tail-merged. One caller (0x25E4B, game-mode rules).

## 0x0019A030 CScoreCombo::CurrentEvent

---- score_006.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x0019a030
Two callers (0x18F4F9, 0x18F53F, this = racer+0x11F4).

## 0x0019A050 ScoreComboStep

FUNCTION: 0x0019a050
One scoring event on a racer's combo (kind: 1 streak, 3/4 takedown kinds, 5 slam; victim the other racer).
A repeat on the same victim within a second of the last step grows the combo count (kind 2, or 3 when the
victim's own combo targets us and is newer; 4 for another victim) and posts the repeat message and points on
both sides. Otherwise the event's message: slams from the slam tables (own and victim), others from the event
table, where 0x40 is a takedown (0x41/0x43 with the trade bonus flag +0x11EE, else 0x40/0x42). Records the
victim and the time on both.
esc246 (ddc body): separate time stores in both chain arms, the repeat level and the table index computed
at each read, the slam index built up in steps, 1.0f read as g_k3B168C[0].
