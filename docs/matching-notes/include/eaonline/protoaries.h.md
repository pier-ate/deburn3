# Matching notes: include/eaonline/protoaries.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: ProtoAries, the message transport of the lobby and buddy clients (.text 0x221320-0x221E80,
config/tu_split_eaonline.csv ea15). Non-/GL C (tools/srcsets.py).

Wire format (ea5b, from the senders 0x221B40 / receiver 0x221C60; the connection is a ProtoSSL socket, the
0xE4-byte tail of the ref keeps the stream cipher state, see ProtoAriesSend):
  +0x00  u32 BE  kind   4cc message id ('@tic', '?tic' ticket set-up, then the lobby / buddy commands)
  +0x04  u32 BE  type   sub id / sequence
  +0x08  u32 BE  size   whole packet length, header included (the sender rounds it through 0x226460)
  +0x0C  payload (size - 12 bytes; text payloads are sent with their NUL: size -1 = strlen + 1)
Send buffer = packets back to back (+0x70 data, +0x64 used, +0x68 flushed position, +0x6C capacity); the
compactor 0x221320 walks the packet sizes to find the first unsent packet boundary.
The receive side is one malloc'ed packet at +0x7C (+0x74 total size, +0x78 bytes received so far).

`ProtoAriesT *ProtoAriesCreate(int iBufSize);`
0x221420 (ea8e: LobbyApiCreate passes 0x8000; unused)

`void ProtoAriesUpdate(ProtoAriesT *pAries);`
0x221630 (returns nothing: ea23e)
