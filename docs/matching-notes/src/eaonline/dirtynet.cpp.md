# Matching notes: src/eaonline/dirtynet.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: DirtyNet, socket address text and byte order (.text 0x214A30-0x214CD0, config/tu_split_eaonline.csv).
Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). (p4x) An object of its own: a function that calls one
further down in its file is written behind it, and SocketLookupPoll 0x214910 (dirtynetxbox.cpp), which calls
SocketHtonl, stands in front of all of these; the zero data agree (0x41CD38 dirtynetxbox.cpp's, 0x41CD40 this file's).

## 0x00214A30 SocketTextToAddr

FUNCTION: 0x00214A30 _SocketTextToAddr (k1s 73 -> MATCH: the digit loop as an inlined helper that takes the byte's
address. Earlier notes: the game indexes `[esi+ebp+4]` with i in ESI and pAddr in EBP and keeps the zero in dl; ours strength-reduces to a running pointer; tried: for and do-while loops; best score 73)
"a.b.c.d" into the four address bytes; 0, or -1 (address cleared) when the text is not four numbers

## 0x00214AB0 SocketAddrToText

FUNCTION: 0x00214AB0 _SocketAddrToText (k1s 136 -> MATCH: a byte over 99 writes its tens digit in the same arm; ours
left a zero tens digit out ("10.105.0.1" as "10.15.0.1"). Earlier notes, wrong: the game divides with `mov ecx,100; cdq; idiv ecx` and reuses the remainder in edx (a divisor that is not folded to a multiply), ours uses the multiply-by-reciprocal; tried: `#pragma optimize("s")` (198, worse); suspect: variable divisors / a /Os-style helper; best score 136)
"a.b.c.d" into pText (needs 16 characters); returns pText

## 0x00214BF0 SocketHtonl

FUNCTION: 0x00214BF0 _SocketHtonl
the mirror of SocketNtohl: the word stored into a byte array and read back byte by byte (ea16e: every shift /
mask expression of the value itself scored 25-31; the array gives the game's `mov ch, al` and the reload)
