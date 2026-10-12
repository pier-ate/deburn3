esc57_ebxstack report (finished; stopped at the coordinator's turn-limit message)

BASELINE
- progress before: build/esc57_before.txt (2596 matched / 4269 game functions, 459281 bytes), build/esc57_before.json
- finallink before (build/finallink_esc57a): identical 466 / masked-equal 1045 / differs 2642 / not emitted 93
  (the task's 471/1053/2629 was an older tree; other agents' edits landed in between)
- group B (classify.py): 226 (B1 53)
- convention diffs in group B (build/agent_esc57/convdiff_a.txt): 80; an orig EBX param lost in the final link:
  59 harness-MATCH functions (build/agent_esc57/ebx_a.txt), 54 keep it.

FINDING (lab evidence)
- Bisection by object (build/agent_esc57/objbisect.py over build/ltcgfull/obj, a subset LTCG-linked as a DLL by
  build/agent_esc57/sublink.py, ~15 s per link): CListenerSet::Release 0x1CA220 loses its EBX `this` with only
  audioengine.obj + gameobj.obj + assets_001.obj (main). Without main it keeps EBX.
- Lab build/agent_esc57/var/lab3.cpp: main() -> noinline Mid -> CSoundMgr::Func_1CA620 -> Release.
  plain main: Release regs[ebx]; main with CONV_ALIGN_OBJ() (a deleted CVec2): Release stack[+4] ret 4;
  _controlfp alone: EBX; a deleted double (CONV_ALIGN_NEED shape): EBX.
  => an 8-aligned object (CVec2 / __declspec(align)) anywhere in a function, even optimised away, removes EBX as a
  parameter register from every function below it in the call graph, at any depth (3 levels here). This is R11
  (which already limits EAX/ECX/EDX to two below such a function) extended to EBX. ESI/EDI params survive
  (SetCount 0x1CA1E0: EBX+EDI in the game -> EDI + stack here).
- Cause in src: main 0x156400 (src/assets/assets_001.cpp) used CONV_ALIGN_OBJ() to get its `and esp,-8`; main is
  an ancestor of nearly everything, so every EBX parameter reachable from main moved to the stack.
- Ruled out (labs): the non-LTCG callee (RwAudioFree as .nogl or as a plain /GL definition: no change), the name
  `main`, _controlfp, a double, the alignment parity of 0x1CA620 (variant with 0x1CA620 taking ESI: Release still
  stack), the CONV_STACK_THIS asm in 0x1CA620 (removing it changes nothing in context).

FIX
- src/assets/assets_001.cpp main 0x156400: CONV_ALIGN_OBJ() -> CONV_ALIGN_NEED() (+ comment). Harness: main MATCH
  (progress --force assets/assets_001: 1/1). Final link: main keeps `push ebp; mov ebp,esp; and esp,-8`.

TABLE
va | size | status | attempts | note
0x156400 | 416 | MATCH (harness, kept) | 1 | the fix; final link still differs (body), prologue unchanged
0x1CA220 |  80 | MATCH, final now identical/masked (was differs) | 0 | c2, fixed by main
0x1CE100 |  64 | MATCH, final now identical/masked (was differs) | 0 | c2, fixed by main
0x1596B0 |  96 | MATCH, final improved (EBX back) | 0 | c2
0x17C0A0 |  80 | MATCH, final improved | 0 | c2 (via WStrFormat 0x1B2FF0; 0x1B2FF0 itself still loses EBX)
(96 harness-MATCH functions better in the final link in all; list = compare finallink_esc57a vs _esc57b rows)

FINAL LINK (build/finallink_esc57a -> build/finallink_esc57b; other agents' commits landed in between)
- identical 466 -> 483, masked-equal 1045 -> 1098, differs 2642 -> 2572, not emitted 93 -> 93
- harness MATCH x differs 1131 -> 1040; EBX losers among harness MATCH 59 -> 32 (build/agent_esc57/ebx_b.txt)
- 96 better, 6 worse; the 6 are not from this change: 0x11550 0x11560 0x10AAD0 0x1AB650 -> "not emitted"
  (blob changes by others), 0x109CE0 0x14EAC0 identical -> masked-equal (layout).
- group B count not recomputed after (budget).

MATCHES lost / gained (harness): none lost, none gained. Only TU touched: assets/assets_001 (1/1 MATCH before and
after). Full progress.py was NOT rerun (turn limit); totals still 2596 matched / 4269 (merged progress.json).

OPEN (for batch agents)
- 32 remaining EBX losers: 0x1B5C0 0x31010 0x32580 0x44E10 0x44E70 0x92EA0 0x96120 0xC3260 0xCFCC0 0xD3F30
  0xD45E0 0xDD740 0xF8590 0x111680 0x131780 0x14C4E0 0x152330 0x1574A0 0x158B10 0x165F30 0x16F400 0x172BC0
  0x172D20 0x17DEB0 0x18E2A0 0x1AEDB0 0x1B2FF0 0x1B4260 0x1B8EF0 0x1C9200 0x1C9500 0x1C9580. Look for a CVec2/
  CVec4 object (incl. CONV_ALIGN_OBJ/CONV_ALIGN16_OBJ, 20 src files use them) in an ancestor that the game
  doesn't have; bisect with build/agent_esc57/objbisect.py "<symbol>" ebx <own obj> (needs a fresh ltcgfull obj).
- Note: never name a scratch script bisect.py (shadows stdlib bisect -> recursive spawn; happened here, killed).

NEW RULES: docs/RULES.md one line (esc57); docs/research/final-link.md section "esc57".
SPLIT CORRECTIONS: none. MERGE ITEMS: none. PROPOSED symbols.csv ROWS: none.

FILES CHANGED
- src/assets/assets_001.cpp
- docs/research/final-link.md (section esc57)
- docs/RULES.md (one line)
- research/esc57_ebxstack/lab3_alignobj_ebx.cpp (new lab)
- scratch: build/agent_esc57/* (convdiff.py, ebxcount.py, dllconv.py, sublink.py, objbisect.py, cc.py,
  disdll.py, var/, ae/, mainv/, sub/), build/finallink_esc57a, build/finallink_esc57b, build/esc57_before.*,
  build/reports/esc57_ebxstack.txt
