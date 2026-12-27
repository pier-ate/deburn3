# Matching notes: src/profile/profile_001.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0001AF40 __declspec

FUNCTION: 0x0001af40
Out-of-line copy of Floor (core/maths.h). A COMDAT, as in the game: its callers keep no XMM register over the call
(0xC6720, i2w).

## 0x0001B2B0 Profile_1B2B0

FUNCTION: 0x0001b2b0
Clear the flags (dst=EDX). esc319: every run after the head is a byte clear loop over a field group (each expands to its
own zero, which is why the game re-zeroes EAX and alternates EAX/ECX); the head is a memset (mov ecx,N before mov edi:
memset; lea edi first: loop).

## 0x0001B3A0 Profile_1B3A0

o5x: one loop per count, as in the game: written out, VC sinks the two float stores to the end (16)

## 0x0001B6F0 AddClamped

core/maths.h Min/Max (MMX asm helpers, HAND-ASM there) forced inline: ApplyProfile expands both
after Floor/MaxF (0x1BF64: movd/pcmpgtd/pand/pandn/por/emms), but calls them out of line when
they are named directly (esc18: ApplyProfile then differs). The wrappers carry no asm of their own.

## 0x0001BA00 SProfileRecord::RecordBestA

FUNCTION: 0x0001ba00
The "already beaten" exit is a flag + break (one store of the new best at the end); an early
`return` from the scan loop put both saves in one block and swapped the ESI/EBX push order (esc90).

## 0x0001BCC0 SProfileRecord::IsTrackOpen

A member that never uses `this`: its two callers load g_profile for it (h2l).
FUNCTION: 0x0001bcc0

## 0x0001BE60 ApplyProfile

`float progress = MaxF((float)(g_calculatedData.m_medals[3].total + g_calculatedData.m_numCarsUnlocked - 3), 0.0f);`
esc62: the game loads 0x44D1B8 first

## 0x0001C340 Profile_1C340

n13x: the flags and the counts are places in ONE object, so a flag store may change a count, and the plain loops below are the game's; as
four globals of their own 161.
FUNCTION: 0x0001c340 (MATCH; n13x 23 -> 0, plain C++, 7 builds: no helpers, the arrays cleared by loops, one set of locals for both passes, one data object)
Which events (g_calculatedData.m_eventUnlocked) and vehicles (g_calculatedData.m_crashUnlocked) a record has unlocked, from the
unlock rules of the vehicle database's entries.

## 0x0001C9D0 Profile_1C9D0

FUNCTION: 0x0001c9d0 Profile_1C9D0
esc338 MATCH: the last 49 points were the count loop, fixed by counting through a view of the
g_calculatedData.m_trackOpen block (see below).
Open the tracks of every unlocked, played event of the record (cups expand to their member events), then count the open tracks.

The count stays in memory (`inc dword [0x44D164]` per track): the flags read here are in the same object (esc338).

## 0x0001CBC0 IsCarEarned

FUNCTION: 0x0001cbc0 IsCarEarned
h8p 283 -> MATCH: every kind sets `earned` and breaks to one return (the bool then lives in AL and `arg` in ECX, and
EBX is saved only at the switch), the counters are tested as `counter >= arg`, CarUnlockArg selects its value with one
`?:` into a local (the game's `mov eax,[rank]; mov ecx,eax`), and the flag loops of kinds 0xC / 0xD leave through a
goto (`break` unrolls the loop, `earned = false; break;` jumps to the other fail exit). `bool all` loop helpers: 74-87.
Notes from before the match:
w51i (283, unchanged): escadd.py --each over g_carClass/g_carRank/g_calculatedData.m_eventUnlocked/g_calculatedData.m_numGold/g_calculatedData.m_numSpecialGold/g_fe_44D*/g_calculatedData.m_numTargetsMet moved
nothing. The game's only caller (UpdateUnlockedCars 0x1CE70) holds record in EDI and still calls with `mov ecx,edi`: the callee's
ECX record is the game's own choice, not the caller's register. The game pushes EBX only in the jump-table dispatch block (the
default / kind-0 exits pop only EDI/ESI) and its kind 0xC/0xD/0xE blocks sit in table order with `jge 0x1CE79` to the shared
`pop ebx; pop edi; mov al,1; pop esi; ret`.
w49k (283, unchanged): the game's layout read from the listing: `xor al,al` (earned = false) before the kind switch, the
range-checked kind read twice (arg, then the switch), `push ebx` only at the switch (BL = 3 for the loops; the default and
kind-0 exits pop without it), every `if (cond) return true;` kind is `jcc 0x1CE17` (to the shared exit with AL = 0) then its
own `pop; mov al,1; pop; ret`, the loop kinds fail to a shared `xor al,al`. Kinds 1/2 + 0xB-0xD in that `earned`/break form
only (record stays ECX -> EDI copy, nothing lost) 309; with 4/5/6/9/10 too 309 and UpdateUnlockedCars 0x1CE70 +
ApplyProfile 0x1BE60 are lost (record becomes a direct EDI param: no `mov edi,ecx` at entry, the callee loads EDI).
w27b (283, unchanged): the game's simple kinds are `if (cond) return true; break;` over a `bool earned = false`
held in AL (`xor al,al` at 0x1CC11, fail paths jump to the exit with AL still 0: `jb 0x1ce17`), ours `return cond`
as setcc. Writing kind 1/2 that way scores 288/285, and kinds 4/5/6/9/10 as well LOSE UpdateUnlockedCars and
ApplyProfile in this harness (the same direct-EDI `record` effect as match_m7): a pinned convention for
IsCarEarned in the driver is the untried lever.
NONMATCHING: the game keeps a bool result in AL (`xor al,al` before the kind switch), the argument
in ECX and the constant 3 in BL (ebx pushed at the switch); ours keeps the argument in EAX and
returns per case. Every `earned`-variable form tried (match_m7: 10 variants) moved `record` to a
direct EDI param and cost UpdateUnlockedCars 0x1CE70 and ApplyProfile 0x1BE60 their match.
Whether car `car` (0..66) is earned under `record`: by its unlock kind g_carClass[car] (0 = always,
1 = its event unlocked, 2 = its event won (result 3), 3 = a whole series won, 4/5/10 = counters, ...).

## 0x0001D490 UpdateGoals

The region of a track variant from its id's first letter: U 0, E 1, A 2, else 3. GetTrackRegion
(0x1586A0) inlined: the game reads g_trackVariants[variant] at the call. It is TrackRegionAt in
assets/trackregion.h (esc167 replaced this TU's private TrackRegion).

## 0x0001D4C0 Profile_1D4C0

FUNCTION: 0x0001d4c0
Per-region counts of the events and vehicles (by best level), and the special-event flags.
esc390: the entry pointer `e` with e->info re-read at each use (119 -> MATCH): the game keeps the
folded `[base+i+0x34]` load plus a dead `add eax,ebp` (loop 1) / an unfolded `add eax,ebx` (loop 2).

## 0x0001DFC0 SelectEventOrVehicle

FUNCTION: 0x0001dfc0 ?SelectEventOrVehicle@@YAXHPAUSProfileRecord@@@Z
f38j: the event and vehicle indices are two locals (`event`, `vehicle`) joined in `index` at the end of each arm;
one `index` reused for both calls gave the isEvent flag ECX and the loaded level EDX (score 9 for 30+ forms).
Remember the front end's selected event or vehicle at `level` and keep the best level reached.

## 0x0001E1A0 Func_1E1A0

FUNCTION: 0x0001e1a0 Func_1E1A0
Whether event `event` is still open to this profile and fits its current pick (bestRank = ECX). esc106: the
last statement is `return true` (the game's final block is the true epilogue; a trailing `return false` puts
the false epilogue last), the member-loop hit jumps to it, and every other exit is an early `return false`.

## 0x0001E2B0 Func_1E2B0

Index of a track variant (the inlined copy of FindTrackIndex, 0x158640): TrackIndexOf in
assets/trackregion.h (esc167 replaced this TU's private FindVariantIdx and TrackVariantSlot).

## 0x0001E5C0 Func_1E5C0

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CB3ProfileCalculatedData g_calculatedData;`
0x0044CFC8 (q33x: from core/zerodata.cpp)

`CRaceStats g_raceStats;`
0x0044D620 (q33x: from gamemodes/C_vt_003AAE48.cpp)
