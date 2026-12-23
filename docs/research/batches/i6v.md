i6v (Opus): vehicles, traffic, world, game modes: the large drafts
STATUS: finished. No new MATCH; 3 functions better (0x11ECF0, 0x1AB820, 0x112E70), 0 lost; two tool jobs done.

va | size | status | attempts | note
0x11ECF0 | 573 insns | NONMATCHING 123 -> 46 (applied) | ~780 | CCarSlot9Base::Slot9. Rule 1. Left: gap read before the choice of record, `setne dl`, scratch register at the two Step calls
0x1AB820 | 773 insns | NONMATCHING 278 -> 211 (applied) | ~900 | SDebugWallBuffer::GatherWalls. Rule 2. Left: see leads
0x112E70 | 409 insns | NONMATCHING 138 -> 119 (applied) | ~90 | Func_112E70. Rule 3. Left: slotB in ESI and pair in EDI, the game the reverse
0x1A4710 | 913 insns | NONMATCHING 396 | ~1,600 | nothing landed; see leads
0x19F560 | 531 insns | NONMATCHING 357 | ~850 | nothing landed; cause found, see leads
0x118410 | - | NONMATCHING 116 | ~260 | nothing landed; 10 rows left without the stack slots
0x1ADD60 | - | NONMATCHING 110 | ~215 | nothing landed
0x11AEF0 | 722 insns | NONMATCHING 144 | 31 | nothing landed; one zero register, see leads
0x115130 | 878 insns | NONMATCHING 328 | 24 | nothing landed
0x10DD20 | 517 insns | NONMATCHING 140 | 0 | read only: 4 rows differ, everything else is stack slots (i3v tried ~400 slot forms)
0x10AC20 | 426 insns | NONMATCHING 213 | 0 | listing only: 168 rows; not attempted
0x11D460 | - | NONMATCHING 674 | 0 | NOT attempted (turns used up)
0x166C90's neighbours, 0x123FD0, 0x122830, 0x166C90, 0x121B50, 0x167150, 0x19D400, 0x111750, 0x1B58E0, 0x1A20F0, 0x126520, 0x10FCE0 | NOT attempted

Behaviour: none of the three changed functions computes anything else than before; no behaviour bugs found in the functions read.

RULES
1. `if (a) x = a && b; else x = 0;` : the repeated test of `a` leaves no instruction, but takes one scratch register, so the EAX / ECX / EDX
   rotation of everything after it moves by one step (0x11ECF0; 13 other spellings of `b != 0`: no change).
2. A 16-bit local for a 16-bit field used once (`unsigned short count = t->m_count; f(count - 1)`) does the same: the game's `movzx edx,[ecx+0xc];
   dec edx` against `movzx ecx,[ecx+0xc]; dec ecx` (0x1ABB9B in 0x1AB820). It turns the rotation of everything behind it: 171 -> 154 in the cut
   measure, the largest single step there. An `int` local, `const`, a cast and `-1 + n` do nothing.
   Also in 0x1AB820: a `dd` local for a difference that is compared and then returned makes VC share the two return tails (`jl` where the game has
   `jge; mov; jmp`, 0x1AB9D0); write the difference out again at the return.
3. `v = v + n * s` where s = -x: give -x its own local and splat it (`_mm_load1_ps(&overlap)`). Negating the old local and `(n * s).v` give an extra
   16-byte temporary and the other XMM role (0x112E70, 0x11340C-0x113431: 138 -> 119). With the old local splatted (no new one) the frame
   loses 0x10 (247), so the name matters.

LEADS (what is left, so that nobody repeats it)
- 0x1AB820: the second road point is stored (q1, q3) before the first is loaded; no order of the four stores or two loads does it with the pair in
  locals. Near triangle: the game has a in XMM0, b in XMM2, `da = b - a` stored first in slot 0x20; writing da first gives those roles' slots
  but 254. Passing the caller's e2 / e1 as da / db gives the game's frame 0xA4 with soft 62 (true 246): the frame is right that way.
  The loop's quad: nd * 10 kept in ESI and hasB in [esp+0x13]; a returned node pointer against a recomputed one are 211 (soft 61) / 212 (soft 53).
- 0x1A4710: lod should live in EBX (ours: the CSE of `d + 0xA0` takes EBX and lod goes to the stack); no spelling of the pointer, the sphere
  reads, lod's scope or the append helper changed it. Then: view in EDX at entry, `[g_lod*]` loaded before `[view+0x90]`, 0.5f before the cross
  product of the last loop, lods 0x60 / flowLods 0x120.
- 0x19F560: in both loops the game keeps `fr` and the counters only in memory and drv in EBX. Made volatile as an experiment (not applied)
  357 -> 313, soft 180 -> 91, so everything else follows from that. Not the cause: fr late, one counter per loop, Jitter as a COMDAT,
  inline flag / frame accessors, gap helpers, the loop body as one inline helper.
- 0x118410: place of the `g_60EA24 = 4` block, the `add esp` after Vec4Cross / Rotation, rows 0 and 2 loaded before the stores, m_3A78 loaded
  before the add; slots: the `at` pair at 0x18 (ours 0x30).
- 0x1ADD60: stream EBP / index EDI / counter EBX in the game, EDI / EBX / EBP here; the flags byte is `movsx`.
- 0x11AEF0: the game's one zero register is the loop counter (`cmp eax,esi`, both counts, `cmp ecx,esi`). Tried: the counter in the compare, chained
  assignments, the counter from the count, one counter for both loops, unsigned, while forms, five places of the declaration: 144 at best.
- 0x115130: the last loop with `dirty = dirty | 0xF0` and `n--` after it, and the spin factor in two steps, are nearer in structure (soft 96 -> 90)
  but 343 in the true score; the registers (car EBX, manager ESI, index EDI) have to come first.

FILES CHANGED
src/vehicle/playercarrumble.cpp, src/debug/entitymgr.cpp, src/vehicle/surfaces.cpp, tools/loadonly.py, tools/objset.py (new). No header, no harness file.
Unsafe forms added: none. Splits: none. Symbols: none.

TOOLS
- tools/objset.py DIR 0xVA MAPNAME CORE : i5v's bis.py. Snapshot dir as argument, paths through repo_paths, --time / --link-timeout, keep.txt.
  New against bis.py: an /EXPORT whose function sits in a dropped object failed the link in spite of /FORCE (LNK1120), which with
  build/ltcgfull_i4 made most small sets unusable; those lines are now left out and the link repeated. Checked on 0x19DDF0
  (`objset.py build/ltcgfull_i4 0x19DDF0 Probe@CTrafficAxle world__world_009`): core 65, full link 4, RESULT cg1__math__math_001, 18 links, 171 s.
  That is IntersectSegmentTriangle's file, i5v's fix. Before the export repair: 3 objects, 82 links. One run per output dir at a time (--out).
- tools/loadonly.py: the IndexError came from its default input, build/ltcgfull_g20, which no worktree has: no globals, so rows[0] failed. It now
  takes the newest finished build/ltcgfull*/ of its own checkout, says which, and stops with a message when there is none; a missing
  build/progress.json is a note. Checked in this worktree: it prints its table.

MERGE ITEMS
- docs/RULES.md / ltcg-matching.md: rules 1-3 (rules 1 and 2 are one rule: "a value that takes a scratch register without an instruction of its own").
- CLAUDE.md "Commands" + docs: one line for tools/objset.py. No unit test was written for it.

CHECKS
- progress.py --force + tuscore.py --cmp: playercarrumble 48/56, entitymgr 35/39, surfaces 31/37, one function better in each, 0 lost.
- One relink (build/relink/i6v_1 on build/ltcgfull_i4, the three changed files replaced): gained 0. It lists 0x3D690 and 0x103F50 as lost; neither
  file is mine or was replaced, and i5x's null relink of this snapshot lists the same two. Not re-checked with dllcmp by me.
- annbind clean; constset 0 rows; argroles no crossed arguments; switchcheck nothing for the three functions.
