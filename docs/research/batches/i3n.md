i3n: tree-wide check of stored constants (tools/storec.py), then networking

PART 1: WRONG CONSTANTS (tools/storec.py --loose over all NONMATCHING functions; every row read against the game's code)

PROVEN WRONG, both in frontend/online (not this batch's files: NOT edited, merge items)
function | our source line | game (address: instructions) | ours | right value
0xA1AC0 lobby page | src/frontend/online/C_vt_003ABF34.cpp:373 RawAt<CVec2>(0x7E8 + 0x20*r) = CVec2(15.0f, 21.0f)
   | 0xA2014 movss xmm3,[0x3B1C64]=42; 0xA2042 [esp+0x2c] (one push deep) -> 0xA2219 [edi+8]; 0xA2220 [edi+0xc]=21 | 15 x 21 | CVec2(42.0f, 21.0f)
0xA1AC0 | :375 RawAt<CVec2>(0xA20 + 0xC0*r) = CVec2(1.0f, 13.0f)
   | 0xA2048 [0x3B1B3C]=13 -> 0xA2238 [eax+0x10]; 0xA2056 [0x3B16B4]=15 -> 0xA223F [eax+0x14] | 1 x 13 | CVec2(13.0f, 15.0f)
0xA1AC0 | :371 RawAt<CVec2>(0x580 + 0x50*r) = CVec2(g_fe_56EBDC, 0.0f)
   | 0xA200E [esp+0x34]=xmm3=1.0 (0xA1AE6 [0x3B168C]) -> 0xA2209 [ecx+0x1d0] | g_fe_56EBDC | CVec2(1.0f, 0.0f)
0xA1AC0 | :381 RawAt<float>(0xA60 + 0xC0*r) = 10.0f
   | 0xA2081 [0x3980F8]=16, 0xA2093 [esp+0x50] -> 0xA229C [eax+0x54] | y never written | CVec2(10.0f, 16.0f)
0xA1AC0 | :386 RawAt<float>(0xAA0 + 0xC0*r) = 21.0f
   | 0xA2099 [esp+0x68]=16 -> 0xA22F3 [eax+0x94] | y never written | CVec2(21.0f, 16.0f)
   The function's comment "two CVec2 temporaries whose second component the game never writes" is wrong: both are written
   one push deep, in front of the `add esp, 4` at 0xA20A7.
0xACB90 | src/frontend/online/C_vt_003AC0F0.cpp:832 t->m_arrow.pivot = CVec2(0.5f, 0.5f)
   | 0xADAB1 [esp+0x30]=xmm0=0 (xorps at 0xACC22) -> 0xADACB [esi+0xc78] | 0.5, 0.5 | CVec2(0.0f, 0.5f)
0xACB90 | :829 t->m_arrow.colour = g_feFade.colour
   | 0xADA59..0xADA76: four stores of xmm2=1.0, movaps [esi+0xc60] | the theme colour | CVec4(1.0f, 1.0f, 1.0f, 1.0f)
(line numbers as of 2026-12-24 00:59; both files may move under their owner)

CHECKED, VALUES RIGHT (artefacts)
0x1A13F0 (rows shifted by one: another loop base), 0xCE2B0, 0xD2020, 0x73CE0, 0x33740, 0x34130, 0x97520, 0xAE800, 0xDC3E0,
0x169540, 0x9CB60 (the value sits in another register or is pushed on one side), 0xA30D0 (0x40000104 is a flag word),
0x837F0 / 0xB1660 / 0xC5B20 (64.0f: the game reads it from the D3D section, 0x35BF1C), 0x14A710 and 0x90FC0 (leads of the first
version: gone with real control flow), 0xFB900 (12.5 is the .data tunable 0x409880), 0xFAE00 (only a comparison draft builds).

TOOL: tools/storec.py + tools/test_storec.py (8 tests). Against the first version: constants followed over the control flow
and through stack slots (esp tracked through pushes, `add esp` and the callees' `ret N`), compared per displacement
(FIELD / COUNT / FIELD?), --loose for values anywhere, --sites for the instructions. It checks 440 functions in about 25 s.
docs/README.md indexes documents, not single tools, so no line there. For CLAUDE.md (owner's edit), proposed line:
python tools/storec.py [VA ..] [--tu S] [--loose] [--sites]   # (i3n) constants STORED or pushed, game vs our last harness build, per
   displacement: a wrong width / pivot constset.py cannot see (0xEDDC0, 0xA1AC0, 0xACB90) -> build/reports/storec.tsv; ~25 s, no compile
tools/constset.py: the constant range now starts at 0x2CC200 (library sections), which removes three false 64.0 rows.

PART 2: NETWORKING

va | size | status | attempts | note (scores: harness before -> after; link = whole-program relink)
0xFBE20  | IpToString | MATCH (32 -> 0; link too) | ~12 forms + micro file | SIpOctets (include/net/ipoctets.h)
0xFBE80  | CNetPlayerAddr::SetAddress | MATCH (42 -> 0; link too) | same | SIpOctets; `addr != ip` operand order matters (`ip != addr`: 1)
0x103FB0 | UnpackFull | MATCH (26 -> 0; link too) | 19 | `else if (f2c & 2) m_10 = 1; else m_10 = 0;` instead of `(f2c >> 1) & 1`
0x1B6E10 | CNetPlayer::Func_1B6E10 | NONMATCHING 181 -> 22 (link 24) | ~520 | left: `hello` loaded into CL before the ack store, `id` in EDX before
          the pushes; ~200 forms of those statements all give 22
0xFD830  | NetPollLobbyPeer | NONMATCHING 110 -> 20 (link 65 -> 26) | ~700 | left: `now` / lookup-result stack slots exchanged, one scheduled store
0xFDBA0  | HandleJoinInfo | NONMATCHING 37, unchanged (link 82 -> 76); BEHAVIOUR FIX, see below | 44 | EDI/EBX of b and the pushes hoisted over the branch. Tried, all 37: the value
          as a local / helper parameter / accumulated, a and b through one pointer, one __int64 parameter; inverted test 40.
          Left in the link: the 4-constant is not kept in ESI there and g_73B92C is stored late
0x103950 (11), 0x103150 (28) | NONMATCHING, diff read only, no new form tried | left as i1n: XMM0/XMM1 in the last component (c2.z)
NOT ATTEMPTED (budget): 0xFA840, 0x1020A0, 0xFB900, 0xFBF50, 0xFC710, 0xB4930, 0x1BBAE0, 0xB4770, 0x1BEA60, 0x1BB6B0, 0x102610

NEW RULES
1. `shr r,24` followed by a redundant `and r,0xff`: the source narrows and then masks, `(unsigned short)(x >> 24) & 0xFF`
   (0xFBE20, 0xFBE80, 0x1B6E10).
2. All of a call's values computed before its first push: they are int members of a small struct filled by its constructor. Plain
   locals, arrays and out-parameters fold back into the pushes (the same three functions).
3. `movzx edx,al; shr edx,1; and edx,1` after `test al,1`: an `else if (v & 2) x = 1; else x = 0;` chain that VC turns into a shift.
   A written shift, `!= 0` or `?:` gives `shr eax,1` (0x103FB0; ~380 earlier forms missed it, all of them expressions).
4. The same byte read twice in a row (`mov dl,[ecx]; mov bl,[ecx]`): the two source reads have different widths, so VC does not share
   them: `*(const int *)m & 1` and `m->flags & 2` (0x1B6E10 141 -> 22 in the final form; two byte reads are shared). An int read
   from the header's start is VC-narrowed to the byte. `volatile` gives the same score and is not needed.
5. Opaque stand-ins that take `this` in other registers than the game's callee rotate the whole caller: link the real body
   (0xFD830 110 -> 59 with FindListEntry and ConnectVoicePeer).
6. `movss xmm1,K; comiss xmm1,x; ja ret` is `if (x < K) return;` (0xFD830).
7. A micro file of ~3000 generated bodies compiled without /GL, compared with the game's text, finds a leaf's shape in under 3 minutes.
8. (Part 1) a constant stored one push deep in front of an `add esp` was misread as "never written" (0xA1AC0).

9. A conv or harness diff that agrees can hide crossed arguments when the opaque stand-in was fitted to the draft's roles; the same
   call with exchanged registers in the whole-program link (real callee body) shows it. Check link-only register swaps for this.

BEHAVIOUR BUGS
- FIXED, 0xFDBA0 HandleJoinInfo (src/net/net_013.cpp): UnpackPeer's two arguments were crossed. The game (0xFDC5E..0xFDC68) passes
  the racer's record (racer+0x10D0) in EAX and the slot's message (slot+0x14) in ECX; 0x102C00 reads ECX and writes EAX. Our source
  unpacked the racer's record into the 0x50-byte lobby slot, writing past its end, and the joining player's data never reached the
  racer. The stand-in in harness/net/net_013.join.cpp had the wrong roles too, so the harness could not show it. Not play-tested.
- Not mine, not fixed: 0xA1AC0 and 0xACB90 of Part 1 (display bugs, frontend/online).
Apart from 0xFDBA0, all changed bodies were read against the old ones: same behaviour. In 0x1B6E10 the flags word is read as an int (little-endian, bit 0);
a big-endian port would need the byte read.

LINK: two relinks, build/relink/i3n over build/ltcgfull_i2, the second with all five changed objects: 3831 -> 3834, gained 0xFBE20,
0xFBE80, 0x103FB0, lost 0. No null relink was run.

CHECKS: tuscore --cmp against the baselines taken before any change: C_vt_003AC6E8 53/58 (1 gained), net_009 4/4 (2 gained),
netsession 21/24, online_001 43/44, net_013 6/7; 0 lost. switchcheck, argroles and constset: no row on the changed functions
(net_013 changed after those runs: only tuscore and the relink cover it).
annbind on src/net and src/cg1/online: no row. tools/test_storec.py: all pass.

SPLIT CORRECTIONS: none.   SYMBOLS: none new.   UNSAFE FORMS (_MSC_VER guard): none used.

MERGE ITEMS
- frontend/online owner: 0xA1AC0 and 0xACB90 constants (table above).
- CLAUDE.md owner: the storec.py line above.
- docs: rules 1-6 are for ltcg-matching.md and RULES.md (not edited here, the files are shared by the wave).

FILES CHANGED
src/net/net_009.cpp, src/net/net_013.cpp, harness/net/net_013.join.cpp, src/net/netsession.cpp, src/net/C_vt_003AC6E8.cpp, src/cg1/online/online_001.cpp, include/net/ipoctets.h (new),
harness/net/netsession.p434.cpp, tools/storec.py (new), tools/test_storec.py (new), tools/constset.py
