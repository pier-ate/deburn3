i6s: menu screens and flow, then networking (Opus)
STATUS: done. 1 new MATCH (0xFCE80), 1 large drop (0xFAE00), 0 lost in the harness. Relink: see the end.

va       | size | status        | before -> now | attempts | note
0xFCE80  | 1404 | MATCH         | 718 -> 0      | ~60 forms | net/netsession.cpp, rewritten from the game's code
0xFAE00  | ~2570 | NONMATCHING   | 1992 -> 210   | ~3,000    | now in src/net/net_004_panelex.cpp (own driver + r2d6 file)
0x837F0  |      | NONMATCHING   | 82 = 82       | 280       | member-body order search over the head and the loop's blocks
0x73490  |      | NONMATCHING   | 106 = 106     | 48        | six forms of the kind store x seven of the first arm: 156-239
0x1BEA60 |      | NONMATCHING   | 31 = 31       | ~200      | OnPacket's parameter types, orders, locals and bit-field flags (below)
0x1B2F90 |      | NONMATCHING   | 36 = 36       | ~100      | reader forms (while / for, *s or a char, s[-1], digit local, one exit): 48-69+
0x7C060  |      | NONMATCHING   | 15 = 15       | 13        | arm-local list pointers, EntryPrev / EntryNext inlines: 20-23
0x84570  |      | NONMATCHING   | 4 = 4         | 36        | clear-store order, declaration order, row address forms: 4-15
0xB4770  |      | NONMATCHING   | 36 = 36       | 60        | i5s climber lead (flag store before the panel Alloc) = 41; caption / texture forms no change
0x1B6E10 |      | NONMATCHING   | 22 = 22       | ~150      | i5s climber lead taken apart into its six changes, every combination 22 or worse
Read only (diff and source, no form tried): 0xFA840 88, 0x6D4C0 79, 0x8C920 68, 0x759F0 43, 0xB4930 42, 0xFBF50 42,
  0x73CE0 37, 0xFDBA0 37, 0x8BFF0 33, 0x103950 11, 0x828F0 17, 0x85F70 17, 0x82010 17, 0x80BD0 16, 0x1BEF30 17,
  0x101790 7, 0x102610 6, 0x1B5E70 6, 0xFD830 6, 0x6A130 8, 0x1B33A0 10.
Not opened: 0x1BB6B0 49, 0x103150 28.

NEW RULES
1. A set of equal -1 constants held in several registers that are copied from one (`or edx,-1; mov edi,edx; mov ebp,edx`) is a
   memset(&rec, 0xFF, sizeof rec) that VC turned into scalars. Written assignments, loops and constructors fold to one
   register (0xFCE80, 143 -> 54).
2. The arm order of `c ? a : b` around an inlined bool search moves the block layout: `!RankedBefore(..) ? candA : candB`
   (0xFCE80, 54 -> 24).
3. A copy loop through a pointer to the destination array (`int *d = p->ids; d[i] = list.ids[i]`) gives another load / store
   order than indexing the member (0xFCE80, 54 -> 30).
4. One function-wide `int i` for loops that share a stack slot (0xFCE80, 239 -> 215); a search repeated in one function is one
   inlined bool helper.
5. `hostPlayer = Find(id); ref = hostPlayer ? hostPlayer->id : local;` with the local-id test inside the inlined finder, not
   repeated by the caller (0xFCE80, 546 -> 239).
6. A colour choice with two stores per arm is if / else with both stores in each arm; a ternary selects a pointer instead
   (0xFAE00, 488 -> 351).
7. Two equal products that the game computes twice need their operands in different source orders, else VC computes one and
   copies it: `lo = W * c; hi = c * W;` (0xFAE00, 271 -> 255).
8. CVec2 members copied one float at a time in the game (movss / movss) are written `.x` / `.y`; the struct assignment gives
   dword moves (0xFAE00, 719 -> 521).
Negative, 0x1BEA60: declaring value as int gives the game's `movzx` for it and `xor eax,eax; mov ax` for port, but in EAX and
   with the flag byte still in AL and stored first; the game's BL / ESI homes did not appear with any type (int, unsigned, short,
   unsigned char, const reference), parameter order, set of locals or bit-field flags. The cause is not the types.

SPLIT / FILE LAYOUT
- src/net/net_004_panelex.cpp is new (0xFAE00 only) and belongs to tu 347 (0xFAD30-0xFB810) beside src/net/net_004.cpp. The old
  B3_MVP / B3_FINAL_DRAFTS draft was removed from net_004.cpp, so any tool or port list that names files must add the new one.

MERGE ITEMS
- config/symbols.csv names 0x572814 g_fePanelShade, 0x572808 g_fePanelWideScale, 0x409800 g_fePanelEdge32, 0x409808
  g_fePanelEdge16. By use they are the frame's edge offset factor, the wide line width in pixels and the two corner sizes in
  pixels; the source calls them g_fePanelEdge, g_fePanelLineW and g_fePanelCorner[2].
- port: the panel's draw callback changed (UVs read from g_2dCorners[10..19] instead of g_2dUVs); no visible change expected.
- tu_split / file lists: add src/net/net_004_panelex.cpp.

SYMBOLS.CSV ROWS
none

BEHAVIOUR BUGS
none found. The i5s climber output for 0x80BD0 (build/agent_i5s/r/80bd0.best.cpp) is WRONG code: it stores m_fade and m_68 into
locals and drops the member stores. Do not take it over.

UNSAFE FORMS
none added (Lerp's existing inline assembly in core/vec4.h is used as is).

FILES CHANGED
src/net/netsession.cpp, src/net/net_004.cpp, src/net/net_004_panelex.cpp (new),
harness/net/net_004_panelex.drv.cpp (new), harness/net/net_004_panelex.r2d6.cpp (new). No shared header.

CHECKS
- progress.py --force on netsession.cpp; progress.py on net_004.cpp (1/1), net_004_panelex.cpp (0/1, 210).
- Folder baselines (build/agent_i6s/base.py cmp, last harness builds): only 0xFCE80 changed, 828 of 860 match, 0 lost.
- 22 drivers include net_004.cpp. Its live code is unchanged (only a disabled block went), so only online_003, widgets_009,
  C_vt_003ABE74 and C_vt_003AB540 were rebuilt: no DRIFT line. The other 18 were not rebuilt.
- switchcheck, constset, argroles on netsession: no rows. annbind src/net: no hit.
- fieldcheck and constset on 0xFAE00: nothing flagged. argroles was not run on it.

RELINK (one, build/relink/i6s against build/ltcgfull_i5: netsession.cpp and net_004.cpp replaced, net_004_panelex.cpp added
after net_004)
3878 -> 3879, gained 0xFCE80, lost 0.
