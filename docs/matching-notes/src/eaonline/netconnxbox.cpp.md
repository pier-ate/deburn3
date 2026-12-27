# Matching notes: src/eaonline/netconnxbox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: NetConn, the Xbox network connection module (.text 0x214CD0-0x2157E0, config/tu_split_eaonline.csv;
ea3e: 0x214CD0-0x214FC0 are its static helpers; the idle callbacks behind it are netconnidle.cpp, p4x).
Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).

## 0x00214CD0 NetConnXnetStart

FUNCTION: 0x00214CD0 _NetConnXnetStart (static: plain /O2 passes the flag in ECX and pRef on the stack, ea3e; the
parameter order (pRef, flag) is what NetConnStartup's code shows: arguments are evaluated right to left, so strstr
runs before pRef is pushed and all three calls' argument pops merge into one `add esp, 0x10`)

## 0x00214D40 NetConnFlagTag

ea9a note: the five helpers 0x214D40-0x214EF0 are static and their only callers are NetConnIdleProcDirty 0x214FC0 and
NetConnConnect 0x2153B0 (not decompiled yet), so the real TU harness reports them `symbol not found`. FlagTag, TitleId,
XblQuery and XblStatus MATCH when a scratch caller (same call shapes) references them; XblTag differs as noted.
FUNCTION: 0x00214D40 _NetConnFlagTag (static: plain /O2 passes the flags in EAX and pRef on the stack, ea3e; MATCH in the real harness since ea13a wrote its caller NetConnIdleProcDirty)
the connection tag for the adapter's link flags ('+isp' also marks the connection as ISP)

## 0x00214DB0 NetConnTitleId

FUNCTION: 0x00214DB0 _NetConnTitleId (static: the text arrives in ESI; MATCH with its caller NetConnConnect, ea13a)
a title id: "dev" / "prod" for the EA ids, else hex

## 0x00214E00 NetConnXblQuery

FUNCTION: 0x00214E00 _NetConnXblQuery (static: pRef arrives in ESI; MATCH in the real harness, ea13a)

## 0x00214E80 NetConnXblStatus

FUNCTION: 0x00214E80 _NetConnXblStatus (static: pRef arrives in ESI; MATCH in the real harness, ea13a)
the Xbox Live sign-in state as a tag; the first time it is signed in the xuid is copied into pRef

## 0x00214EF0 NetConnXblTag

FUNCTION: 0x00214EF0 _NetConnXblTag (static: pRef arrives in EAX). ea18e: the last test is an if, not a
`? '-dup' : '-xbl'` ternary; with the ternary ours kept the LAST `return '-svc'` block and jumped to it from the
others, the game keeps the first (41 -> MATCH, found by the permuter)

## 0x002153B0 NetConnConnect

FUNCTION: 0x002153B0 _NetConnConnect (ea18e: the pin test is a 4-byte memcmp, which VC expands as
`lea edx,[pin]; mov eax,[edx]; cmp eax,[ecx+0x44]`)
logs on the saved account named by the config (-1 not ready, -2 bad title id, -3 no such account, -4 logon failed)
