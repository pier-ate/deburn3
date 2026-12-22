h3c: vehicle/playercarrumble, vehicle/surfaces, vehicle/vehiclemodel, vehicle/crashprops (continuation of h1c, h2c)
Baselines: build/agent_h3c/{playercarrumble,surfaces,vehiclemodel,crashprops}.base.json
Result: 0 new MATCH, 5 functions improved, 11 worked on, 0 MATCH lost (progress.py --force and tuscore.py --cmp on the three changed TUs).

va | size | status (old -> new score) | attempts | note
0x110420 | - | NONMATCHING 73 -> 45 | ~60 forms + 2 permuter runs | LocalCarAt(0) accessor, `n = 19` before the id read, start before n in the else arm, `short n`, an `index` local. Left: the cue walk's i-loop (game reloads [esp+8] and the row at each i, ours hoists them and jumps in), an xor scheduled before the -1 store. The permuter's 39 used self-assignments: not taken.
0x110AF0 | - | NONMATCHING 68 -> 14 | driver fix + ~60 forms + permuter (480 s, 2245 variants, no gain) | HARNESS change only: PIN_FUNC removed, ALIGN_PROVIDER() in HarnessEntry50. Left: DebrisKind's mode in EDX (game EAX), fx loaded before the switch (game after).
0x1121F0 | - | NONMATCHING 324 -> 158 | ~75 forms | see rules 2-5 and 8. Left: byte slots of the swipe's `light` / the shunt's `took` / the shunt's `light` (shifts every temporary by 4, 47 rows). `char light` in the swipe alone scores 108, but it moves the swipe's flag into CL where the game keeps it in the stack: not kept.
0x10E690 | - | NONMATCHING 134 -> 67 | ~95 forms + 1 permuter run (64, not taken) | Left: dyn->m_matrix loaded above the division, TransformPoint's temporary in its own slot (frame 0x68 vs 0x58), the two `* 0.5f` folded into one.
0x10DD20 | - | NONMATCHING 214 -> 193 | ~36 forms | la / lb declared at the pair arm's scope. Left: frame 0xD8 vs 0xC8: the game's three TransformPoint temporaries are in 0x20 (lb's slot) / 0x50 / 0xC0, ours share one.
0x113960 | - | NONMATCHING 285 unchanged | 18 forms (8 stand-in, 10 source) | frame still 0x2C4 vs 0x2B4. VelocityAt without its pin gives 273 but 0x1121F0 158 -> 264.
0x113890 | - | NONMATCHING 40 unchanged | 11 forms | the game copies pair->a (mov edx,eax) before reading its hull; no helper signature gives that copy.
0x18D790 | - | NONMATCHING 27 unchanged | ~75 forms | register choice of KeyAcquire's mode / idx.
0x18CBC0 | - | NONMATCHING 2 unchanged | 10 forms | base / index order of two leas only.
0x11F890 | - | NONMATCHING 28 unchanged | diff read, no new builds | same +0x1440 pointer-copy problem as 0x11A8F0 (6), which esc657 / f2c / h1c worked through.
0x111750 | - | NONMATCHING 37 unchanged | diff read, no new builds | the game keeps the pair parameter in EBP and returns it, ours reloads [ebp+0xc]; the note already logs 70+ forms.
Not attempted (read only or not looked at): 0x112E70 375, 0x10FCE0 385, 0x115130 376, 0x111CD0 457, 0x1135E0 48, 0x10F8D0 22, 0x118410 358, 0x11AEF0 189 (read), 0x18E2F0 18, 0x117520 17, 0x11BC60 17, 0x11A810 18, 0x18C510 15, and the other unmatched playercarrumble functions.

Rules (evidence = harness scores)
1. A target pinned with PIN_FUNC (address taken) has no aligned entry. When callsiteaudit.py --padshape lists a game frame exactly 4 bytes larger, unpin it and put ALIGN_PROVIDER() in the driver entry (0x110AF0 68 -> 14, no source change).
2. An inlined helper that compares its pointer argument with a caller's pointer (`x == carA`) keeps the compare; pass a constant bool per call (0x1121F0, together with rule 3, 289 -> 176).
3. `push 3; jmp; push 5; call` = the call written in both arms and tail-merged; `light ? 3 : 5` as the argument gives `sete; lea`. Needs rule 2 (300 without it).
4. A result in the stack slot of one of its operands = that operand variable reassigned (0x1121F0 dA, 298 -> 289).
5. `mov eax,1 / xor eax,eax`, a byte store, then `cmp al,1; setne` = an int flag stored as char (0x1121F0 324 -> 307).
6. A pointer set in both arms of a test, rather than preset and overwritten, stops another pointer from being spilled (0x10E690 128 -> 84).
7. A tested float later used as a divisor: a by-value float parameter of an inlined Vec4Div keeps the register copy (0x10E690 75 -> 67).
8. The position of `bool light = false;` (before the function static's guard, before the strength) sets the store order (0x1121F0 176 -> 158).
9. `i < count ? &slots[i] : 0` as an accessor called with 0 fits the registers better than `count <= 0 ? 0 : &slot` written out (0x110420 63 -> 59).
10. Address-taken locals shared by the rest of an arm go at the arm's scope, not in the inner block, and only as a pair (0x10DD20 214 -> 193; either one alone 214).
11. A pin on a stand-in's pointer is not always the culprit: swapping SetupPair's / ApplyForce's pins or using the real GenerateContacts body gave 0x113960 nothing or cost its neighbours (0x112E70 375 -> 407).

Merge items: none. Split corrections: none. symbols.csv rows: none. Behaviour bugs: none found.

Changed files
src/vehicle/surfaces.cpp
src/vehicle/crashprops.cpp
src/vehicle/vehiclemodel.cpp (annotations only)
harness/vehicle/surfaces.drv.cpp
