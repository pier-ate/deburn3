# Matching notes: src/online/submitranking.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

online/submitranking: the game's source file of row 278 of config/xcu/header_profiles.csv. Part of lobbyerrorbox.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x000B4B10 C_vt_003ABE64::Func_B4B10

FUNCTION: 0x000b4b10 ?Func_B4B10@C_vt_003ABE64@@QAEXXZ
esc576: MATCH (3 -> 0, permuter --gen mix) once the best lap is read from its field at each use instead of a
`float lap` local (the local held the RSURVDIST value out of EBX); the three-mode sums are written in address
order (the harness data check caught the game's load order). One CRASHEXTRA call after the mode-2/mode-4
if/else-if fixed the shared tail (33 -> 3).
i6p: the three counts of each sum are the `byLevel[3]` of m_medalsByKind's rows (they were separate ints here). In some
whole-program links the first sum is `add eax,ecx; add eax,edi` for the game's `add ecx,eax; add ecx,edi`: it comes
with the size of the link, not with one object, and no source form changed it (ltcgfull_i5: score 11).
k1: it follows the symbol pad (tools/padscan.py: 0 at 42 of 64 pads); 22 more forms, none better (a helper on the row pointer 32).

esc576: the best lap read from the field at each use (a `lap` local kept the RSURVDIST value out of EBX)
