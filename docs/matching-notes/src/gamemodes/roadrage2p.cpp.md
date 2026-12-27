# Matching notes: src/gamemodes/roadrage2p.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A9B18: the game's source file of row 37 of config/xcu/header_profiles.csv. Part of crashmode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).

## 0x00024400 C_vt_003A9B18::V67

FUNCTION: 0x00024400 ?V67@C_vt_003A9B18@@UAEXXZ
h18c 27 -> MATCH: the lap count is a per-racer array like the other three (`laps[i]`); a scalar local folds into the
compare for both racers, the game loads racer 0's into ECX first (0x24421). Older notes (h12c: 27 holds, 8 forms incl. the racer pool through g_world; h10c: 27 after 39 forms of the two tests as inlines with locals or a 4-byte view; prologue, frame (0x18) and everything from the loop at 0x244a0 on follow the original, but the unrolled flag set-up allocates lim=ECX/temps=AL/anyAbsent=DL where the game has lim=EAX, the field in ECX, temps and anyAbsent in CL, and cmp [mem],reg for racer 1; tried: first draft (frame 0x14), locals initialised before the V67 call (frame now right), lim local with <= and >= forms, level local; sv18_10: no lim local, racer pointer local, walked pointer, bool temps, assignment-in-if, inline Reached helper (expr and if/return forms), statement/flag order swaps, anyAbsent declared after the call: all 27 or worse; suspect: pure allocation tie in the unrolled first iteration, probably a cross-module LTCG effect; best score 27; esc662: esc660's aggregate / memcpy copies of lap and/or the lap count (in the loop or hoisted; the racers sit at constant addresses after unrolling, so the copies are forwarded) and the count read first: 27, `laps <= lap` 32, hoisted byte aggregate 29 (11 forms). The game's two iterations differ: racer 0 loads lap into ECX and `cmp ecx,eax; setge cl`, racer 1 `cmp [lap],eax; setge al`: the setcc result takes the register of an operand that dies; f5c: 10 more forms, all 27: the lap count read before the loop, lap/laps at function scope in either order, no locals, an unsigned char laps local, lap read through racers[i], `!(lap < laps)`, `? true : false`; worse: a bool local stored into reached[i] 147, a do-while walking the pool 146. The game never uses EDX in the unrolled part yet takes ESI for the absent field: its EAX/ECX/EDX rotation saw one more temp than ours; f38r, 8 more forms: the lap count read first with r / lap in three orders, racers[i] set first and read back, no r local, the lap read inside the compare: 27; racers[i] stored after the flag 38, `missing` declared first 33; no look-alike)
Slot 67: run the 0x3A99A8 slot 67 on this object, then finish the local racers of a split-screen
race: when a local racer is out, the other one that has reached the finish count (or the last
one standing) is finished too.
