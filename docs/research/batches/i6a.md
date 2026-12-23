i6a (Opus escalation): AI, audio, scoring, tuning values, input
================================================================
RESULT: 0 new MATCH, 1 improved (0x16D420 960 -> 817), 0 lost. The brief asked for at least eight functions done well: one was
(0x16D420); six more got a targeted climb with no gain; seven were read (diff + source) only; three more were only looked at.

va | insns | status | forms this batch | note
0x16D420 | 1174 | NONMATCHING 960 -> 817 | ~1,100 | rebuilt from the game's code (below); link 1014 -> 894 for the 825 form
0x146530 |  334 | NONMATCHING 69 | ~400 | buffer sizes, scopes, exposed / plain t and base, helper forms: none under 68; nothing applied
0x175B10 |  363 | NONMATCHING 100 | ~1,100 | node-first walks, by-value (seg, node) helpers; one 89 form REJECTED (see below)
0x176290 |  537 | NONMATCHING 322 | 206 | hop walk as a pointer-out helper / done flag / do-while: 325-445
0x16C4B0 |  810 | NONMATCHING 52 | 112 | division forms, right search as while / for, owner copy: 52 at best
0x1CC130 |  102 | NONMATCHING 22 | 235 | which params are exposed (none matters), plain `d = a`, copy loops, if for switch: 22 at best
0x16EC70 |  210 | NONMATCHING 34 | ~980 | cover / dt locals, row copies, helpers: 34 at best
0x192EA0 |  366 | NONMATCHING 42 (link 30) | 0 | read; harness vs link compared, see below
0x171E30 |  388 | NONMATCHING 72 | 0 | read
0x178630 |  134 | NONMATCHING 14 | 0 | read
0x175190 |   63 | NONMATCHING 17 | 0 | read
0x1CC910 |  363 | NONMATCHING 17 | 0 | read
0x16A3E0 |   68 | NONMATCHING 9  | 0 | read
0x13FE10 |  248 | NONMATCHING 39 | 0 | read
0x154A70, 0x149B30, 0x178E10 | NONMATCHING 28 / 6 / 44 | 0 | source or diff looked at, nothing tried
0x16FCD0, 0x13DE10, 0x177B90, 0x176AF0, 0x169540, 0x195DD0 | not attempted (budget)

0x16D420, what changed and what is left
- Start + node walk, the two lane searches and the step loop are now three inlined helpers (SweepKey, SweepFind, SweepStep). SweepKey and
  SweepStep work on their own copy of (segment, node) and write it out through pointers at the end, the shape of the matching KeyLookup
  0x175570 / KeyLookupSeg 0x1756E0. Walk registers are now the game's: dir ESI, node / seg in stack slots, id*8 EBX, next ESI.
- `found` int plus if / else in place of three gotos (game: neg / sbb / inc, kept across both searches).
- Each half has its own five vectors; b and c are in short scopes in the second half, so the spilled square-root scratch
  shares their slots (frame 0x84 -> 0x74).
- E1 of the second half is summed in two statements; the first half's dots use the register copies bn / cn; A and B through SweepOffset.
- Left: frame 0x74, the game's is 0x64. Most of the score is that one displacement (about 200 stack-slot rows). Ours needs a sixth scalar
  slot, I think because in the first half `map` holds EBX and the node stays in memory; the game has the node in EBX and reads map from
  [ebp+8] at each use. At the start the game keeps `map` in EDI and reads map->m_racer again in each arm, ours keeps the racer.
  Tried for both: seg / node / rn / map exposed (874-1308), start written through the out pointers (888-913), offset helpers (817).

Per function, what is left
- 0x192EA0: harness vs link differ only in the KeyLookup call set-up (node in found's slot). The other 30 look like one cause: the game
  loads the racer into ESI before the +0xC8 store, ours into EAX, which rotates EAX / ECX / EDX for the rest.
- 0x175B10: dseg in [esp+0x14] / next in [esp+0x10] (ours reversed, 13 rows), +0x1D4 loaded before the compare, the node loaded before
  the segment in every walk. The 89 form re-reads the driver's segment in the fallback (`seg = d1->m_seg`), where the game stores the
  copy it holds in [esp+0x14] (0x175C96): lower score, wrong code, not applied.
- 0x16C4B0: an EAX / ECX / EDX rotation that starts at +0x354 with no differing row before it, the reciprocal copied before the multiply,
  one owner copy.
- 0x1CC130: name EBX / mode ESI (game ESI / EBX) and the strcpy byte in AL (game BL). It still carries a MATCH_VOLATILE re-read of `a`
  from earlier batches.
- 0x16EC70: XMM3 / XMM4 for cover and the end-vehicle time (ours XMM6 / XMM7), one load order at +0x3F. Its link score stays 179.
- 0x171E30: a second copy of the car pointer in the slide test, velocity copy before the matrix load, zero in XMM5 (game XMM4).
- 0x178630: `movzx; lea` against the two loads in the link-0 step. 0x175190: ESI / EDI swap, one lea before the pad.
- 0x1CC910: XMM1 / XMM2 swap only. 0x16A3E0: the index multiply before the segment load.
- 0x13FE10: +0x20, +0x44, +0x58, +0x5C, +0x24 stored between the pushes of the first call (scheduling).

RULES (for docs/research/ltcg-matching.md; evidence is one function, 0x16D420, plus the two matching KeyLookup twins: treat as leads)
1. A walk whose (segment, node) pair stays in stack slots while another local has the callee-saved register: write it as an inlined
   helper that copies the pair into its own locals and writes it back through pointers at the end. CONV_EXPOSE on the pair gave
   1120-1308 in the final structure. Did NOT carry over to 0x176290's hop walk (325-445 against 322).
2. A spilled square-root scratch shares a slot with an address-taken vector once that vector's scope has closed: copy it to an __m128 in a
   short block, normalise outside (frame 0x84 -> 0x74, 884 -> 839 together with separate vector sets per half).
3. i5a's rule 2 (opaque stand-ins of leaves that keep XMM): xmmclobber.py on audio/, ai/, score/, cg1/, input/ prints no `!` row, so it
   found no NONMATCHING caller here that keeps a register the stand-in destroys. No SOUNDCORE_REAL_ISPLAYING driver was added. i5a's
   rules 1, 5 and 6 were not searched for across the folders.

CHECKS
- base.py chk ai/ai_014.cpp (progress --force + tuscore --cmp): only 0x16D420 changed, better, 0 lost. It is the only file edited, no driver
  or header changed, so no other TU was re-run.
- On the 825 form: annbind, argroles (34 paired call sites) and constset clean, no switchcheck row for ai_014. fieldcheck: 2 low FLOAT rows,
  the order of the x and z terms (game z first); read by hand, the 0.3 / 0.5 factors sit on the right axes. Not repeated for 817, which
  only moves `- map->m_44c` into a helper.
- Relink i6a on build/ltcgfull_i4 (825 form): gained 0, lost 2, the known artefacts 0x3D690 and 0x103F50. The 817 form was not relinked.

BEHAVIOUR BUGS: none found.
MERGE ITEMS: rule 1 is cited from the 0x16D420 annotation as "rule in ltcg-matching.md"; it is not in that file yet (docs/ was off limits).
SYMBOLS: none new. SPLIT CORRECTIONS: none.
FILES CHANGED: src/ai/ai_014.cpp
SCRATCH: build/agent_i6a/ (s16a.py .. s16e.py = 0x16D420 / 0x16C4B0 / 0x16EC70 specs, s175.py, s1762.py, s1cc1.py, s1465.py, sl.py = slot map game -> ours)
