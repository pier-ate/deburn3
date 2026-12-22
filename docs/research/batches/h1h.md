Batch h1h (Opus): audio TUs (audio_014, audio_015, vehicleaudio, C_vt_003AD188, cg1/audio/audioengine)
6 new harness MATCH, 3 improved, 0 lost. Final progress.py --force --no-map on all five TUs: no DRIFT.
16 targets: 12 worked on, 4 not attempted.

va | size | status (old -> new score) | attempts | note
0x13DCA0 | 365  | MATCH (199 -> 0) | ~30 forms | CEngineLayers::Update; rules 1-4
0x14F690 | 1428 | MATCH (129 -> 0) | ~40 forms | CTrackAudio::Func_14F690; two behaviour bugs fixed; rule 11
0x1489B0 | 593  | MATCH (109 -> 0) | ~20 forms | CAmbientSlot::UpdateDoppler; rule 6
0x146FA0 | 1879 | MATCH (71 -> 0) | ~35 forms | CAmbientSlot::UpdateSlot; rules 9, 10; needs one MATCH_VOLATILE (see below) and a harness change
0x148080 | 263  | MATCH (48 -> 0) | ~15 forms | AmbientSlotStartHorn; rules 7, 8
0x13B270 | see batch file | MATCH (36 -> 0) | few | UpdateRacerSounds; rule 5
0x146530 | see batch file | NONMATCHING 163 -> 107 | ~30 forms | AmbientSlotUpdate; left: d2 packs into a's slot, a dead lerp store (7 insns)
0x13EF40 | see batch file | NONMATCHING 43 -> 21 | ~20 forms | Func_13EF40; rule 12; left: `any` in AL, game in the EBX zero register
0x145F60 | 794  | NONMATCHING 40 -> 34 | 8 forms | Func_145F60; left: index/pointer of the free-slot search in EAX/EDX, game EDX/EAX
0x1C99D0 | 348  | NONMATCHING 133 (unchanged) | 8 forms | FindBankSound
0x13FB30 | see batch file | NONMATCHING 46 (unchanged) | 20 forms | scratch-register rotation of one after ToMatrix
0x149B30 | see batch file | NONMATCHING 52 (unchanged) | 5 forms | exposing the counter moves the zero register to EBX
0x149730 | 731  | not attempted, 36 | 0 | read the diff only (30+ earlier forms)
0x136610 | see batch file | not attempted, 99 | 0 | read only; one register decision, 40+ earlier forms
0x14A710 | see batch file | not attempted, 96 | 0 | read the diff only; XMM homes of pooled constants
0x1CC130 | 253  | not attempted, 22 | 0 | read the diff only; name/mode in ESI/EBX
0x13DE10 (not a target) | NONMATCHING 569 (unchanged) | parameter order changed for 0x13DCA0

Behaviour bugs fixed (both in 0x14F690, both jittered copies of the cue; the harness does show them, as stack-slot rows):
- the second random offset was added to params.m_vy; the game adds it to params.m_z (0x14FA21..0x14FA25).
- Jitter * volume was written to params.m_20; the game writes params.m_volume (0x14FA49), so the copies played at the first voice's level.

New rules
1. inline float splat temps (`float t = s; _mm_load1_ps(&t)`): the game's slots give the statement order. Two temps
   stored early in distinct slots = the products were taken into their own CVec4 locals first
   (`CVec4 right = x * B; CVec4 left = x * B;`), whose mulps is then forwarded to the use (0x13DCA0 182 -> 158).
2. `CVec4 pos[2]; pos[0] = ..; pos[1] = ..;` (operator= into an array) instead of `CVec4 a = ..; CVec4 b = ..;` keeps the
   XMM homes and evaluation order (199 -> 182).
3. A register argument evaluated BEFORE all pushed ones (`mov ecx,[m]; cmp ecx,-1; sete cl; push ..`) is the LAST
   parameter of the declaration, although LTCG passes it in ECX: arguments are evaluated right to left (115 -> 27).
4. An initialised pointer table `wheels[2][2] = {{..},{..}}` with the swap index written in each element (27 -> 0).
5. A clamped value whose register crosses the whole function: clamp into its own variable, three arms with the plain value
   last, not in place (0x13B270 36 -> 0).
6. A splat scale stored early but multiplied late is `_mm_load1_ps(&local)` on the local's own address, not operator*(float)'s copy
   (0x1489B0 74 -> 46). A value kept in XMM0 across a store through a pointer is a named local (31 -> 0).
7. ESI pushed before a jump table while EDI is pushed after a call: the call is written in every switch arm and
   tail-merged (0x148080 48 -> 16). A store and reload of the same member after the merge comes from the same thing.
8. The store order of a parameter block decides the XMM alternation: constants and globals first, then x, y, z (0x148080 16 -> 0).
9. Slots: when a variable is reused for an unrelated value, try a second named variable. 0x146FA0: the horn level split from
   `along` lets the ClampF temp share its slot (51 -> 44), and the distance vector in its own local fixes p / c30 (71 -> 65).
   The reverse also happens: 0x146530 needs ONE vector for the owner's direction and the listener offset (163 -> 155).
10. A dead byte store at the top byte of its dword ([esp+0x17]) = the bool ranks first. In 0x146FA0 only MATCH_VOLATILE declared at
   function top does it (29); CONV_EXPOSE emits the store but packs it behind the floats (44); a volatile in the block 51.
   Same in 0x13EF40 (inSession 21 -> 18, not kept because the function does not match yet).
11. Generator step on a pair of int members: `((CRandom *)&m_randA)->Int()` written at each use reloads a after storing b, as the
   game does (0x14F690 123 -> 34); one named CRandom pointer or an int * helper keeps it in a register (133). Then x87 order against the
   integer stores: first product in a named local (28), remaining operations one statement each (`d *= 4; d -= 2;` -> 0).
12. `test byte [p+1],imm` with the immediate NOT hoisted in a loop = a mask on the wider member (`*(unsigned short *)(car + 0x1160) & 0x200`),
   not a byte read at +1: the byte form hoists the mask into BL (0x13EF40 43 -> 21).

Split corrections: none.

Merge items
- include/audio/vehicleaudiomgr.h: UpdateLayerGroup's parameter order CHANGED (grounded is now last), beyond the "gain declarations only" rule for
  shared headers. grep finds only src/audio/vehicleaudio.cpp using it. Needed for the 0x13DCA0 match; please review.
- harness/audio/audio_014.p338.cpp: the CRandomGen::Next stand-in is now `extern inline __declspec(noinline)` (a COMDAT). src/game/gameobj.cpp 0x15510
  defines it as a plain function (another owner's file, not changed), so 0x146FA0 may lose its match in the whole-program link
  until the real one is a COMDAT too (plain `extern inline` there gets inlined under inline_depth(1): 402). Not checked.
- No whole-program link (ltcgfull) was run for any of these changes.

MATCH_VOLATILE added: one, `ahead` in 0x146FA0 (rule 10), with its reason in the source.

config/symbols.csv rows: none.

Files changed
- src/audio/audio_014.cpp, src/audio/audio_015.cpp, src/audio/vehicleaudio.cpp, src/audio/C_vt_003AD188.cpp
- src/cg1/audio/audioengine.cpp (annotation only)
- include/audio/vehicleaudiomgr.h
- harness/audio/audio_014.p338.cpp
