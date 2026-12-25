p1x (Opus escalation, 2026-12-26): the EA online SDK's last open function, and the readability of its two files. Worktree wave-i.
STATUS: finished, ready to land. EA online SDK 433 / 433 functions, 86405 / 86405 bytes in the harness (was 432). Harness results are evidence only.

va         | before -> after | status                       | builds | note
0x213280   | 212 -> 0        | MATCH                        | 6      | TagFieldSetRaw (tagfield.cpp), plain C: findings 1 and 2
0x211020   | 0 -> 0          | MATCH since ea11e            | 0      | BuddyApiMakeEntry (buddyapi.cpp): only the annotation said NONMATCHING; corrected

FILES CHANGED (nothing else in src/, include/, harness/, config/, docs/)
- src/eaonline/tagfield.cpp: TagFieldSetRaw, its delimiter, one macro, comments.
- src/eaonline/buddyapi.cpp: names and comments only, no change of the code it compiles to (76 of 76 before and after; the object code equals the game's, see CHECKS).
Behaviour: unchanged in both files.

FINDINGS (non-/GL C)
1. Block order decides whether two equal tails are joined. C2 joins them late, after register allocation (C2.Dll 0x1075C99B, image base 0x10700000), and only where that costs no extra jump. The game keeps two
   delimiter appends apart because the "field found" arm stands between them; ours fell through from one into the other. With `while (*p != '\0') {..}` and the end-of-record code behind the loop, exits from inside the
   loop are laid out in front of the code behind it: joined, 386. With `for (;;) { if (*p == '\0') { append; set; break; } .. if (found) { set; break; } .. }` the arms stand in source order: 94, the whole layout right.
2. The delimiter byte 0x3C5DA0 is a file-level `static char` that nobody writes. Of a public global (also as an array element, a struct member, signed) pass 0x1077C08E puts one early load in front of both uses at the end
   of the function; of a static it does not, and the EBX / EBP homes come right with it: 94 -> 0. Neither change is enough alone: static with the old loop scores 337.
3. EA's objects are native code, so they can be compared without the harness's address masking. build/agent_p1x/rawcmp.py does it for the last harness builds: every byte outside the relocation fields, where every
   relocation points (one symbol = one game address over all files), and the data the files define. Result for the whole folder: 450 annotated functions, 90,784 bytes of code, 2,732 relocation fields, 4,967 bytes of
   data: 0 code bytes differ, 3 rows of data / names, all outside my two files (M1, M2). It sees what the harness cannot: a wrong constant such as 0x100000 or 0x400000 looks like an address there.
   Self-test (`--selftest`, my two files): one changed code byte in each of 104 functions and one changed byte in each of 23 data symbols, all 127 reported. Limit: a relocation is only checked where the symbol has an
   annotation or occurs twice (78 changed relocations gave 48 rows); 570 of 571 addresses in the comments of declarations agree with the code, the other one is M2.
4. The placeholder names of the buddy functions say something else than the functions do. The game's own texts settle it (table in M5): "Block" sends a friend request, "Invite" removes a friend, "IsPending" means "is a
   friend". One comment of the file also had the invite flags the wrong way round (0x4000000 is "timed out", not "received"; 8 is "accepted", not "sent"): the XDK's XONLINE_FRIENDSTATE_FLAG_* values in
   BuddyClientApplyFlags 0x21DA70 and the menu texts ("ACCEPT GAME INVITE" for 0x400000, "CANCEL GAME INVITE" for 0x20000) agree on it.

WHAT CHANGED FOR READING (buddyapi.cpp)
- Named bits for BuddyRecT::uFlags (BUDDY_FRIEND, _MUTED, _ASKED_US, _ASKED, _TEMP, _PADD, _NO_REPLY; BUDDY_GAME_* for the invite) in place of raw masks; four-character codes in place of hex numbers.
- struct BuddyWaitT for the untyped 0x28-byte node (`pNode[9]`, BuddyApiRemoveAll 0x212A90 / BuddyApiAddEntry 0x210F00); member names in place of `(char *)pRec + 0x35` and `pMsg[4]`.
- A comment on every function whose name misleads; five local helpers renamed after what they test; one unused local helper (BuddyFlagPending) removed.
Neither file had a `// TODO` left.

CHECKS (final sources)
- progress.py eaonline --no-map: 433 / 433. tuscore.py --cmp: tagfield 1 gained, 0 lost; buddyapi 0 changed. gate.py p1x: 0 errors, 0 warnings. annbind.py: no hit.
- rawcmp.py tagfield buddyapi: 104 functions, 14,014 bytes of code, 272 relocation fields, 2,042 bytes of data, 0 rows.
- difftest.py 0x213280 as it stands: DIFF. The cause is the harness, not the function: the memmove stand-in moves nothing (M3). With a stand-in that moves (scratch DLL, 28 / 28 in it): SAME in all 13 runs
  (12 real records, 1 with random memory; 150 trials each, 41 to 80% of the code per run) (build/agent_p1x/dt2.py).
- Own emulation, game against ours, random records and fields, comparing the result, the record and guard bytes: 40,000 runs in two seeds plus shorter ones, 0 differences; 56 of the 57 basic blocks entered. The last
  one (0x213482, delimiter other than '\n') cannot run in the game; with another delimiter poked into both, 10,000 runs, 0 differences (build/agent_p1x/emu.py, blocks.py).
- No information from: fieldcheck.py (looks at non-matching functions only), datacheck.py 0x213280 (0 checked), xcuvals.py (skips src/eaonline), argroles.py --va 0x213280 (0 call sites paired). switchcheck.py: 1 table, same.
- Not run: no whole-program link (these files are not in it), no PC build, no difftest for buddyapi.cpp (its object code is unchanged).

MERGE ITEMS (not applied: files or folders outside my task)
M1. src/eaonline/buddyclient.cpp lines 56-57, two tables longer than the game's, so a link of the EA objects would shift the data behind them:
      old: static int s_aReqTags[] = { 'addu', 'delu', 'send', 'user', 0, 0, 0, 0 };   // 0x3C5E28
      new: static int s_aReqTags[4] = { 'addu', 'delu', 'send', 'user' };   // 0x3C5E28; slots 4 and 6 read on into s_apShow, as in the game
      old: static char s_aHexDigits[] = "0123456789abcdef";    // 0x3C5EBC
      new: static char s_aHexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };    // 0x3C5EBC, no NUL
    The game has s_apShow at 0x3C5E38 and g_pcMd5Hex at 0x3C5ECC. The first one changes which value a request of slot 4 or 6 carries when it times out (a pointer in the game, 0 in ours); by reading the code both are an
    unknown type to BuddyApiAddCb and give event 10, so nothing visible changes. The PC port may want to keep the zeros: reading behind an array is undefined there.
M2. src/eaonline/eaonline_221e80.cpp calls 0x2268C0 `EaDnsPoll` (lines 463, 544) and 0x226860 `EaDnsQuery` (lines 462, 528). Their owner eaonline_226500.cpp calls them EaDnsGetResult and EaDnsAddUser, and its own
    EaDnsPoll is another function (0x226740). Rename in the declarations, the calls and harness/eaonline/eaonline_221e80.standins.nogl.cpp. port/online/eagaps.cpp:138 and port/web/online/eaaliases.cpp cover it with an alias.
    M1 and M2 tested together in scratch compiles (build/agent_p1x/tryfix.py): rawcmp 0 rows over all 450 functions.
    Eleven more addresses have two names in the folder; a link of the EA objects alone needs one each: 0x1B35F0 BuddyListCount / DirtyGetCount, 0x213D40 TagFieldSetMulti / TagFieldMerge, 0x2206A0 BuddyHexParse /
    SocketFn_2206A0, 0x220F90 BuddyXboxControl / NetConnControl, 0x221290 BuddyLocalIp / NetConnAddrStatus, 0x226430 EaSecPayloadLen / EaSecFn226430, 0x243210 NetConnElapsed / EaRand / ProtoAriesTick, 0x243880 strncpy /
    EaFn_243880, 0x31AA80 XOnlineTaskContinue / XOnlineFn_31AA80, 0x31AB16 XOnlineLookup / XOnlineGetUserSession, 0x33932E XNetGetTitleXnAddr / XnetGetTitleXnAddr (`rawcmp.py --alias` prints them with places).
M3. harness/eaonline/tagfield.standins.nogl.cpp: a memmove that moves, so that difftest works for this file. New text: build/agent_p1x/std/tagfield.standins.nogl.cpp. 28 / 28 with it.
M4. include/eaonline/buddyapi.h: member names of BuddyApiT for its iUnk.. fields. Tested in scratch copies of the header and buddyapi.cpp (build/agent_p1x/tryname.py: 12 + 81 places, rawcmp 0 rows):
      iUnk10 iLastResult (-1 = a request is running) | iUnk14 iShow (SHOW index, 1 = CHAT) | iUnk40 bRosterChanged | iUnk8C iInviteArg | iLimit90 iMaxListB | iLimit94 iMaxTemp | iLimit98 iMaxListI
      iUnkA8 iConnectTimeout | iUnkAC iRequestTimeout | iUnkB0 bHoldPresence | iUnkB4 bTextReply | pEntries pWaiting (a list of BuddyWaitT)
    Better limits, now that the meaning is known: iMaxFriends, iMaxTemp, iMaxMuted. The two enums and BuddyWaitT of buddyapi.cpp belong in this header too; buddyclient.cpp uses the same bits as numbers. Parameter names
    that differ from the .cpp now: BuddyRosterGetMsg iPeek -> bMarkRead, BuddyApiLookup iArg -> iAnswer, BuddyApiRequestEx iArg -> iMarks, BuddyApiDropOldest bInGameOnly -> bTempOnly. The uFlags comment of BuddyRecT is out of date.
M5. Function names (headers eaonline/buddyapi.h and cg1/buddyclient.h, symbols.csv, harness, front end: a job for a script). Evidence = the text the game shows beside the call, ids from build/fewq/textbank.tsv.
      va                   | name now                                      | what it does                             | evidence                                                   | suggestion
      0x211390 / 0x1BE360  | BuddyRosterIsPending / IsPending              | on list B: a friend                      | 0x211FC0 only invites such users into the game             | ..IsFriend
      0x211320 / 0x1BDD50  | BuddyRosterFlag / GetBuddyFlag                | on list I: messages blocked              | menu 0x95510 "UNBLOCK", else "BLOCK MAIL"                  | ..IsMuted
      0x211340 / 0x1BE530  | BuddyRosterIsInvited / HasInvites             | a friend request came from him           | "ACCEPT / REJECT / BLOCK FRIEND REQUEST"                   | ..AskedUs / HasFriendRequests
      0x211360             | BuddyRosterIsBlocked                          | our friend request is open               | "REVOKE FRIEND REQUEST"                                    | ..IsAsked
      0x211C80 / 0x1BE320  | BuddyRosterIsInGame / IsInGame                | none of these: only in the roster        | "ADD AS FRIEND"                                            | ..IsTemp
      0x211DA0 / 0x1BE5E0  | BuddyApiBlock / Block                         | sends a friend request ('RADM')          | "Adding friend to your list"                               | ..AskFriend
      0x212A50 / 0x1BE060  | BuddyApiInvite / Invite                       | removes a friend ('RDEM', 'RDEL' LIST=B) | "Removing friend from your list"                           | ..RemoveFriend
      0x2129F0             | BuddyApiNamedRequest                          | blocks his messages ('RADD' LIST=I)      | 0x942B0 "Blocking messages.."                              | ..Mute
      0x211D70 / 0x1BE190  | BuddyApiUninvite / Uninvite                   | unblocks them                            | 0x944B0 "Unblocking messages..."                           | ..Unmute
      0x211E70             | BuddyApiLookup                                | answers a friend request, 2 = revokes    | 0x94690 "Revoking your friend request"; ANSW = Y / N / B   | ..AnswerFriend
      0x211C20 / 0x1BDF50  | BuddyApiAdd / AddBuddy                        | user search ('USCH')                     | "Searching for your friend"                                | ..FindUser
      0x211FC0 / 0x1BE650  | BuddyApiSendAction / SendAction               | invites a friend into the game           | "You have invited your Friend to join you"                 | ..InviteToGame
      0x1BE710             | CBuddyClient::Ignore                          | takes our game invite back               | "CANCEL GAME INVITE"                                       | CancelInvite
      0x212A90             | BuddyApiRemoveAll                             | adds the names that waited               | the code                                                   | BuddyApiAddWaiting
      0x2113D0             | BuddyRosterIsJoinable                         | bit 13: plays this title                 | without it "Insert %1 disc" follows                        | keep, or ..InThisTitle
    The game's files test the same bits as numbers: online_008.cpp:250, C_vt_003ABF94.cpp:1307 and 1314, C_vt_003AB560.cpp:402 and 411.
M6. Docs (other agents are editing both files, so as text).
    docs/RULES.md, after the (ea24e) line:
    - (p1x) In non-/GL code VC joins equal tails late and only where that costs no extra jump, so block order decides: when the game keeps two equal tails apart with another arm between them, write the search as ONE `for (;;)` loop with its ends in source order, each left by `break` (`while (*p) {..}` with the end behind the loop puts "found" in front and joins them: 0x213280 386 vs 94). A datum that only one file reads and nobody writes is a file-level `static`: a public one is loaded early in front of several uses (94 -> 0). Check native objects byte by byte with rawcmp.py (no address masking).
    docs/research/ltcg-matching.md, new section "p1x: the EA SDK's last function; native objects compared byte by byte": findings 1 to 3 above. For finding 4: docs/research/game-architecture.md "EA online SDK".
M7. rawcmp.py is worth a place in tools/ (as tools/earaw.py, say) and a run before every landing that touches src/eaonline: 2 s, no compile.

LEADS
- The "WRONG?" rows of datacheck.py for buddyclient.cpp (0x220760 0x220830 0x2208D0 0x220900 0x2209B0 0x220AD0 0x220F90 0x221250) look like false alarms: g_pBuddySocks, g_pBuddyFreeSocks and g_iBuddyXmap are statics, which
  the harness map does not list. In the object each stands for one address in all uses, the one in its comment (0x41CFE4, 0x41CFE8, 0x41CFEC).
- After M1, M2 and one name per address, the code and data of these objects are the game's, as far as rawcmp.py sees. Still open before they can replace b3ea.lib: function and data order (the sources are not in address
  order), .bss, and data that no annotated function refers to. Not looked at.

SLIPS
- Two shell commands were blocked by the hook (a heredoc; a stray `python -`). Nothing was written; both were run again without it.
- My runs overwrote shared tool outputs: build/reports/difftest.tsv, xcuvals.tsv, xcuvals_ops.tsv, argroles.tsv, fieldcheck.tsv, switchcheck.tsv hold only my rows now. Run the tools again for a full table.
- One search passed its 120 s limit and finished in the background. Nothing of mine is running now.

SYMBOLS
0x003C5DA0,_TagField_cDelim,data,,high,p1x,EA online SDK TagField: static char that ends a field in a record (0x0A); only TagFieldSetRaw 0x213280 reads it

SCRATCH: build/agent_p1x/ (2.7 MB). tf.py (forms of a function in one compile), ps.py (code generator's tuples at every pass border), rawcmp.py, emu.py, blocks.py, dt2.py, tryfix.py, tryname.py; counter.json 6.
