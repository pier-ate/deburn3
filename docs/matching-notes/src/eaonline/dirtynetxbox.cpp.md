# Matching notes: src/eaonline/dirtynetxbox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: DirtyNetXbox, the XNet address lookup of a peer (.text 0x2147A0-0x214A30, config/tu_split_eaonline.csv
ea3; the address text helpers behind it are dirtynet.cpp, p4x).
Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).

(p4x) .rdata 0x36FFEC, no NUL. Nothing in the game reads it: a function that did was dropped by the linker. It is this
object's, dirtynet.cpp's or netconnxbox.cpp's (behind tagfield.cpp's literals, in front of netconnxbox.cpp's).

`typedef struct XnKidT { unsigned char ab[8]; } XnKidT;`
XNKID (8 bytes; the XDK's BYTE ab[8]: ea22e)

## 0x002147A0 SocketLookupNew

FUNCTION: 0x002147A0 _SocketLookupNew (k1s 25 -> MATCH, behaviour bug: the slot pushed last is the function's parameter, the peer's
entry text, not auZero[1]; ours parsed address 0. auZero cleared with memset)

## 0x00214910 SocketLookupPoll

FUNCTION: 0x00214910 _SocketLookupPoll
(ea22e: the XNKID is the XDK's byte-array struct; its 8-byte struct copy gives the game's direct first store and
`[edi+4]` second store, a two-int struct or word copies do not)
1 when the lookup ended (*pAddr = resolved address in network order, *pDoneArg = the start's iDoneArg), else 0
