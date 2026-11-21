w49aa report (Opus escalation)

va | size | status | attempts | note
0x3BA10 | 1436 | NONMATCHING 221 -> 123 | ~8 builds | offset.v movaps local + in-place *=, left/right one local, unsigned char colours + Horner pack, n after Begin
0x1A7910 | 2319 | NONMATCHING 237 -> 171 | ~6 builds | DriveAxleAt split (DriveAxleDir; rd Dot before the row-3 store of the second axle step); step-in-XMM7 variants all worse
0x10DD20 | 2015 | NONMATCHING 214 (unchanged) | namesearch + analysis | frame-slot ordering; namesearch INSENSITIVE; no edit
0x15C130 | 3256 | NONMATCHING 226 (unchanged) | read only | allocator-home analysis already exhaustive in the note (f23a, w10a)
0x17C170 | 2588 | NONMATCHING 208 (unchanged) | read only | conv DIFF on CrashStartCall wrapper (esc685 trade-off, shared header out of scope)

TU checks: tools/tuscore.py --cmp: traffic_003 and skids 0 lost, 0 gained, 1 improved each. The other three TUs were not edited.

New matching rules: see docs/research/batches/w49aa.md "Proposed RULES lines".

Split corrections: none.

Merge items: none (no shared header touched). Observation for the include/gamemodes/modes007.h owner: harness conv line for
0x10DCA0 (CrashStartCall wrapper) is DIFF in fx/C_vt_003B122C; direct Func_10DCA0 = 185 vs 208 there (w33c) but esc685 saw it lose in the final link.

Proposed symbols.csv rows: none.
