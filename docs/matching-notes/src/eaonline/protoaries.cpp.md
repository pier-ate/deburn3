# Matching notes: src/eaonline/protoaries.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00221320 ProtoAriesBufReserve

`memcpy(pAries->pBuf, pAries->pBuf + iOff, pAries->iBufLen - iOff);`
the member re-read, not pBuf: `lea esi,[edi+eax]` (ea10e)

## 0x00221630 ProtoAriesUpdate

FUNCTION: 0x00221630 _ProtoAriesUpdate
(MATCH once SslControl took (pBuf, iLen) in the game's order, coordinator 2026-11-29.) Connection state machine (1
accepting, 2 connecting, 3 listening/ready, 4 pending send), send buffer flush and the two-stage packet receive. ea23e 417 -> 17:
ProtoAriesNewRecv is __forceinline (the plain __inline copy stayed out of line under /Ob1), the function returns
void (no eax set on any exit), one iResult serves as the accept address length and the send / receive results
(the game's [esp+0x24] stores), the SslConnect result is tested directly, `iRecvTotal = iRecvGot = ..` chained
(iRecvGot stored first). Left: SslControl's last two parameters are (void *pBuf, int iLen) in the game
(BuddySockControl 0x220DF0 memsets arg 3 by arg 4), which protossl.h has swapped; with the pointer passed third
(checked with casts) this function MATCHes: protossl.h / protossl.cpp now have it, and the calls below pass
`&pAries->uFamily, 0x10` and `&Sock, 0x10`.
