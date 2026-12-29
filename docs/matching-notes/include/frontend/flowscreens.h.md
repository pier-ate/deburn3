# Matching notes: include/frontend/flowscreens.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x717B0 (as C_vt_003AC044::Show): shade of the slot, the owner id (0 = none) and whether it is a
team event, a flag, a constant 1, then the car and its colour. esc394: isTeam/flag/one are bools: the
callers push bool results unextended (0x66B4C push eax after IsTeamEvent; flag from a byte slot read
as a dword) and the body reads `one` as a byte (0x717E5 mov cl,[ebp+0x20]). Returns true (0x71ADD mov al,1); both
callers ignore it.

0x89950 is defined as ChoiceViewShow (recordsselect.cpp, stdcall free function); Show forwards to it
so callers reach that one definition (esc54: was B3_MVP-only, an alias in the final link).

0x813B0 is ExtrasListOpen (src, stdcall); "Close" is a misnomer kept for the matched callers.
Forwarder in every build since esc54 (was B3_MVP-only, an alias in the final link).

`int   m_08;`
+0x08 (Show clears it before the group loop, esc472)

esc694: __stdcall (a member's `this` is then pushed) while the body is a draft the whole-program link
does not compile: the unresolved call took this in ECX (ResultMenu 0x69340).
