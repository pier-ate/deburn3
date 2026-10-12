esc49_setcc report

Rule (docs/research/ltcg-matching.md "esc49_setcc", RULES.md "Branches, returns, bool" line):
VC 7.1 picks setcc vs branches from the IL shape when if-conversion / jump threading run; destination type
(bool/char/int), ternary vs if/else, signedness do not matter (labs research/esc49_setcc/lab1-5.cpp).
 (a) diamond `cmp; jle L; mov [x],0; jmp J; L: mov [x],1; J:` = each arm held more than the one store when
     if-conversion ran: the whole inline initialiser per arm. A lone conditional store -> setcc. (lab1 E vs A/B/C/F)
 (b) a flag set only by branches is jump-threaded away; it survives as `mov cl,1; jne; xor cl,cl` when the flag's
     if tests its own load of the field (lab3 / 0x11FE90). Ours setcc+test where the game branches = a flag assigned
     from a value: assign only by branches (0x5FFD0).
 (c) `sete al; test al,al; je` with one visible test = bool local tested a second time on a path where it is
     known (lab4 B/F, lab5 H/J; 0x1544C0).

Counts (progress.py per TU) before -> after:
  frontend/screens/C_vt_003AC0F8.cpp   8/12 -> 10/12
  frontend/screens/C_vt_003ABF1C.cpp   4/7  -> 6/7
  frontend/online/C_vt_003ABE84.cpp    2/5  -> 3/5
  frontend/frontend_001.cpp            1/2  -> 2/2
  vehicle/playercarrumble.cpp         24/57 -> 24/57
  audio/audio_020.cpp                 35/45 -> 35/45
No function lost.

va | size | status | attempts | note
0x00079880 | - | MATCH | 1 | body2 = InitChoiceInl in each arm (m_0e 0/1)
0x00079A00 | - | MATCH | 1 | same
0x0008D490 | - | MATCH | 2 | TU-local InitBodyChoice helper (SMenuBody), body1 also through it
0x0008D330 | - | MATCH | 3 | + TU-local InitBodyRange (range->max - range->min through a COptionRange*)
0x000B2E50 | - | MATCH | 2 | bodies 2,3 helper per arm; body1 through the helper (shared `mov al,4` follows)
0x0005FFD0 | - | MATCH | 1 | `if (shade != start) again = true;` instead of `again = shade != start;` (also fixed i EBX/EBP)
0x0011FE90 | - | NONMATCHING | 4 | flag part now matches (own load of state in the flag's if); left: replay block scratch regs rotated (EAX/ECX/EDX vs ECX/EDX/EAX) - pre-existing, verified with the old source
0x001544C0 | - | NONMATCHING | 1 | sete/test now matches (`if (idle) goto step;` after the idle block); left: PickTrackBank lea order, flags618 loaded to ECX + test cl,2, LoadBank arm layout
not attempted (same family): 0xA01F0, 0x2AF10, 0x53A10, 0x84CF0, 0x732E0, 0x1CD800, 0x1CD620, 0x1A5680, 0x152ED0, 0x157B40, 0xC7C20, 0x17DB20, 0x1A4150, 0x125100

Files changed:
  src/frontend/screens/C_vt_003AC0F8.cpp (0x79880, 0x79A00 bodies + annotations)
  src/frontend/screens/C_vt_003ABF1C.cpp (+#include frontend/menuoption.h, TU-local InitBodyChoice/InitBodyRange; 0x8D330, 0x8D490)
  src/frontend/online/C_vt_003ABE84.cpp (TU-local InitBodyChoice; 0xB2E50)
  src/frontend/frontend_001.cpp (0x5FFD0)
  src/vehicle/playercarrumble.cpp (0x11FE90 flag form + note)
  src/audio/audio_020.cpp (0x1544C0 second idle test + note)
  docs/research/ltcg-matching.md (section esc49_setcc), docs/RULES.md (one line)
  research/esc49_setcc/lab1.cpp .. lab5.cpp (new)

Split corrections: none.
Merge items for header owners: three TUs now carry a COption::InitChoice inline twin (InitChoiceInl in
  C_vt_003AC0F8, InitBodyChoice in C_vt_003ABF1C and C_vt_003ABE84) over SMenuBody/COption, which are the same
  0x14-byte record. A shared __forceinline in include/frontend/menudesc.h (SMenuBody) would serve all three, but
  check other menu builders first (left TU-local per RULES p534b caution).
Proposed symbols.csv rows: none (no new addresses).
