m7c (Opus escalation, wave i): HUD, prompts, panels, menu screens, net, cg1 small folders. STATUS: done

1 matched of 28 attempted (0xFBF50). Attempts = different builds counted from build/agent_m7c/counts_<va>.txt, all written by hand
(no climb, no permuter). "kept" = in src/. Every other src/ change is a comment.

va | size | status | attempts | note
0x000FBF50 | - | MATCH | 14 | 15 -> 0: messages 0 and 1 written out, one BLOCK_BORDER after message 0's flags / seq
0x0005C380 | - | NONMATCHING 122 | 43 | two 8-byte alignment holes in our frame; a third vector for the sheared point gives the game's frame 0x154 but 149 (slots)
0x0005B670 | - | NONMATCHING 281 | 12 | const-reference and operator forms 281-392
0x00055150 | - | NONMATCHING 67 | 27 | m1c's 41 (volatile, not kept) is not improved: borders 49-59; left is scale formed in XMM1 (ours XMM0)
0x0015F5E0 | - | NONMATCHING 22 | 23 | m5b's `z ? z : z` 22-168; 16 at best (volatile limit read, with a volatile or reference read of m_1C or m_track: same 16); equal arms / borders 52-245
0x000828F0 | - | NONMATCHING 2 | 10 | borders 2-16, volatile title / bank reads 2; solved by m5b, not touched here
0x0004FCA0 | - | NONMATCHING 7 | 27 | equal arms on the draw arguments 13, borders 7-30; m5b's `z ? z : z` on the second loop's arguments 7-264
0x001B33A0 | 107 | NONMATCHING 10 | 29 | border between the m_2C store and `result = file` gives 5, not kept
0x001BB6B0 | - | NONMATCHING 49 | 44 | border between `player` and its test in both loops gives 31, not kept
0x001B58E0 | - | NONMATCHING 14 | 40 | border instead of the ternaries gives 10, not kept
0x00085F70 | - | NONMATCHING 17 | 34 | border after the fader's m_0B store gives 13 (only the layer's register left), not kept
0x00080BD0 | - | NONMATCHING 16 | 6 | borders 17-48
0x00102610 | - | NONMATCHING 6 | 7 | walked destination 70-84
0x00056300 | - | NONMATCHING 6 | 5 | borders 6-37
0x00054D90 | - | NONMATCHING 8 | 9 | borders 8-16, const references 37
0x0004E960 | - | NONMATCHING 8 | 6 | borders 8-128 (twin 0x1C1CB0 not built separately)
0x001C1060 | - | NONMATCHING 15 | 22 | 13 with a volatile read of `next` (known)
0x000837F0 | - | NONMATCHING 48 | 7 | a border inside the loop stops VC from unrolling it: 1141
0x0007C060 | - | NONMATCHING 15 | 7 | arm-local list pointer with a border or equal arms 15-23
0x0008BFF0 | - | NONMATCHING 33 | 13 | borders 35-59
0x00050F60 | - | NONMATCHING 17 | 12 | border 17-18, volatile store 22-30, equal arms 68-144
0x00054700 | - | NONMATCHING 13 | 11 | equal arms 13 or 30-122
0x0005DD40 | - | NONMATCHING 31 | 11 | axis.y first 73-105
0x0005DFD0 | - | NONMATCHING 34 | 13 | equal arms / border 34, others 102-192
0x001B2F90 | - | NONMATCHING 16 | 12 | all 16
0x001B6E10 | - | NONMATCHING 12 | 28 | 12 at best, volatile byte read 94; m5b's `z ? z : z` on the byte, id, owner 12, on the message pointer 14-24
0x0005F0A0 | - | NONMATCHING 59 | 52 | not in the task list; nothing below 59
0x000FA840 | - | NONMATCHING 88 | 10 | not in the task list; q[4] / q[5] stored just before their midpoints 127-259

Not built (read only or not reached): 0x73CE0 (31, two XMM homes and [a+b] operand order), 0x57FA0 (150: only CFeTexDict::Alloc's
parameter order is left, i5p's merge item), 0x1C1CB0, 0x1C8510, 0xFAE00, 0x58F80. 0x82010 had its border forms in m6c.

New rules (evidence for rule 70)
- A block border matches a long run of constant stores that has no call in it: put it after the stores that must stay in front
  (0xFBF50, after flags / seq of the first message). The zero stores of the next object can then not move over the -1 stores.
- Inside a loop that VC unrolls, a border stops the unrolling (0x837F0: 48 -> 1141). Beside a call it holds back `add esp` / the
  reloads and costs rows (0x80BD0, 0x56300, 0x54D90, 0x55150).
- Equal arms on a plain parameter or local are folded and change nothing; they act only when the arms read memory again or
  compute an address (0x1BB6B0), and a condition nobody else reads stays behind as a dead load.

Unusual forms in src/: one BLOCK_BORDER(firstMessage) in 0xFBF50 (function at 0).

Behaviour differences: none found, none changed. 0xFBF50 stores the same values to the same fields as before.

Checks: progress --force net/net_010 2/2, tuscore --cmp 0 lost in all changed TUs (net_010, filedevice, C_vt_003AC6F8, timer,
C_vt_003ABEEC, game_010; the last five are comments only). annbind 0 rows. branchmap --slack 0, fieldcheck, constset, switchcheck and
argroles print no difference for 0xFBF50, but branchmap and fieldcheck only look at NONMATCHING functions, so they say nothing here.

gate m7c: 0 errors, 0 warnings.

Link: one relink of the i15 snapshot, build/relink/m7c_a: gained 0xFBF50, lost only 0x458C0 (the known rename). 4031 -> 4031.

m5b's rotation rule (coordinator's message, arrived near the end) was tried on 0x15F5E0, 0x4FCA0 and 0x1B6E10, 8 or 9 builds each:
no gain. In 0x1B6E10 the byte store and the pointer reload are also in another order, so the row is not a pure rotation row.

Merge items: config/symbols.csv, 0x000FBF50: the notes column still says "NONMATCHING (store order)"; drop it.
Split corrections: none. Proposed symbols.csv rows: none.
Files changed: src/net/net_010.cpp (code); comments: src/cg1/fs/filedevice.cpp, src/cg1/online/C_vt_003AC6F8.cpp,
src/cg1/timer/timer.cpp, src/frontend/screens/C_vt_003ABEEC.cpp, src/game/game_010.cpp.

Leads
- 0x1B33A0 at 5: the success path must return EDI itself while the NULL stays in EBP; the border gets the store order right.
- 0x85F70 at 13: only the layer's register (game ECX with `lea esi,[ecx+2]`, ours ESI with `add esi,2`). The same helper matches in
  0x86F70.
- 0x1BB6B0 at 31: the byte offset has to stay in ECX beside the pointer in ESI in both loops.
