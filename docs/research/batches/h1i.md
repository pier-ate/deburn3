h1i: front-end widgets (C_vt_003AB4D0, C_vt_003AB5A8, C_vt_003AB588)
1 new MATCH, 7 more better, 0 lost, 0 worse. Harness counts: C_vt_003AB4D0 27 -> 28 of 45, C_vt_003AB5A8 23 of 30, C_vt_003AB588 2 of 6
(both edited TUs rebuilt with a forced progress.py and compared with tuscore.py --cmp against scores saved before the first edit).

va       | size | status (old -> new score)      | attempts         | note
0xDD250  | 985  | MATCH (74 -> 0)                 | 35               | {sel, count} pair written through an inline Set() (SPickRange)
0xCF820  | 619  | NONMATCHING (111 -> 33)         | 100 + permuter   | SFeIconRect rect; tip = rect.pos; tip += ..; scheduling left
0xE0740  | 677 | NONMATCHING (107 -> 27)         | 85               | points in a block, __int64 id test, unsigned second compare, zero after root, driver escape
0xD6980  | 914  | NONMATCHING (219 -> 145)        | 85 + permuter    | written like its MATCHed mirror 0xD6670; XMM numbers and the spr[2] block left
0xE0080  | 462  | NONMATCHING (146 -> 84)         | 16               | point + CVec2(dx, 0) temporaries; dead store of &m_isVehicle unexplained
0xE0250  | 482  | NONMATCHING (30 -> 11)          | 42               | one operand order left
0xCE080  | 189  | NONMATCHING (76 -> 73)          | 90               | the game keeps the constant 1 in EAX
0xCF2E0  | 560  | NONMATCHING (140 -> 136)        | 105              | KbShifted(); see merge item 1
0xCE140  | 187  | NONMATCHING (50, unchanged)     | 130              | arms merge into the second copy, the game's into the first
0xDDCF0  | 1314 | NONMATCHING (60, unchanged)     | 27               | backdrop pairs by const reference / temporaries: same code (60) or worse (231+)
0xDAED0  | 1448 | not attempted (59)              | 0                | diff and notes read; f33a/f35a ran ~55 variants, no new lead
0xDE220  | 5249 | not attempted (33)              | 0                | diff and notes read; w10c/w11a/f1b exhausted the same leads
0xDF6E0  | 634  | not attempted (16)              | 0                | diff read; zero-register reuse (EBX), as f38e
0xCD7F0  | 697  | not attempted (69)              | 0                | diff read; last unrolled pass only, as esc345/f11b
0xE2D80  | 945  | not attempted (52)              | 0                | diff read; the MoveBar tail scheduling (0xE32F0 has the same)
0xE3980  | 366  | not attempted (90)              | 0                | diff read; f38n's two-pointer Free gives 66 but breaks 0x1C68C0

Variant counts are approximate.

New rules
1. Two adjacent fields always written together ({sel, count}) can be an inline Set(a, b) member of a small struct: the stores go
   through the inline's own pointer, so later loop guards re-read the fields, and a constant argument shares a register with an
   equal loop start. 0xDD250 74 -> 0 (a plain pointer store: 34).
2. A 2D position followed in the frame by 8 unused bytes and a colour = one SFeIconRect local; a derived point is a copy plus `+=`
   (`tip = rect.pos; tip += a * b`), not `tip = at + a * b`. 0xCF820 111 -> 33.
3. `point + CVec2(dx, 0.0f)` instead of `CVec2(p.x + dx, p.y)`: the y is loaded and stored without an add, through a temporary.
   0xE0080 146 -> 84, 0xE0250 30 -> 11.
4. Before tuning one of two mirrored functions, write it like the matched one. 0xD6980 after 0xD6670: 219 -> 145.
5. The same local compared with -1 twice in a row (`cmp esi,-1` .. `cmp esi,-1`): ours folds both tests into one branch chain unless
   one compare is unsigned (`(unsigned)entry == 0xFFFFFFFF`, or an inline whose index parameter is unsigned). 0xE0740 88 -> 58.
6. `push ecx` before a call and `add esp,8` after a one-argument call can be the alignment pad, not a second argument (0xE0080;
   corrects esc403/esc404's reading).
7. Reading a by-value parameter only as `(&first)[1]` leaves the named parameter unused: LTCG drops it from every caller
   (0xCF2E0: four callers lost). Score the whole TU after such an edit, not the target alone.

Merge items
1. include/frontend/C_vt_003AB5A8.h: CB3OnScreenKeyboardComponent::Func_CF2E0(int type, int index) probably takes ONE by-value
   CFeIdPair (the game takes its address for Is() and keeps both slots alive). Reading the index through the pair gave 134 and the
   game's slots for the three flags, but needs the signature changed with its ~22 callers (src/frontend/online, screens, this TU)
   and 11 harness stand-ins. Not tested as a signature change.
2. Same header: CFeIdPair::Is 0xCD7D0 returning bool gives 0xCF2E0 3 points (`test al,al`), measured with a cast only. An earlier
   note says a bool Is costs 0xCD7D0 its MATCH (6); I did not retest it.

config/symbols.csv rows: none.
Split corrections: none. Behaviour bugs: none found. render2d_006.cpp pins: no lead there from these targets.

Changed files (all in the owned set)
  src/frontend/widgets/C_vt_003AB4D0.cpp
  src/frontend/widgets/C_vt_003AB5A8.cpp
  harness/frontend/widgets/C_vt_003AB4D0.e0740.cpp   (g_feTexture464514 escaped: it lies inside g_carSlots, whose address the game takes)
C_vt_003AB588.cpp and its harness are unchanged. Scratch: build/agent_h1i/.
