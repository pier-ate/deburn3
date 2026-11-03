tools1103 (tools round, worktree branch worktree-agent-ae96286c1251f23c8)

Commits
  7763169f harness.py --show: calling-convention verdict per target and paired callee (tools/convverdict.py, --no-conv)
  805d187b permuter: mutators ported from decomp-permuter, restart alternation, sideways acceptance
  cff0e4c9 libmatch.py --small: neighbour pass for small library functions
  581bf786 twins.py: not-yet-matching functions with instructions identical to a MATCH's
  7ce4942e docs: permuter.md, CLAUDE.md commands, decomp-wtf.md credits

Tests (plain-python runners; pytest is not installed): test_permuter_mutators 13/13, test_permuter_core 5/5,
test_convverdict 5/5, test_libmatch 5/5, test_twins 5/5.

A. Permuter
- New tools/permuter_core/mutate_ported.py (imported at the end of mutate.py, registered in MUTATORS, weights 1-2):
  pad_local, remove_local, refer_to_var, expand_expr, split_assignment, duplicate_assignment, self_assignment,
  float_literal, factor_mult, factor_shift. struct_ref went into access_form/access_simplify (p[0].f,
  (X + i)->f, (&X[i])->f and back).
- pad_local experiment (build/agent_tools1103/pad): VC7.1 /O2 drops `int pad0;`, `int pad0 = 0;`, unused V4,
  even `(void)&pad0`; an int copy of a param is propagated; a used 16-byte struct copy keeps a 16-byte frame slot.
  So pad_local carries a value through an array local (T pad0[k]; pad0[0] = E).
- Note: decomp-permuter's perm_refer_to_var really adds `if (v) {}` (/O2 deletes it). refer_to_var here follows
  the task text instead (reuse a variable that holds E), the inverse of expand_expr.
- search.py: accept() (sideways, opts.sideways 0.02) and Search.restart_base() (original vs best pool,
  opts.restart_orig 0.5; the original's score travels in the "search" command, older 7-tuples still unpack).
  permuter.py: --restart-orig, --sideways. permuter.py and convprobe.py now read orig/ via repo_paths (they
  failed in a worktree).
- Smoke: 180 s, --jobs 3, vehicle/playercarrumble 0x119C00 (worktree score 1), 270 variants (1.5/s, busy
  machine), 0 build failures. New mutators built/accepted: split_assignment 5/4, duplicate_assignment 6/4,
  self_assignment 3/3, float_literal 2/2; pad_local, remove_local, refer_to_var, expand_expr, factor_* did not
  fire on this function. Adapted final weights 0.60-0.78 (from 1). No improvement (score 1 -> 1).
  Applicability over 200 vehicle/physics functions (10 tries each): pad_local 51%, duplicate 57%, self 67%,
  float_literal 47%, expand_expr 12.5%, split 12%, factor_mult 7%, factor_shift 3%, remove_local 2.5%,
  refer_to_var 0%.

B. harness.py --show convention verdict (tools/convverdict.py)
- After the target status lines, before "N/M matched": `conv target|callee 0x<va> <sym>: SAME|DIFF(..)|UNRES|
  UNRES-REGS|MATCH  game ... | ours ...`, then `conv verdict: conventions differ: fix the driver/stand-in first
  (<list>)` or `conv verdict: conventions agree: work on the code`. Callees are paired through the aligned
  listing (difflib on mnemonics), so no stand-in naming is needed; uses standinaudit.conv_diff and
  convprobe.analyse/fmt_conv. UNRES-REGS = an opaque /FORCE:UNRESOLVED call to a game function taking register
  args (counts as differ).
- Cost: MATCH targets are not analysed; 1.5 s analysis budget per run, then "N differing targets not analysed
  (use --only VA)". Whole playercarrumble TU without the budget was 3.0 s for 56 targets; --only is ~0.1 s.
- Exit code unchanged; lines start with "conv" (never match the progress/tryfn/supervisor status regexes; test).
  --no-conv skips.
- Live lead from the test: in the worktree build of playercarrumble, 0x119C00 calls 0x118E60 unresolved while the
  game passes ESI/EDI (UNRES-REGS), and 0x11FE90's stand-in takes EAX where the game uses ECX (DIFF(regs)).
  The main checkout scores 0x119C00 at 1, so its tree may differ; worth a look there.

C. libmatch.py --small
- Run: orig/default.xbe vs libcmt, libcp, libcpmt, xapilib, xgraphics, dsound, xnet, xonline, xvoice, xmv,
  xacteng, dmusic, uix, d3d8, d3dx8, xperf (retail variants). 207 new small library functions (1287 small
  library bodies, 23274 XBE functions, 3 rounds). 74 in .text 0x11000-0x2CC200, all at 0x1CF599-0x24EC5D:
  the library/CRT stretches between the LTCG regions. 0 inside progress.py's game range 0x11000-0x1CF05E, so
  none is currently counted as a game function. One lies at the start of harness.LTCG_REGIONS[1]: 0x1D7030
  (6-byte jmp-thunk shape; symbols.csv RW_BEGIN label).
- Name conflicts with symbols.csv (tiny shapes such as jmp [import] fit several library bodies; flagged
  "(or N other)"): 0x1CFF7A MmFreeContiguousMemory (import-thunk) vs _GetSystemTimeAsFileTime@4;
  0x1CFF80 XGetAVPack vs _GetTickCount@0; 0x243A41 atol vs _atoi (5-byte jmp). symbols.csv not changed.
- Full list: build/agent_tools1103/libmatch_small.log / .csv (worktree).

D. tools/twins.py
- 0 exact (or shape) twins of a MATCH among NONMATCHING / unattempted functions at >= 8 instructions: all 94
  duplicate-shape groups that contain a MATCH are fully matched. 3 groups of two NONMATCHING twins:
  nm-exact 0x1C4850 = 0x1C4750 (cg1/render2d/render2d_005, both score 2), nm-shape 0x1EBD0 ~ 0x1E8D0
  (profile/profile_002), nm-shape 0x121F80 ~ 0x109BB0 (traffic/C_vt_003B1188 vs vehicle/C_vt_003B1108).
- --try validated on the nm-exact pair: 0x1C4750's body in 0x1C4850's TU copy -> score 2 (differs), 1 build.

Table
va | size | status | attempts | note
(none: tools round, no functions assigned)

New matching rules
- VC7.1 /O2 removes unused locals entirely, even with (void)&x; only a used aggregate copy keeps a frame slot
  (build/agent_tools1103/pad/pad.cpp, pad2.cpp).

Split corrections: none.  Merge items: none.  symbols.csv rows: none proposed.
