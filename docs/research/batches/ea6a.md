# ea6a: EA online SDK buddyclient, second pass (2026-11-28)

Continues ea5a (src/eaonline/buddyclient.cpp, 0x21C930-0x221320). TU result after this pass: `progress.py eaonline/buddyclient`
28 -> 31 harness matches of 37 annotated (the three new MATCHes are the XNet helpers below). All via the harness itself.

## Results

| va | size | status | note |
|---|---|---|---|
| 0x2207E0 | 74 | MATCH | `BuddyXnetResult(int)`: static, EAX param; WSAGetLastError (0x3398C4) mapped to 0 / -5 / -2 / -6 / -7. Needed callers (Send/Recv) in the TU |
| 0x220A40 | 130 | MATCH | `BuddySockConnect(sock, addr, len)`: the same mapping is written inline here (a `__forceinline static` twin), clears cConnected, `XnetConnect` 0x339395 on `BuddyXmapAddr(addr, &copy)` |
| 0x220AD0 | 178 | MATCH | `BuddySockAccept(sock, addr, unsigned *len)`: family 2 only; `*len` is unsigned (`jae`); new node (cConnected = 1) linked into 0x41CFE4 |
| 0x220550 | 141 | NONMATCHING 20 | `BuddyUtf8Decode` static (ECX text, ESI out: convention matches). Left: 2-byte arm `mov eax,2` before the ands + `movzx dx,al` (ours ax) |
| 0x2205E0 | 191 | NONMATCHING 103 | `BuddyUtf8ToAnsi(dst, dstLen, src, defChar, range table)`; frame right (`dstLen--` is the limit); the game keeps usCode in si and pStart on the stack, ours spills iOut |
| 0x220760 | 125 | NONMATCHING 36 | `BuddyXmapAddr` static (EAX addr, ESI copy: convention matches); prologue pushes differ (game pushes only edi before the early-out) |
| 0x2209B0 | 133 | NONMATCHING 6 | `BuddySockClose`: store order around `push 0` (unchanged); permuter 240 s run: see below |
| 0x220B90 | 210 | NONMATCHING 101 | `BuddySockSend` (UDP protocol 254 adds a 2-byte header, max 0x63E, XnetSend 0x3393FD / XnetSendTo 0x339417) |
| 0x220C70 | 370 | NONMATCHING 138 | `BuddySockRecv` first draft (XnetRecv 0x3393D4 / XnetRecvFrom 0x3393EE, arrival time stamped big-endian at from+8, flag 0x20) |

Not reached (budget ~70 calls): 0x21C930 (EBX/EDI register params, callers 0x21CCF0 large and 0x21D0E0), 0x21D230 / 0x21D280 /
0x21CAB0 / 0x21CAF0 (their callers are 0x21F6xx large / 0x21D780 / 0x21DCxx, which pull in other-TU callees 0x2134B0, 0x213DA0, 0x214040),
0x220DF0 (tag switch 'cnnc' / 'bind' / 'peer' / 'stat'), 0x2202C0, 0x220460, 0x220830 (stand-in), 0x221050, 0x221190 / 0x221290,
0x21D780, 0x21DD10, 0x21DE90, 0x21DA70, 0x21E3A0, 0x21E5F0, 0x21E1E0, 0x21D840, 0x21DBD0, 0x21D0E0, 0x21CB70, 0x21D550, 0x21E6E0,
0x21DF60, 0x21D2F0, and the large ones.

## New facts (rules)

- Harness output: the `diff:` block of a function is printed BEFORE its `0x... name: differs` heading line (the heading closes the
  block). Reading it the other way round mis-assigns diffs (cost me 3 runs).
- A static single-parameter helper called from several functions (BuddyXnetResult) gets the EAX convention once it is referenced;
  it only exists in the DLL when a driver-reachable function calls it ("symbol not found" until then).
- A function that the game expands inline (0x220A40 expands the 0x2207E0 mapping) is a `__forceinline static` twin of the called helper.
- Register-convention helper: `static int Decode(unsigned short *pOut, const unsigned char *pText)` got ECX/ESI only after the
  lead-bit loop worked on a COPY (`uBits = c`), so `c` lived in EAX and the pointer moved to ECX. A loop that shifts the value it
  also returns pins the register.
- `if ((c & 0x80) == 0)` on an unsigned char gives `test al,al; js`; `(signed char)c >= 0` gave `jl` and plain `char` gave movsx.
- An argument decremented in place (`iDstLen--` as the limit) reuses the parameter slot (frame 8 instead of 12).
- A `while (cond) { ... }` with a mid-loop `if (...) return x;` form for the xmap rule table: do-while + one return after is
  what the game's single early-out looks like (36 vs 57 with for(;;)+break).
- Unsigned `*pLen < 0x10` (`unsigned int *`) for `jae`.

## Names (include/ unchanged; BuddyCharRangeT / BuddyXmapT / BuddySockAddrT live in the .cpp)

Callee placeholders added to harness/eaonline/buddyclient.standins.nogl.cpp: XnetGetLastError 0x3398C4, XnetConnect 0x339395,
XnetAccept 0x3393A0, XnetSend 0x3393FD, XnetSendTo 0x339417, XnetRecv 0x3393D4, XnetRecvFrom 0x3393EE, EaGetTick 0x243210
(called with no argument here, with one in 0x21D280: probably a different, time-in-seconds function: check).

## Merge items

- none (no shared headers touched; the driver/stand-in files are this TU's own).

## Proposed symbols.csv rows

0x00220550,BuddyUtf8Decode,func,custom,likely,ea6a,"static: ecx = UTF-8 bytes, esi = unsigned short out; returns the sequence length"
0x002205E0,BuddyUtf8ToAnsi,func,cdecl,likely,ea6a,"(dst, dstLen, utf8, default byte, range table {lo,hi,map}) -> bytes incl. NUL"
0x00220760,BuddyXmapAddr,func,custom,likely,ea6a,"static: eax = sockaddr_in*, esi = scratch copy; applies the 0x41CFEC rewrite rules {match,mask,replace}"
0x002207E0,BuddyXnetResult,func,custom,likely,ea6a,"static: eax = XNet result; < 0 -> WSAGetLastError mapped to 0/-5/-2/-6/-7"
0x00220A40,BuddySockConnect,func,cdecl,likely,ea6a,"(sock, addr, len)"
0x00220AD0,BuddySockAccept,func,cdecl,likely,ea6a,"(sock, addr, unsigned *len) -> new node"
0x00220B90,BuddySockSend,func,cdecl,likely,ea6a,"(sock, buf, len, unused, to, toLen); UDP 254 header"
0x00220C70,BuddySockRecv,func,cdecl,likely,ea6a,"(sock, buf, size, flags, from, fromLen); stamps arrival time at from+8"

## Context pack gaps

No ctxpack for EA TUs (as in ea5a). harness.py prints each diff before its heading. `--only 0xVA` still builds/prints every target.
