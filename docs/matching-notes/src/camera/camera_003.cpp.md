# Matching notes: src/camera/camera_003.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 422 of config/xcu/header_profiles.csv; q7x): the navigation screen's boxes. The 28 rows
of each table are the places of the three regions, 9 + 12 + 7 (frontend/widgets/C_vt_003AB4D0.cpp).

## 0x001587E0 GetLayoutPointAt

FUNCTION: 0x001587e0 ?GetLayoutPointAt@@
The plain twin of the header inline GetLayoutPoint (R6e: 0xE0080 keeps XMM1/XMM7 across the
call, so this is not a COMDAT copy; esc41). The game computes the byte offset once (`shl ecx,2`)
and loads [ecx+table], [ecx+table+2]: an explicit shifted byte offset added to the x and y
field bases (indexing the struct array gives [ecx*4+table]). `vehicle` is not read here; 0xE0080
passes its m_isVehicle (the address is stored at 0xE0136 and 0xE01C0).

## 0x00158840 GetLayoutBoxPosAt

FUNCTION: 0x00158840 ?GetLayoutBoxPosAt@@
The plain twin of the header inline GetLayoutBoxPos (R6e): 0xDB4E0 keeps XMM1 / XMM2 across the calls (i6w). All five
out-of-line call sites (0xDAED0, 0xDB4E0) use it, so the link holds one copy (i8w).

## 0x001588A0 GetLayoutBoxEndAt

FUNCTION: 0x001588a0 ?GetLayoutBoxEndAt@@
The plain twin of the header inline GetLayoutBoxEnd (R6e): 0xE12D0 calls it out of line with
layout=ECX, index=EDX, return slot=EAX (the driver calls it through an esc195 wrapper, R11).
The schedule (x loaded first, the adds kept in the size registers) needs the position built
first, the width read twice without a named local, and the size vector added to in place.
