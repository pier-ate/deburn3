# Matching notes: src/vehicle/vehicle_002.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00106500 CCarEntity::ApplyForce

FUNCTION: 0x00106500
this in EAX, force in ECX, point on the stack (ret 4).
esc519: `extern inline` (esc514/esc516): callers spill XMM values across it (spillscan 4 of 10, 0 kept).

## 0x00106590 __declspec

FUNCTION: 0x00106590
this in EAX; return slot, point and force on the stack (ret 0xC).
esc519: `extern inline` like ApplyForce (0x125E20 spills XMM values across it).
noinline: ApplyImpulse 0x1064B0 calls it out of line (plain `extern inline` expanded it there).
