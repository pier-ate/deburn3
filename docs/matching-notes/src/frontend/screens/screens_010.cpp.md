# Matching notes: src/frontend/screens/screens_010.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CB3BackgroundComponent::Open (mode 7), expanded: the fader block written through a reference local with the
layer numbers read as two member reads (esc326 rule, the 0x8B210/0x74C60 form); its deleted 16-byte object
gives the caller's `and esp,-16` frame (esc328).

`extern const wchar_t kCheatsTitle[] = L"CHEATS";`
0x0038F9D8 (p5x: a constant array in the game)

## 0x000769F0 C_vt_003ABF74::Activate

FUNCTION: 0x000769f0
h4l 100 -> MATCH: the entries are filled in by inlined setters (each argument is evaluated before the entry's first
store); the same stores written out here, in any order, scored 94-108. The `and esp,-16` frame needs the W callees
of harness/frontend/screens/screens_010.activate.cpp (esc649) and FeFaderOpen7's dead object (esc328).
NOTE: config/tu_split.csv lists this function as 0x1F bytes (0x769F0..0x76A10, cut by the
0x76A10 "start"); it really runs to 0x76C86. Becomes the current screen, fills in the entries'
names and limits, lays the list out and opens the plain backdrop.

## 0x00076FD0 ForceCompletion

FUNCTION: 0x00076fd0 (h2l MATCH 76 -> 0: case 3 without locals: thresholds, takedowns and rank read from the racer's
fields at every use (the game's ESI / EDX / ECX and `push ecx` for Retire follow), Retire called in both arms; case 4
with `thresholds[--i] >= time`. SUPERSEDED history: the notes' cases 2/3 are today's cases 3/4 (switchcheck.py fix); w26c 119 -> 76: case 2 reads the thresholds pointer first, then the 0x111C / 0x1138 stores, a second read of m_item5C.m_value into a local (the game's second 0x1138 store and the loop compare use the same register), `thresholds[--i]` in a do/while (3 -> 0, index [eax*4-4], no strength reduction: the earlier `thresholds[i - 1]; i--` and `for (i = 2; i >= 0; ..)` forms were pointer-walked / counted from 2), Retire's argument as `arg = 5; if (rank == 4) arg = rank;`; left: thresholds in EDX/value in ESI where the game has ESI/EDX (+ the `push ebp` before the second store), the game's `push ecx` / `push 5` arms tail-merging into one call (ours selects the argument in EAX and calls); case 3 unchanged. esc397 128 -> 119, behaviour fix: case 1 also stores the entered position into g_block73B8A0 after Retire (the game's case 1 pushes 5/2 and jumps into case 0's call + store tail at 0x77019), which also gives `menu` in ESI in cases 0/1 (now the same instructions). Left: case 2 reads the threshold pointer before the 0x111C store in the game; the game's Retire(rank == 4 ? .. : 5) pushes ECX in the ==4 arm and 5 in the other (ours setne/add, or `push 4` with an if/else), and the threshold loops index [esi+eax*4-4] where ours walk a pointer; tried: do-while pointer, for i=2..0, for i=3..1 with i-1, extra dead menu read; esc397: thresholds read between the 0x111C and 0x1138 stores (no change), if/else Retire(rank)/Retire(5) (push 4, 119))
DebugMenuAction ("FORCE COMPLETION"): copies the entered results (time, score, takedowns, position,
cash) into the local racer's result block, according to the event type, and ends the race.

esc397 behaviour fix: the game stores the entered position here too (case 1's Retire
calls jump into case 0's call + store tail at 0x77019).

## 0x00077400 C_vt_003ABF24::Slot3

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
