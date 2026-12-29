# Matching notes: src/gamemodes/onlineturncrash.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A98A0: the game's source file of row 51 of config/xcu/header_profiles.csv. Part of onlinemode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
gamemodes/onlinecompcrash (0x3A9280), gamemodes/onlinecrash (0x3A9EA0).

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

`#include "game/snapshotin.h"`
k2x: g_snapshotIn (0x004D5144, was two globals)

## 0x0002B690 C_vt_003A98A0::V02

m8s (31 forms; 7 found, not used): `value = V62(); int laps = mode->GetLapCount(); int v = *(MATCH_VOLATILE int *)&value; BLOCK_BORDER(laps) if (v >=
laps)` splits the compare as in the game and fixes the loop-head pad. Left: the store of value comes two rows early. It looks like a
register variable the game spills: a separate `int ahead` takes EDI from the constant 0xB (72).
m9s 18 -> MATCH (39 builds in both batches): m8s's form, the vtable read into a local in front of the store (8), and equal arms on
the snapshot count in state 6, which turn EAX / ECX there. The older notes below describe the way there.
FUNCTION: 0x0002b690 (older notes: h19c: 18 after 18 forms of the lap compare (arrays, references, inline tests). h16c: 18 after 12 forms that store or read `value` through aggregates, AssignRef and
reference helpers. h10c: 18 after 15 forms of the lap test as inlines / a 4-byte view of value; f5c 34 -> 18: the game's frame has ONE slot ([esp+0x10]) that holds both the
V62() result here and state 6's query result (whose address is taken: 0x2B910), so both are one function-scope
`int value`: memory-resident without volatile, with `mode` read first (ESI, before the V62 call) and the 0xB /
0xF constants kept in EDI / EBX. Left (3 rows + the loop-head pad that follows the size): the game stores the
result after `mov edx,[esi]; mov ecx,esi` and reloads it (`mov ecx,[esp+0x10]; cmp ecx,eax`), ours stores at
once and folds `cmp [esp+0x10],eax`; all 18: `!(value < laps)`, a laps local, `(value = V62()) >= ..`, a copy
of value read after GetLapCount, the store through `int *`; `laps <= value` 20, `value - laps >= 0` 31, the
inverted if 119, `int ahead = V62(); value = ahead` 81; a separate `int ahead` with mode first takes EDI (72;
also as a (laps, mode) helper in three forms), a `const int &` helper reads mode after the call (34).
f38a: a forceinline `LapsReached(value, mode->GetLapCount())` with (int, int) or (const int &, const int &)
parameters: 18, same rows.
Earlier: esc606: 39 -> 34: the FE4D0 stand-in now has the game's convention (this=EAX,
full on the stack, ret 4; the old loop body kept `this` in EBP, which LTCG cannot pass in a register, so it went
on the stack) and case 10 stores m_11d before m_11c (as case 9); tried esc606: `CStageBase *mode = g_game.current;`
after the m_121 store (ESI = mode as the game, but `ahead` then takes EDI and the hoisted 0xB constant is lost:
72), `V62() >= mode->GetLapCount()` / `mode->GetLapCount() <= V62()` (VC calls GetLapCount first: 36/38);
esc534: 75 -> 58 with the player count read once before the Post loop (the
game keeps it in EDI); left: the game loads g_game.current into ESI BEFORE the V62() call and spills V62's
result (tried: `CStageBase *mode = g_game.current;` first, 206: the whole switch lost its hoisted 0xF/0xB constants;
`GetLapCount() <= V62()`, 62), the loop-head pad (mov edi,edi vs ours jmp+lea+nop, follows the size before it),
and Func_FE4D0 (this=EAX) / Func_2AD10 (mode=EBX) come out stack-only in ours (CONV_STACK(full) on the
FE4D0 stand-in: no change). Older: first-cut (same shape as 0x284E0) body, not diffed in detail: the game hoists the constants 0xF/0xB/1 into ESI/EBX across the switch (cmp eax,esi at entry; mov ebx,1 shared by Func_2A060 args, flag stores and the g_73B8A8 compare) where ours uses immediates; tried: plain switch only)
The mode's state machine (per frame; this class keeps its state at +0x68). States: 0 start, 1 music up,
2 net clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready, 9 snapshot header,
10 snapshot received, 12 wait for the guests, 13 leave, 14 load the next screen, 15 done.

m9s: the game reads the mode's vtable, stores the lap count reached, calls GetLapCount (slot 6) and
reads the count back for the compare. Only this spelling gives that order; the #else is the meaning.

m9s: equal arms: no instruction, the count goes to EAX and the limit to ECX as in the game.

`m_11d = false;`
esc606: m_11d first, as case 9 (the game's store order)

## 0x0002C070 C_vt_003A98A0::Slot63

---- gamemodes_014.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0002c070
Slot 63.

## 0x0002C080 FormatWithText

---- gamemodes_015.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0002c080
