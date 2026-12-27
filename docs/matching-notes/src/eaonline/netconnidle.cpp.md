# Matching notes: src/eaonline/netconnidle.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: NetConn's idle callbacks and the machine id (.text 0x2157E0-0x215A30, config/tu_split_eaonline.csv).
Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). (p4x) An object of its own: a function that calls one
further down in its file is written behind it, and NetConnStartup 0x2151D0 and NetConnShutdown 0x215790
(netconnxbox.cpp), which call NetConnIdleAdd and NetConnIdleReset, stand in front of these.

## 0x002157E0 LobbyGetMachineId

(p4x) 0x370010, 16 characters and no NUL: the "PING" behind them is lobbyapi.cpp's first string
