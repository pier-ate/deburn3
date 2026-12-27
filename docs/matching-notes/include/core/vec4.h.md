# Matching notes: include/core/vec4.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q21x) The game's file has no krUnitScale (thirteen files of cg1/): it must not get one from here, the file's own constants stand in its place.

(q1x, q6x: also in a file that includes the game's header constants itself) The game's name for it is krUnitScale: 0x3832AC is dword 15 of its file's header constants, the lone 1.0 behind the maths constants.

No out-of-line copy found. (i1p) `s.GetY() * s.GetY()` is not `s.y * s.y` to VC 7.1: each by-value result is a
value of its own, which adds register copies and changes the homes (0x11D90, 0x17E490).

0x00013C60 (app/mathcopies): xyz dot product (this in ECX, o in EAX, result in XMM0). m43x: a caller-pop call: 0x118410 carries the pop of the
cdecl call before over two calls of Dot (0x118B87, 0x118B98), which a thiscall callee would end. Perhaps a free function originally.

0x0002C0D0: Normalise that also returns the length (this in EAX, length in XMM0; 54 callers
across the game). A header inline the game never expands (defined below the class): an out-of-line
COMDAT, so no caller keeps an XMM register across the call (esc175). Out-of-line copy marked in
src/gamemodes/normaliselength.cpp.

0x0002C0D0 CVec4::NormaliseLength: the same body as Normalise plus the length stored through a float local.
esc229: was a plain member in normaliselength.cpp while every caller's harness used this COMDAT form
(harness/common/normaliselength.h, esc175); the final link then knew its real clobbers (XMM0-3) and kept
XMM4-6 live across the call (0x164480, 0x1A7600, 0x1A8220; linkctx.py kind 1).

a + (b - a) * t in SSE inline asm (from the HUD pilot). The HUD code spills both addresses to
stack slots (b's first) and reloads them into ESI/EDI. Referencing the parameters directly in
the asm (as references or as pointers) lets VC fold a constant address into `mov esi, imm`;
going through pointer locals reproduces the spill. This form is only ever inlined: the 19 game
sites that call the out-of-line copy 0x340E0 use LerpCall below (esc383; esc380's dead
`__asm mov eax, a/b` pin here gave that copy's stack a/b but cost two inlined users one slot each
and left pa/pb copied out of the parameter slots).
Other source forms of the same asm: LerpDirect (operands named in the asm; math/intersection, hud/stylisedtext2d,
C_vt_003AB368) and LerpSpillA (only `a` through a pointer local; C_vt_003AB500).
esc679: __forceinline (the whole-program link called it twice from 0x16F400).

esc383: the out-of-line Lerp, 0x340E0 (render/streaks), for the game's 19 call sites that do not inline
it (render/streaks 0x34130 x5, hud_010 0x542D0 x2, hud/hudscore 0x57FA0, hud/stylisedtext2d 0x5B670/0x5C380 x2 each,
C_vt_003AB530 0xC6720, C_vt_003AB500 0xE8A70, carstats 0xC0960 x4, C_vt_003AA0C4 0x15D340). Its body
is the direct form: the asm names the reference parameters, which keeps a/b on the stack with the
result slot in EAX and reads [ebp+8]/[ebp+0xc] straight into ESI/EDI, as the game's copy does
(harness MATCH). noinline: the direct form is small enough that VC inlines it otherwise (0xE8A70 97).
