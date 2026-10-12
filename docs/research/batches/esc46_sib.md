esc46_sib report: the SIB base/index order cluster (0x119C00, 0x17E030, 0x180520, 0x1C68C0)

Results
va         | size | status      | attempts | note
0x0017E030 | -    | MATCH       | 0        | already matched before this round (match_m25: declared (int slot, CBreakerState *state)); left alone
0x001C68C0 | 0x56 | NONMATCHING | 5        | CAUSE FOUND: the original is declared Free(int layer, void *mem); a probe with that declaration gives every instruction of the game's function with the same registers. Not applied: it needs feheap.h and about 228 call sites in 49 files changed (merge item 1)
0x00119C00 | 0x90 | NONMATCHING | 11       | narrowed down, not matched: the branch around the loop decides the order (see the rules); no code-neutral source form found
0x00180520 | 0x90 | NONMATCHING | 2        | SIB solved by a plain dmg local (re-checked), but the convention (car=ESI/fx=EAX in the game) and the frame still differ; not applied

Compile-and-compare runs: about 21 (6 variants.py runs, 11 probe builds, 4 progress runs).

TU counts (python tools/progress.py <tu>), before -> after; no function lost (checked per function against before.json):
  cg1/render2d/render2d_006.cpp  14/35 -> 14/35
  fx/C_vt_003B122C.cpp           13/21 -> 13/21
  physics/corona.cpp             13/54 -> 13/54
  vehicle/playercarrumble.cpp    24/57 -> 24/57

New matching rules (written to docs/research/ltcg-matching.md "esc46_sib" and as one line in docs/RULES.md)
R-A  When a SIB pair is swapped and one operand is a parameter, the order of the whole parameter list decides it, even
     when the other operand is a field loaded from `this`. FeFree: Free(void *mem, int layer) gives [edx+ecx+4];
     Free(int layer, void *mem) gives the game's [ecx+edx+4] and the rest of 0x1C68C0 (research/esc46_sib/freeorder.cpp,
     D<int>::FreeR vs D<int>::Free). mem is not an operand of the add, but its position still decides the order.
     short/unsigned short/char layer: movsx/movzx plus [ecx+edx] in either order (match_m23's "converted -> base").
R-B  For a reloaded pointer plus a loop counter, the condition of the branch around the loop decides the order, not the
     address form (research/esc46_sib/branchctx.cpp). Counter as base: no if, or an if on a direct field of the object
     or on ptr[0]. Pointer as base: an if on any global (also as an early return), on this->p->field, or on another
     loaded pointer. Not chaotic: dead loads, copies, helper forms, index-first inline helpers, unsigned, for/do and 13
     spellings of the condition all leave it unchanged.

What was ruled out for 0x119C00, in the real context and in probes:
  condition spellings: accessor, inline bool member, free inline, bool local, early return, else arm, `!= 1-1`, `A && B`;
  address forms: S::st[i] member array, char& accessor, GetPs()[..], ps+i then [0x4B2], switch, ++i in the while;
  index: unsigned, for vs do, count in a local, `int i` declared before everything;
  declaration and helpers: base local in the loop, index-first helper At(int i, char *p), pointer-first helper,
  forced-inline loop helper Loop(int i, V *v) and Loop(V *v, int i), a `car` copy declared after i, dead loads or
  copies before or after the branch.
  The only thing that flips it in the real function is loading ps (this+0xCC4) into a local before the branch
  (`ps_top`), and that hoists the load (27 diff lines).
  Next step: work out the original's condition. A test on a direct field gives the game's order.

Split corrections: none.

Merge items for header owners
1. include/frontend/feheap.h: declare `void Free(int layer, void *mem);  // 0x1C68C0`, and swap the arguments at every
   `g_feTexDict.Free(mem, layer)` call site (about 228 in 49 src files: grep "g_feTexDict.Free(") and in the harness
   stand-in definitions (harness/frontend/online/C_vt_003ABE34.enter.cpp:43 and any other `CFeTexDict::Free`
   stand-in). Then flip the definition in src/cg1/render2d/render2d_006.cpp:199 and the call in
   harness/cg1/render2d/render2d_006.drv.cpp:229 (`Free(layer, mem)`). Arguments are evaluated right to left, so callers
   that compute both arguments may change: take a full progress.py snapshot before and compare per function after (the
   Alloc(parent, layer) swap in match_m24/m26 fixed four callers this way). FreeInline doesn't change: its inlined sites
   already match (0xD3860).
2. include/hud/hudwidget.h:121 says "CFeTexDict::Free 0x001C68C0 (spr=EAX, pool=ECX, ...)". Update the parameter names when
   item 1 lands.

Files changed
  src/vehicle/playercarrumble.cpp       (0x119C00 NONMATCHING note: esc46_sib findings)
  src/cg1/render2d/render2d_006.cpp     (0x1C68C0 NONMATCHING note: cause found, merge item)
  src/physics/corona.cpp                (0x180520 NONMATCHING note: SIB solved, convention left)
  research/esc46_sib/freeorder.cpp      (new probe: parameter order -> SIB, FeFree)
  research/esc46_sib/branchctx.cpp      (new probe: enclosing branch -> SIB, 0x119C00's loop)
  docs/research/ltcg-matching.md        (new section "esc46_sib")
  docs/RULES.md                         (SIB line 308 pointer, new esc46_sib line)
Scratch: build/agent_esc46_sib/ (sib7..sib17 probes, variants files, before/after.json).

Proposed config/symbols.csv rows: none (no new addresses).
