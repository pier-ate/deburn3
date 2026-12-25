Batch p4x: EA online SDK (src/eaonline), merge items of p1x and link readiness (2026-12-26). Nothing is committed.

RESULT
python tools/ealink.py links the 26 EA objects in the place of the game's own bytes (blobs for the rest of the image, /OPT:REF
/OPT:ICF, imagebld, xbe_finalize): the finished XBE has SHA-1 2b25b18c759f72386917b711291cf2fb79da5d5c = the target, and cmp
with orig/default.xbe says same.
  .text  0x210710-0x2276E9  0 of 94,169 bytes differ      .rdata 0x36F7E8-0x3710D4  0 of 6,380
  .data  0x3C5DA0-0x3C5ED0  0 of 304                      .bss   0x41CD30-0x41D160  0 of 1,072
  rest of the image         0 of 7,745,604                symbols of ours at another address: 0
What this does NOT show: everything outside those ranges is still the game's own bytes. The EA objects are not in
tools/finallink.py yet (p2x's file; M-1 below).

TABLE (no matching task; functions touched, all still 0 differences)
va | size | status | attempts | note
0x210710-0x2276E9 | 86,405 | MATCH 433 / 433 | - | src/eaonline; earaw.py: 450 bodies, 0 rows without masking
0x214A30-0x214CD0 | 615 | MATCH 6 / 6 | - | new file dirtynet.cpp
0x2157E0-0x215A30 | 547 | MATCH 5 / 5 | - | new file netconnidle.cpp
0x222E60-0x222EB0 | 65 | MATCH 1 / 1 | - | new file eaonline_222e60.cpp

MERGE ITEMS OF p1x
M1 done  the two oversized tables have the game's size; five tables now come from the XBE by tools/gentables.py.
M2 done  one name per address over src, include, harness and port (tools/identrename.py, extended to take .csv files; map
         files build/agent_p4x/names.map, xdk.map, csv.map). _EaDnsPoll at 0x2225FA / 0x2226F6 is EaDnsGetResult 0x2268C0;
         EaDnsPoll is only the static 0x226740. earaw.py --alias: no address with two names.
M3 done  the memmove stand-in.
M4 done  BuddyApiT's member names and the enums, in include/eaonline/buddyapi.h.
M5 done  the misleading buddy function names, in src, include, harness, config/symbols.csv and port.
M6 not assigned, open (text in the docs).
M7 done  tools/earaw.py with tools/test_earaw.py.

SPLITS (config/tu_split_eaonline.csv rows ea3b, ea4b, ea17b)
  0x214A30  dirtynetxbox | dirtynet:   SocketLookupPoll 0x214910 calls SocketHtonl 0x214BF0 but stands in front of it
  0x2157E0  netconnxbox | netconnidle: NetConnStartup 0x2151D0 and NetConnShutdown 0x215790 stand in front of the callees
  0x222E60  cryptarc4 | eaonline_222e60: table 0x370A78 stands behind cryptarc4's string literals

GUESSES IN THE SOURCE (the image is right either way; each is marked in the file)
  owner of data nobody refers to: g_acXnHexDigits 0x36FFEC, g_aLobbyErr 0x3C5DA8, g_aSslUnused 0x41D110
  g_aBuddyUnused0 0x41CFC8, g_iBuddyUnused1 0x41CFE0: size and place known, meaning not
  BuddyXboxAnnounce, BuddyClientXboxText: functions the linker removed. Only their literals are in the game; the bodies are
  invented to give these literals in this order.

BEHAVIOUR
  Changed towards the game: two buddy state texts are "name lookup fail" and "misc connection fail" (0x370414 / 0x3703EC), ours
  said "failed"; the hex digit table in netconnidle.cpp has no NUL. No other behaviour change intended.

RULES (docs/research/final-link.md "p4x", one line in docs/RULES.md)
  order of functions, of zero data and of literals in a native object; literals of removed functions stay; conditions for /OPT:ICF
  folding and which copy survives; imagebld and default.map.

TOOLS
  new:     tools/ealink.py, tools/earaw.py, tools/funcsort.py, tools/cutfunc.py, tests test_earaw.py (3) and test_funcsort.py (7)
  changed: identrename.py (.csv), gentables.py (kind u8, five EA rows), coff.py (aux record writes a section's checksum if given),
           blobrelink.py (finds xboxkrnl_ordinals.json from a worktree; before this, delink.py stopped here)
  no test: ealink.py (its own run is the check), the .csv branch of identrename.py

CHECKS RUN
  progress.py eaonline: 433 / 433 (after the last edit)
  progress.py whole tree, once: 4,252 of 4,254. Against my start: 0x5CA10 gained, 0x5C380 and 0x63B80 lost. The merged
    build/progress.json now says 4,250: both are back, and 0x5F0A0, 0x5F4A0, 0x5FD30, 0xBA6A0 differ. p3x lists these four as
    symbol-pad ties turned by shared header edits. I touched none of those files, but I did not test each one with my own
    edits taken out, so "not from this batch" is likely, not shown.
  relink on build/ltcgfull_i30, my 11 /GL files replaced, compiled from HEAD plus only my renames: 0 gained, 0 lost against 4,255.
    The two open functions are the same (0x5CA10, 0xF31E0). fullgap prints "4255 -> 4473" because my 218 functions are counted
    under two paths. The comment edits in include/cg1/buddyclient.h came after the relink (comments only).
    Not replaced: files that only include a changed header (worldtime, online_009, C_vt_003ABEEC, netsession); their
    names did not change.
  delink.py and blobrelink.py in their default form: target SHA-1 both
  portbuild.py --jobs 2 (compile only): 38 of 38 files; eaonline again after the last edits, 26 of 26
  gate.py p4x: 1 ERROR, 0 warnings: "merge item: include/eaonline/buddyapi.h modifies/deletes 29 existing line(s)". That is
    the assigned M4 rename (member names, enums) and needs a decision or --force-gate when landing. The gate takes its files
    from this report, so it may not have looked at every file of the batch.
  annbind and symstarts: 0 rows;
  gentables --check ok; datacheck: no eaonline row
  NOT DONE: port/web/online/eaaliases.cpp was edited but is not compiled by portbuild.py (web only). No port exe linked or run.
    docrefs.py reports 306 suspicious citations in the tree; I only checked that none names eaonline.

FOR OTHERS
  M-1 (p2x) finallink.py: use the 26 objects in address order in place of b3ea.lib, behind xonlines. Check which copy keeps 0x1B35F0.
  M-2 (p2x) some imports still have names of ours (Xnet*, Crt*, Xdk*); library names by libmatch in build/agent_p4x/imports.txt.
      Rows with two or more candidates (0x1D19FD, 0x1D2238, 0x33A271, ..) are not decided.
  M-3 CLAUDE.md lists neither ealink.py nor earaw.py (I do not edit that file).
  M-4 BuddyBlockCallback 0x1BE610, BuddyInviteCallback 0x1BE1F0 and PollUninvitePrompt 0x944B0 keep their old names; online_008.cpp,
      C_vt_003ABF94.cpp and C_vt_003AB560.cpp test buddy flags as numbers where the enums would do.

SLIPS
  Three commands contained a stray `python -`; the shell hook blocked each one, nothing was written.

SYMBOLS (not in config/symbols.csv yet; nine other rows were added there and five corrected)
0x0031AB4E,XOnlineFriendsEnumerate,func,stdcall,high,p4x,XDK xonlines.lib xonline.obj
0x0031AB59,XOnlineFriendsEnumerateFinish,func,stdcall,high,p4x,XDK xonlines.lib xonline.obj
0x0031AB6F,XOnlineFriendsGetTitleName,func,stdcall,high,p4x,XDK xonlines.lib xonline.obj
0x0031AB85,XOnlineFriendsRequestByName,func,stdcall,high,p4x,XDK xonlines.lib xonline.obj
0x0031ABE8,XOnlineFriendsJoinGame,func,stdcall,high,p4x,XDK xonlines.lib xonline.obj
0x0031AA96,XOnlineGetUsers,func,stdcall,high,p4x,XDK xonlines.lib xonline.obj
0x003392A9,XNetRegisterKey,func,stdcall,high,p4x,XDK xonlines.lib xnet.obj
0x003392D6,XNetDnsLookup,func,stdcall,high,p4x,XDK xonlines.lib xnet.obj
0x00243210,NetTick,func,cdecl,likely,p4x,millisecond tick (name of ours)
