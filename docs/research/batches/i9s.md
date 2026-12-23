i9s (Opus): menu screens, screen flow, networking leftovers
STATUS: complete. 1 new MATCH, 2 improved, 0 lost. Of 28 targets, 9 had forms built, 14 only had their diff read, 5 were not attempted.

Sizes are not listed (not collected). Attempts are source forms built and scored. "read" = diff read only, no form tried.

va       | status       | before -> now | attempts | note
0xB4770  | MATCH        | 36 -> 0       | ~95      | FeStatsScreenStart. Also 0 in the whole-program link. No volatile. Two causes, see rules 3 and 4.
0x73490  | NONMATCHING  | 106 -> 35     | ~430     | link 35 too. Left: the game counts in AL with one shared movzx for kind and argument index; `unsigned char a` gives that but moves i from EDX to EDI (193-239).
0x837F0  | NONMATCHING  | 82 -> 48      | ~210     | link 48 too. Head exact. Left: `lea ebx,[label 0]` + store 4 rows early, the 1.0f and 560.0f loads earlier, last icon store later.
0xFA840  | NONMATCHING  | 88            | ~150     | loop / helper / chain / order of q[4], q[5] and the midpoints: next best 97.
0x103150 | NONMATCHING  | 28            | 57       | PackFixed88 forms: the last component's XMM pair. 0x103950 has the same cause.
0xB4930  | NONMATCHING  | 42            | ~140     | two failure copies with `break` give the game's structure but an EBX zero register (91); an `if` for the inner switch of case 1 removes EBX (57) with other compares.
0x1BB6B0 | NONMATCHING  | 49            | ~105     | `&rows->row[i]` gives the second loop exactly but rotates the first (74/76).
0x1B2F90 | NONMATCHING  | 36            | 65       |
0x828F0  | NONMATCHING  | 17            | 57 built | list / fill / add-row inlines with the volatile count (17 at best) and with a plain int count (116 at best). 3 more forms did not link and count as untried.
0x8C920  | NONMATCHING  | 68            | read     | the 26 lead needs volatile: not applied.
0x1B6E10 | NONMATCHING  | 22            | read     | `hello` loaded to CL before the ack store, id into EDX before the pushes. 12 lead not tried.
0x73CE0  | NONMATCHING  | 37            | read     | [edx+eax+4] index order in the four block takes (0x1C6850 itself has 2 left for the same kind of tie) and the bar tail (game: gain in XMM5).
0x85F70  | NONMATCHING  | 17            | read     | fader: m_layers read after the m_0B store in the game, before the m_64 store in ours.
0x82010  | NONMATCHING  | 17            | read     | EDX against EAX/ECX for +0x68C / m_610.
0x7C060  | NONMATCHING  | 15            | read     | the game forms the list pointer inside each arm, ours once before the test.
0xFBF50  | NONMATCHING  | 15            | read     | `or eax,-1` before the first block's stores in the game.
0x1B33A0 | NONMATCHING  | 10            | read     | success path returns EDI directly, ours through EBP.
0x6A130  | NONMATCHING  | 8             | read     | two stack slots exchanged (i 0x64 against 0x5C, out2 0x5C against 0x1C / 0x64).
0x101790 | NONMATCHING  | 7             | read     | scratch registers only.
0x102610 | NONMATCHING  | 6             | read     | `mov eax,ebp` before / after `lea ecx,[edx+0xcb0]`.
0x1B5E70 | NONMATCHING  | 6             | read     | m_14 store before / after the strncpy destination push.
0x84570  | NONMATCHING  | 4             | read     | ECX/EDX exchanged for two pointers.
0x103950 | NONMATCHING  | 11            | read     | see 0x103150.
not attempted: 0xFAE00 210, 0x6D4C0 79, 0x8BFF0 33, 0x1BEF30 17, 0x80BD0 16.

LINK
relink.py i9s_a against build/ltcgfull_i7 with the 3 changed objects: 3892 -> 3893, gained 0xB4770, lost 0. One relink of two used.
The relink was made before the last two edits of 0xB4770's files: the driver's Alloc body (harness only) and the annotation comment. The function's code is the one that was linked.
Process note: I started it with other Link.Exe processes alive and looked at what they were only afterwards. They were harness links under build/agent_i9a (two had no readable command line); no other relink was seen, and the result is complete.
The unmodified snapshot scores equal the harness for most targets; different: 0x6D4C0 84/79, 0x8C920 74/68, 0x1BB6B0 57/49, 0x8BFF0 86/33, 0x1B6E10 24/22, 0x80BD0 18/16 (link/harness).

RULES
1. A counter whose only uses go through inlined `unsigned char` setter parameters can be an `int` in the body: every home of the function came right (0x73490 106 -> 35).
2. A store run that looks shuffled can be: struct members, then the by-value origin, then the array elements, each in plain member order (0x837F0 82 -> 48). About 2,500 climbed orders had missed it because the origin stayed first.
3. A hand-expanded "text over a panel" block where the game copies the sprite to a second register (`mov edi,esi`) and spills the texture id = the caption arm of the inline ShowTextPanel (frontend/textpanel.h). Two things matter: both inline levels read the texture id themselves, and the sprite is stored first and then passed to the inline SetupStyledText re-read from the member. Through a local pointer the same code scores 56, through the member 8 (0xB4770).
4. A sink stand-in for CFeTexDict::Alloc (SS_ALLOC) moved a caller's spill store across the first push: 8 left in the harness, 0 in the link. The real body in the driver gives 0. When a near miss is a moved spill in front of a call, score it in the link and try the callee's real body before any source form.
5. 0xB4930 is one use away from the EBX zero register; each inner switch adds one (agrees with esc22).

BEHAVIOUR
No bugs found, no behaviour changed in the three functions (same stores and values).
Port: no guarded or port-unsafe form, no volatile added.

MERGE ITEMS / LEADS
- include/frontend/textpanel.h (not mine): write the caption arm of BuildText with the re-read of rule 3. online_003.cpp could then call ShowTextPanel instead of its own copy (needs stand-ins for SetPromptText, SetupTextBox, g_feCameraTarget, g_feTextBoxParams in the driver). Untested on the users: frontend/online C_vt_003ABE04, ABE34, ABE54, ABE74, ABE7C, ABECC, ABF84, ABFAC, AC0C0, online_002, xblserver and widgets_010 must be re-scored. Lead for any of them with a missing sprite copy or spilled texture id.
- Drivers with SS_ALLOC whose near misses are a moved spill: try the real Alloc body (rule 4).
- symbols.csv rows: none. Split corrections: none.

FILES
src/online/online_003.cpp, src/frontend/screens/C_vt_003AC0A4.cpp, src/frontend/screens/C_vt_003ABED4.cpp, harness/online/online_003.drv.cpp (used by no other driver).
The modified frontend/widgets files in the tree are not mine.

CHECKS (after the last edit)
progress.py --force + tuscore.py --cmp on the 3 TUs: 0 lost. switchcheck 4 SAME, constset no rows, argroles no rows (each function run), storec no rows, websubst_check 16 / 0 bad. annbind run on the 3 TUs, no output.
storec.py's --sites mode was not available in the copies I found; I ran the plain mode.
