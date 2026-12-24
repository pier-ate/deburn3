Batch l4t (Opus escalation): whole-program link gap and the EA SDK. Worktree wave-i, snapshot build/ltcgfull_i13.
STATUS: finished. 10 new harness MATCHes, 1 improved, 0 lost. 0 relinks used. Harness results are evidence only.
EA SDK: 432 of 433 listed functions match (left: 0x213280), plus 5 callbacks the function list does not contain.

va | size | status | attempts | note
0x223500 | 0xD30 | MATCH (new) | ~40 | SslCertVerify, never written before; first draft 426
0x2233D0 | 0x6D | MATCH (new) | 1 | SslCaDecrypt (static, ProtoSSL)
0x223440 | 0x61 | MATCH (new) | ~6 | SslAsnHead (static __inline)
0x220DF0 | 0x19E | MATCH (new) | 4 | BuddySockControl; 79 -> 30 -> 0
0x213770 | - | MATCH (was 21) | ~25 | TagFieldSetAddress
0x219B40 | 0x36C | MATCH (new, not in the function list) | ~31 | RankQueryViewDone; 170 -> 103 -> 0
0x21BA90 | 0x109 | MATCH (new, not in the list) | 1 | LobbyTrackerOnColumn
0x21E590 | 0x5D | MATCH (new, not in the list) | 1 | BuddyClientFn21E590, the Xbox friends hook
0x220830 | 0x98 | MATCH (new, not in the list) | 1 | BuddyClientFn220830, the sockets' idle callback
0x220FC0 | 0x5F | MATCH (new, not in the list) | 1 | BuddyLookupResolve
0x213280 | - | NONMATCHING 214 -> 212 | ~98 forms (over the 40 cap) | TagFieldSetRaw; compare loop with both class reads in the condition
0x1CC130 | - | NONMATCHING 22, unchanged | 35 new forms | BuildLangDir: name-walking loops 57-65, equal-arm ternaries 58 / 85; file not changed

Scores checked with progress.py --force + tuscore.py --cmp: tagfield 27/28, protossl 19/19, buddyclient 77/77, lobbytracker 11/11,
rankquery 19/19, buddyapi 76/76, eaonline_2262e0 9/9, protoaries 12/12, protohttp 6/6; nothing lost. No DATA? line on a new function.
annbind and switchcheck clean; gate --all-src: 7 errors, none in my files (4 of them are stale progress.json rows: 0xF6DC0 0x1834E0
0x31AB0 0x40820).

LINK GAP (job 1). fullwhy on i13 against the present harness results lists 11 functions:
- only snapshot lag, gained by later relinks (l2w, l2x): 0x18C510 0x111750 0xB5D80 0x26A70 0x1834E0 (i13's vehiclemodel object is older).
- real: 0x14170 (6), 0x14B600 (456, only through 0x1CC130), 0x66C40 (2), 0xBA6A0 (6), 0x5F4A0 (2), 0x2AEA0 (7), 0xFAC70 (20). No new fix.
  0x66C40 0xBA6A0 0x5F4A0 0x2AEA0 flip with the symbol count; 0x14170 as i9t; 0xFAC70 = place of push ebx.
ESCAPES (job 2). i13 has 224 data exports, 97 only loaded/stored. The FULL-WORSE functions read almost none of them (0x21790 g_defaultDevice,
0x16EC70 g_aiRiskScale; g_vehicleIds and g_widgetMgr are address-taken), so no new data_noescape / cppescape row was worth a relink.
FULLSCORE (job 3). FULL-MATCH 1 (0x1834E0, stale harness build), FULL-BETTER 9 (0x123FD0 345/310, 0x32020 107/101, 0xC6720 395/391,
0xEF600 11/7, 0x33740 128/126, 0x4E450 35/33, 0x759F0 43/41, 0xEDDC0 46/44, 0x48C00 463/462), FULL-WORSE 26. No harness repair made.
Small sublinks that reproduce FULL-WORSE (own TU / callees depth 1 / depth 2 / callers / both):
  0x40820 424/418/418/424/418 (k1t)   0x1A20F0 550/293/179/550/234   0x16EC70 34/34/179/34/34 (AIAddSweptBox 0x16D420's XMM set, k2t)
  0x118410 499/151/151/499/151        0xB53F0 197/130/130/197/130 (2 TUs)   0x146530 357/113/113/357/113 (5 TUs)

RULES (non-/GL C, for ltcg-matching.md)
1. A value the game loads into DL and copies to AL is read before the previous value's store: read it early (volatile) in front of that store
   (0x213770 21 -> 0; one statement later 21).
2. A value loaded twice in front of a loop: the loop condition contains the read; VC copies the condition (0x213280).
3. Identical tails merge when their variables sit in the same registers; separate statements or labels do not stop it (0x223500).
4. `static __inline` under /Ob1: VC expands only the call with constant null arguments, the ~18 others stay calls (0x223500 372 -> 208).
   Where the game expands a helper that other callers call, a __forceinline body + a plain static wrapper gives both (0x220DF0 / 0x2207E0).
5. A walker spilled into a parameter's home is the parameter itself (0x223500 426 -> 372); two end pointers in other slots = two variables (5 -> 2).
6. Two early returns as two ifs, not `||` (0x223440 26 -> 0). `if (e == K) return -6; return -7;` instead of a ternary lets VC thread the
   expanded result into the caller's compare (0x220DF0 30 -> 0); the out-of-line copy is the same code either way.
7. A copy helper's redundant outer `if (iSize > 0)` turns [eax+edi] / [edi+eax] in two copies (0x223500 2 -> 0).
8. An allocation kept in its own `void *` and then assigned to the typed walker: the walker is rebased to its later fields ([edi], [edi-0x20])
   and gets the game's register (0x219B40 103 -> 0). One variable for both: 103.
9. `xor r,r` right in front of a loop condition's call, also at the loop's end = a flag cleared at the top of `for (;;i++)`, with the call in an
   if inside (0x219B40 110 -> 103). Work shared by two cases goes after the switch under the flag (170 -> 110).
10. A fifth switch value with the default's body roots the tree one value lower, as in 0x21B860: 0x21BA90 matched at once with it.
TOOL LEAD: the list from original_function_starts() lacks functions only reached by address. build/agent_l4t/gapfn.py finds padded code starts
   no annotation covers; in the EA range exactly the five above. Worth a run over the game's .text. progress.py does not count these five.

MERGE ITEMS
A. PC PORT LINK, must go in with this batch (port/ not edited, port not built here):
   - port/online/eagaps.cpp defines BuddySockControl 0x220DF0, BuddyClientFn220830, BuddyLookupResolve 0x220FC0 and LobbyTrackerOnColumn 0x21BA90;
     src/ has the real bodies now: delete the port's copies (duplicate symbols otherwise). The web build's "no network" arm of BuddySockControl
     then has to come from the socket functions below.
   - new imports the port must supply (stdcall, extern "C"): XnetGetSockName(int, void *, int *) 0x339374, XnetGetPeerName(int, void *, int *)
     0x33937F, XnetSelect(int, void *, void *, void *, const void *) 0x3393AB (select, 5 args), CrtWaitForSingleObject(int, unsigned int) 0x1D1608.
     CrtWaitForSingleObject must return 0 for the fake event 1 that xonline.cpp's XnetFn3398C9 hands out, or no name ever resolves.
   - XnetGetLastError must give the 0x27xx WSA codes after XnetGetPeerName (it does after the others).
   - g_aSslCa (0x370DF0, pointers inside) and g_aSslOid: declared with address comments, so portdata.py should fill them; not tested.
   - RankQueryViewDone, BuddyClientFn21E590 and SslCertVerify were traps in the port and are real now: 'cate' replies parse, the certificate is
     checked against EA's three authorities (an own SSL server would be refused: codes -1 .. -27).
B. config/tu_split / function list: add the five callbacks so progress.py counts them.

BEHAVIOUR: no bug found in existing src/ bodies. Notes: SslCertVerify with an unknown signature kind compares 0 bytes and passes.

SLIPS: one read-only `git status --short` at the start; one run of l1t's bl.py in D:/Projects/b3-alloc (rewrote its scratch
build/agent_l1t/micro); 0x213280 over the 40-build cap; one `git --version` inside a check command.

FILES CHANGED (all free at the start; tagfield.cpp was noted here before the first edit, the others only now)
src/eaonline/tagfield.cpp protossl.cpp buddyclient.cpp lobbytracker.cpp rankquery.cpp
include/eaonline/protossl.h buddyclient.h
harness/eaonline/protossl.standins.nogl.cpp buddyclient.standins.nogl.cpp buddyclient.drv.cpp lobbytracker.standins.nogl.cpp
rankquery.standins.nogl.cpp

PROPOSED config/symbols.csv ROWS
0x002233D0,SslCaDecrypt,func,custom,high,l4t,EA online SDK ProtoSSL: decrypts a signature with an authority's key (static)
0x00223440,SslAsnHead,func,custom,high,l4t,EA online SDK ProtoSSL: reads one ASN.1 tag and length (static)
0x00219B40,RankQueryViewDone,func,cdecl,high,l4t,EA online SDK RankQuery: reply to the 'cate' request
0x0021BA90,LobbyTrackerOnColumn,func,cdecl,high,l4t,EA online SDK LobbyTracker: reply to the 'sdta' request
0x0021E590,BuddyClientFn21E590,func,cdecl,high,l4t,EA online SDK buddy client: Xbox friends hook (pending invite)
0x00220830,BuddyClientFn220830,func,cdecl,high,l4t,EA online SDK buddy sockets: idle callback
0x00220FC0,BuddyLookupResolve,func,cdecl,high,l4t,EA online SDK: polls a name lookup
0x00220DF0,BuddySockControl,func,cdecl,high,l4t,EA online SDK buddy sockets: 'bind' / 'conn' / 'peer' / 'stat'
0x00370DF0,g_aSslCa,data,,high,l4t,ProtoSSL's trusted certificate authorities (3 entries of 0x24 bytes + end)
