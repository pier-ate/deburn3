# Matching notes: include/traffic/trafficcar.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x1A03F0 (src/world/trafficsystem.cpp): this=ESI, mode=EAX, three stack arguments (ret 0xC). `mode` is
declared LAST: SettleOnLane 0x19F3B0 loads it before the pushes of the stack arguments (f39b, R9).

0x19FFA0 (not decompiled): the lane frame at path parameter t (this in ECX, ret 8).
Defined as CTrafficCar::GetFrame (same record); this view forwards so the final link
needs no alias (esc54).

schedules above their stores (esc244, ddc)
