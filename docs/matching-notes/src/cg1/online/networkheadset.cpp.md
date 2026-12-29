# Matching notes: src/cg1/online/networkheadset.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001BEA60 JoinPacketCallback

FUNCTION: 0x001bea60
i7s 31 -> MATCH. The game loads type, value and port before it stores the flag byte, so five values are live at once
and the byte takes BL. Plain reads into locals are moved past the store (2,000 forms, all 31); type, value (as an
int) and port each need the volatile read, in this order.
esc313: m_value (+0xC) goes to OnPacket's stack slot, m_port (+0x14) to EAX.

## 0x001BED00 CPeerJoin::OnPacket

FUNCTION: 0x001bed00
esc313: declared (from, port, value, type): the only caller (0x1BEA60) sets ECX=type first, so type is
the last declared register arg (esc293); still MATCH. value is the stack slot (packet +0xC, unused).
(formerly not matching:: register assignment of the arguments (game: type=ECX, from=ESI, port=EAX; here type=ESI, from=EAX, port=ECX); the tail-call structure matches; M38: declaration orders (from, port, value, type) and (port, type, from, value) give the identical allocation, the body decides, not the order; sv52_09 tried: wrapping if + breaks (16, kept), (from, type, ...) decl+caller swap (16), no value-slot pin (worse), switch(type) in STARTING arm (worse), int port copy (worse); suspect: which of the 3 params is pushed out to ESI is an allocator tie, maybe a different STARTING-arm source; best score 16)

## 0x001BED80 CPeerJoin::Restart

FUNCTION: 0x001bed80  (MATCH esc318: the 60-byte clear is a BYTE loop, which MSVC turns into `lea edi; mov ecx,15; rep stosd` (lea first); the memset intrinsic always sets ECX first (6), and an int loop of 15 is fully unrolled (85))
