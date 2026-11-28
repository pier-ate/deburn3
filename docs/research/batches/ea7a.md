# ea7a: EA online SDK, three new TUs (2026-11-28)

New TUs (all harness-checked with the harness itself): src/eaonline/eaonline_21c5c0.cpp, eaonline_2262e0.cpp, eaonline_226500.cpp
+ include/eaonline/<same>.h + harness/eaonline/<same>.{drv,standins.nogl}.cpp. No existing EA file touched.
Not attempted: buddyxbox (19 functions, 0x2256C0-0x2262E0) and eaonline_21ae50 (2); budget spent on the three TUs above.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x21C5C0 | 135 | MATCH | 3 | `EaLock(EaLockT *)`: recursive lock (owner thread id, count, spin flag via _InterlockedExchange, kernel critical section at +0x0C); `p ? p : &g_default` macro re-evaluated per use; two locals (`pUse` for the contended path, `p` for the loop) |
| 0x21C650 | 47 | MATCH | 1 | `EaUnlock` |
| 0x21C680 / 0x21C6B0 | 42 / 81 | MATCH | 1 | `EaCallbackAdd` / `EaCallbackRemove` ((fn, arg) pairs, table 0x41CE98, count 0x41CFC0) |
| 0x21C710 | 59 | MATCH | 1 | `EaNetSync`: EaLock(&poll lock) then the unlock expanded in place (no call) |
| 0x21C750 | 220 | NONMATCHING 43 | 5 + permuter | `EaNetPoll`: callback loop under the poll lock; the game does `uCount++` then loads the callback count after the stores, ours schedules the load first (and pads the loop head); permuter 240 s: 43 -> 28 (introduce_temp), not applied |
| 0x21C830 / 0x21C870 / 0x21C900 | 51 / 142 / 46 | MATCH | 1 | `EaNetThread` (poll + Sleep(50) while the handle is set), `EaNetStart(iPriority)` (init both locks, CreateThread, SetThreadPriority, CloseHandle), `EaNetStop` |
| 0x2262E0 | 5 | MATCH | 1 | `EaLookupCreate`: tail jmp to 0x221050 (VC emits `jmp` for a same-argument forward even without /GL) |
| 0x2262F0 / 0x226330 / 0x226380 / 0x2263B0 / 0x226430 / 0x226460 / 0x226480 / 0x2264E0 | 49-170 | MATCH x8 | 1-3 | packet security (`EaSecT`: secure flag, ready flag, two stream-cipher states at +8 / +0x10A, trailing 8-byte MD5 check): EaSecretGet, EaSecInit, EaSecEncrypt, EaSecCheck, EaSecPayloadLen, EaSecPacketLen, EaSecSign, EaSecDecrypt |
| 0x226500 | 160 | NONMATCHING 6 | 4 | static `EaDnsAdd(pName, iNameLen, pList, iType)` (EAX len, ECX name): game keeps tail in EAX / cursor in ECX, ours the reverse |
| 0x2265A0 | 55 | MATCH | 2 | static `EaDnsRemove(pPrev, pNode)` (ESI, EDI): `while (pPrev->pNext) { if (pPrev->pNext == pNode) {..release; return;} pPrev = pPrev->pNext; }` with the list head cast as a node |
| 0x2265E0 | 238 | NONMATCHING 28 | 4 | static `EaDnsStepUser(pNode)` (ESI): block order of the "same user" arm (lookup arm first in the game) |
| 0x2266D0 / 0x226740 | 108 / 159 | MATCH | 1 | static `EaDnsStepHost`, static `EaDnsPoll(pList)` (EAX) |
| 0x2267E0 | 32 | NONMATCHING 15 | 3 | `EaDnsCreate`: game zeroes via a pointer copy (edx), ours folds into immediates |
| 0x226800 / 0x226860 / 0x2268A0 / 0x2268C0 | 87 / 56 / 32 / 170 | MATCH | 1-2 | `EaDnsDestroy` (the remove loop expanded in place, written out by hand), `EaDnsAddUser`, `EaDnsAddHost`, `EaDnsGetResult` |
| 0x21AE50 / 0x21AEB0 | 88 / 297 | not attempted | 0 | see split corrections |
| buddyxbox 19 functions | | not attempted | 0 | |

Counts: 24 MATCH / 28 attempted / 28 assigned in the three TUs (plus 21 not attempted).

## New facts and rules

- A kernel import used as `call dword ptr [abs]` is declared `extern "C" __declspec(dllimport) ... __stdcall RtlEnterCriticalSection(...)`
  (imports 0x36B880 Enter, 0x36B87C Leave, 0x36B910 Initialize). The harness link has no import library: in the stand-ins file
  define `void (__stdcall *g_pEaEnter)(void*) = Stub;` and `#pragma comment(linker, "/alternatename:__imp__RtlEnterCriticalSection@4=_g_pEaEnter")`
  (harness/eaonline/eaonline_21c5c0.standins.nogl.cpp). VC then hoists the import into a register exactly as in the game (EBP in EaLock).
- `p ? p : &g_default` repeated in the source (a macro) reproduces the game's repeated `test ebx,ebx / mov esi,ebx / jne / mov esi,default`;
  a local copy computed once at entry (`pUse`) gives the EDI-held copy used on the contended path.
- Contended-then-uncontended lock paths: write `if (xchg(...) == 0) { Enter; owner = tid; } else { Enter; if (xchg != 0) { Leave; continue; } owner = tid; count++; return; }`
  (the tail block ends up last, as in the game); the `!= 0` first form puts it right after the jump.
- Unrolled helper bodies: the game inlines the unlock (`EaUnlock` with a constant lock) into three callers but also calls the out-of-line copy from other TUs:
  write a macro for the body in the TU's own callers (EA_RELEASE), keep the real function for the rest.
- `memcmp(pData + n, aDigest, 8)`: operand order sets which side is ESI (`repe cmpsd`); the result `? 0 : -2` compiles to the game's `sete / dec / and -2`.
- A 12-byte by-value struct argument (`XOnlineLookup(0, xuid, ...)`) compiles to `sub esp,0xc / mov edx,esp / 3 stores` as in the game.
- A list head whose first member is the first node pointer is walked as a "node" (`EaDnsNodeT *pPrev = (EaDnsNodeT *)pList`): this reproduces
  `cmp [esi],0 / loop: eax=[esi]; cmp eax,edi` of the remove loop and the tail walk of the add (EAX = head when empty).
- Static helper parameter order: `EaDnsAdd(pName, iNameLen, ...)` puts the length in EAX and the name in ECX (the reverse of the declaration order a reader would guess).
- Three address-taken pointer locals passed as `&pOut34, &pOut58, &pOut60` get stack slots base+8/+4/+0 in declaration order 60, 58, 34, assigned in the order 34, 58, 60.

## Split corrections / evidence (config/tu_split_eaonline.csv)

- ea8 `eaonline_21ae50` (0x21AE50-0x21AFE0): both functions are static register-convention helpers called from one place,
  0x21B326/0x21B32D inside lobbysession.cpp's 0x21B1A0 (`LobbySessionSetState` area; the `ebx`-register function 0x21AE50 = read 4 "xmap"-style
  table rows via TagFieldFind/TagFieldGetString-like 0x213EC0 into [obj+0x80], the `eax`-register 0x21AEB0 = XBOX_REMAP config: TagFieldFind('confno'...)
  then up to 4 `a.b.c.d mask` pairs into .bss 0x41CE00-0x41CE64, then 'xmap' / 'xdns' via 0x220F90 (BuddyXboxControl)). They can only match inside
  lobbysession.cpp (static, in the TU of their caller): move rows ea8 into ea9 (lobbysession 0x21AE50-0x21B830) once ea6c's rename is done.
- ea13 `eaonline_21c5c0`: evidence = Rtl{Enter,Leave,Initialize}CriticalSection imports + CreateThread/Sleep/SetThreadPriority/CloseHandle CRT wrappers
  (0x1D18B0 / 0x1D161A / 0x1D1660 / 0x1D19FD), thread id 0x1D191E. It is the SDK's network lock + idle-callback thread, not an "unknown module".
- ea21 `eaonline_2262e0`: not "transport/SSL" helpers only: packet security (MD5 trailer + stream cipher pair 0x226970 / 0x226AD0, 0x226970 = another copy of CryptArc4Init)
  plus the thunk to 0x221050; callers 0x221630 / 0x221B40 / 0x221D90 / 0x2215D0 (protossl) and 0x21EBD0.
- ea22 `eaonline_226500`: not "XDK socket wrappers": the asynchronous host/user lookup list (calls NetConnStatus 'xuid' / 'host' / 'serv' / 'onln',
  XOnline task 0x31AA80, xnet lookup 0x339307 / release 0x339323); callers 0x222390..0x222450 (the DirtySock host-lookup wrapper). Boundary 0x226970 is
  right (0x226970 / 0x226AD0 are the cipher pair of another TU).

## Merge items / callees to switch to headers later

Declared locally (stand-ins carry bodies; switch to headers when ea6c's renames land):
- 0x1B9070 `DirtyMemAlloc` (include/eaonline/netconnxbox.h), 0x1FEDC0 `EaFree1FEDC0` (harness name of buddyclient stand-ins), 0x2155A0 `NetConnStatus` (netconnxbox.h),
  0x2206A0 `BuddyHexParse`, 0x220700 `BuddyHexFormat` (buddyclient.cpp), 0x214C20 `EaNtohl` (byte swap, no symbol yet), 0x225550/0x225580/0x2255E0 `CryptMd5*` (cryptmd5.h, used via the header),
  0x221050 `BuddyLookupCreate`, 0x226970 `EaCipherInit` / 0x226AD0 `EaCipherApply` (EaCipherT = 0x102-byte state; not CryptArc4T's 0x108).
- ea5a's `EaLock` / `EaUnlock` / `EaNetSync` / `EaNetHookRemove` / `EaNetClose` placeholders in buddyclient.cpp are my real functions: 0x21C5C0 `EaLock(EaLockT *)` (takes a pointer, 0 = default lock; buddyclient calls it with 0),
  0x21C650 `EaUnlock`, 0x21C710 `EaNetSync`, 0x21C680 `EaCallbackAdd`... careful: 0x21C680 was named `EaNetHookRemove` there but the body is `EaCallbackAdd(fn, arg)` (adds a pair; 0x21C6B0 removes); `EaNetClose` 0x21C870 is `EaNetStart(iPriority)`.
  Also 0x2208D0 (`BuddyClientNetStop` in ea5a) calls EaNetStart and installs hooks: it is a start, not a stop; 0x221250 (`BuddyNetShutdown`) calls 0x21C900 = `EaNetStop`.
- Header declarations in the new headers are standalone (include/eaonline/eaonline_21c5c0.h, eaonline_2262e0.h, eaonline_226500.h).

## Proposed symbols.csv rows

0x0021C5C0,EaLock,func,cdecl,likely,ea7a,"(EaLockT *, 0 = default lock .bss 0x41CE70): recursive lock, owner thread id + count + spin flag + critical section"
0x0021C650,EaUnlock,func,cdecl,likely,ea7a,"(EaLockT *)"
0x0021C680,EaCallbackAdd,func,cdecl,likely,ea7a,"(fn, arg): appends a pair to the idle table 0x41CE98 (count 0x41CFC0)"
0x0021C6B0,EaCallbackRemove,func,cdecl,likely,ea7a,"(fn, arg): zeroes the matching pair"
0x0021C710,EaNetSync,func,cdecl,likely,ea7a,"locks and unlocks the poll lock 0x41CF98 (waits out a running poll)"
0x0021C750,EaNetPoll,func,cdecl,likely,ea7a,"runs every idle callback under the poll lock; compacts empty slots"
0x0021C830,EaNetThread,func,cdecl,likely,ea7a,"thread proc: EaNetPoll + Sleep(50) while 0x41CFC4 is set; 0x3C5E24 run flag"
0x0021C870,EaNetStart,func,cdecl,likely,ea7a,"(priority): init both locks, CreateThread(EaNetThread), SetThreadPriority, CloseHandle"
0x0021C900,EaNetStop,func,cdecl,likely,ea7a,"clears the thread handle, waits for the run flag to drop"
0x002262E0,EaLookupCreate,func,cdecl,likely,ea7a,"tail jump to 0x221050"
0x002262F0,EaSecretGet,func,cdecl,likely,ea7a,"(secret, out 0x20 bytes, out 0x34 bytes): copies both halves, returns 1"
0x00226330,EaSecInit,func,cdecl,likely,ea7a,"(EaSecT *, key 32 bytes or 0): two EaCipherInit(.., 16, -1)"
0x00226380,EaSecEncrypt,func,cdecl,likely,ea7a,"(sec, data, len): EaCipherApply on the +8 state, sets ready"
0x002263B0,EaSecCheck,func,cdecl,likely,ea7a,"(sec, data, len): MD5 of len-8 bytes, compares the 8 byte trailer: 0 / -1 / -2"
0x00226430,EaSecPayloadLen,func,cdecl,likely,ea7a,"(sec, len): len - 8 when secure and ready"
0x00226460,EaSecPacketLen,func,cdecl,likely,ea7a,"(sec, len): len + 8 when secure"
0x00226480,EaSecSign,func,cdecl,likely,ea7a,"(sec, data, len): MD5 trailer into the last 8 bytes"
0x002264E0,EaSecDecrypt,func,cdecl,likely,ea7a,"(sec, data, len): EaCipherApply on the +0x10A state"
0x00226500,EaDnsAdd,func,custom,likely,ea7a,"static; eax = name length, ecx = name, stack (list, type): appends a 0x180-byte node"
0x002265A0,EaDnsRemove,func,custom,likely,ea7a,"static; eax = list head slot, edi = node: releases the XDK lookup, frees the node"
0x002265E0,EaDnsStepUser,func,custom,likely,ea7a,"static; esi = node: user id lookup state machine"
0x002266D0,EaDnsStepHost,func,custom,likely,ea7a,"static; esi = node: host name lookup start"
0x00226740,EaDnsPoll,func,custom,likely,ea7a,"static; eax = list: first finished node"
0x002267E0,EaDnsCreate,func,cdecl,likely,ea7a,"allocates the 8 byte list head"
0x00226800,EaDnsDestroy,func,cdecl,likely,ea7a,"(list): removes every node, frees the list"
0x00226860,EaDnsAddUser,func,cdecl,likely,ea7a,"(list, \"$hex\" user id, name, len) -> id"
0x002268A0,EaDnsAddHost,func,cdecl,likely,ea7a,"(list, unused, name, len) -> id"
0x002268C0,EaDnsGetResult,func,cdecl,likely,ea7a,"(list, buf, int *len, EaDnsInfoT *): fills the result of the first finished node, removes it"
0x0036B87C,__imp_RtlLeaveCriticalSection,data,,likely,ea7a,"kernel import thunk ordinal 294"
0x0036B880,__imp_RtlEnterCriticalSection,data,,likely,ea7a,"kernel import thunk ordinal 277"
0x0036B910,__imp_RtlInitializeCriticalSection,data,,likely,ea7a,"kernel import thunk ordinal 291"
0x001D191E,CrtGetCurrentThreadId,func,cdecl,likely,ea7a,"fs:[0x28] + 0x12C"
0x001D161A,CrtSleep,func,stdcall,likely,ea7a,"(ms)"
0x001D18B0,CrtCreateThread,func,stdcall,likely,ea7a,"(attr, stack, proc, arg, flags, &id)"
0x001D1660,CrtSetThreadPriority,func,stdcall,likely,ea7a,"(handle, priority)"
0x001D19FD,CrtCloseHandle,func,stdcall,likely,ea7a,"(handle)"
0x00214C20,EaNtohl,func,cdecl,likely,ea7a,"byte swap of a 32 bit value"

## Context pack gaps

No ctxpack for EA TUs; waves.py gave the VA lists; convprobe `--callers` per VA found every static helper (regs[...] rows). The tu_split notes for ea13/ea21/ea22 were wrong
(see above); the call into 0x21AE50 comes from inside lobbysession.cpp, which the split puts one TU earlier.
