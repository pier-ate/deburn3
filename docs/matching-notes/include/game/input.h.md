# Matching notes: include/game/input.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Bounds-checked read and threshold test, used by the button loops. The two inline layers
matter for XMM register choice (flags-investigation.md rule 18).
h15c: the test sits in a bool, which puts the zero arm in front of the load (0x19A10, 12 -> 2).

`#define kPadDeadZone 0.15f`
(q1x, q6x, q37x) a literal: only nine files have a 0.15 among their constants; all code reads app/padbuttons's, 0x384A80

Two definitions of one body (RULES R6e): Update is a plain function (menurepeat.cpp, 0x19900),
called by the five repeating menu sites, whose caller keeps EDX/XMM5 across it; the four
non-repeating sites (0x19E50) expand the header inline UpdateBody. Not noinline: a COMDAT
copy clobbers every scratch register.
value before dt (esc620): MSVC evaluates arguments right to left, so the stack dt is pushed
before the caller computes `0.0f - x` into XMM1, as at 0x19C95 (CMenuInput::Update 28 -> 12).

`__forceinline void SendRumble(int player)`
esc679: no out-of-line copy in the game
