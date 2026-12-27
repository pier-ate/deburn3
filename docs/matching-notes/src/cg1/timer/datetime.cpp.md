# Matching notes: src/cg1/timer/datetime.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

timer/datetime: the game's source file of row 542 of config/xcu/header_profiles.csv. Part of raceclock.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`const float krTickRange = 4294967300.0f;`
2^32, in front of the maths constants as in rows 541 and 543-545 (q38x)

(q27x) The texts of the UPnP code this file also held: it asks the router for a UDP port mapping, so that other players can reach the console. The
code is not in the game, only these named texts are; nothing reads them. "User-Agent: PS2": they came from the PlayStation 2 build.

## 0x001B5BC0 CDateTime::FromSeconds

FUNCTION: 0x001b5bc0
Seconds since 2000 in the coarse calendar the stats server uses. esc86: `x - q*K` gives imul +K /
sub only where it is an initialiser or a plain value (rem = seconds - ..., m_second = rem - ...);
`x -= q*K` gives imul -K / add (the three middle fields).
