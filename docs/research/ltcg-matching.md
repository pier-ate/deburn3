# Matching MSVC 7.1 LTCG code (`/GL` + `/LTCG`)

Practical notes on byte-matching code that was compiled with whole-program optimisation, learned on
Burnout 3. They should carry over to any XDK title built with VC 7.1 LTCG. Each claim cites a harness
case in `research/phase1/harness/` that demonstrates it.

## What LTCG changes

With `/GL`, `cl` emits intermediate code (CIL) instead of machine code. The linker (`/LTCG`) then runs
the back end over all `/GL` modules at once. This leads to the following, compared with a normal build:

1. **Custom calling conventions.** If every caller of a function is known, its address is never taken,
   and it isn't exported, the compiler can pass arguments in arbitrary registers. That includes
   floats in XMM registers and `this` outside ECX. In Burnout 3:

   | Function | Arguments |
   |---|---|
   | `0x3C8A0` | `this` in EAX |
   | `0x3D690` | `this` in ESI |
   | `0x185C0` | `this` in ECX, int in EAX |
   | `0x18BB0` | `this` in ECX, int in EDX |
   | `0x11610` | `const&` in EDX, return slot in EAX, float in XMM0 |

   Stack arguments may also be callee-popped (`ret 4`) where the declared convention would be cdecl.

   **Not unique to LTCG:** VC 7.1 also passes arguments in registers to `static` (internal-linkage) functions
   whose address isn't taken, even without `/GL`. So register-argument calls alone don't prove LTCG; what
   LTCG adds is doing it for *external* functions and member functions across files.
2. **Inlining across source files.** A function from one `.cpp` file can be inlined into another.
3. **Callee code depends on callers.** For example, a `bool` return is produced as `mov al,1` when
   callers test `al`, but as `mov eax,1` when a caller uses the result as an int (case 01).
4. **Only `/GL` modules take part.** Code from a normal (non-`/GL`) object or library is external to
   LTCG and always gets standard conventions. So hand-written or extracted assembly can't stand in
   for a function that the original called with a custom convention.

Libraries in this state: `d3d8ltcg.lib` and `xgraphicsltcg.lib` ship as CIL and take part in LTCG.
The other XDK libraries are ordinary machine code.

## The harness (`tools/harness.py`)

A case file holds:
- the decompiled function(s);
- type stubs with correct field offsets;
- an exported `HarnessEntry` that calls the targets the way the original call sites do.

The harness compiles the case with `/GL`, links a DLL with `/LTCG /NOENTRY /NODEFAULTLIB`, finds each
target in the map file, and compares instructions. Two kinds of difference are masked:
- branch and call targets outside the function;
- numbers that are image addresses on both sides.

```sh
python tools/harness.py research/phase1/harness/case01_raceobj.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show
```

The harness accepts **several source files** (`harness.py a.cpp b.cpp …`). Each compiles to its own
object and they're linked together with `/LTCG`, which is how cross-file conventions and inlining are
tested. `research/phase1/harness/multi01/` puts case 01's methods and their callers in different files
with a shared header; **4/4 still match**, so the custom conventions behave the same across files.

Declare targets as `// TARGET 0x<va> <map-symbol-substring>`. Several variants can point at the same VA,
which makes it easy to compare source shapes side by side.

## Rules of thumb so far

- **Write callers like the real call sites.** Look at how the original callers use the result (`test al,al`,
  `cmp eax,[x]`, and so on) and do the same in `HarnessEntry`. That changes return-value codegen (case 01).
- **Use `/Ob1`.** With `/Ob2` (implied by `/O2`), small methods get inlined into the harness caller and
  disappear (case 01). The game's non-inlined small methods point to `/Ob1`.
- **Register choice follows the shape of the source, not the call chain.** For `0x185C0` the caller's
  convention, free vs member function, parameter order and every flag had no effect (cases 04 and 05).
  Rewriting the body did: `reinterpret_cast<const CQuad*>(&slots[slot])` plus a per-iteration
  temporary gives EAX/ECX like the original (case 07, `SumR`).
- **Taking a parameter's address keeps it on the stack.** `_mm_load1_ps(&s)` on a float parameter blocks
  the XMM0 convention. The original copied it first: `float t = s; _mm_load1_ps(&t);` (case 08).
- **Block order follows how conditions are written.** `if (a && b) return true; return false;` matches;
  `return a && b;` gives a different shape (cases 01 and 02). Early returns
  (`if (bad) return 0; ...; return value;`) reproduced `0x18BB0`'s layout (case 07, `TryA` and `TryC`).

## Header inline functions (from `pilot-core.md`)

- **Placement of out-of-line copies.** When some call site doesn't inline an `inline`/in-class function,
  the linker keeps one out-of-line copy (COMDAT). It goes in the **first module in link order that uses
  it**, at the header's position, before that module's own functions. So **the order of definitions in a
  header becomes address order**. Keep header order when adding functions. Lone small functions at the start
  of a split file are usually such copies (for example the maths block at `0x114E0`–`0x11FB0`).
- **Forcing those copies in a harness:** `#pragma inline_depth(0)` before `HarnessEntry` (restore with
  `#pragma inline_depth()`).
- **Inline asm forces memory.** Asm that names `this` or a parameter forces it into memory, which changes the
  convention (CMatrix::operator* keeps `__thiscall`; CVec4::operator- gets `this` on the stack).
- **Float `+` is reassociated** by VC 7.1, so operand order in sums often has no effect on the code.

- **Not every out-of-line maths helper is a header inline (esc1).** `CQuatPos::ToMatrix` (0x13E50) is
  called at all 17 game call sites and never inlined; as a header inline LTCG inlined it into small
  callers (0x162A30 Place, 0x1C8A60). It is now a plain function defined in `src/app/app_001.cpp`;
  harnesses whose targets call it link `src/app/app_001.cpp` through `harness/<tu>.app001.cpp`. Test for
  a helper: if no game function holds an inlined copy (search a literal it uses, e.g. SQRT2 0x3A34B8 for
  `CQuat::ToMatrix`), it was not `inline`. `CQuat::ToMatrix` (0x13D10) passes that test too, but making it
  plain moves 0x13E50's `this` from EAX to EDX in the app_001 harness (our 0x13D10 is NONMATCHING and
  clobbers less, R6), so it stays inline until 0x13D10 matches.
- **`CMatrix m; m = f();` vs `CMatrix m = f();`** (esc1, 0x162A30): the assignment reads the rows
  through the pointer the call returns in EAX (`movaps xmm0,[eax+0x20]`); copy-initialisation builds the
  result in `m` and reads the local.

## Cross-file inlining needs `inline`

Under `/GL` + `/Ob1`, LTCG inlines a function into callers in *other* files only if it was declared `inline`, even when
the definition sits in a `.cpp` (`research/phase4/xtu_inline/`: `inline int CPad::Marked()` defined in callee.cpp was
inlined into caller.cpp's `HarnessEntry`; the identical plain `Plain()` stayed a `call`). So functions the game inlines
across files (for example `CPad::Button16`, FindTrackIndex, GetTrackRegion per wave2-misc.md) were declared `inline`
in the original.

## Folded vtables (whole-program ICF)

The original stores the same vtable address for two different classes in some constructors (for example
`0x3ABFFC` and `0x3AC084` in `CScreenMgr::CScreenMgr` 0x63B80). This is **`/OPT:ICF` folding identical
read-only COMDAT data**: two vtables whose virtual functions all became identical were merged. The XDK's
release configuration enables `/OPT:ICF` (`EnableCOMDATFolding=2`), and **the Phase 5 final link must use it
too**. A harness context can't reproduce the fold, because whether two vtables fold depends on the whole
program, and with `/OPT:ICF` in the harness, stand-in dummies over-fold instead. So the harness links without
it, and the address-mapping check treats "one original vtable → several new vtables" as a note, not a failure.

## Convention selection

The full rules and recipes are in [`ltcg-conventions.md`](ltcg-conventions.md). Summary: the convention is the output of
the callee's own register allocation (bottom-up); callers don't influence it.

## Pinning a callee's convention

**Taking a function's address makes LTCG keep its declared convention** (`research/phase4/pin_convention.cpp`).
An identical member function called directly got `this` in EAX and its argument in ECX; the address-taken copy
kept `thiscall` (ECX plus a stack argument, `ret 4`). The game itself relies on this: virtual methods and
callbacks always use standard conventions. Harness stand-ins use it through `harness/common/pin.h`.

## Rules found by the permuter (`permuter.md`)

- **A ternary call argument and a call repeated per branch are different code.** In `f(this, i, flag ? k : c)`,
  the branch is evaluated before any push. `if (flag) f(this, i, k); else f(this, i, c);` lets the compiler
  push the shared arguments before the test. The second form fixed 0x1A5880, CTrafficNode::UpdateLinks. It's
  the same rule as r3_cg1's "repeat the whole Send call per branch".
- **A pointer copy can change store scheduling.** 0x1A4420 matched only with a chained row-0 store
  (`dst->row[0].v = t.v = …`) together with a copied row pointer (`CVec4 *a = dst->row; CVec4 *b = a;
  b[1].v = t.v;`). Each one alone still differs by 3 lines. This is unexplained, and the source shape is
  probably not the original's.

## More rules (from `flags-investigation.md`, 15 more functions matched)

- **x87 code doesn't mean `/Op`.** The game's float `abs`, `floor`, `atan` and so on are **inline-asm
  helpers** (`fabs`, `fpatan`, `frndint` in `__asm` blocks), and VC 7.1 inlines functions containing
  `__asm`. 277 of the 280 `fabs` instructions follow that pattern.
- **Float→unsigned goes through x87 and `_ftol2`** (`0x244DF0`); float→signed uses `cvttss2si`.
- **Constant multiplies are folded** unless written as separate statements.
- **VC 7.1 has no NRVO.** An EBP frame without `and esp` means an 8-byte-aligned local.
- **The register LTCG picks for `this` depends on what its callees clobber**, so stand-in callees in a
  harness case must use registers like the real ones.
- **The order of loads reveals the order of source statements.** The jump-table range shows which
  `case` labels were written out explicitly.
- **Known failures:** `0x2AEA0` (memcpy source/destination loads swapped) and `0x4E300` (the harness
  passes the `bool` in EBX, the original on the stack).

## Rules from consolidation 3 (`consolidation-3.md`)

- **A callee's parameter declaration order shows in its callers even when the registers don't
  change.** `CValueRegistry::RegisterFloat` (0x1AEE20) takes flags=EAX, group=ECX, name=EDX in any
  order; declared `(name, group, var, cfg, min, max, count, flags)`, the callers set up flags before
  name as the game does. That made rumbletuning 0x1F7C0 and aituning 0x16AFD0 match (37 and 69 call
  sites).
- **Open-coded header inlines don't match their inlined form.** locks.cpp 0x18B30 compared
  `m_current->m_id` with the constant in memory; written as the header inline
  `CurrentStateId(&g_saveFlow) == id` it loads the id into ECX/EAX like the game and matches.
- **An `__int64` member in a class that introduces a vptr pads the vptr to 8 bytes** and moves every
  field by 4. Reach such fields through an accessor instead (`CLink::VehicleId()`, +0x70).
- **Polymorphic members break harnesses that define the owner as a global.** A member of a class
  with virtuals gives the owner (e.g. `CB3Game`, defined as `g_game` in dozens of drivers) a
  constructor and a vtable reference. Keep data views (`CSeriesView`, `CPadDevice`) for such members.
- **One inline can't serve both an inlined and an out-of-line shape.** core/vec4.h's `Lerp` with
  pointer locals matches the HUD's inlined uses; the out-of-line copy 0x340E0 needs the parameters
  named in the asm, which costs three HUD matches (hud_007 0x51910/0x51970, hud_014 0x59BD0).

## CRandom step: statement boundaries survive reassociation (esc2)

The game's additive generator (`CRandom {int a, b;}`, include/core/random.h) is inlined at 45 sites
on global generators (scan of .text for `movsx r,[g+2]; mov r2,[g]; shl r2,16`: 0x4501E, 0x5EE73,
0x8D655, 0x1401F0, 0x1553D0, 0x1A5DC0, 0x1A5F90, 0x1A6591, 0x1C9ADF, ...; generators at 0x460768,
0x4D1FD8, 0x64ACE8, 0x478A38, 0x4A1BE0, 0x40F790, 0x40FBB8, 0x47A078, 0x649B28). Every site loads
the high half first and adds `b` last: `movsx ecx,[a+2]; mov eax,[a]; shl eax,16; add eax,ecx;
mov ecx,[b]; add eax,ecx; add ecx,eax`.

- `a = (a << 16) + (a >> 16) + b;` in one expression is reassociated by VC7.1 into
  `hi + ((a<<16) + b)`: b is loaded first and one more register is spent. Every operand order,
  `(short)` cast, unsigned/int mix, union/short-member read, `* 65536` and temp-local variant gives
  the same code (cl /FAs experiments, build/agent_esc2/x/t1-t3.cpp).
- `a = (a << 16) + (a >> 16); a += b; b += a;` (the `+ b` as **its own statement on the stored
  member**) gives the game's sequence. A local temp (`int v = ...; v += b;`) is not enough; the
  intermediate has to be assigned to the member and then `+=`'d.
- On a register-homed `this` both forms compile identically (out-of-line CRandomGen::Next 0x15510,
  CRandom::Float 0x48760 still match), which is why the out-of-line copy didn't reveal it.
- Canonical form: `CRandom::Int()` in core/random.h. `CRandom::Float()` is `(float)Int() * kRandScale`.
  Matched by switching to it: 0x1A5F90, 0x1A5DC0, 0x1A6590 (trafficmodels), 0x1553D0, 0x1556C0,
  0x153AA0, 0x153950 (audio_020), 0x1A9040 (traffic_004), 0x142020 (audio_009), and 0x8D630
  (screens_031, plus `return id` inside the loop instead of `break`).
- General rule: when VC7.1 reassociates a sum of three loads, splitting the last addition into a
  separate `x += y` statement on the stored lvalue fixes the order.

## XMM parameter registers and side findings (esc3)

- The XMM register of a float parameter is the callee's own allocation; callers know each callee's
  exact XMM clobbers. Rule, evidence and the `XmmBusy<n>()` stand-in recipe: ltcg-conventions.md R8.
- `if (n < 3) return 0;` written three times (0x1B0C00 ClipTriangleToBox): the last one folds into
  `setl/dec/and` and the first `return 0` block is laid out right after the first test. With the last
  test written as `return n < 3 ? 0 : n;` the return block moves to the end.
- A `CgsID` (`unsigned __int64`) read straight into a call argument (`GetRegion(*(const CgsID *)&f0c)`)
  loads the high word first; through a named local the low word loads first (0x189940).
- Argument set-up order shows the declaration order even when every register is right: 0x15A710
  `Solve(basis, out, dir, f, g)` (`push g; lea dir; push out`), 0x189C40 `BlendEnvSun(from=ECX,
  to=EAX, ...)` (callers set EAX first). Assignment order of two locals in one branch also shows
  (0x1899D0 `from = 2; to = 1;`).

## Argument order, returned pointers and aggregate aliasing (esc4)

- Call sites set up arguments right to left in **declaration** order, register arguments included,
  and evaluate `this` last (ltcg-conventions.md R9). Fixed in shared headers: `Utf8ToUnicode(src,
  dst, size)` / `Utf8ToUnicodeChecked(src, dst, size)` (cg1/unicode.h), `FormatStrUnit(str, dst,
  fmt, unit)` (score/scoremessage.h), `CMeshRenderer::RenderList(list)` (world/staticworld.h; was
  `CMeshGroupList::Render(r)`). +7 matches: 0x589E0, 0x58A40, 0xD2A90, 0xD2B90, 0x17A720, 0x2C080,
  0x1AE200.
- `WStrCpy` returns the end of the copy (`UTF16 *`, cg1/wstring.h): that is why dst is in EAX
  (R10). 0x1B2DF0 matches.
- **Stores into an array member of the same global aggregate force reloads of its other members.**
  0x25850 reloads `g_raceState.numRemote` (0x73A1C4) after every `[ecx] = 2` store in its loop. The
  stores go to the AI drivers at 0x73F190 + i*0x2470 + 0x23F8, which are **inside** the race state
  (0x73A184 + 0x500C, after `racerPool[2]`; the entity manager reaches them as 0x60EA00 + 0x130790
  counted by +0x12B7C4 = numRemote). Declared as a separate global (`g_feShowCars`) the compiler knows
  the two can't alias and hoists the load; the worker needed `volatile`. With
  `CRaceState::aiDrivers[5]` (game/racers.h, racerPool shrunk from a guessed [8] to [2]) the plain
  loop `for (i < g_raceState.numRemote) g_raceState.aiDrivers[i].m_23F8 = 2;` matches. When a loop
  bound is reloaded after stores, look for the stored-to object being part of the bound's aggregate
  before reaching for `volatile`.
- A vtable slot that copies 16 bytes to `[esp+4]` and returns `ret 4` returns a `CVec4` by value
  (0x18DFD0 `CB3AICar::Slot5`, like 0x18CA70): `return *(const CVec4 *)(this + 0x40);` matches.

## Shared return tail: one `return -1` for several paths (esc6)

- When unrelated paths branch into the **same** constant-return block (here a loop guard `n <= 0`
  jumping into the plain case's `or eax,-1`), the source had **one** `return -1;` at the end of the
  function that those paths fall through to, not one `return -1` (or ternary arm) per path.
- Evidence: the seven list steppers NextList0..6 (0x62830 0x62880 0x628D0 0x62920 0x62970 0x629C0
  0x62A10, src/frontend/loadscreen.cpp). Original: `lea eax,[edi+1]; cmp eax,K; jl RET; or eax,-1;
  RET: ret`, and the loop guard `jle` hits that `or eax,-1`. With `return cur+1 < K ? cur+1 : -1;`
  (or `if (..) return cur+1; return -1;`) plus a separate final `return -1;`, VC7.1 lays the epilogue
  `ret` after the loop's `or eax,-1` at the end, so the plain `jl` targets the last `ret` (2-line diff;
  permuter 270 variants and 6 hand variants for loops/ternary/early-return order could not fix it).
  Matching shape:

      if (plain) { if (cur + 1 < K) return cur + 1; }
      else { if (cur == -1) return list[0];
             for (int i = 0; i < n; i++) if (list[i] == cur) return list[i + 1]; }
      return -1;

  A `goto none; ... none: return -1;` also matches. A shared result variable (`r = -1; ... return r;`)
  or `if (!plain) {...} else if (...)` order does not (26-29 lines: different registers/blocks).
- Reading it: the `jcc` of a "return X" path targets the `ret` that follows the block of the
  **source-level shared return**. If the `jcc` lands on a different `ret` than ours, count how many
  distinct `return <const>` statements the original's branch targets imply and merge ours to match.

## Address-taken functions and stack alignment (esc7, R7c)

Taking a function's address **in code** counts like a call edge for stack alignment. If the function that takes
the address is in aligned mode (aligned entry, see R7b in `ltcg-conventions.md`), the address-taken function gets
an aligned entry for its *own* stack-argument size. It stays cdecl (address-taken, so its arguments stay on the
stack), and it pads its calls to alignment-needing callees with a dead `push ecx` ... `pop ecx`. An address taken
only in **data** (a vtable, or a static initialiser like `void (*g_keep[])() = {...}`), or in a function that is
not in aligned mode, gives no aligned entry.

Evidence in the original (`tools/alignscan.py --all`, game range, functions without direct callers, sorted by where
their address appears):
- Referenced from code (`mov [g],imm`, `push imm`, `mov reg,imm`): 13 `push ecx` pads and 9 EBP frames without `and`
  (both need an aligned entry), and **no** `and esp,-8`.
- Referenced only from data (vtables): 81 `and esp,-8` realigns (31 with a pad), and no pad-only or `ebp8` frames.

Toys (build/agent_esc7/toy/t1-t20): `CbB` called directly from a provider pads, but with an address taken anywhere
(data, code in HarnessEntry, a non-/GL file) the callback gets no pad: **t20**, where `Take0/1/2` are aligned helpers
that store `&cb` to a global, gives `push ecx` in the two-argument callbacks. The argument size decides the parity:
a `(bool)` callback taken in the same place has no pad because 4 argument bytes already align its calls.

**The lever:** the buddy client calls its prompt callbacks as `cb(ok, user)` (BuddyF0Callback 0x1BDFD0 pushes two
dwords). The game's callbacks are declared with the unused `void *user`. With it, and with the address taken by
`ALIGN_TAKE(...)` (harness/common/align.h: a NEED helper called from a provider), the pad matches in all 13
callbacks of the group (0x94DF0-0x95E60, 0xADF10, 0xAC920, 0xA9420, 0xA94C0, 0xB01F0). Their remaining
differences were FeSetPrompt register choices, which they all share (solved in esc8: one call per branch, below). Static `g_pin = &Cb;` initialisers in drivers
make a callback data-only, so remove them.

Side findings:
- A stand-in made W with a live CVec2 frame (`ONL_ALIGNED_FRAME()`) can change the callee's `this` register (ECX
  where the game has EAX). `ALIGN_NEED()`, a deleted double, makes it W without a frame: COnlineScreen3AC0F0::BuildMenu,
  0xABB20/0xAC720 matched.
- In a data-referenced function with two W callees, `CONV_ALIGN_NEED()` gives `and esp,-8` (t6 `Cb1`). That
  contradicts conv.h's "a deleted double never realigns" for that context. It did **not** carry over to the virtual
  0x8CDB0 (still frameless; open).

## Tail-merged inline copies: one call per branch (esc8)

- When both arms of an if/else end in the **same inlined call** (here FeSetPrompt, the inline form of
  C_vt_003AB5A0::SetPrompt) and the game shows one shared tail after the arms, the source usually made the call
  **in each arm**, and the compiler tail-merged the two inlined copies. Writing one call after the if/else (with the
  differing argument in a variable or a ternary) gives a different register allocation and schedule in the tail.
- Signature of the merged form (VC7.1 /LTCG): the else-arm's loads take another register (`mov edx,[g_textBank]` vs
  `mov ecx,...`), the tail zeroes the second button (ECX) before the first (EDX), and `mov ecx,this` comes **before**
  `xor al,al; push 2` (the inline call's register args are scheduled ahead of the last push). When the common
  prefix is a single call before the branch (OnlineSetLeavePrompt 0xB01F0: one Func_CCC90, then `if (v)
  FeSetPrompt(A) else FeSetPrompt(B)`), the merge also hoists the first button load and `xor ecx,ecx` above the branch.
- Evidence (harness): 0xADF10, 0xAC920 (C_vt_003AC0F0 5/7 -> 7/7), 0x94E90 0x94F10 0x95010 0x95090 0x95110
  0x95E60 0x94DF0 (C_vt_003ABF94 1/14 -> 8/14), 0xA9420 0xA94C0 (online_004 8/14 -> 10/14), 0xB01F0 (C_vt_003ABE14
  4/5 -> 5/5). Declaration order inside FeSetPrompt, a widget parameter, and the SetPromptTexts declaration
  are not the cause (onlinefe.h is unchanged).
- Stand-in side finding: SetPromptTexts (0xCBE40) has an `and esp,-16` frame, i.e. a 16-class (CVec4/__m128) local,
  which is **not** W for the 8-byte stack-alignment rules (R7b). A CVec2 stand-in made it W, and with the extra W
  callee D4700 the callbacks 0xA9420/0xA94C0 changed from a `push ecx` pad to `and esp,-8`. A CVec4 local
  (the SetPromptTexts stand-in in harness/frontend/online/online_standins.h, now the default; the 13 online drivers
  give the same per-function results either way except these two) restores the pad. Give stand-ins of `and esp,-16`
  callees a 16-aligned local, not a CVec2.

## Inlining budget: why the game calls some `inline` functions out of line (esc9; mechanism superseded by esc27 "Inliner thresholds scale with whole-program size")

- **Mechanism.** VC7.1's LTCG inliner has a *global* budget. Call sites of `inline` functions are ranked
  (sites inside loops first, then by callee size) and expanded until the budget runs out. The game is a
  whole program with a lot of inlining, so it runs out: a mid-size header inline is expanded at
  high-priority sites and called out of line (its COMDAT copy, e.g. 0x13CA0 TransformPoint, 0x11640
  Normalise, 0x13D10 CQuat::ToMatrix, 0x11900 CMatrix::Rotation) at the rest. A per-TU harness is a tiny
  program and never runs out, so it expands every site. This is the "(b) the game calls out of line what
  the harness expands" cluster, and also why one function can inline a helper in its loop and call it
  outside (0x2C140: four TransformPoint calls for the racer box, four inlined copies in the traffic loop;
  widgets FeFree inlined in loops only).
- **Evidence.** c2.dll has the switches `-inlT#`, `-inlS#`, `-inlcrmax#`, `-inlld#`, `-inlnold#`... (strings
  next to "Inlining %s (%d instrs) into"); the linker passes them with `/d2:-inlT<n>`. On 0x2C140's harness:
  T <= 44 expands no TransformPoint, T 47-65 expands only the four loop sites (the game's split), T 68 five,
  T >= 71 all eight (the default). The same split appears with the *default* T when another file adds 1500
  functions each holding a loop call site (budget consumed elsewhere), and not with 300: the budget is
  program-wide, not per caller. Pinning the callee's address or adding non-loop callers does not change it.
- **Recipe (harness form, src stays natural).** Put `// HARNESS-LINK: /d2:-inlT<n>` in the driver
  (tools/harness.py reads it from any case file; `$HARNESS_LINKFLAGS` for experiments). Pick n with
  `python tools/inlsweep.py 0x<va>`: the highest value that turns the game's out-of-line calls into calls
  and loses no match in the TU (lower values also out-line helpers other functions need expanded:
  C_vt_003ABF34 drops 20/30 -> 17/30 at T <= 60). Values used: 0xF3000 fe3d (60, now MATCH), 0x35A80
  render_007 (60), 0x14C880 audio_015 (70), 0x135DC0 vehicleaudioai (60), 0x2C140 track_001 (55). The
  final link needs no flag: the whole program reproduces the budget by itself (if the source is right).
- **Cross-TU expansion (kind a).** /Ob1 only expands functions declared `inline`, so a helper the game
  expands in one TU and calls from others (FindTrackIndex 0x158640 / GetTrackRegion 0x1586A0 expanded in
  0x158920's loop, called from camera_002, profile, audio_020) was a header inline cut by the budget at
  the other sites. Harness form: an `inline` copy in a harness file plus an address pin
  (harness/camera/camera_004.tables.cpp, as C_vt_003AB568.drv.cpp already did); 0x158920 now matches.
  Merge item: the camera_001 range 0x1585A0-0x1586F0 looks like a run of COMDAT copies of track-table
  header inlines, not a TU.
- **Side findings.** A struct-returning function with `ret 4` and a float pushed = `__stdcall` (0xF3000
  GlobeDirection: slot=EDI, lon=XMM0, lat stacked). `CMatrix m; m = f();` / `CVec4 r; r = f(); return r;`
  read the result back through the returned pointer as the game does (0xF3000, 0x14C880).

## Whole-program link (ltcgfull) versus harness (esc12)

The full analysis is in `ltcgfull-gap.md`.
- **Export stands in for address-taking.** An externally visible (`/EXPORT`ed) function keeps the standard
  convention out of line, like a vtable slot or callback. A virtual function whose vtable isn't emitted (no
  constructor decompiled), or a callback whose table isn't, otherwise gets a custom register convention because
  it has no callers. Evidence: `0x168A40` OnMessage@C_vt_003A9C3C, where the first argument moves from `[esp+4]`
  to ECX. ltcgfull now exports 564 such functions (+216 matches).
- **Data escape changes code.** `0x27D50` C_vt_003A9280::V01 schedules two global stores differently unless the
  globals are defined with their real types *and* their addresses escape. Undefined, defined but not escaping, or
  `/alternatename` storage: all three still differ. An undefined external behaves as non-escaping.
- **One function, one name across TUs.** A call to a decompiled function under another class view or signature
  stays unresolved in the whole-program link (47 cases, e.g. `CPadDevice::Reset` versus `CXInputPad::Init`
  `0x1B5000`). A harness stand-in with the caller's name hides this.

## One function, two names: forwarders (esc13)

esc12 found 47 decompiled functions that other TUs called under another mangled name (another class
view, another argument type, `__stdcall` versus `__cdecl`). In the whole-program link such a call stays
unresolved and LTCG emits a standard call. esc13 retargeted the callers; ltcgfull went from 1234/2240
to 1252/2244 with no harness match lost.

- **Forwarder recipe.** Keep the caller's view class (its layout is what the caller's code was matched
  against), and turn the method into an inline that casts `this` to the defining class:
  `void Reset() { ((CXInputPad *)this)->Init(); }` (input.h, 0x1B5000), `CHudView::AllocSprite` ->
  `CFeTexDict::Alloc` (hudwidget.h, 0x1C6850), `CSound3D::IsPlaying` -> `CVoice::IsPlaying` (0x1CCDD0),
  `CWorldObject::Relocate` -> `CPackedTexture::Fixup` (0x1C8E20). A virtual must be called qualified
  (`C_vt_003AAE28::Init(...)`, savegame.h) or it becomes a vtable call. Every forwarder tried left the
  caller's harness result unchanged (no case lost, about 40 TUs).
- **Member-less views: typedef.** `typedef CAudioStreamPool CSoundStreams;` (soundmgr.h, 0x1CE1F0) makes
  existing stand-ins (`void CSoundStreams::StopAll()`) define the real name with no other change.
- **Stand-ins follow the name.** A stand-in that defined the caller's old name must define the real one,
  or the harness links a different symbol. When the TU already had a stand-in under the real name
  (gamemodes_013's `CNetSession::ResetSlots`), merge the two bodies: the shape that made the caller match
  (EDI loop) has to survive, or the caller is lost (0x2BC40 went from MATCH to differs until it did).
- **Cast once.** `LoadGame` (0x18910) calls `CGameOptions::ApplySound` (this=EDI) and then
  `CSoundMgr::ApplyOptions(&g_options)`. The game reuses EDI (`mov ebx, edi`). Writing
  `((CGameOptions *)&g_options)->ApplySound(); g_soundMgr.ApplyOptions((const CGameOptions *)&g_options);`
  rematerialises the constant. One typed local (`CGameOptions *options = (CGameOptions *)&g_options;`)
  matches again.
- **Overloads in annotations.** `harness.find_targets` matches the `// FUNCTION:` name as a substring of
  the map. `?IsNearZero@@` matched both `IsNearZero(float)` (0x19FB0) and `IsNearZero(const CVec4 &)`
  (0x3B060), so ltcgfull scored the wrong one. Give overloads their full mangled names.
- **Check the link log, not call order.** esc12's namemis.json pairs calls by position, which is wrong
  in NONMATCHING callers. 0xFE6F0, 0x1B8960 (from 0x2A440), 0x146E0 (C_vt_003AC1DC/1F4) and 0x1B4F00 (its
  own TU) were false positives: their names resolve. 0x1B35F0 is an ICF fold (DvdFTell and the lobby's
  getter are two functions with identical code), not a name mismatch.
- **Include clashes block forwarders.** `CHudView::Render` -> `CSpriteView::Render` (0x1C67D0) needs
  render/eatrax.h, whose `CFont` clashes with hudwidget.h's. Merge the fonts first.

## Constant registers: when 0 / 1 goes into a register (esc17)

VC7.1 turns a repeated small constant into a register (`xor r,r` / `mov r,1`) instead of immediate
operands by **counting the uses of that value in the whole function**, then splitting the register's
live range. Experiments: research/phase4/constreg/c01-c10 (`python research/phase4/conventions/run.py
research/phase4/constreg/c06_count.cpp -s "?Z" --dis`).

- **What counts as a use**: every store of the value (dword, byte, word), every `push`, every compare
  of a *register* against it (`if (f() != 1)` with the result in EAX: c09 W1). The value's C type does
  not matter: int, unsigned, enum, pointer null and `false`/`true` stores are one constant (c08). A
  `switch` case label is **not** a use (it lowers to `dec eax`/`sub eax,N`). A compare of memory
  against 0 (`cmp [esi],0`) did not tip any count we tried (c07 C5).
- **Thresholds** (c06, c07, c10): the value must survive a call (callee-saved register, EBX for byte
  uses) -> about **5 uses**; 2-4 stay immediates. Within one call-free stretch (scratch register) ->
  **3 dword uses**, or **2 byte uses** (`xor cl,cl` / `mov cl,1`); 2 dword uses stay immediates.
  Word (`short`) stores are not merged with dword ones.
- **Uses in inlined copies are counted before identical blocks are merged.** Five switch cases that
  each expand the same inline (each with `m_state = 0`) count 5 zero stores even though the final code
  has one merged block: 0x153F80 (audio_020) gets `xor ebp,ebp` from this; writing the cases as shared
  labels gives the game's immediates (68 -> 27 lines) but a range check instead of the game's table.
  match_m16 narrowed it with CMusicPlayer::SetMode(1) inlined in CB3FrontEnd::StopMovie 0x152E0 (one more `1`
  after the switch, `push 1` for RwStreamSetState): with 5 StopTrack bodies the build puts 1 in EDI for the
  whole function (score 53); `case 1:` + `case 2: case 3: case 4: case 5:` (2 bodies) gives the game's
  `mov ecx,1` (score 32) but a range check; 3 bodies already give the table and EDI again. So the table needs
  3+ distinct bodies, and with this body each one counts its `cmp [m_state],1` and `restarted = true`: the
  original's StopTrack must count fewer uses per copy (unsolved; same in Stop 0x14D80 with `mov esi,1`).
- **Solved (match_m18): an inlined function is the general out-of-line body with constant arguments.**
  The inlined SetMode copies are the out-of-line 0x154110 (SetModeOol) body with `mode` constant-folded:
  the mode-5/6 pause/fade logic, two stop bools, a distinct `case 4:` arm (`if (mode == 5 && m_state != 13)
  stopA = stopB = false;`, table 0x15425C entry 3 = 0x154193) falling through into ONE stop body shared by
  `case 1: case 2: case 3: case 5:`, and `if (m_state != 1 || mode == 4)`. With mode 0/1/3 the case-4 arm
  folds to nothing *after* switch lowering, so the table stays 5 entries to one block, while the stop
  code exists once and its constants are counted once -> immediates. This one header change
  (include/audio/musicplayer.h) matched 0x152E0, 0x67880 and 0x848A0 with no source edit, and 0x14D80 /
  0x153F80 with one small local fix each. Recipe: when every inlined copy of a helper hoists a constant the
  game keeps as an immediate, find the helper's out-of-line copy (a call with a run-time argument) and
  inline *that* body; a "per-case copies" or "shared labels" guess is the folded form, not the source.
- **Open (mvploop81): 0x165FA0 counts one 6 more than the game.** The game keeps `m_2C = 6` (x2), `push 6`
  (Func_167CE0) and the inlined CFlowTimer::Start's `i174 = 6` as immediates; ours puts 6 in ESI for the first
  three. Diagnostic (race_001 harness, build/agent_mvploop81/h0-h4): passing i174 from a volatile removes the
  ESI hoist (178 -> 139 lines), so the inlined Start's constant argument is what tips the count. Not a fix:
  the real Start body as an `inline` definition in race_001 (h2), the same definition in a separate /GL module
  inlined across modules by LTCG (h4), and the m_2C stores through a __forceinline helper (h1) all leave
  178 lines and the hoist. The 1 in EBX (m_30, [+0xD8], route `ahead`, timer mode, m_32) is unchanged by all
  of them. Whatever stops the game counting i174 is still unknown.
- **Fade floats are .data variables, not literals**: SetMode loads 0x3EC930 / 0x3EC934 (g_sfxScaleC/D,
  written by CMusicPlayer::Init 0x153B00). A literal matches in the harness (addresses masked) but would
  land in .rdata in the final link. **Don't escape such a global in the harness**: the game never takes
  its address, so LTCG knows no pointer store aliases it and hoists the load above the caller's
  `[ecx+0x20]` stores (0x69B90) or the m_paused store (0x153F80). With `void *volatile esc[] =
  {&g_sfxScaleC}` the load stayed below those stores and 0x69B90 / 0x6C280 / 0x848A0 / 0x67880 differed.
  Rule: an escape array is right for a global whose address the game takes, wrong otherwise.
  Still open in 0x153F80 (this=EDI): the game re-reads m_mode after the g_musicFlag_40FBAE store;
  written as a volatile flag store (escaping the flag instead did not reproduce it).
- **Placement / live range**: the register is loaded at the start of each region that needs it:
  with no use in the entry block, each switch arm with 2+ uses gets its own `mov ebx,1`, single-use arms
  keep immediates (c09 W0, W4). One use in the entry block (a compare) pins it at entry for the
  whole function: 0x19CD10 CWorldStream::Update had `if (Poll() != 1) return;` -> `mov ebx,1; cmp
  eax,ebx` + EBX stores in every arm; the game's `dec eax; jne` + immediates is a
  `switch (Poll()) { case FILESTATE_OPEN: break; default: return; }` (MATCH, with two layout fixes).
- **Which register**: scratch candidates are taken in the order EAX, EDX, ECX among the free ones;
  callee-saved in the order ESI/EDI/EBX/EBP left over by the params (byte uses need EBX). A **return
  value pulls its constant into EAX**: LTCG keeps a return value even when no caller uses it, so
  "0 in EDX, 1 in EAX" in a void-looking Init is `return true;`/`return 1;`. 0x1B5A80 CRaceClock::Init
  is `bool Init() { ...; return true; }` (MATCH; callers at 0x1AA156 ignore EAX). Signature: the
  constant sits in EAX at the `ret` with no use there.
- **A zero register that is a variable**: `xor ebp,ebp` used only by `mov eax,ebp` on one exit (0x1B33A0
  CFileDevice::OpenFile) or `mov eax,ebx` on a second epilogue (0x1B6310 RecvFrom) is a local holding
  0 that the optimiser could not propagate (a result variable assigned on another path), not a
  constant CSE. Loop/`break` and `result` rewrites we tried were all propagated (unsolved).
- Not a constant-register problem: 0x136C50 keeps the voice in EDX across the CSoundParams ctor call
  in the game and in ESI here, which pushes the zero from ESI to EDI; `/d2:-inlT` and inline_depth
  variants give the same allocation.

## Inline asm: when and how (esc18)

Criterion's source used inline asm for its maths helpers, and most of the game's x87, MMX, `cmov` and
"SSE through a pointer" code is that asm expanded at call sites. The rule (RULES.md) is unchanged: asm in
`src/` only where the original was hand-written. What esc18 measured is that, for these helpers, the
compiler forms do **not** reproduce the bytes, so the asm is the original source and not a forced match.

What VC 7.1 emits from C and intrinsic forms (`/O2 /Ob1 /G6 /arch:SSE /Oi`,
`research/esc18/intrinsic_forms.cpp`, compiled with `/FAs`):

| C / intrinsic form | VC 7.1 output | Game (hand asm) |
|---|---|---|
| `fabsf(x)`, `(float)fabs(x)` (XDK math.h float overloads) | `fld [x]; fabs`, then the value **stays on x87**: `fcomip` compare, no `movss` reload | `movss [s],xmm0; fld [s]; fabs; fstp [s]; movss xmm1,[s]` / `comiss` from the slot (0x16FB91, 0x120635) |
| `sinf`/`cosf`/`atan2f`/`sqrtf` | `fsin`/`fcos`/`fpatan`/`fsqrt` inline, results kept on x87 and fused into x87 chains | each helper a separate `fld/op/fstp` through its own slot (0x159CAC) |
| `_mm_min_ss(_mm_set_ss(a), _mm_set_ss(b))` | `minss xmm1,xmm0` in registers (plus an EBP frame) | `movss [a],xmm0; movss xmm0,[a]; minss xmm0,[b]; movss [r],xmm0; movss xmm0,[r]` (0x175909) |
| `a < b ? a : b` (int / unsigned) | `cmp; jl/jb` branch. **VC 7.1 never emits `cmov`** | `cmova ebx,[m]` with a dead `sub` (0x1C821B), `cmovne` (0xCD7B9, 0x1B23F0) |
| `abs(x)` | `cdq; xor; sub` in registers | AbsInt: the same three ops but through stack slots (0x19D100) |
| `x < 0 ? -x : x` | `test; jge; neg` | - |
| int min/max | branch | MMX `movd/pcmpgtd/pand/pandn/por/emms` (0x1BF64): **VC 7.1 never emits MMX** |
| `_mm_and_ps(_mm_load1_ps(&mask), *a)` | both operands loaded to registers, `andps xmm0,xmm1` | `mov esi,[ebp+8]; andps xmm0,[esi]` (0xFF0A2) |
| `(int)f` | `cvttss2si eax,[f]` (memory operand when f is a parameter) | FloatToInt (ftoi.h): `eax` always, slot reload |

In-context test: `research/esc18/maths_intrinsics.h` is core/maths.h with Abs/Sin/Cos/ATan2/Sqrt/AbsInt/MinF
as intrinsics. Included ahead of the real header it drops app/boottask from 16/16 to 2/16,
render/C_vt_003AB368 to 2/11, net/net_018 0xFEFD0 and awarddebug 0x7B6C0 to 0/1.

Fingerprints of hand-written asm (any one is enough; all are seen in the game):
- MMX instructions or `emms`; `cmovcc`; `mov reg,0` / `cmp reg,0` where the compiler emits `xor`/`test`;
- an operand stored and reloaded at once (`mov [esp+c],ecx; mov esi,[esp+c]`, `movss [s],xmm0; movss xmm0,[s]`):
  the asm names a C variable, so the compiler must put it in memory at the asm boundary;
- `mov edi, offset global` then `[edi]` (the compiler would use the global as a direct operand);
- an EBP frame with no locals and a `dec ecx; jnz` loop (0x38C00), byte registers as loop counters (0x1B23F0);
- `lea edi,[esp+N]` repeated right after a `rep movsd` that left EDI elsewhere (0x40AFE).

How to write it:
- Keep the helper in its header (core/maths.h, vec4.h, matrix.h, collisionhull.h) with a portable body behind
  `#if defined(_M_IX86) ... #else ... #endif` (esc18 added these to every asm helper in include/). Under
  `_M_IX86` the text is unchanged, so no match moves (28 TUs re-run: no loss).
- When a caller needs the helper inlined but `/Ob1` calls it out of line, a **`__forceinline` wrapper that
  only calls the header helper** forces the expansion: `static __forceinline int MaxI(int a, int b)
  { return Max(a, b); }` keeps ApplyProfile 0x1BE60 and ProfileAdd 0x1B760 matching; naming `Max`
  directly makes 0x1BE60 differ. hud/hudmath.h MinInt/MaxInt became the same wrappers (hud_007/hud_010
  unchanged per function). No duplicate asm bodies needed.
- Under `#pragma inline_depth(0)` even that does not inline, so a body that needs the helper expanded
  spells the asm out in place, marked `// HAND-ASM: core/maths.h X expanded`, with `#else x = X(x);`
  (0x16FB50, 0x1205E0, 0x175860, 0x159C90).
- Dead asm used only to home a parameter in memory (`if (0) { __asm mov eax, this }`) goes through
  `CONV_STACK_THIS()` / `CONV_STACK_ASM()` from core/conv.h, which expand to nothing off x86.
- A `__declspec(naked)` original (FrustumTest 0x1B23F0) keeps its `// FUNCTION:` line inside the
  `#if defined(_M_IX86)` block (the tools read the name from the line after the annotation) and gets
  a scalar C version in `#else`.
- Check the portable branches with the XDK compiler: a wrapper TU that includes `<xtl.h>` first, then
  `#undef _M_IX86`, then the source file; compile with `/Zs` (`/U_M_IX86` on the command line breaks WinNT.h).

## Vtable slots: signatures, ICF bodies and virtual overrides (esc20)

The F01 game-mode vtables (16 of them, 65/67/68 slots; config/vtables.csv) now carry real slot
signatures in `include/gamemodes/gamemode.h`, and every tiny slot body is a real virtual override.

- **Reading a slot's signature.** Scan every body of the slot across the vtables: the callee pop
  (`ret N`) gives the stack-argument bytes; the return register gives the type. A `xor al,al` /
  `mov al,1` body is bool. A body that sets EAX (`xor eax,eax` / `mov eax,1`) is *not* proof of int:
  VC7.1 emits the full-register form for a bool function that returns a branchy `||` / `&&`
  expression. Evidence: 0x15610 `bool V41() { return m_40 == 1 || m_40 == 4; }` and 0x243A0
  `bool BothKindZero(a, b) { return a->kind == 0 && b->kind == 0; }` both match with `mov eax,1`;
  written as `if (...) return true; return false;` the same function gives `mov al,1` and differs
  (harness A/B, gamemodes_006). The callers decide it: 0x278B0 tests `al` after the slot-65 call.
  With slot 65 bool, 0x155C0 (`mov al,1; ret 8`, 9 modes) is the base body and 0x243A0 the override.
- **ICF bodies.** One body in many slots (0x24B90 `return 0` sits in slots 11/12/14/17/58/62 of most
  modes) was an inline/one-line virtual per slot, folded by the linker. Define it once, under the slot
  where it is the base default (CB3GameMode::V14), and leave the other slots declared-only (they are
  ICF copies; a stand-in defines them in the harness). Class-specific constants go on the most
  specific declared class that holds them (0x15640 `return 15` = C_vt_003A9280::V10).
- **Keeping virtual bodies in the harness.** PIN_METHOD on a virtual takes a vcall thunk, not the
  body. Use a qualified direct call from an exported driver function (`m->CB3GameMode::V15()`;
  gameobj.drv / gamemodes_007.drv `KeepSlots`) or emit the vtable with an instance. A virtual
  keeps its declared thiscall either way (every gameobj/gamemodes_007 tiny body still matches,
  and match in ltcgfull, which /EXPORTs vtable slots).
- **Views retired.** CModeIface66 (slot 66), CModeSlot58View (gamemodes_013) and CSessionMode36
  (C_vt_003AC148) were vtable views for slots declared void; with real signatures the callers use
  the slot directly (`V66()`, `mode->V58()`, `->V36()`); harness counts unchanged (0x277E0 still matches).

## Dead stores: when VC7.1 keeps a store it could kill (esc21)

VC7.1 deletes a store that is overwritten before anything can read it, also across blocks (an `if` between the
two stores does not save it: research/phase4/deadstore/d11_audio.cpp S_after). Whether "anything can read it"
is decided by alias analysis, and under LTCG that depends on the **callees** that receive the block.
Experiments: `research/phase4/deadstore/d01..d13` (`sh research/phase4/deadstore/count.sh <file> -s <sym>`
prints how many stack slots each function stores twice).

- **A local block keeps its overwritten stores only when both hold** (d13): (1) its address escapes: some
  callee stores the pointer or passes it on to code LTCG can't see (a non-LTCG library); and (2) between the
  default store and the overwrite there is a load through a pointer **that was itself loaded from memory**
  (`g_slotCars[i].car->velocity`, `racer->pos` where `racer` was loaded, a parameter homed on the stack by
  `CONV_STACK`). Loads through a register parameter or a direct global don't count (d13 EP, EGD: dropped;
  EG, EGL: kept). It is flow-insensitive: a pointer loaded before the constructor still keeps the stores (EGL).
- **Memory reached through a pointer** (heap objects, `this->`): a store is kept when a load through any other
  pointer that may alias it comes between it and the overwrite (d09 K_load, K_lchar). Stores in between,
  through any pointer type (int, char, the same struct), don't keep it (K_other, K_int, K_char).
- **Things that do not keep a dead store** (all measured): in-class, out-of-class, `__forceinline`, base-class
  and cross-module `inline` constructors, a constructor calling an inline `Reset()` (d01, d03); constant-trip
  loops in the constructor (d05); a union member (d12); `__asm` blocks between the stores, even ones naming a
  local (d06, d07, d08); escape alone, with only register-parameter or global loads (d02).
- **A callee that never reads the block lets LTCG delete every store into it** (d01 first run: `Use(p)` that only
  copied the pointer got an empty `sub esp; lea; call`). Stand-ins that receive a block must read it.

Matching consequences:
- The stand-in of a block-consuming callee must reproduce the real callee's escape. 0x1CC3E0 CVoice::SetParams
  passes the block on (`push edi; call 0x1FBAE0` at 0x1CC68B) and 0x1CA9A0 PlaceVoice likewise: their callers
  0x159330 and 0x159060 keep every CSoundParams default before the velocity/position loads. With a reading
  and escaping stand-in (`g_esc = params;`) 0x159330 MATCH. 0x1CD8D0 CSoundPlayer::Play only reads the block:
  its stand-in in harness/audio/audio_014.standins.cpp escaped it, so 0x147EA0/0x147F90 kept the
  `m_voice = -1` the game drops (the `r->m_110` load goes through the stack-homed `slot`); without the escape
  both MATCH. Read the real callee for `push <block>` / `lea reg,[block]` into a call or a store of the pointer.
- Kept dead stores show the constructor's statement order directly (nothing reorders them across the loads):
  CSound3DParams now uses the CSoundParams order (pos, vel, sound/flags, volume, m_20, frequency, pan, m_34,
  max, min, voice, bytes), and a chain `a = b = c = k` stores c, b, a (`pos.z = pos.y = pos.x` gives x first).
- Before blaming the optimiser for an extra store, check it is not a missing statement: 0x116310's "dead"
  `colour.g = 0.0f` before the loop was a source statement (MATCH once written).
- Not dead stores: a `push ecx` pad before saving registers is the aligned-entry pad (R7b): 0xD3AD0 MATCH once
  the driver calls it from an `ALIGN_PROVIDER()` helper and its callee stand-in has `ALIGN_NEED()`. A constant
  stored to a stack slot then overwritten in a loop (0x1B8390, `or ebx,-1; mov [esp+4],ebx`) is a spilled
  variable's live range, not a kept dead store (unsolved).
- Unsolved: 0x1B8270/0x1B8300 keep `slot->flags = 3` (heap memory) with no load between it and `flags = 0`
  in the final code; reading the flags back through a parity helper (`pkt[0] & 1`, `pkt[0] & 2`, folded to
  `| 3`), in-body or as an inline helper, did not keep it.

## Flags (current best guess)

**Settled:** `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`, with no `/GS`, `/EH`, `/Op` or `/J` (21 flag sets
tested in `flags-investigation.md`). `/O2` and `/Ox` produce identical code given `/GF /Gy`, and
`/G5`/`/G6`/`/GB` produce identical code in VC 7.1. `/Gy` is required: without it there's no ICF,
and LTCG reverses function order. `/Zp` is still undetermined.

| Flag | Status | Evidence |
|---|---|---|
| `/O2` or `/Ox` | not yet distinguished | |
| `/G6`, `/G5` or `/GB` | not yet distinguished | |
| `/G7`, `/O1`, `/Os` | ruled out | break case 01 |
| `/Ob1` | likely | small methods aren't inlined |
| `/arch:SSE` | confirmed | about 79k `movss` |
| `/GS` | off | cookie at `0x3C6F44` is never referenced |

## Function layout under LTCG

Tested with `research/phase1/order/` (three files of four functions that call each other in a cycle,
plus an entry file), using `/O2 /Ob1 /G6 /Gy` and linking with `/OPT:REF`. The output order is the
same with and without `/GL` + `/LTCG`:
**object files in link-command order, and functions in definition order within each file.** So:

- Each original `.cpp` should be one contiguous run of functions in `.text`, and the runs follow the
  project's link order. The game agrees: `CB3Game` methods sit together at `0x172D0`–`0x17390`, and
  the save functions at `0x18510`–`0x185F0`.
- Expect holes. Functions that were inlined everywhere (or unreferenced and dropped by `/OPT:REF`) don't
  appear, and `/OPT:ICF` can fold identical functions into one copy.

**Data layout** (literals, const data, `.bss`, float pool, initialisers) has its own rules, which are
not simply object and definition order: see [`ltcg-data-layout.md`](ltcg-data-layout.md). Two of them
matter for code too: under LTCG *all* LTCG code is placed before every non-LTCG object in `.text`, and VC 7.1
`/OPT:REF` already implies ICF for functions.

## Open questions

- Does the harness reproduce cross-file *inlining* decisions (header `inline` functions used from several files)? Multi-file support exists now; cases are still to be written.
- How do header-defined inline functions that weren't inlined get placed (first file to use them?), and how does ICF interact with them?

## Switch lowering (esc22)

Experiments: research/phase4/switch/s01-s08 (`python research/phase4/conventions/run.py
research/phase4/switch/s05_grid.cpp -s S_R --dis`). VC7.1 /O2 decides the switch shape **at lowering, from the
labels and arms written in the source**, before dead code is removed; the jump targets are merged afterwards.

- **Chain vs table.** 1-3 labels: a `sub eax,K0; je / dec eax; je / sub eax,N; jne` chain (first test is
  `sub eax,0` for a `case 0`). 4+ labels: a jump table (`cmp eax,R-1; ja default; jmp [eax*4+T]`) up to a range
  of at least 128; range 256 splits into a compare tree with sub-tables (s01, s08). A `cmp reg,K; je` chain
  (`test reg,reg` for 0) is an **if-chain**: VC7.1 does not turn if-chains into switches (0x14E780; a `switch`
  there gives a table, s04/audio variants).
- **Bias.** The index is `value - min label` (`dec eax`, `add eax,-3`); `cmp eax, max-min`. So the table range
  shows the smallest and largest labels that survived lowering.
- **Which labels survive.** An arm counts if it has any statement that makes IL: a call (even to an empty inline),
  `return;`, `if (x) {}`, a dead local store, `+= 0` (s02 R1-R5, s03 T1/T4/T5/T7/T9). Dropped: `break;` alone,
  `;`, `{}`, `(void)0`, a bare expression `f;`, and labels grouped with `default:` (s03 T0/T2/T3/T6/T8, s07 V1/V2).
  A kept arm that later becomes empty points its table entry at the switch exit, merged with default.
- **dword vs byte-index table.** With R = table range and t = number of distinct arms at lowering (labels sharing
  one arm count once; a kept dead arm counts): a byte-index table (`movzx eax,byte [eax+B]; jmp [eax*4+T]`) iff
  **3R > 4t + 12** (byte table R + dword table 4(t+1) + ~8 bytes of code smaller than 4R). Fitted on s04-s06 and
  s08: R8 t4 dword, R11 t5 byte / t6 dword, R12 t5 byte / t6 dword, R16 t8 byte / t9 dword, R25 t9 byte.
- **Reading the original.** Dump both tables (`xbedata.py T n --as dword`, `xbedata.py B R --as byte`) and map
  every value to its block before writing labels: 0x1B4A0's byte table sends type **11** (not 9) to the counts[4]
  arm; with `case 9` the range was 1..9 and the table dword (MATCH with `case 11`).
- **Two dword entries on one block** = an explicit arm whose body equals another (usually default's), merged after
  lowering. 0xE6160 FeTextIdForBit: entry 0 (bit 1) and the default entry both hit `mov eax,0x35e`: the source has
  `case 1: return 0x35e;` as its own arm (sets the sub-table base to 1) and, for the block order, `default:` first in
  the source, `case 1:` last (MATCH; case 1 first or before default: 18-22 lines).
- **Matches.** 0x6EE00 (`case 3: return;` gives the 4th label), 0x68C50 (a dead double temp in case 0x19 keeps the
  label and is also the 4th W object for `and esp,-8`, R7b; with ALIGN_NEED in the three aligned screen callees'
  stand-ins), 0x1B4A0, 0xE6160.
- **Open: 0xB4930.** With both inner status tests as switches (the game's dec chains) the block layout matches
  but VC7.1 picks EBX for zero (each dec-chain test seems to count as a use of 0 on top of the 9 zero stores/pushes;
  if-chains or one copy of the failure block stay below the threshold). Not solved (variants in build/agent_esc22).

## Block layout (esc23)

Experiments: research/phase4/layout/l01-l06 (`python research/phase4/conventions/run.py
research/phase4/layout/l05_compound.cpp -s "?R3@" --dis`). VC7.1 /O2 lays blocks out in source (IL) order with the
then-arm falling through after its test, with three exceptions that decide most "the game puts block X elsewhere" diffs:

- **`||` conditions put the then-arm last.** `if (A || B) S1; else S2;` (and `if (A || B) return K; rest`) lays out
  S2 / rest first and S1 after it; the tests jump forward to S1 (l05 C4, R3, G3; l01 L1). A single condition or
  `&&` keeps S1 right after the last test, the jcc inverted to skip it (l05 C1, C2, C5, R1, R2). The one exception
  is `if (A || B) S1;` with no else and no exit in S1 (l05 C3: falls through). To put a block straight after
  its tests, split the `||` into separate `if`s; to put it last, use `||` or make it the else-arm.
- **Identical exit blocks are merged at the last copy, and goto targets follow the last test that reaches them.**
  `if (A) return 4; if (B) return 4; return G;` and `if (A) goto f; if (B) goto f; ... f: return 4;` put the
  `return 4` block right after the B test (`jne` to the rest), with A's jcc jumping forward into it (l02 L4/L5,
  l05 G4). But two separate `return 4;` statements are separate blocks *until after* the push placement, so
  when a callee-saved push happens between them the first copy gets its own shrink-wrapped epilogue; one
  `goto` label keeps one block (0x1785C0 RoadLaneCheck: `goto none` MATCH, two returns 37 lines, `||` 15).
  0x1CE920 CAudioStream::Close: `if (decoder) goto closing; if (file && busy) goto closing; release...;
  closing:` puts the closing block first like the game (MATCH; the `||` form 9 lines).
- **An inlined bool helper with several returns is jump-threaded into the caller's `if`.** Each `return x`
  becomes a branch straight to the caller's then/else target: the first return's path falls into the caller's
  then-body, later returns are laid out after it and jump *back* into it. Signature: an if/else whose else-arm
  sits after the code that follows the join and jumps back into it (`je <earlier block>`), with the failure
  path last. 0x28310 / 0x288A0 / 0x2A440 share `IsSessionHost()` (`if (g_5A375A) return
  LobbyIface().IsGameOwner(); if (host == local) return true; return false;`): 0x28310 and 0x288A0 MATCH; with
  the open-coded if/else (or a ternary, `||` of `&&`s, goto into the tail) the layout never matched. The helper's
  `return host == local;` form materialises the bool (`sete`); the if/return form threads. Writing the caller's
  tail in both arms also gives the right layout (cross-jumped), but other registers (0x288A0: `mov esi,[esi+60h]`
  instead of EAX).
- **Then-arm first, also for gotos.** 0xD6070 (C_vt_003AB598 Slot0): the game tests `phase<2`, `phase<=4`, `phase!=5`
  and only then the slide call; `if (phase > 4) { if (phase != 5) goto zero; goto keep; } SlideBars();` lays the
  phase-5 tests as the then-arm and the slide call after (MATCH; `if (phase <= 4) Slide(); else if (phase == 5)
  goto keep;` puts the slide first). (Also needed: the SlideBars stand-in must read `this` in ECX.)
- **`if (b) return true; return false;` vs `return b != 0;`.** 0x2BEE0: ending with `if (g_752D33) return true;
  return false;` gives `mov al,[g]; test al,al; setne al` and leaves the other `return true` copies merged at the
  first single-condition one (`V62() >= laps`), which is what the game has; `return g_752D33 != 0;` gives
  `xor eax,eax; test cl,cl; setne al` and moves the merged block (MATCH; 7-14 lines for the other forms).
- **Calls in a duplicated tail.** `V62() >= g_game.current->GetLapCount()` (both calls in one expression) vs
  `int laps = ...; if (V62() >= laps)` changed the register of the following `m_state` load from ESI to EAX in
  0x28310 (MATCH): a named local live across the second call changes which dying register the allocator reuses.
- Not solved here: 0x9F7D0 (the shared Play tail is placed at the first copy; else-if with duplicated calls 18 lines,
  `if (m_10 || m_1C) { if (m_10) .. else .. }` worse), 0x1C6850, 0x1C9C80, 0x6E370, 0x8B370, 0xAC760, 0x14FC30,
  0x1B4CF0 (not attempted for lack of budget; check them against the rules above first).

## Lazy saves (esc23, open)

How VC7.1 places a callee-saved `push`/`pop` (research/phase4/layout/l04_shrink.cpp, l06_pop.cpp):

- In every toy case VC7.1 /O2 /GL shrink-wraps: the push goes at the start of the first basic block that uses the
  register (after early-exit tests, after earlier calls in other blocks; l04 S1-S7), and the pop goes right after the
  last use, before a later `jne` (l06 P1-P5, also with /O1 or /Os). Registers are handled one by one: in the game's
  0xAB750, ESI/EDI are pushed at entry and EBP only after the switch, popped right after `cmp esi,ebp`.
- The game sometimes does *not* shrink-wrap where the toy (and our harness) does: 0x7DEE0 pushes EBX in the entry
  block (before the first `jne`) for an EBX-param call deep in the body; 0xB15A0 keeps `pop edi` at every exit after an
  EDI-param Poll call; 0xAB750 is the reverse (the game shrink-wraps EBP, our harness pushes it at entry with ESI/EDI).
  Not explained by: if/else order, early return vs nested if, local results, /Os, a loop before the use, SSE stores,
  64-bit pushes. Untested candidates: a register-held variable that was later deleted (dead after optimisation but
  allocated first), EH/unwind state, or the callee's convention as seen whole-program (an EBX/EDI param callee
  whose standalone build differs). Treat these as permuter / later-research items.

## Copy locals move register homes (esc24)

Seven ai_016 notes said "body ops identical, ESI/EDI swapped" or "params arrive in EAX/ECX instead of ECX/EAX".
The cause in every solved case was a **named local that copies something the original re-read or used
directly**. VC7.1 allocates registers per variable (a named local, a parameter, or a CSE/strength-reduction
temporary), and a named copy is a different variable with its own priority, so it can take ESI where the
original's CSE temporary took EDI, or keep a scratch parameter from arriving where the original's did.
Evidence (harness variants, research/esc24/*.txt; all MATCH after the change):

| va | copy local in our source | original form | effect of the copy |
|---|---|---|---|
| 0x1727C0 CalcDifficultyIndex | `int n = g_raceState.numRacers;` | `i < g_raceState.numRacers`, `qsort(.., g_raceState.numRacers, ..)` | n took ESI and the strength-reduced pickup pointer EDI; the CSE temp takes EDI |
| 0x174FE0 RoadNextOnLink | `CRoadNode *nodes = seg->m_track->m_nodes; unsigned n = *node;` | `seg->m_track->m_nodes[*node].m_seg[link]` written out at both uses | seg arrived in EAX and link in ECX; the original has link=EAX (copied to ESI), seg=ECX |
| 0x175020 CRoadSeg::StepLink | `nodes` local as above | `m_track->m_nodes[*node]...` | this=EAX/link=ECX; the original has this=ECX/link=EAX |
| 0x178D20 GetSplineIndices | `int p = node;` used in the looped arm | the looped arm uses `node` itself (only the clamped arm has an int) | this=EDX, node=EDI; the original has this=EAX, node=DX, temporaries in EDI |
| 0x174F70 / 0x174EE0 | `unsigned short n = *node;` at the top | `n = *node` declared after the early returns | n took SI and was stored to its slot early; the original keeps it in CX/DX until the `&n` store |

So the scratch-register *arrival* order (R3) is decided by the body, not only by the declaration: for 0x174FE0 the
orders (node, seg, link) and (node, link, seg) both give link=EAX/seg=ECX once the copy is gone. The
callee-saved part of R3 holds: a perm of all six parameter orders with the fixed body
(research/esc24/perm4fe0.py) matches exactly when `link` is declared after `node` (last-declared callee-saved
param gets ESI); the old worker had tried every order but always with the `nodes` local, and the
local-free body alone is not enough either. Both had to change.

Related shapes found on the way (same TU, all MATCH):
- **Entry pushes vs shrink-wrapping (partly answers "Lazy saves")**: StepLink 0x175020 and FollowLink 0x1750C0
  push EBX/EBP/ESI at entry and leave through one `return 0` block. Writing early `return 0;`s (id == 0xFF, !s,
  blocked) shrink-wraps the pushes behind the first test (55 differing lines). Writing the RoadNextOnLink step as a
  null-result variable (`CRoadSeg *s = 0; if (id != 0xFF) { next = ..; s = &g_roadSegs[id]; } if (s) { ... }
  return 0;`) and the blocked test as a `bool ok` flag puts the pushes at entry with one shared failure exit.
- An expanded `ClearAhead(next, 1)` declares the count before the cursor (`unsigned short left = 1; unsigned
  short k = next;`): count=ESI, cursor=EDX. The reverse order swaps the `mov esi,1`/`mov edx,eax` pair (0x175020).
- A dead `test eax,eax; jne <next insn>` after the last call = `if (!r) { r = f(1); if (!r) return 0; } return r;`
  (0x174F70, 0x174EE0); `if (!r) r = f(1); return r;`, `r ? r : 0` and `if (r) return r; ... return 0;` drop it.
- A reg-reg copy `mov ecx,edx` of a just-loaded pointer before a second use = the source re-reads the member chain
  (`(v + seg->m_track->m_count) % seg->m_track->m_count`) instead of an `int c` local (0x174F70).

Not solved by the rule: LaneState 0x178520 (`CRoadNode *nd` form got 56 -> 21 lines; the original still pushes ESI at
entry for the node array, and declaring `r = 0` first moves `this` to the stack), RoadStepFind 0x175190.

**Checklist for an ESI/EDI (or scratch-arrival) swap with identical ops:** (1) delete every local that only copies a
parameter, a global or a member chain and write the expression at each use; (2) declare locals at first use, after the
early returns; (3) then permute register-parameter order (R3 reverse order for callee-saved homes); (4) only then
look at loop and use counts.

## Disabled callees: the convention comes from the callee's own body (esc25)

Four callee bodies had been kept out of the build (`#if 0`) because compiling them changed the convention LTCG gave
them and cost a caller that only matched against a stand-in. In every case examined the real cause was in the
callee's own source shape, as R1-R7 predict. Experiments: `build/agent_esc25/{w,p,c}/` (variant runner
`build/agent_esc25/gvar.py`).

- **A named copy of a global decides scratch registers (0xEDAF0 -> 0xEDA80).** `int root = g_feTextureId;` at the
  top of `C_vt_003AB550::Func_EDAF0` (used by the Alloc call in each of three arms) gave text=EAX, mode=CL; reading
  `g_feTextureId` directly in each `Alloc(m_layer + 1, g_feTextureId)` gave the game's mode=AL, text=ECX, and
  0xEDA80 matches with the real body linked. This is R3b ("copy local the original did not have") for a *global*
  copy. The same symptom (byte flag in CL, root in EAX; game AL/ECX) is in 0xEDC70, but there removing the local alone does not fix it (esc25 retry).
- **Which pointer becomes the register parameter: the last-declared of the tied ones (0xEDAF0).** Three pointers
  (text, textPos, textPivot) each used once per arm after the Alloc call, only one register home available (EDI via a
  scratch copy): the build gave it to the last-declared one. Declaring text after textPos/textPivot
  (`Func_EDAF0(bool mode, const CVec2 *textPos, const CVec2 *textPivot, const unsigned short *text, ...)`) gave the
  game's stack order (textPos, textPivot, height, a9, a10). Same direction as R3's reverse-order callee-saved homes.
- **When three scratch candidates compete and one must leave, the first-declared one leaves to ESI (0x163630).** With
  m0 pinned on the stack and its load temporary taking a scratch register, `CKey::Hermite(prev, m1, m0, t)` put
  `this` (first declared) in ESI. Free-function toys: `(prev, m1, cur)` -> prev=ESI, m1=EDX, cur=ECX;
  `(m1, cur, prev)` -> m1=ESI, cur=EDX, prev=ECX; `(cur, prev, m1)` -> cur=ESI, prev=EDX, m1=ECX (first declared ->
  ESI, last declared -> ECX, middle -> EDX). The game's prev=ESI, next=ECX, m1=EAX therefore means `this` is the
  *previous* key: `CVec4 CKey::Hermite(const CVec4 *m1, const CKey *next, const CVec4 *m0, float t)`, called
  `k->Hermite(&m1, &keys[i + 1], &m0, t)` (R9 also says m1 is declared first: its `lea eax` is set up last).
  Without `CONV_STACK(m0)` and with m0 first used after m1, the entry is the game's exactly (m0 loaded into EDX).
  Not finished (row store order, HermiteBasis's return slot, PosAt's local slots), so 0x163630 stays disabled.
- **A pointer local over an indexed array is a copy local too (0x12C3F0).** `const SPartBox *box = base + i;` in the
  loop made `this` a stack parameter re-homed in EBX; indexing the array at each use put `this` in a register (ECX).
  The game also returns the dword `best` (`mov eax,[esp+0x10]`), i.e. an `int` result; the remaining difference is
  that our -1 return value takes EAX (game: this=EAX, -1 in EDX). Still disabled.

Rule of thumb: before disabling a callee because its real body costs a caller, diff the callee's own entry against the
game's (the register each parameter arrives in) and fix that with R3/R3b shapes (copy locals, declaration order,
pinned parameters). The caller follows by itself.

**esc28 follow-up (0x52AB0, 0x5EC40; build/reports/esc28.txt).** Two of the remaining disabled bodies are not
convention problems of the callee at all: the real body perturbs a *sibling* that only matched in a narrow context.
- **A W caller re-homes the grandchild stand-ins' register params (0x52AB0 -> 0x53300/0x53420).** With CB3HUDManager::Setup
  compiled, HudInitLayoutWidgetsA/B pass `player` to the CB3HUDCrashCombo/CCrashBreakerWidget/CStrikeWidget::Init
  stand-ins on the stack instead of EDX (game: EDX). Bisect: any CVec2 local in Setup triggers it, even when Setup is
  never called (dead, discarded at link); Setup without CVec2 locals, or with them but without the LayoutA/B calls,
  keeps both MATCH. So the alignment classification (R7b W/NEED) sees every /GL function before dead-code removal,
  and a W caller changes how its NEED callees pad their own calls (here by moving a register parameter to the stack,
  R7a), even for the realign16 stand-in whose own frame does not care. Calling Setup from an ALIGN_PROVIDER helper
  (its frame is then the game's: EBP, sub 0x10, no `and esp`) does not fix it. Corollary for harness work: a dead
  definition in the src TU is not neutral for stack alignment; only `#if 0` really removes it.
- **A 64-bit select in a loop flips a callee-saved pair elsewhere (0x5EC40 -> 0x5F4A0).** PickEventCar is not called
  by SetupMultiRace. The bisect trigger is the inline `CarIdAt(i)` (`i == -1 || i >= NUM_CARS ? g_carIds[0] :
  g_carIds[i]`, a 64-bit phi) inside a loop: with it SetupMultiRace's `data->track = request->m_track` becomes
  lo=EDI/hi=EBP with both loads hoisted (game: lo=EBP, stored, then hi=EDI). Plain `g_carIds[i]` loops (lo, hi or
  both halves), one select outside a loop, and the identical select loop in a driver function (even over g_carIds)
  leave it MATCH; moving PickEventCar to the end of the file, a struct copy of the halves, and dropping the driver's
  extra direct Setup* calls do not fix it. 0x5F7B0 SetupTeamRace has the same lo/hi symptom with the stub, so this is
  one unsolved tie in the Setup* family, not a PickEventCar convention problem.

## Float parameters in the wrong XMM: look at the body first (esc26)

R8 (ltcg-conventions.md) says a float parameter's XMM register is the callee's own allocation:
XMMn means n other XMM values are live somewhere in its range. esc26 took four "param arrives in the
wrong XMM" notes and in each case the fix (or the cause) was in the callee's body, not in the
convention or the stand-ins:

- **Missing code.** 0x1634A0 RoadWalk (camera/cameratuning.cpp): our dist came in XMM1 (game XMM0)
  and every float register was shifted by one. The draft only had the `dist > 0` loop. The game also
  has a second `while (dist < 0)` loop that walks backwards (`*frac * len`, `-dist > rem`,
  `i--` / wrap to `count - 1` / link, `*frac = 1.0f`). With that loop added every XMM register
  matches (the remaining diffs are integer registers). Before you treat an XMM shift as an allocation
  problem, compare the function's size and its blocks against the disassembly.
- **Multi-argument constructors load everything first.** 0xD7E00 FeSetPulseRect: with
  `CVec2 sz(size->x * s, size->y * s)` both components are loaded before either is stored, so two
  extra XMM values are live and t moved to XMM3. `CVec2 sz = *size * s;` (CVec2::operator*(float)
  stores x before it loads y) gives the game's t = XMM1 and the game's x-then-y order. Storing
  `c.w = t` and the colour after `p = *anchor - half` reproduced the store order too (diffs 57 to 25).
  Only the colour-copy integer register (EDI vs ESI) remains.
- **Store-to-load forwarding stretches a parameter's range.** 0x159E80 FlowShotSetup: ours forwards
  `rig->m_b0 = fov` and `rig->m_b4 = a` into the later `Solve(..., rig->m_b0, rig->m_b4)`
  arguments, so fov stays live until the call and takes XMM1. The game reloads both from the rig
  (`movss xmm1,[edi+0xb0]`, `mov eax,[edi+0xb4]`), so fov dies at `fov + 180` and gets XMM0.
  Whenever a construct broke the forwarding (CMatrix struct copy, CVec4::operator= on the rows; both
  go out of line here), fov went to XMM0. We did not find the in-line construct that blocks it.
  Things that changed nothing: float-array stores for m_b0/m_b4, and a 12-byte struct copy for
  m_90.xyz.
- 0xD7730 SetPhase is not a parameter problem (R8b): t lands in XMM2 because the 0.5 constant is
  loaded at entry, where it interferes with the `(int)t` temporary. In the game it is loaded after
  the zero compare and shares XMM2 with it. Six orders of first use of 2.0/1.0/0.5 in an earlier
  function of the TU, double literals and `?:` forms changed nothing.

Side rules:
- `p.Dot(p)` (out-of-line CVec4::Dot, this=ECX, o=EAX) computes the address twice
  (`lea eax / lea ecx`). Through one reference, `const CVec4 &q = p; q.Dot(q)`, it computes it
  once (`lea eax / mov ecx,eax`), which is what 0x1B0500 does.
- An XMM numbering swap between two values of equal standing is so far unsolved (0x1B0500
  to/from, 0x169490 duration/now, 0xD3F30 x/0.5, and the constant-load order in 0xE4270). In every
  case the game gives the lower register to the value defined first, and ours does the reverse.
  Nothing changed the tie: declaration and load order, direct member use instead of locals, the
  include order of the globals' declarations, address-taken stand-ins (worse), member assignment
  instead of a constructor, or /G7, /Ox and /arch:SSE2. Leave these to the permuter.

## Matrix transposes come from XGMatrixTranspose (p230_rend)

The game's 4x4 transposes are the XGRAPHICS library's `XGMatrixTranspose` (xgraphicsltcg.lib, LTCG intermediate code,
so it inlines into the caller), not hand-written code. A hand-written `TransposeStore` in radialblur.cpp gave the right
operations with the wrong register shape; calling `XGMatrixTranspose` with the real library linked
(`// HARNESS-LINK: ... xgraphicsltcg.lib`, see esc15) matched 0x31920 SetBlurConstants exactly. Before hand-writing an
SSE shuffle sequence, check whether it is an XGRAPHICS helper (tools/cilmatch.py names the out-of-line ones).

## Inliner thresholds scale with whole-program size (esc27; replaces the esc9 "global budget")

The LTCG inliner has no consumable program-wide budget. Each call site of an `inline` function is decided
on its own, and the thresholds it is compared with depend on **the size of the whole /GL program**. A harness
is a tiny program, so it gets the most generous thresholds; the game, and ltcgfull, get tighter ones.

- **Decision (c2.dll 7.10.3077, `0x1078D1AA`).** `cost` = callee IL size minus savings, with `-inlfcsw` times a
  per-site count among the savings. If `cost < -inlS + 5` the site is inlined; otherwise
  `score = (cost*1e8/count + 6*cost) / 7` (`-inld` = 7), where `count` is the site's static execution
  estimate. The site is inlined iff `score < -inlT`. So a site's chance depends on the callee's size, the branch
  structure around the site (count), and the expansions already made in the same caller: a second Normalise in
  another `if (x)` block is called out of line while the first is expanded (research/esc27/e5, e6: P_h, P_c, P_i).
  Defaults (`0x107085E4`, /O2 /Ob1 path): `-inlS9 -inlT74 -inlfcsw30`, `-inld7 -inlld3`.
- **Program-size ladder (`0x1070C9B9`).** Before inlining, c2 sums the IL size N of every function in the
  program and adjusts the thresholds (the user's `/d2:-inlT` too, there is no "was it set" test):

  | N (IL instructions) | -inlT | -inlfcsw |
  |---|---|---|
  | <= 50,000 | +15 | +10 |
  | <= 100,000 | +10 | +5 |
  | <= 500,000 | +5 | 0 |
  | <= 1,500,000 | -3 | 0 |
  | <= 2,500,000 | -5 | 0 |
  | > 2,500,000 | -10 | 0 |

  Evidence: research/esc27/e1 vs e7 (the same P_top plus ~2000 filler functions of 30 statements): the
  Normalise flips between /d2:-inlT62 and 64 in the small program and between 81 and 83 in the large one,
  an 18-19 step, which is +15 minus -3.
- **The game is in the 500k-1.5M bracket (T 71, fcsw 30).** The harness equivalent is
  `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` (game minus +15/+10). Bracket sweep (research/esc27/brackets.py,
  harness diff scores via research/esc27/score.py):
  0xF3000 matches at 56/54/49 and not at 64 (G2); 0x1632E0 and 0x35A80 get the game's out-of-line Normalise
  at <= 56 and not at 64; 0x2C140's call count matches from 64 down; 0x106D00 diff score 81 -> 47 at 56 and 54
  (-> 64 at 49); 0x135DC0 loses two TU matches at 49 (G5). That leaves 71 (<= 1.5M) or 69 (<= 2.5M); the
  game's ~2.5 MB of LTCG x86 makes <= 1.5M IL the likely one, and 56 and 54 gave identical results everywhere tried.
- **Link takes one `/d2:` only** (LNK1239 "/D2 specified multiple times"): put both switches in one quoted
  argument, `/d2:"-inlT56 -inlfcsw20"`. `$HARNESS_LINKFLAGS` with a `/d2:` now replaces the driver's (tools/harness.py).
- **The whole program reproduces it by itself.** In the current ltcgfull build (all of src/), 0x2C140, 0x35A80,
  0xF3000, 0x135DC0, 0x14C880, 0x1632E0 and 0x19F030 have the original's direct-call count with no flag
  (research/esc27/fullcalls.py: 3024 functions compared, 112 with a call-count difference). The final link
  needs no `/d2:`. Do not add one to ltcgfull unless its N lands in another bracket than the game's.
- **Why esc9's per-harness values varied (50-70) and some never worked.** The esc9 values set only -inlT and left
  fcsw at the harness's 40 (game 30). Sites whose savings include the fcsw term (0x106D00's
  operator*= with a constant, Dot, operator*) stay under the `S+5` fast path in a harness at any -inlT
  (esc9 tried 12-65 on 0x106D00), and are out of line in the game only because the fcsw term is 10 smaller there.
  The esc9 1500-function experiment pushed the harness past N = 50k (T +15 -> +10), which looked like a
  consumed budget.
- **Harnesses that link big LTCG libraries** (d3d8ltcg.lib: graphicsmgr, render_012) may sit in a higher
  bracket than +15/+10; the equivalent there is 71 - adj(N), 30 - adj(N). Not measured (the probe idea in
  research/esc27/harnessn.py does not work: the probe's own cost depends on its context).
- **The rule is not "budget ran out late in the program".** The game's Normalise is called out of line at 167
  sites and expanded at ~44, spread over every TU (research/esc27/scan_inline.py), with no link-order pattern.

## esc29: EBX/EDI `this` direct needs a non-AE caller; ALIGN_UNTRUSTED_CALL fails under an aligned HarnessEntry

C_vt_003ABF94 (src/frontend/online/C_vt_003ABF94.cpp, build/reports/esc29.txt). The game's Slot0 0x923F0, a realigning
virtual (`and esp,-8`, not AE), tail-calls PollBlockPrompt 0x94690 / PollInvitePrompt0-2 0x94860/0x94A30/0x94C00
with `mov ebx,ebp` (this=EBX direct) and PollBrowseInput 0x931B0 with `mov edi,ebp`. Ours re-homed `this` from the
stack (`push ebx; mov ebx,[esp+0xc]`, ret 4) and copied EAX into EDI, whatever the body.
- **Cause: the driver caller was AE.** HarnessEntry held `ONL_ALIGNED_FRAME()` (a CVec2), and called the prompt helper
  through `ALIGN_UNTRUSTED_CALL`. That macro takes the helper's address *inside the aligned HarnessEntry*, which by R7c
  is an aligned call edge: the helper became AE (`push ecx` pad, no `and esp`) and an AE caller re-homes its callees'
  EBX parameters (R7d). Bisect: the same body called once from a plain HarnessEntry gave EBX direct; as soon as any
  aligned function (even an uncalled one left in the driver: R3d) reached the target, it was re-homed again.
- **Fix (driver only):** HarnessEntry has no aligned object; the aligned frame and its callers move into a noinline
  `AlignedHelper` (plus `ALIGN_PROVIDER()` so its callees stay AE); the target is called from a plain noinline helper
  (ALIGN_PROVIDER, then a `switch (s->m_state)` of tail calls, like the game's Slot0). PollBlockPrompt and all three
  PollInvitePrompt took EBX directly; PollBrowseInput took EDI directly.
- **Tail-merge stub shape (same TU):** `test eax,eax; mov ecx,W; jne Fail` with the other failure paths entering via a
  `mov ecx,W; jmp Fail` stub = the failing `W.Func(); FeSetPrompt(fail)` written **in the inner arm too** (its own copy
  plus `return`), not one shared tail after `if (error == 0 && ready)`. The compiler cross-jumps the copies and hoists
  the common `mov ecx` above the branch (0x94690, 0x944B0 MATCH; 0x944B0's earlier tries of ternaries/&&/nested ifs
  all kept one copy).
- **Devirtualised `call [edx+4]` on a global widget** (`mov edx,[obj]; mov ecx,obj; call [edx+4]`): call through a
  base pointer (`CFeWidget *prompt = &g_widgetMgr.m_w0D80; prompt->Release();`); calling on the object is a direct call.
- Stand-ins fixed along the way (C_vt_003ABF94.widgets.cpp): Func_BAB00 this=ECX/arg=EAX needs both used before the
  call (`g_sink = arg << (int)this; g_sink2 = m_layer; g_fp();`); a use after the call moved `this` to ESI. Init 0xE2880
  height=XMM0 needs the float stored before the call (a use after the call put it on the stack). Alloc 0x1C6850: the
  real body (the shift/add leaf put `this` on the stack).
Result: 8 -> 17/20 in this TU (PollDialog4/8/14 and LobbyPromptCb7 matched once EnterBrowse took EAX again).

**How widely it applied (esc30 sweep, build/reports/esc30.txt).** Only one more TU gained from the driver restructuring
itself; the other aligned-HarnessEntry + ALIGN_UNTRUSTED_CALL drivers had no EBX/EDI-homing NONMATCHING to fix.
- CB3PostEventComponent (20 -> 22/45): with the aligned frame moved out of HarnessEntry, FeRowSwap 0xE8420 took `b` in EBX
  directly (no `push ebx; mov ebx,[ebp+8]`); the rest was its body (below). SetItemsOfType 0xE8B70 needed the converse:
  its only game caller 0xE8BC0 aligns for it (AE, `push ecx` pad) and it passes the item to 0xE8A70 in EBX. Two causes:
  (a) not-AE callers (aligned-frame CallerA/CallerB/HarnessEntry, a direct ALIGN_UNTRUSTED_CALL of 0xE8A70) put
  0xE8A70's `this` on the stack; call SetItemsOfType only from an ALIGN_PROVIDER helper; (b) 0xE8A70's CVec2
  temporaries are stored straight into members (`m_0C->size = CVec2(s, s)`) and did **not** make it W, so its caller
  did not pad; CONV_ALIGN_NEED() in 0xE8A70 fixed both (alignscan lists 0xE8A70 as an 8-aligned-frame callee).
- C_vt_003ABF04, CB3OnScreenKeyboardComponent, C_vt_003ABE6C (provider HarnessEntry + untrusted call), C_vt_003ABE34
  (ONL_ALIGNED_FRAME + direct PollUserState call): restructured the same way, no count change (their NONMATCHINGs are
  register allocation or frame shapes, not homing). C_vt_003AB5A0's HarnessEntry was already unaligned.
- **A realign16 frame from `CVec4::operator=`.** `dst->colour = g_vec;` returns a CVec4 temporary (operator= returns by
  value) that counts as a 16-class local: FeRowSetNames 0xE79A0 got `and esp,-16` though it has no locals. `dst.v = src.v`
  removed the frame (the game's 0xE79A0 is entry-aligned with a pad).
- **The EBX home can be forced by another caller.** 0xE79A0 (index=EBX in the game) still takes index on the stack;
  commenting out the call in our NONMATCHING 0xE6200 gave EBX directly. One mis-shaped caller re-homes a register
  parameter for every caller; fix the callers first (same family: 0xE4340 spr=EBX, 0xE4410 this=EBX via 0xE4990).
- **SIB base/index order.** The game's `byte ptr [edx + eax + 0x1c0]` (index a in EDX as base, w in EAX) in FeRowSwap
  needed integer address arithmetic `(signed char *)(a + (int)this + 0x1c0)` in a member; as a free function with the
  same form, and every pointer form (`(char *)this + 0x1c0 + a`, `types[a]`, `bytes[a + 0x1c0]`), gave `[eax + edx]`.
  The function became CB3PostEventComponent::SwapRows (was FeRowSwap; only the harness called it).

## esc31: hidden return slot on the stack = the callee calls something; COMDAT callees clobber integer registers too

**CMatrix::Rotation (0x11900).** The game's copy takes `axis` in EAX, `degrees` in XMM0 and the hidden
return slot *pushed* (`push edx; mov eax, axis; call 0x11900`, caller-pop; the body loads it with
`mov ebx, [ebp+8]`). Every harness built it with the slot in EAX and the axis in ECX, which also moved the
callers' frames (0x18DA00, 0x170B30, 0x3A740). Cause: the harness's generous inliner thresholds expand
Normalise (0x11640) inside Rotation, so Rotation has no call and its slot becomes an ordinary first scratch
parameter (EAX, axis next in ECX). In the game Normalise is called out of line; the slot is then used
only after a call (the final `rep movsd` + `mov eax, ebx`), so it wants a callee-saved home, and in an
`and esp` frame that parameter stays on the stack (R2/R7d), which frees EAX for the axis.
`#pragma inline_depth(0)` in a stand-in file does not reliably do it; the driver line
`// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` (the esc27 game thresholds) does, in every caller harness
tried (vehiclemodel 0x18DA00, CB3AICar 0x170B30, render_009 0x3A740, core/vec4 0x11900 itself; no
match lost in 8 TUs). General form: a struct-returning callee whose slot arrives on the stack while a
later parameter takes EAX has an out-of-line call in its body; check the callee's inlining first.

**COMDAT callees clobber every scratch register (integer too).** CLightVolume::Setup (0x3A740) gets
`rotate` in BL (the caller does `mov bl, dl`) and keeps it across `call 0x38C60` SetBox, a leaf that never
touches EDX. Ours kept it in DL, since the compiler knew SetBox's real clobbers. Moving SetBox into
include/render/lightvolume.h as an `inline` member (src keeps `HEADER_INLINE`) makes the call target an
out-of-line COMDAT copy, which callers treat as clobbering EAX/ECX/EDX: rotate goes to BL and 0x3A740
MATCHes (SetBox still MATCHes). Same rule as R8's XMM case. A parameter in a callee-saved register where
ours keeps it in a scratch register across a leaf callee = that callee was a header inline in the game.

**Open (not investigated).** Of 82 game call sites of CMatrix::operator* (0x116E0, standard thiscall,
`ret 8`), 55 copy the product from the caller's own temp (`movaps xmm0, [esp+N]`) and 10 from `[eax]`;
our harnesses read `[eax]` (0x18DA00, 0x15A030). Whatever selects the temp read is a caller-side rule.

**Blanket sweep (2026-10-06, tools/t56sweep.py):** adding `/d2:"-inlT56 -inlfcsw20"` to every driver that lacked it gained nothing: of 454 TUs, 437 were unchanged, 15 would have lost matches, 2 failed to build with it, 0 gained. The game thresholds help only where a specific out-of-line callee decides a convention (as with Rotation here); add the line per driver when a diff shows an inlined callee the game calls, not across the board.

## esc32: a missing zero register is often a register stolen by a wrongly cached global

**Symptom** (about 49 NONMATCHING functions listed in build/esc/zero.txt): the game sets a callee-saved
register to zero at entry (`xor ebx,ebx`) and then uses it for every zero: `cmp al,bl` on bool loads,
`mov byte [x],bl` stores, `push ebx`, `cmp reg,ebx`. Ours puts the zero in EDI, which has no byte form,
so byte compares become `test al,al` and byte stores become immediates. Or ours keeps the constants as
immediates.

**Cause, in the audio_015 cluster** (0x14D5F0, 0x14D8A0, 0x14DB50, 0x1516C0, 0x14F130): EBX was
taken by something the game does *not* keep across calls. That was `g_numLocalRacers`, the bound of
the `for (i < g_numLocalRacers) inCone |= Func_1518F0(i, pos, g_trackAudioConeCos)` loop. The game
reloads it after every call (`mov ecx,[0x73A1C0]; inc edi; cmp edi,ecx`). Ours cached it in EBX,
because LTCG could see that the callee chain (Func_1518F0 -> ClampedDot) writes no memory: the
harness stand-in for ClampedDot 0xFF0E0 was written in plain C. The game's 0xFF0E0 expands the
hand-asm `ClampF` (maxss/minss through stack slots, 0xFF12B). A function that contains `__asm` is
opaque to LTCG's mod/ref analysis, so its callers reload globals after the call. Writing the stand-in
as `return ClampF(d, -1.0f, 1.0f);` (the same body as the real src/net/C_vt_003AC6E8.cpp version)
gave the zero back to EBX, along with all the `cmp al,bl` forms.

**The other half of the evidence:** in the same loop the game keeps `g_trackAudioConeCos` (0x3EC414)
in EBP across the calls (`push ebp; mov ebp,[0x3EC414]` before the loop). The game never writes
0x3EC414: Ghidra shows only reads, and the value is initialised .data. So LTCG knows that no call,
not even an asm one, changes it. The driver had listed it in `harness_escape_cone[]`. A global whose
address escapes through a `void *volatile` array counts as writable by any opaque call, so ours
reloaded it every iteration. Giving it its initial value and taking it out of the escape array fixed
this.

After those two harness fixes only small source-shape fixes were left:
- 0x14D5F0 and 0x14D8A0 copy pos through a `CVec3f p` temp (`params.m_pos = p`, which shows as
  integer-register copies).
- `params.m_20 = 1.0f` is set after the replay branch.
- The HUD-hidden loop is an index loop, `hidden = hidden || (&g_hudHidden)[i * 0x27E0]`. It gives
  `mov edx,count; cmp edx,ebx; jle; mov ecx,ptr`. The pointer-walk form puts count and pointer in
  ECX/EDX swapped.
- 0x14DB50 has no temp: its state byte is stored before the pos copy.
- 0x1516C0 declares `hidden` first (BL) and sets it with `if (hidden || hud) hidden = true;`. This
  form makes `test bl,bl; jne set` jump straight to the `mov bl,1`. The `!hidden && hud` form jumps
  past it.

**Rule:** before you shape the source for a missing zero register, find out what holds EBX in our
build. If it is a global or a param that the game reloads after a call, the problem is the harness:
- a callee that is too transparent. A stand-in in plain C for an original that contains hand asm,
  or any stand-in with no stores, lets LTCG cache across it;
- an over-escaped read-only global.

Make the stand-in as opaque as the original. Expand the same asm helper, or give it a store to an
escaped global. Keep the escape arrays to globals the game actually writes.

**Not explained by this rule:**
- 0x150E80: the entry compare `g_numLocalRacers > 1` pins its constant at entry. With `>= 2` the
  constant 2 takes EBX. The game keeps it as an immediate and gives EBX to 0 after the early return.
  The cause is the constant-choice heuristic, not a stolen register.
- 0x14F130: the game reloads `params.m_sound` from its slot after `Jitter` (0x14A6B0, a plain-C
  member that writes `this->m_randA/m_randB`), but ours keeps it in ESI.
- The frontend candidates in zero.txt mostly come down to conventions or `this` homing (CONV_STACK,
  alignment), not to this rule.

### esc35: tools/standinaudit.py, an audit for both error classes

`python tools/standinaudit.py [--asm|--esc] [--tu src/x/y.cpp] [--all]` (docstring has the details; the
XBE side is cached in build/standinaudit_cache.json and takes ~4 s to build):
- **(1) ASM rows**: harness stand-ins (tied to a VA by a `0x...` comment on or above the definition, or
  by a unique name) whose original contains asm, but whose body is plain C. "Contains asm" means a src/
  FUNCTION body with `__asm` or a call to an inline asm helper (ClampF, Cos, Abs, FloatToInt, ...; the
  dead `if (0) { __asm }` of CONV_STACK_THIS/ASM does not count), or a byte signature in the original:
  x87 transcendental ops (fsin/fcos/fpatan), MMX registers, `fld m; fabs; fstp m`, or
  `movss xmm0,[stack]; maxss/minss xmm0,[m]` (the ClampF shape). ASM = a plain leaf (strong);
  ASM? = plain but calls other harness code; CALLS-ASM = the original calls an asm function directly.
  Stand-ins that call through `g_fp()`, use CONV_STACK_THIS/ASM or call .nogl code are already opaque.
- **(2) NEVER-WRITTEN rows**: escape-array globals (`void *volatile x[] = {&g, ...}`) whose VA (from a
  `// 0x...` declaration comment, symbols.csv or a hex name suffix) no instruction in the XBE stores to:
  every DIR32 reloc into the global's range is decoded with capstone (store / read / address taken).
  Only initialised .data/.rdata counts. A .bss global with no direct store must be written through a
  pointer to an enclosing object (g_worldTime 0x60EA20 and g_numLocalRacers 0x73A1C0 sit inside
  g_world 0x60EA00, whose address is taken 39 times), so those stay escaped (`--all` shows them
  as BSS-NO-STORE).

**Making a stand-in opaque:** `ASM_OPAQUE()` in harness/common/pin.h is `__asm { nop }`. Tested on the
esc32 ClampedDot stand-in (audio_015, 0x1516C0/0x14DB50/0x14D8A0/0x14D5F0): a plain clamp gives
distances 113/90/82/89, `__asm nop` or any other real asm instruction gives 0/0/0/0, and an **empty
`__asm { }` gives 113/90/82/89**: it is not opaque. Use the braced form, because a bare `__asm nop` eats
the rest of the line, including a closing `}`.

**What it found (esc35):**
- Escapes matter. In audio_015, removing the four NEVER-WRITTEN globals g_audio3EC408/40C/410/41C from the
  driver's escape arrays turns 0x151990 into a MATCH (17 -> 0) and improves 0x151B70 (52 -> 23),
  0x151D30 (43 -> 26) and 0x14A710 (228 -> 210), with no other change. That was a scratch-copy test,
  because audio_015 is esc32's TU.
- Removing NEVER-WRITTEN escapes changed no score in corona, physics_002, playercarrumble,
  CB3PostEventComponent, CB3SatNavComponent or crashprops. The globals are read outside call loops there.
- Opacity is not always a win. Making a flagged stand-in opaque can make a caller worse:
  - CB3SatNavComponent::Func_E12D0 (game body has fsin at 0xE168D) costs 0xE1F10 142 -> 156;
  - CVehicle::Func_109BB0 costs 0x11FC60 and 0x11A020 one point each.
  Both were left transparent with a comment. A byte signature only shows that asm is present *somewhere*
  in the original's callee. The caller's source may still be shaped to the transparent stand-in.
  Apply opacity one stand-in at a time, and keep it only where no score gets worse.

## esc33: block placement of returns and shared tails

Candidates: build/esc/tail.txt (layout-only NONMATCHING). Toys: build/agent_esc33/toy/t1-t6.cpp
(`python research/phase4/conventions/run.py build/agent_esc33/toy/t6.cpp -s "?V" --dis`).

- **An early `return K` that the game places at the function end is the else-arm of a wrapping `if`.**
  `if (bad) return false; body;` lays the return block right after the test (`jle` over it, then-arm
  falls through). `if (!bad) { body } else return false;` lays the else-arm after the join, and when the
  then-arm falls through into later code (a switch fall-through into `case 2:`), after everything (game
  `jg <end>`). Evidence: CBootTask::Start 0x12790 (62 -> 3 lines; `if (c) return false; else {..}` and
  `do{}while(0)` stay at 62). The last 3 lines were an escaped global: the game hoists the
  `g_bootKeepView` load above the `m_step` store, so it must not be in the driver's `harness_escape[]`
  (MATCH, app/boottask 17/18 -> 18/18).
- **Nested `if (g_5A375A) { if (IsGameOwner()) X; } else if (host == local) X;` is the inlined
  IsSessionHost helper** (esc23 rule, two more cases): `if ((lobby->IsConnected() || g_5A3759) &&
  IsSessionHost(lobby)) X; else Y;` with `static __forceinline bool IsSessionHost(CLobbyClient *lobby)
  { if (g_5A375A) return lobby->IsGameOwner(); if (host == local) return true; return false; }`.
  Signature: one X block right after the IsGameOwner test, the host==local compare placed later (after the
  common tail, or after X) with `je` back into X. CB3OnlineStage::Stop 0x1ADF0 and BoardShow2 0x8AFF0 MATCH.
  Call IsGameOwner through a pointer (`lobby->`); `g_netSession.m_lobby.IsGameOwner()` is devirtualised
  to an unresolved direct call. Still open with the same shape: flow_019 0x6DE50 (none/owner path),
  C_vt_003ABF34 line 85 (was in flight).
- **A shared handler placed after a specific test = one goto label inside the arm of the LAST test that
  reaches it.** 0x14E780 (types 0,1,4,5 -> handler A after the type==5 test, 2,3,6 -> B after type==6):
  `if (type == 0) goto a; ... if (type == 4) goto a; if (type == 5) { a: A; return; } if (type == 6) { b: B; }`
  gives the game layout exactly. The `||` if-chain puts the handler at the end; seven single `if`s with
  the call written in each keep the FIRST copy (type 0) and jump back. (Still NONMATCHING on the
  convention: flag=ECX/type=EDX in the game.)
- **IL-identical tails are canonicalised; the kept copy is the last one.** In the toys, 12 source forms of
  "loop hit / Right / Up arms ending in the same call" (goto label in the first arm, the call written per
  arm, else-if chain with the call after, `for(;;)`+break, a forceinline wrapper, a named copy of the
  argument, `(int)false` for 0) all compile to the same bytes: one copy of the tail, after the arm that is
  last in source order, earlier arms `jmp` forward to it. When one copy differs at IL level (V1: an
  out-of-line `FlP()->N()`), the remaining identical copies still merge at the last of them.
- **So a game that keeps the EARLIER copy and has later arms jump back into it (sometimes into the middle,
  after shared pushes) was cross-jumped late from copies that were different in the source.** Examples:
  State1 0xAFF30 (Up arm `jmp` back to the hit arm's Play), 0x22520 (case 0 IDLE and error==3 `je` back
  into the case-1 ERROR copy, with the error==3 compare kept: the two case-0 arms were not identical in the
  source, ours are and get merged with the compare removed), 0x649E0, 0x9F7D0. What made them different
  is not known (an inline expansion in one copy only fits 0x22520's "Notify inlined in one arm"). Don't spend
  retries on goto/else-if/per-arm variants for these: they all canonicalise to the same code.
- Not solved: CB3OnePlayerStage::Start 0x1A000 / CB3OnlineStage::Start 0x1A930 (the game keeps two `return false`
  copies, the StartRace one first without `xor al,al`, the delay one second; 14 shapes tried, see the
  annotation), render2d 0x1C6850 (the game tail-duplicates the `spr` tail into three copies, the null path
  as `mov eax,8; mov [eax+0x38],ecx`; every if/else form canonicalises to the same 32-line diff).

## esc34: frame-shape audit and realigning functions with no local

**Tool.** `python tools/alignaudit.py src/<tu>.cpp [...] [--all] [--build]` (or `--list build/esc/align.txt`) reads
the prologue of each annotated target in the original and in the TU's latest harness build
(`build/harness/src__<tu>/case.dll`) and prints the frame class when they differ: `AND-MISSING` (game
`and esp`, ours not), `AND-EXTRA` (ours realigns, game does not), `AND-WIDTH` (-8 vs -16), `EBP`, `PAD` (dead
`push ecx` slot) and `SIZE` (only `sub esp,N`). It reads existing builds, so run `progress.py <tu>` or pass
`--build` first: a stale build shows a frame difference that the current source no longer has (0x96520,
0x15C070 in esc34). The tree-wide run on 2026-10-06: 354 NONMATCHING, 34 AND-MISSING, 11 AND-EXTRA, 2 AND-WIDTH,
52 EBP, 52 PAD, 203 SIZE. Most PAD rows are not alignment: a `push ecx` 4-byte slot against `sub esp,4`, or an
extra callee-saved push that takes the pad's place (0x69340: ours keeps `this` in ESI, the game reloads the
stack slot and pads; same parity, so it is a homing problem, R2).

**Realign with no local (`push ebp; mov ebp,esp; and esp,-8`, often `push ecx`).** A function that is not
entered aligned (a virtual, a callback, `main`, or one whose callers do not align for it) realigns with no
local when it holds *its own* deleted aligned object **and** calls callees that are in alignment mode (W or
NEED). Both halves are needed; which object works depends on the callees:
- `CONV_ALIGN_NEED()` (a deleted double) is enough when the callees realign or are W: 0x4D800
  CB3HUDBoostBar::Update (callees 0x4C390/0x4D310 realign16) MATCH. Try it first: it has no side effects.
- A dead named CVec2, new macro `CONV_ALIGN_OBJ()` (include/core/conv.h; needs core/vec2.h), when the double
  does not realign: 0x8CDB0 C_vt_003ABF1C::Slot0 (with a `switch` for the `sub eax,0; dec eax` dispatch;
  callees 0x8CDF0/0x8D020 are aligned-mode) MATCH, 0xB5A40 C_vt_003AB488::Slot0 (callee 0xB7E60 is an
  aligned-entry EBP frame) MATCH, 0x1C8C10 CRenderTarget::Create (RenderWare callees) frame now right
  (the double did not realign it; an `add esp,0x38` schedule is left).
- A dead CVec2 is a W object under R11: it limited 0x4D310's callee 0x4B1C0 (lost its MATCH with CONV_ALIGN_OBJ
  in 0x4D800; CONV_ALIGN_NEED or a CVec2 inside a callee-free inline helper keep it). Check the TU's other
  functions before keeping CONV_ALIGN_OBJ.
- `main` 0x156400 MATCH needed CONV_ALIGN_OBJ *and* ALIGN_NEED() in three or more of the driver's stand-ins
  for its callees (Init/LoadStep/Update/RenderLoadingFrame): the provider count of R7b (>= 4 W including itself).
  Neither half alone realigned it (also not from an ALIGN_UNTRUSTED_CALL caller).
- Not fixed by an own object (no realign with CONV_ALIGN_NEED, CONV_ALIGN_OBJ or an inline-helper CVec2):
  0x96A90, 0x85840, 0x674A0, 0x97AF0. In the harness their callees are not aligned-mode: shared online/screen
  stand-ins without W (0x97AF0: the real same-TU callee 0x97EE0 lacks its pad because its own stand-in callees
  are not W). The fix goes in the stand-ins (ALIGN_NEED in the callees the original pads for), not the target.
- Game realigns although its only caller aligns at the call (0xF8480 under 0xF8590, 0x1C8C10 under 0x2ECC0):
  the callee is not AE in the game, ours is. Not solved for 0xF8480 (provider/untrusted driver contexts and a
  CVec2 in an inline helper leave ours AE; the body also differs in XMM numbering).

**esc36 follow-up (alignaudit list; per-TU JSON before/after in build/agent_esc36/, no MATCH lost).**
- Same-TU dispatcher callees need their own deleted temporaries: 0x85840 C_vt_003AC0E0::Slot0 MATCH with
  `CONV_ALIGN_NEED()` in Slot0 *and* in both real callees 0x85AC0/0x85DB0 (src/frontend/screens/screens_024.cpp).
  Evidence that the callees really hold one: 0x85DB0's frame went from `sub esp,0x18` to the game's 0x20, and all
  six frames of the TU now agree with the game. The esc34 "fix the stand-ins" advice applies to real bodies too.
- Own object must be a double when a callee has a `this`/register param (R11): 0x97AF0 realigns with
  CONV_ALIGN_NEED in Slot0 + PollPrompt/PollDone + `#define ONL_ALIGNED_CALLEE` in the driver; with
  CONV_ALIGN_OBJ (CVec2) in Slot0 instead, the callee 0x97EE0 lost its register `this` (pushed on the stack).
  Frames now equal; left: PollPrompt's this in EBX (game ESI).
- Driver context: a virtual-only target called *directly* from the harness takes a custom convention
  (0x70CB0: `this`=ESI, no `mov esi,ecx`) and doesn't realign. Emit the vtable (one static instance plus
  stand-ins for the other virtual slots) and call it through a volatile pointer from a non-aligned
  HarnessEntry: 0x70CB0 then realigned exactly (`and esp,-8; sub esp,0xC00`). The rest was body and stand-in:
  a one-case `switch (m_result) { case 2: }` (game `mov esi,[esi+8]; sub esi,2; jne`), `d[0] = d[1] = 2`, and
  the Play stand-in reading `channel` before its W4A aligned-object call (so channel stays in EAX). MATCH.
  A member-function pointer to a virtual gives a vcall thunk (`??_9@$BA@AE`), which doesn't emit the target.
- 0xED960 C_vt_003AB590::Slot0 frame right after ALIGN_NEED in the 0x1C3380/0x1C34A0 stand-ins (alignscan
  lists them as ebp8 callees) and moving the driver's aligned frame + ALIGN_PROVIDER out of HarnessEntry
  into a noinline helper. Left: a 6-instruction load schedule (permuter candidate).
- Not solved: 0x96A90 (own double/CVec2 + ALIGN_NEED in both direct callees 0x8A730/0xCAD00 + virtual call: still
  plain; only 3 W candidates, the 4th is an indirect call), 0x674A0 (ALIGN_NEED in the 0x828F0/0x82FC0
  stand-ins + double/CVec2 own: no realign, CVec2 again cost 0x67420), 0x76110 (realign16 sub 8 under
  aligned callers; a dead CVec4 with a value only removes our pad), 0xC3370 (AND-EXTRA; a CVec4-framed noinline
  caller still pushes `this` on the stack, which breaks the call parity; +ALIGN_PROVIDER cost 0xC40C0).

## esc37: wrong `this`/param register is usually a symptom (2026-10)

Triage of 45 "this/param in the wrong register" NONMATCHING functions (build/esc/thisreg.txt). Most are not
convention problems at all: the register follows from something else, and fixing that something moves `this`.

- **Callee-saved param pushed instead of arriving direct = the body needs that register for a temp.**
  CAudioStream::Init 0x1CE3B0 (game: buffer direct in EDI, never saved): ours put buffer on the stack and used EDI
  for `size - 0x40800`, computed twice. One `int data = size - RING - HEADER;` local (after the `m_packets`
  store) plus declaring `DSSTREAMDESC desc` before `WAVEFORMATEX format` (zeroing order, EAX/ECX) freed EDI and
  the convention followed: MATCH. Its caller CAudioStreamPool::Init 0x1CE050 then MATCHed with CONV_STACK on
  device/buffers and `buffers + i * size` instead of `buffers += size`: the indexed form lets the compiler load
  `buffers` (and push EDI) only inside the `count > 0` guard, as the game does.
- **Scratch `this` in ECX instead of EAX = the body's byte temp wants AL.** CMusicPlayer::Func_153230 0x153230:
  the game's `not cl; movzx ecx,cl; shr ecx,4; and ecx,2` is the compiler's form of
  `if (bits & 0x20) x = 0; else x = 2;`. The hand-written `((unsigned char)~bits >> 4) & 2` gave AL temps and
  moved `this` to ECX. With the if/else (and the stream sub-object as one pointer local, game `lea esi,[eax+8]`)
  it MATCHes; the driver also had to call it on the global object (`g_musicPlayer.Func_153230()`, game
  `mov eax,0x4115E8`) instead of through a cast pointer.
- **this/local swapped between ESI and EDI = an unpinned standard-convention stand-in.** CVehicleAudioAI::Init
  0x1357E0: the driver's InitCommon stand-in (game: `mov ecx,esi` + 3 pushes, ret 0xC) was not pinned, LTCG gave
  it this=EDI, so the caller homed `this` in EDI. PIN_METHOD on the stand-in put this=ESI, bank=EDI as in the
  game. (Body still NONMATCHING: found-slot addressing.)
- **An out-of-line header-inline callee that keeps EDX alive in the game.** CLayeredLoop::Start 0x152330: the
  game passes `sound` in EDX and keeps it across the out-of-line `CSoundParams()` (0x1CD180). Our
  `#pragma inline_depth(0)` copy is a COMDAT, which callers treat as clobbering all scratch (R6b), so sound
  arrives in EAX and is copied. Experiment (reverted): making the ctor a declared-only member with a plain
  definition in the driver gave Start MATCH. The game's CSoundParams ctor is expanded inline in ~40 functions
  and called out of line from 17 sites, so it is an inline function whose out-of-line copy LTCG still knows the
  clobbers of. R6b (SetBox) is the opposite case; what separates them is open. Thresholds alone
  (`/d2:"-inlT56 -inlfcsw20"` without inline_depth(0)) inline the ctor and do not reproduce it.
- Not solved, body-shaped: DvdDevice::NextRequest 0x1B3CD0 (the game reloads m_numFiles/m_next into a register
  every iteration under pressure; tried index, walk, volatile and start-local forms: 32+ diffs) and
  CAudioGame1150::Init 0x14B3D0 (this is already ESI direct; left are a separate `xor eax,eax` for 0x514/0x518
  and the XMM3 hoist; an inline member Clear() for the pair is merged into the BL zero).

## esc38: "XMM numbering only" diffs that were not register ties

esc38 took the 50 NONMATCHING functions whose note says the diff is only/mainly XMM numbering
(build/esc/xmm.txt) and looked for the cause outside the register allocator. Two were matched,
both by fixing something that the note did not mention; the pure ties stayed unsolved.

- **`x * -c + d` is folded to `d - x * c`.** VC rewrites a multiply by a negative constant followed
  by an add, written in one expression, into `movss d; subss` with the positive constant
  (lab: `p->x = (p->y - a) * b * -0.2f + 1.2f` gives `mulss [0.2]; movss xmm1,[1.2]; subss xmm1,xmm0`;
  the same with an inline `a + (b - a) * t` lerp helper). It keeps `mulss [-c]; addss [d]` when the
  product and the add are separate statements (`float s = x * -c; s + d`, or `s *= -c; s += d`).
  The folded form holds one more value in a register, which re-homed every XMM in 0xC4450
  (C_vt_003AB4B0::Animate). Its .rdata also showed the source: 0.20000005 and -0.20000005 are
  `1.2f - 1.0f` and `1.0f - 1.2f`, not the literal 0.2f (0.2f is 0.20000000). The function is a lerp
  between literal end points: `LerpF(a, b, t)` in core/maths.h (`d = (b - a) * t; return d + a;`),
  with colour.w stored after the lerp and g_fe_5704D4 read directly instead of through a local
  (the local made the entry load the end time before m_time). That gives a MATCH. The harness masks
  constant addresses, so it does **not** check constant values. A wrong literal (0.2f instead of
  1.2f - 1.0f) passes the harness and only fails the final link. To find candidates,
  `python tools/oddconst.py 0x<va>...` lists the .rdata floats a function uses
  that are not the nearest float of a short decimal. Over all NONMATCHING functions most are unit
  factors (13.4112 = 30 mph in m/s, 180/pi). 0x2EF90 (0.8164290 + 0.1835710 = 1) and 0x313E0
  (-0.429043) look like folded literal expressions.
- **A wrongly escaped read-only global changes XMM homes.** 0x135740 CSoundMgr::SetSfxVolume had
  "XMM0/XMM1 swapped between the clamped volume and the products". harness/audio/soundcore.standins.h
  escaped g_sfxGainCScale (0x3EC424, .data 0.3). The game only reads it (5 reads, no write and no
  address taken: build/standinaudit_cache.json). Removing it from the escape array gives a MATCH with
  no other change. Escaped, the load cannot pass the `m_sfxGain` store, so the product is computed
  after it in a different register. tools/standinaudit.py `--tu` missed it because it only scanned
  harness files named after the TU. It now also follows their `#include "..."` harness headers.
  Removing five more NEVER-WRITTEN escapes changed no status (C_vt_003AD188, C_vt_003AB578,
  carstats, game_010, strikeout). They were kept because the build is more faithful without them.
- **Two-value ties are robust in VC7.1 (lab, build/agent_esc38/lab).** For `a = g1; ...; b = g2;
  store b; if (a != -1) z = a + b;` the operand order of `a + b` vs `b + a`, the store order,
  declaration order, inline getters, an inline Add helper, `+=` forms and a ternary all compile to the
  same bytes (ICF folds them). The value whose first use is a store (b) gets the lower register and
  the sum. One more use flips it (an extra `m_38 = duration` gives duration XMM0, but the sum stays
  in now's register). So a pure tie like 0x169490 cannot be steered by order. Something
  in the game's function must differ: an extra use, a store of the other value, or an aliasing
  barrier. Neither /Op, /Ob2, /Oa nor /Ow changed 0x169490.

## esc39: one helper both expanded and called = two definitions (CSoundParams / CgsSoundParams, 2026-10)

The sound-parameter block's default constructor is expanded inline in ~110 game functions and called out of line
(`lea eax,[params]; call 0x1CD180`) at 17 sites in 16 functions (audio_003/014/015/018, vehicleaudio, C_vt_003AD188).
Earlier notes treated this as an inliner choice (wave3-audio "whole-program inliner", esc37 merge item) and forced
the calls with `#pragma inline_depth(0)` or a `noinline` helper. That never matched where the caller keeps a value
in a scratch register across the call: CLayeredLoop::Start 0x152330 keeps `sound` in EDX, UpdateGearSound 0x136C50
the voice in EDX, Func_150480 XMM3/XMM4. A COMDAT copy of a header inline is treated as clobbering everything (R6b).

**Evidence that it is not the inliner.**
- The split is per caller function, never per site: no function has both an expanded copy and a `call 0x1CD180`
  (build/agent_esc39/sites.py: scans .text for the 15.0/50.0 constant references and the E8 calls).
- No threshold reproduces it. In the audio_018 harness the inline constructor stays expanded in Start even at
  `/d2:"-inlS0 -inlT10 -inlfcsw0"`: its cost is under the S+5 fast path, so the threshold test never runs.
- 0x1CD180 sits in the middle of the cg1 audio-engine module, between CVoice::SetMixLevels 0x1CD0D0 and
  CSoundPlayer::Init 0x1CD200, not at a module head where a COMDAT copy would go. Its callers know its real
  clobbers (EAX, ECX, XMM0-XMM2), as for any plain LTCG function.
- An `inline` definition in only one .cpp is not a way out: an unreferenced inline function is not emitted, so
  the out-of-line references fail to link (LNK2001). If that TU also references it, the other TUs expand it at
  any threshold.

**Structure (include/audio/soundparams.h).** There are two types with the same layout:
- `CSoundParams` keeps the inline constructor and is used by every caller that expands the defaults.
- `struct CgsSoundParams : CSoundParams { CgsSoundParams(); }` declares a plain constructor, defined once in
  src/cg1/audio/audioengine.cpp at 0x1CD180. It reaches the base through a protected empty `CSoundParams(NoInit)`,
  so no inline stores come with it.

Under /Ob1 a plain function is never inlined across files, so every `CgsSoundParams params;` is the out-of-line
call. The derived type converts implicitly to `const CSoundParams *` for Play/SetParams, so call sites do not change.
Harnesses link the body through `harness/<tu>.cgsparams.cpp`, which includes harness/common/cgssoundparams.h. The
audioengine driver calls it in `case 199` so that 0x1CD180 stays a target.

**Results (harness, per TU before -> after):**

| TU | before | after | functions |
|---|---|---|---|
| audio_018 | 0/3 | 1/3 | Start 0x152330 MATCH (no inline_depth). UpdateLayer 0x152400: 41 diffs, this/layer swapped (see below). |
| vehicleaudio | 13/21 | 14/21 | UpdateGearSound 0x136C50 MATCH. UpdateVoiceC 0x137D90 went from 5 diffs to 1 (it also needed the `(va, racer)` parameter order). |
| audio_015 | 19/44 | 19/44 | Func_150480: 71 -> 54 diffs (XMM3/XMM4 now live across the call; m_volume/m_20 stored before FindBankSound). The disabled 0x14FC80/0x14FE60 no longer cost 0x14FC30. |
| audio_003, audio_014, C_vt_003AD188 | | | No change (0x13E910 still MATCH without inline_depth). |
| cg1/audioengine | 55/78 | 55/78 | 0x1CD180 MATCH, as a plain function. |

UpdateLayer 0x152400 also needed ClampF (the game's one-asm-block clamp) in place of a local MinF(MaxF()) Saturate,
the sample-rate `if (layer == 0)` arms stored straight into `params.m_frequency`, and
`m_volume * gain; params.m_volume *= life`.

**General rule.** Suppose a helper is expanded in some functions and called out of line in others, and three
things hold:
- the split is all or nothing per caller;
- the out-of-line callers keep EDX or XMM3+ alive across the call;
- the helper stays expanded under `/d2:"-inlT10"`.

Then the original had two definitions: a header inline, and a plain function with the same body in the TU at the
call target's address. Give the plain one its own name or type (a derived type for constructors) and use it at the
out-of-line sites. Do not use `inline_depth(0)` or a `noinline` stand-in: both are COMDAT-like and clobber all
scratch registers.

### esc40: finding the other dual helpers (tools/dualhelpers.py)

`python tools/dualhelpers.py` lists every small callee (calls.csv, size <= 0x140, >= 2 callers) whose callers keep a
scratch register the callee does not write (ECX, EDX, XMM0-7) alive across the call: read after the call before any
write (linear scan to the next call/ret/jmp; `push ecx` slot reservations and the merged destination of
movss/cvtsi2ss/sqrtss are not counted as reads). `keep` > 0 means the callers know the callee's real clobber set, so
it is a plain function, not a COMDAT copy of a header inline (R6b). `--va 0x.. -v` lists every caller. On
0x1CD180 it reports keep=12 of 16 callers (EDX:6, XMM3:8, XMM4:4), the esc39 evidence.

Every HEADER_INLINE / "out-of-line copy" in src/ was run through it (build/agent_esc40/oolkeep.txt). The maths block
0x114E0-0x11FA8 and app_001's 0x13B80-0x13E50 (Min, Max, CVec4 operators, Normalise 86 callers, CMatrix::operator*
41, Length 30, Dot 32, TransformPoint 50, ...) all have keep=0: they behave as COMDAT copies, and the
`inline_depth(0)` that calls them out of line is the right model there. Five did not:

| plain copy | callers (keep) | kept | inline twin | outcome |
|---|---|---|---|---|
| 0x194400 CRaceProgress::GetLapProgress (score.cpp) | 1 (1) | XMM5 | LapProgress (racers.h) | 0x194400 MATCH; 0x164200 keeps the first result across the second call now; its convention (e=EAX, rec on the stack, aligned frame) still differs |
| 0x0211B0 CPad::ClampedButton16 (app_006) | 1 (1) | XMM2 (0.1f) | Button16 (input.h; expanded in 0x51230) | 0x211B0 MATCH; the 0.1f reload in 0x117F90 is gone (it has other, unrelated diffs) |
| 0x019900 CPadRepeat::Update (game_009) | 1 (1) | EDX, XMM5 | UpdateBody (input.h; 4 non-repeating sites in the same caller) | 0x19900 MATCH; 0x19A10 now gets pad in EDI, EBX=0 and EDX kept across the 5 calls as in the game (was pad on the stack); left: one clamp's XMM numbering |
| 0x1587E0 GetLayoutPoint (camera_003) | 2 (1) | XMM1, XMM7 | expanded in camera_004 / CB3SatNavComponent | not done (CB3SatNavComponent was in an in-flight batch) |
| 0x1C68C0 CFeTexDict::Free | 87 (5) | XMM0-4 | FreeInline (feheap.h) | already modelled as two definitions (W4D) |

WStrCpy 0x1B2DF0 has keep=0 (its 11 callers hold nothing live across it), but it sits mid-module in string_001 and is
also expanded (WStrFormat and others), so it is modelled the same way: a plain `WStrCopy` (cg1/wstring.h, defined in
string_001.cpp). That removed `inline_depth(0)` from 0xAEE30 and the `/d2:"-inlT56"` HARNESS-LINK from render2d_005,
with no change to any result (0x1B2DF0 MATCH). With keep=0 a plain function and a COMDAT copy give the same caller
code, so either model is fine; prefer the plain one, since `inline_depth(0)` also pushes every other helper out of line.

Note: a mixed split inside one caller (0x19A10 calls 0x19900 and expands the same body) is not a counter-example. Once
there are two definitions, the source can call either one at each site. Also, a "module head" position (0x19900,
0x211B0) does not prove a COMDAT copy. A plain function can be the first one defined in its TU. The clobber evidence
decides.

## esc41: consolidating dual helpers, shared inlines and stand-in audits (2026-10)

- WStrCopy 0x1B2DF0: every one of its 17 call sites (callers list from `xbedis --callers`) calls the plain
  function, including the tail-merged ones in FormatGoalText 0x81BB0 (3 calls cover 13 source copies).
  awards 0x5A010, screens_021 0x81BB0 (inline_depth(0) region removed), C_vt_003ABF04 0x8A340, CB3HeadingComponent
  0xC8CD0 and score_003 0x17A720 now call WStrCopy; statuses unchanged (0x17A720 stays MATCH with a plain
  WStrCopy stand-in, harness/score/score_003.wstr.cpp). The awards-only alias WStrCpyEnd is gone.
- GetLayoutPoint 0x1587E0 is the plain twin GetLayoutPointAt (camera_003.cpp), used by 0xE0080 (4 calls) and
  0xE1F10; 0xE1AF0 keeps the header inline. Statuses unchanged (0x1587E0's `shl ecx,2` index form is still
  open: the plain definition compiles like the COMDAT copy did).
- IsSessionHost: one `__forceinline` template in include/net/sessionhost.h replaces five static copies
  (gamemodes_009/011/013, worldtime, C_vt_003ABF04) without status change, and improves flow_019 0x6DE50
  (score 276 -> 243); C_vt_003ABF34 0xA41B0 stays MATCH with it. The template takes the lobby pointer
  (CLobbyClient, or the game modes' CLobbyIface view) so IsGameOwner is called through it (no devirtualising).
- Stand-in audit (standinaudit.py): of 26 single-TU ASM stand-ins given ASM_OPAQUE(), all were status-neutral
  except CB3AICar (0x170820 lost), and `--score all` showed 0x1204C0 stand-ins worse in gamemodes_007,
  vehicle_001, vehicle_005 too: Func_1204C0's original is not opaque in the way ASM_OPAQUE models (left plain).
  Escape drops: kept audio_020 (0x1554A0 36 -> 18) and the neutral ones; reverted g_sfxAltMixer (ABED4 0x83500
  worse), g_fe_406EC0/C4 (AB518 0xC3370 worse), g_audioBufA (gameobj 0x16D00 worse).
- 0x2EF90 literals: 0.0399438f/0.960056f/0.183571f were not the .rdata values (0x3D239C13, 0x3F75C63F,
  0x3E3BFA08); 9-digit literals now. 0x313E0's -0.429043 is `L * -c1` folded and already right.

## esc43: re-enabling disabled bodies without losing a neighbour's MATCH (2026-10)

Bodies kept under `#if 0` / `-D` guards because defining them regressed a matching caller or callee. Three causes
found; per-TU before/after JSONs are in `build/agent_esc43/` (no MATCH lost in any TU touched).

1. **A flag that lives across an unrelated call steals a callee-saved register, and with it the callee's
   convention.** 0x14FC80 / 0x14FE60 (audio_015) declared `bool inCone = false;` before `if (g_game.IsShowingReplay())`;
   it lived across that call in BL, so LTCG homed `pos` in EDI and gave the functions this=ECX, pos=EAX. The caller
   0x14FC30 then set up its tail calls differently and lost its MATCH. With the flag declared inside the replay block
   (and the shared `m_priority = 3; Play` tail reached by `goto play` from the cone arm, the 0x14ECB0 shape), the
   bodies get this=EAX, pos=EBX as in the game and 0x14FC30 keeps its MATCH (audio_015 19/44 -> 19/46). The game's
   flag is in AL, merged with Func_1518F0's return value. Rule: when a callee's convention comes out wrong only
   because a param's home register changed, look for a local whose live range crosses a call the game's version
   doesn't cross (bools initialised early are the usual one) and narrow its scope.
2. **A forced-alignment object in the caller's own body re-homes the EBX parameters of its callees (esc15's open
   condition, partly answered).** Enabling 0x1318F0 (physics_002) moved PartProbeExtents 0x131780's EBX `out` to
   the stack (`push ebx; mov ebx,[ebp+8]`) and lost its MATCH. 0x1318F0 held two `CMatrix` locals (forced 16
   alignment), copied `m_050 = ModelPartMatrix(&m2, 2)->row[3]` (a CVec4 copy) in its own body, and the driver
   helper had a CVec4 local + ALIGN_PROVIDER. Any one of the three re-homed EBX. With all three removed (a plain
   4-byte-aligned 64-byte matrix slot `SPartMatrixSlot` (the RwMatrix layout), the row copy in a `static inline
   CopyAnchorRow`, and a plain driver helper), 0x1318F0 still realigns (`and esp,-16`: it is a provider for its
   realigning callees, R7b), its zero register moves to EAX as in the game, and 0x131780 keeps EBX direct and its
   MATCH (physics_002 13/51 -> 13/52; 0x1318F0 score 48 -> 39). This is R11's pre-pass applied to EBX: a forced-
   alignment object that lives only in an inline helper calling nothing doesn't count. Not explained by it: 0x10E690
   holds a CVec4 passed by address to the out-of-line Dot 0x13C60 and still calls 0x10EC10 with `this` in EBX
   directly; so "forced-alignment object in the body" is sufficient in our harness but the game has exceptions.
   Same class, not yet retried: 0x10E690 -> 0x10EC10 (crashprops), 0x171A10 -> TargetSpeedA/B (ai_016),
   0x111CD0 -> 0x112170 (surfaces), 0x12BEB0 (physics_002), 0x128680's EBX `out` (its other callers).
3. **A callee that touches no memory lets the caller move its stores above the call.** 0x1BCA20
   LobbyTranslateError's real body (a compare tree returning constants: a harness MATCH) makes LTCG schedule
   LobbyGameCallback 0x1BAF10's `client->m_failed/m_busy` stores before the call (client kept in EDX, zero moves to
   EBX); the game stores them after it, keeping zero in EDX across the call. Stand-ins reading a volatile global
   (`g_errBase >> code`, `g_errBase + code`) reproduce the game; pure stand-ins that get inlined, and a compare
   against a volatile, do not (the last for an unknown reason). So the game's LTCG did not treat 0x1BCA20 as
   memory-free; the cause is not found and the body stays disabled. (Solved in esc95, section "esc95" below: the
   summary is taken before optimisation; a reference read of the local result reproduces it.) Lesson: R6's "memory side effects are part of a
   stand-in's interface" applies in reverse too: a real body can be *more* transparent than the original was.
4. **(esc44) The EBX re-home is decided by the *pre-inlining direct caller*, so a forceinline call wrapper with no
   aligned object of its own escapes it; this explains rule 2's game exceptions.** 0x10E690 (crashprops) keeps
   CVec4 temporaries and an `and esp` frame in the game and still passes 0x10EC10's `this` in EBX. In our harness any
   16-aligned value in 0x10E690's body re-homes it: a CVec4 local passed to a noinline function, a CVec4 used only by
   inline SSE, and even a pure `__m128` expression with no named object (variants in `build/agent_esc44/v*.txt`).
   Removing every vector from the body keeps the 0x10EC10 MATCH; moving the vector code into a forceinline helper
   that *also* makes the 0x10EC10 call does not. What works is calling 0x10EC10 through `static __forceinline void
   CrashStartPart(dyn, vel, rng, limit) { dyn->Func_10EC10(...); }` from the unchanged body: 0x10EC10 keeps its MATCH,
   0x10E690 keeps its aligned frame, CVec4 temporaries and out-of-line Dot/TransformPoint calls. The same wrapper
   (`CarHit112170`) re-enabled 0x111CD0 (surfaces) without costing 0x112170's EBX `player` MATCH. Limits:
   - the wrapper must actually inline: `#pragma inline_depth(0)` keeps even `__forceinline` out of line (it then is a
     separate function; check the map). 0x111CD0 needed `inline_depth(0)` to keep CVec4::Normalise (0x11640) and the
     negation (0x11570) out of line, so it now uses `inline_depth(1)` and calls those two through member pointers,
     `(dir.*(&CVec4::Normalise))()`, which stay out of line at depth 1. (In ai_016 the member-pointer form cost two
     MATCHes, 0x1781C0 / 0x1754B0, probably as an address-take edge (R7c); there the plain call stayed out of line.)
   - it covers only the wrapped edge. When the EBX callee is reached through other direct callees (0x12BEB0 ->
     0x12AD10 -> 0x14ECB0), wrapping 0x12BEB0's own 0x14ECB0 calls is not enough; remove the aligned objects from the
     body instead (rule 2): the two `CDebugBox` locals passed to GetBox became plain 32-byte slots and the moved-test
     CVec4 went into a forceinline helper that calls nothing. Both were needed; the function still realigns. Result:
     0x12AC70/0x12ACC0/0x12AD10 keep MATCH, 0x12BEB0's 0x14ECB0 calls now pass pos in EBX as in the game.
   - two levels down works the same way: 0x171A10 (ai_016) re-homed TargetSpeedA/B's EBX `this` through the out-of-line
     UpdateTargetSpeed; the cause was the single CVec4 member copy `m_7b0 = *(CVec4 *)(self + 0x770)` in the body.
     Moved into a forceinline helper that calls nothing, all four MATCHes come back and 0x171A10 is at 10 diff lines.
   Practical order for a disabled body that re-homes a neighbour's EBX: (a) wrap the direct calls to the EBX callee in
   a forceinline wrapper; (b) if the callee is reached through other callees, move the body's aligned objects into
   forceinline helpers that call nothing and turn by-address aligned locals into plain slots.
5. **(esc43_traffic) Rule 4 works for transitive subtrees too when the wrapped edges are the roots.**
   CB3TrafficSystem::Update 0x1A20F0 (trafficmodels) keeps its game shape (`and esp,-16`, the CTrafficRacer view[]
   and a CVec4 temporary). Called directly, it re-homed four EBX parameters below it: AdvanceLink 0x1A5C70's link,
   UpdateLinks 0x1A5880's loop counter, StepLinks 0x1A5FE0 (via UpdateRacerSection -> UpdateTrafficSections) and
   ReleaseCar 0x1A3970 (via StepSectionLoad): 29 -> 25. Calling only its three TU callees StepSectionLoad,
   UpdateRacerSection and UpdateLinks through `static __forceinline` wrappers (no aligned object in them) kept all
   29 with the body unchanged. So the alignment mode that re-homes EBX enters a subtree at its root edge, and the
   root's pre-inlining caller decides it; wrap the roots, not the leaves (the other direct callees, out-of-TU
   stand-ins, did not need wrapping).
6. **(esc43_traffic) A register param that lives only to the first compare is a register param only while it
   outranks the function's entry constants.** RunLink 0x1A6070 (link=EBX, node=EDI, pos=EAX copied to ESI,
   point=EDX) came out with link on the stack (StepLinks lost its MATCH) until the body followed the game: the two
   in-loop CRandom steps are the inline `(float)(unsigned)rng.Int() * g_breakerRandScale` (only the third is a call
   to Float 0x48760), the GetTypeInfo arm for the spawn keys exists, the rate sum is not unrolled. Then link and
   node were right but `pos` went to the stack: the entry zero (key2, key3, weight2, the null path: four zero
   stores) took ESI. Writing `lo = pos < point ? pos : point; hi = pos < point ? point : pos;` (four uses of pos)
   instead of one if/else (three) gives pos ESI, the zero falls back to EAX as in the game, and StepLinks MATCHES
   against the real body. A probe that removed the null-path zero store moved the zero to EAX but left pos on the
   stack, so it is the use count of pos, not the zero alone. When a callee's real body moves one of its register
   params to the stack, count that param's uses against the entry constants and loop-invariant values competing for
   the same callee-saved register.

## esc44_parked: four parked bodies, one enabled (2026-10-11)

Report build/reports/esc44_parked.txt; probe diffs in build/agent_esc44p/.

1. **esc43 rule 4 applies to a stack-`this` aligned caller with register-convention leaf callees.** ShowResults
   0xA9D10 (C_vt_003ABE74; `and esp,-16`, CVec4 colour copies, this on the stack) cost SetRowHeader 0xAB130 /
   SetRowLabel 0xAB240 / SetRowCount 0xAB2A0 their register `this` (they went to stack `this`, ret 4) when it
   called them directly. Calling them through `static __forceinline` wrappers (no aligned object) under
   `#pragma inline_depth(1)` (was 0, which keeps forceinline wrappers out of line) kept all three MATCHes on the
   first build: TU 9/14 -> 9/14 with ShowResults harness-visible.
2. **A shared literal constant can join two regions into one callee-saved web and so move a register param.**
   DrawScrapes 0x453F0 (sparks): the game has count=EDX and the constant 1 in ECX for the inlined
   RwXbSetRenderState dirty stores of the blend switch only (the loop's `(float)(j & 1)` is `and eax,1`). Ours keeps
   1 in EDI from the switch into the inner loop (`and eax,edi`, `mov edi,1` re-materialised at its end), the
   switch's scratch registers shift and count arrives in ECX, so the caller CScrapeMgr::Render 0x44E70 sets up
   `mov ecx,edi` instead of `mov edx,edi`. Probe: reading the mask from a volatile instead of `1` gives the game's
   guard (`mov al,[g]; mov ecx,1; test cl,al`), count in EDX and the Render MATCH back (sparks 9/11). `(unsigned)j % 2`
   folds into the same web. No source form yet that keeps `and eax,1` and splits the web; body stays B3_MVP.
   When a callee's register param lands in the wrong scratch register, look for a constant that the game
   keeps in a scratch register over a short region and ours keeps in a callee-saved one over a longer one.
3. **ESI/EBX swap of `this` with a zero register in the game.** Func_1659A0 0x1659A0 (race_001): the game has
   this=ESI, best / constant 4 / zero in EBX (`xor ebx,ebx; cmp [esi+0x20],ebx` before the timer block, the zero
   stored to timer+0xAA0 and flags+0xC24), ws in EDI. Ours has this=EBX and the same scratch values in ESI with
   immediate zero stores, so Update 0x165940 passes this in EBX (19/41 -> 18/41). Same family as esc50 (a
   callee-saved zero needs enough zero stores): the inlined FlowTimerStart / m_flags=0x80 shape probably has
   fewer zero stores than the game's. Not fixed.
4. LobbyTranslateError 0x1BCA20 rechecked: with the real body 0x1BAF10 schedules the call after the two stores
   (the call is pure and sinks to its use) and homes zero in EBX; the game calls first and keeps zero in EDX.
   esc43 rule 3 stands; no new cause found.

## esc51: the "inline-operator temporaries" frame class is inline helpers with reference parameters (2026-10)

Cluster: the 11 esc47 functions whose game frame is larger than ours by CVec2/CVec4 temporary slots
(0xD5F30, 0x1C1250, 0x1C3DB0, 0x1C4FA0, 0xCF820, 0xB7E60, 0x585B0, 0x55400, 0xF9410, 0xC7CF0, 0x5DD40).
Report build/reports/esc51.txt; labs in build/agent_esc51/.

**The CVec2 operator definitions are not the cause.** Lab: `build/agent_esc51/v2.h`, force-included with
`/FI` so it replaces core/vec2.h in the whole harness, `/DV2V=n` picks the shape; scored on 0xD5F30
(baseline 50): 1 `return CVec2(x+o.x, ...)` (RVO) 92; 2 user copy-ctor 88; 3 user `operator=` returning
a reference 107; 4 copy-ctor + operator= 178; 5 free functions by const& 50 (identical code); 6 by-value
operands does not compile (C2719: align(8) formal parameter); 7 `__forceinline` 50 (identical); 8
compound `+=` members with binary forms built on them 109; 9 user `operator=` by value 107. The current
header (`CVec2 r; r.x = ...; return r;`, implicit copy) is the only shape at the baseline, so keep it.

**The cause: an inlined helper whose parameters are references or pointers.** An object bound to a
reference (or whose address is passed) to an inline function lives until the end of the full-expression,
i.e. across the whole expanded body. So the arguments keep their own stack slots, and the operator
temporaries inside the body are given different slots. Written as plain statements in the caller, the
same temporaries die at each `;` and the allocator packs them into one slot.
- **0xD5F30 SlideBars** (C_vt_003AB598.cpp): the game's two-slot alternation (op* and op- results at 0x8,
  the size copy at 0x18 for the top bar, then the other way round for the bottom bar) and the `off` copy
  at 0x10 are what an expanded `CFeSprite::Place(anchor, pivot, size, colour, Draw2DSprite)`
  (frontend/C_vt_003AB5D8.h, `pos = anchor - sz * pivot`) produces. With Place called with named
  block-scoped anchor/pivot/size locals, the frame (0x10 -> 0x20) and every stack slot equal the game
  (score 50 -> 22). Left: two hoisted constants swap XMM registers. The out-of-line
  CFeSpriteDef::SetupRect (0x1C18A0) made inline gives the same result, so Place is used (no header change).
  Calling Place with temporaries (`Place(CVec2(0,0), CVec2(0,1-phase), ...)`) gives the same frame but moves
  the phase parameter from XMM4 to XMM5, which costs the caller 0xD6070 its MATCH. Use named locals.
- **0x585B0 CB3HUDScore::Refresh** (hud_012.cpp): the bar set-up `pos = org - half; size; colour;
  draw = HudDrawBar` is the same helper. `size * pivot` with pivot (0.5, 0.5) is constant-folded to
  (95, 13.5), but it is still stored and copied through the `off` slot. A new header inline
  `CHudSprite::Place` (hud/hudwidget.h, the HUD twin of CFeSprite::Place) gives the game's frame 0x2C
  (was 0x1C) and its pivot/off/size slots (score 188 -> 142). Left: Max/Min calls and the inverse-width
  scheduling.
- **0xC7CF0 FeArrowDraw / 0xF9410 DrawFeIconSprite** (partial, not applied): the game builds the matrix as
  (co, -s), (s, co) and **(0, 0)** temporaries, all live together, and copies them into m. Only then does it
  overwrite m.t with pos + half. So m starts as a pure rotation from an inline helper that takes three rows
  by reference. A `CMatrix2D(const CVec2&, const CVec2&, const CVec2&)` constructor gives the game's frame
  0x40 (from 0x38), but MSVC evaluates the arguments right to left, so the row order differs. A free
  `Set2D(m, x, y, CVec2(0,0))` followed by `m.t = ...` is 160 -> 155. Not applied: header and source restored.
- Tried with no effect: binding the Vec4Min operand as a temporary instead of a named `tint` (0x1C3DB0,
  0xCF820: unchanged), and `CVec4 colour; colour = LerpDirect(...)` (0x5DD40: 218 -> 219).
  0xCF820's frame is *smaller* in the game, so it isn't this class.

**Recipe.** If the game's frame is larger and its temporaries alternate between two or three slots, look
for a known inline helper with the same store sequence:
- `pos = anchor - size * pivot; size = ...; colour = ...; draw = ...` is Place;
- the 2D matrix rows are the case above.
Call the helper with named locals in a `{ }` per call. Don't change the operator header.

## esc47: frame SIZE (`sub esp,N` off by 4..0x60) (2026-10)

Cluster: 49 NONMATCHING functions from `build/esc/frame.txt` whose frame size differs from the game's while the
body is close. Labs in `build/agent_esc47/lab{1..4}.cpp` (run with `tools/harness.py <lab> --dump Fn`); variant
files `build/agent_esc47/v*.txt`. esc46 owns slot *order*; this section is only about how many bytes are reserved.

**Rule 1 (proved): VC7.1 packs the stack slots of address-taken locals by lexical scope, not by live range.**
- lab1 FnA: two CVec4 locals at function scope, disjoint lifetimes, each passed by address to a noinline callee
  that keeps the pointer: `sub esp,0x20` (two slots). FnB, the same two in sibling `{ }` blocks: `sub esp,0x10`
  (one slot). FnF/FnE (a 32-byte struct then a CVec4): 0x30 at function scope, 0x20 in blocks. FnG (one in each
  arm of an if/else): shared.
- lab2 FnH: an address-taken local inside an *inline function* expanded twice shares one slot (the inlined body is
  a scope). FnI: a loop-body local never shares with a later function-scope local (the function-scope one lives
  for the whole function).
- lab4 (CVec2): function-scope escaping u/d `sub esp,0x14` (2 slots), sibling blocks `sub esp,0xc` (1 slot).
- Locals that are *not* address-taken (or don't escape) are packed by live range/SRA: moving them between scopes
  changes nothing (0xD5F30: hoisted, scoped and expression forms all kept frame 0x10).
- Temporaries end at the `;`, so the temporaries of different statements share; a named copy (`CVec4 t = Make()`)
  is a function-scope local.
- Practical: game frame *smaller* by k*16 (or k*8 for CVec2) -> put the address-taken locals the game packs into
  the narrowest `{ }` / if-arm / loop body (they are usually the ones only used in the first part of the
  function). Game frame *larger* -> one of the game's locals lived at function scope (hoist it, or reuse one named
  variable for two values).
- Applied: **0x1868A0** FxHitSparks (corona.cpp): p/pose/vertical in a block -> frame 0xC8 -> 0xB8 (= game);
  **0xCD350** C_vt_003AB580::Setup: pos/pivot (passed by address to SetPromptText) in a block -> 0x28 -> 0x18
  (= game). **0x181130** FxDoVehicleGlass: one named `light*1.75f` local inside the loop body gives the game's 0x114
  (from 0x124), but the game computes the product twice, so not kept. Neither became a MATCH: what is left is slot
  order (esc46) and XMM constant hoisting.
- Disabled body, not tried: 0x5EC40 PickEventCar (game 0x300 vs 0x2F0; joined/name/prefix are function-scope
  buffers; a second function-scope 16-byte buffer for the second loop is the obvious candidate).

**Rule 2: a single named variable reused for two values is one function-lifetime slot.** 0xD5F30 SlideBars: one
`CVec2 off` assigned for the top bar and again for the bottom bar puts the top-bar code on the game's exact slot
sequence (`r` at [esp+8], copied via edx into a separate slot, as in the game: diff 42 -> 34). Two separate
`up`/`down` locals were packed together with the operator temporary. Kept. The rest is the frame: the game gives
the `CVec2(w,h)` size temporaries a slot of their own (0x18, then 0x8) where ours reuses the operator slot, so
the game frame is 0x20 and ours 0x10.

**Classification of the 49 (from the notes, the variant runs and the survey `build/agent_esc47/survey.py`):**
- *Scope packing of address-taken locals* (Rule 1, source-fixable): 0x1868A0, 0xCD350 (both fixed),
  0x181130, 0x1270D0, 0x16D420, 0x1B1780, 0x1B26F0, 0x5EC40, 0x13EA20 (string buffers).
- *Inline-operator temporaries* (`CVec2 r; ...; return r;` copied through integer registers; packed by the
  allocator, not by scope; scope/expr/named variants don't move them): 0xD5F30, 0x1C1250, 0x1C3DB0, 0x1C4FA0,
  0xCF820, 0xB7E60, 0x585B0, 0x55400, 0xF9410, 0xC7CF0, 0x5DD40. Open: the game reserves more temporary slots than
  ours for the same operator chain (0xD5F30, 0x1C1250: game frame larger by 0x10). Leave them to the permuter or
  to a CVec2 header study.
- *Symptom of a convention/stand-in problem* (pushed args, return slots, `this` on the stack): 0x16AAC0, 0x149730,
  0x15C130, 0xE4410, 0xE47B0, 0xE2D80, 0x5C380. Fix the convention first (R1-R7, esc37).
- *Out-of-line versus inlined helper* (a call's return slot and argument temporaries against an expanded body's
  locals): 0x15D340 (Length/operator-/Lerp out of line in the game), 0x5C380, 0xE2D80.
- *Register allocation / spills* (4-byte differences, constants hoisted into XMM, a counter spilled):
  0x16C4B0, 0x1B6E10, 0xB2520, 0xC1ED0, 0xC21F0, 0xE7A70, 0xCA3A0, 0xEFC60, 0xE6320, 0xB9180, 0x1C59A0, 0x155FD0,
  0x1019B0, 0x1298B0, 0x184BE0, 0x182CB0, 0x183EF0, 0xE9DA0. Not a frame problem; the frame follows.
- *Float in a 16-byte slot* (0x17FFF0: h at [esp+0x3C] alone in a 16-byte slot = the .w of a CVec4, or an
  __m128 temporary's low lane): write h as a CVec4 component or an __m128 expression.
- Frame already equal now (stale list entry): 0x15A790, 0x101120.

## esc46: stack-slot layout (which local gets which [esp+x]) (2026-10)

Cluster: functions whose instructions match but whose locals/spills sit at permuted `[esp+x]`
(build/esc/slots.txt). `python tools/slotmap.py <harness --show output>` prints the game->ours slot
pairs of the `!!` lines that differ only in stack operands; a clean permutation is this problem.

Lab (build/agent_esc46/lab/lab1-6.cpp, /O2 /GL, `--dump`):
- **Names never matter** (renaming count/i in 0x79BF0: identical code). Rules elsewhere about
  "symbol order" from older MSVC (hash/name based) do not apply to VC7.1.
  Tree-wide confirmation (esc233, 2026-10-18): renaming 55 classes, 9 globals and 21 methods across
  521 TUs and their harnesses (`tools/renameclasses.py`, class names change every decorated name and
  so the linker's COMDAT names) left every per-function harness status identical (3,010 MATCH rows
  before and after). Explicit `// FUNCTION` symbol substrings and `/ALTERNATENAME` strings
  (`"@@3VCB3GameMode@@A"`) must be rewritten together with the class, or the harness reports the
  function missing or the link fails.
- **Declaration order is only a tie-break** for spilled scalars with the *same* lifetime (lab1 L1/L2:
  six accumulators, the three spilled ones get descending addresses in declaration order, i.e. later
  declared = lower address; reversing the declarations reverses the slots). It has no effect once
  lifetimes differ (lab3 L9 = L11, lab4 L13), and none at all for address-taken scalars (lab6 A1 = A2,
  ICF'd to one body) or for CVec4 locals (0x162440: `CVec4 a, b` vs `b, a`, per loop or hoisted: no change).
- **Variable structure decides**: one variable reused for two disjoint roles and two variables packed
  into one slot are colored differently. lab3 L9 (`count` loop 1 + separate `n` loop 2) puts the
  long-lived accumulator g at the lowest slot; L10 (`count = 0` reused) puts count lowest; L13 shows this
  holds even with count declared first. So the slot order follows the live ranges (webs) the source
  creates, not the text order.
- Address-taken scalars (lab6): the layout is the same whatever the declaration or argument order; it
  follows how the values are used (A1 `t + u*v` vs A5 `(t+u)*v` give different layouts with the same
  declarations). No single "first use = lowest" rule held across all labs, so treat the variable
  structure as the knob, not a formula.

Recipes that matched:
- 0x79BF0 PickRandomTrackA / 0x79DB0 PickRandomTrackAInRegion: count and the pick counter n were two
  variables (packed into one slot, swapped with i at [esp+0x10]/[0x14]); `count = 0;` reused as the pick
  counter gives the game's slots. MATCH (both).
- 0x159C90 Solve: the expanded asm Sin/Cos (core/maths.h helpers, out of line under inline_depth(0)) need
  one *block-scoped* result per expansion, `{ float r; fld rad; fsin; fstp r; sc.x = r; }` twice, as the
  inlined helpers had. Two function-scope temps (sn, cosv) took two slots and moved sc/p (18 diff lines);
  one shared `float t` fixed sc/p but swapped rad and t (7); the scoped pair: MATCH.
  *esc48 correction:* block scope isn't what matters here. Two function-scope temps `float t; float t_0;`,
  declared together right after `CVec4 sc;` inside the `#if` (the permuter's split of the shared `t`), also
  MATCH (harness, `build/agent_esc48/vt/`), as does `t_0` declared just before its `fstp`. So the fix is two
  variables instead of one shared variable, declared where the scoped pair was; esc46's sn/cosv pair
  differed in some other way, probably where it was declared. Don't read this case as "function-scope temps
  never share a slot".
- 0x162440 (partial): the box corners a/b declared once at function scope and shared by the three loops
  fixed the loop-2/3 box slots (89 -> 78 diff lines); a/b still swapped as a pair, plus an unrelated
  byte-count spill.

What did not help (do not retry): renaming; declaration order of address-taken locals or vectors;
swapping inline-helper parameter order (0x16FCD0 MaxF2(b, a)); a per-loop `float v` or one shared `int i`
for 0x16FCD0's two MaxF expansions (the two packed slot groups stay swapped: game {loop1 b, loop2 i} at
0x24, ours at 0x1C); a single-expression inset for 0xF2220 (worse).

## esc50_slots: stack-slot order, labs and what they rule in/out (2026-10-12)

Labs: `research/esc50_slots/lab1-5.cpp` (run `python tools/harness.py <lab> --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab`;
note `/Ob1`: without it the TU results differ, e.g. surfaces drops 3 matches). Each probe returns a distinct constant.

**Address-taken scalars passed to a callee LTCG can see (lab1-4): the slots ascend in the order of each variable's
first *direct* memory reference (load or store `[esp+x]`) in the final code; `lea` (taking the address) does not count.**
- Same for every take order, declaration order (lab1 A/B/I give one layout) and scope (lab4 X: a block local referenced
  first sits below the function-scope local live around it; X2 three locals = order of their first `Use`).
- Changing only the *uses* changes the layout (lab1 G: `a + b*b*b*b + c*c` -> b, c, a; lab2 L/M: a variable written
  directly before its address is taken comes first).
- Sizes: a double went above the 4-byte locals (lab1 E). CVec4s ascend by first reference too (lab3 W).
- Aligned frames (`and esp,-16`, lab3 T, lab4 Z): the same ascending order, but the scalars are packed upward against
  the 16-byte objects; the padding is at the bottom (0x0-0x7 unused in Z, 0x10-0x17 in 0x114F30).
- Sharing: locals whose *memory* lifetimes are disjoint share one slot even when one is function-scope (lab3 R/U/V,
  lab4 X3/Y), because LTCG sees that Take does not keep the pointer. This refines esc47 Rule 1 (lexical-scope packing),
  which holds when the pointer escapes into code LTCG cannot see through. Lab5 F1: a float whose value stays in an XMM
  register after its last memory use shares its slot with a later local (r and len at [esp+8]).

**Where it does not predict the game (open):** spilled non-address-taken values and coalesced CVec4 copies.
0x111850 (i/s spills) and 0x129040 (m_50/m_60 copies) have identical instructions, reference counts and first
references in ours and the game, and still the opposite slots, so the order there is a property of the allocator's
webs (which temporaries coalesce with which copy), as esc46 found. 0x114F30 (game: len 0x18 below the r/t slot 0x1C
though r is referenced first) does not fit the first-reference order either; its layout was reproduced structurally
(below), not from the formula.

**Recipe that fixed slots (0x114F30 CSlotContact, src/vehicle/surfaces.cpp):** the game had inlined `Dot` and
`operator*(float)`, whose locals (`float r` for `_mm_store_ss`, `float t` for `_mm_load1_ps`) live in their own
inline-body scopes. Writing each as its own `{ }` block in the caller (`{ float r; _mm_store_ss(&r, sum); dot = r; }`,
`{ float t = dot; ... _mm_load1_ps(&t) ... }`) made `dot` a register value and put r and t in one shared slot, giving
every stack slot of the game (slot diff lines 12 -> 0). A `static __forceinline` helper does not work under
`#pragma inline_depth(0)`: the helper is called out of line. What is left in 0x114F30 is the out-of-line
CVec4::operator- (0x11570) convention in the surfaces harness (thiscall there, this-pushed/EAX-slot in the game; extra
driver callers and `-inlT56` did not change it).

**Not stack locals at all:** 0x16FCD0's MaxF operand spills at [esp+0x1C]/[0x24] are the caller's dead incoming
stack-parameter homes, so the knob there is parameter liveness. 0x128A20 is not slot-only (the game re-reads `*nearA`
through ESI and copies `PartMatrix(..).row[3]` straight from the result; ~95 non-slot lines).

## esc45: frontend register homes (2026-10)

Candidates: build/esc/fe_regs.txt (60 frontend NONMATCHING functions with register-home diffs). Report:
build/reports/esc45.txt. Per-TU JSON before/after in build/agent_esc45/; no MATCH lost.

- **Register-argument set-up order at a call = declaration order (R9); the registers themselves = the
  callee's first-use order.** Every game call of CBuddyClient::Connect 0x1BDBD0 sets `mov eax,persona` before
  `mov ecx,account`; ours (declared `(persona, account, ...)`) set ECX first. Declaring it
  `Connect(account, persona, addr, port)` keeps persona=EAX (the body reads persona first) and gives the game's
  order: 0xA6030 HandleLobbyStatus MATCH, 0x1BDBD0 and the rest of cg1/online/online_007 still 12/12,
  C_vt_003ABF94 20/28 unchanged. Same symptom open on C_vt_003AB5D8::Init 0xE2880 (game: `mov eax,list` then
  `mov ecx,pivot` at all six sites, 0x8F8B2..0x9CE8C): the declaration should be `Init(pivot, list, anchor,
  height)`; it would fix 0xA59A0 (2 lines left) but touches six TUs, left as a merge item.
- **A constant argument passed by every harness call site is folded into the stand-in** (LTCG constant
  propagation): `g_widgetMgr.m_w6078.Init(...)` always gets the same `this`, so the stand-in lost its `this`
  stack slot and the other params shifted (height went to the stack). The game passes the same `this`
  (0x555FA8) too but has many callers with other args. Use the stand-in shape first; a second call site with
  different args did not move it here, the stand-in body did (height used only before the call, list/pivot
  stored in the order the game's registers want).
- **A direct call from an aligned HarnessEntry to a function the game reaches only from a realigning virtual**
  (0xA5890 PollDownload, called only from Slot0 0xA5500) gave its callee 0xA59A0 a `push ecx` pad and a stack
  `this`: drop the direct call, reach it through `vs->Slot0()` (esc36 extended to non-virtual callees of a
  virtual). Then this=ESI direct; with `rows` computed before the stores and one `CFeListPos *list = &m_list`
  pointer, `this` arrives in EAX and is copied (`mov esi,eax; ... add esi,0x1c`, R3).
- **`this` in EDX for a stand-in whose original loads a global into ECX first** (CSeries::LoadStage 0x2D5B0,
  `mov ecx,[g_game.current]` first): recipe 16, first statement `LsSink((int)g_global, (int)this)` through a
  pinned `__fastcall` sink. 0x6B5B0 C_vt_003AC118::OnMessage MATCH (harness/frontend/flow/flow_014.drv.cpp).
- **A two-callee-saved stand-in (`this` ESI in the caller, param EDI)**: a local created *after* the first call
  and used more takes ESI, the param keeps EDI (UpdateOnlineScreen 0x8A730 stand-in, 0x96A90 now right except
  its realign frame). A local created at the top instead pushed the param to the stack.
- Small ones: `switch ((unsigned char)m_state)` for `movzx` dispatch (0xA7130 MATCH, the rest had been fixed
  since esc21); 4+3 dword zero/copy blocks with two `xor`s = two `char`-counter loops (0x61CF0, 10 -> 1 line;
  a `[eax+esi]` vs `[esi+eax]` SIB order in the second add loop is left).
- Checked, not the cause here: moving a /GL CRT `ceil` stand-in to a .nogl.cpp (no change on 0xA59A0); the
  esc32/esc35 standinaudit on online_004, C_vt_003ABE34, C_vt_003ABE54, C_vt_003AC0C0, C_vt_003ABF34 found no
  stand-in to fix for these candidates.


- **esc49 follow-up (R9b).** The declaration swap is right only when *every* game call site of the callee
  uses the same set-up order; check with `xbedis.py --callers`. Confirmed: C_vt_003AB5D8::Init 0xE2880
  (6/6 sites eax first) -> 0xA59A0 MATCH; UpdateRacerTint 0x189940 (1/1) declared `(env, racer)` -> 0x188D70
  MATCH; SetMasterMatrix 0xFFBF0 (3/3 ecx first) declared `(h, src)` -> 0x10EEF0 MATCH; SetCarMatrix 0x10A440
  (5/5 eax first) declared `(car, m)` -> 0x11A020 59 -> 57; Func_E4BD0 (12/12) declared `(begin, end, ...)` ->
  0xE4CF0 call set-up right (10 -> 8). No other function in those TUs moved (score-all before/after). Not a
  declaration cause: CMatrix::GetQuat 0x11B10 (game sites mix `lea eax; mov ecx` and `lea ecx; mov eax`,
  e.g. 0x15B282, a matched function) and Func_CDDD0 (most sites `push; xor al; mov ecx` like ours, 0x92E70 is
  the exception); pinned `__fastcall` FindListener (positions fixed).
- **The registers can follow the declaration too (R3).** After declaring Init `(pivot, list, ...)` the
  0xA59A0 harness stand-in took pivot=EAX, list=ECX (registers swapped with the order). Making the stand-in
  dereference `list` (`g_sink = list->count`) put list back in EAX with the new set-up order: MATCH. The real
  Init body 0xE2880 in its own harness still differs (list=ECX, pivot on the stack; game list=EAX, pivot=ECX,
  anchor stack); `__asm mov edx,this` instead of CONV_STACK_THIS and a second driver call site changed nothing.
- **Aggregate globals (0x6B380).** The game reloads `g_fe_463B14` after every store into `g_fe_463B2C[i]` and
  `g_fe_463B18` after every `g_tourTracks[i]` store: they are one object. `include/frontend/toursetup.h`
  STourSetup (0x463B10..0x463C30; it must start at 0x463B10 or earlier because the 8-byte CgsID tracks at
  0x463BE0 need an 8-aligned offset) took 0x6B380 from 106 to 26 (loops now identical, rep stosd gone); flow_018,
  flow_019, C_vt_003AC1F0 converted with no change in their counts.

## esc50: constant zero in a callee-saved register (`xor ebx,ebx` + `push ebx`/`mov [x],bl`) (2026-10)

The frontend/online group (0xA6EE0, 0xA71E0, 0xA7A00, 0xA3D80, 0xB3020, ...) shows the game holding 0 in
EBX (or EBP) where our build uses immediates. Labs in `build/agent_esc50/lab*.cpp` (callees opaque via an
indirect call through a volatile pointer, since a `__asm nop` callee still has known register clobbers):

- **What counts.** VC7.1 makes a "zero register" when the function has **>= 4 zero stores to memory**
  (globals, fields, stack locals; byte or dword; `= false`, `= 0`, `= NULL`) live across a call. Pushed
  zero args, `cmp`/`test` against 0 and `xor reg,reg` args in scratch registers do **not** count, but once
  the register exists every push/compare uses it (`push ebx`, `cmp byte ptr [x],bl`, `cmp ax,bx`).
  lab2: 4 stores -> EBX (T5, T10 with a stack local), 3 stores + 1 compare -> none (T6), 3 stores + 4
  pushes -> none (T7); lab6: 3 stores + 2-3 compares (char, bool or int) -> none; 4 byte stores ->
  `xor bl,bl` (T11, byte-only uses give a byte register).
- **Counted before tail merging.** Identical inline copies count once per copy: 0xA71E0 UpdateMenu has
  only 3 zero stores after merging, but cases 0 and 1 each carry the whole accept tail
  (`g_fe_557A68 = 1; g_feFlag_55927F = false; timer; PlayFeStartSound(); return;`), giving 4 before the
  merge -> EBX zero, three pushes at entry, tail jumps (126 -> 41). Together with the game inliner
  thresholds (`// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`, which leaves CloseMenuWidget 0xA8B80 out of line)
  it is a harness MATCH.
- **A zero passed in a callee-saved register param counts and pins the register.** WStrFormat 0x1B2FF0
  takes arg4 in EBX (always 0 in the game's calls). lab3: 2 zero stores + one `WStrFormat(.., 0)` call ->
  `xor ebx,ebx` at entry and every zero becomes EBX; 1 store + the call -> only the `xor ebx,ebx` at the
  call. In 0xA3D80 the EBX arg takes EBX (`this` is reloaded into EBX after the call) and the zero goes to
  EBP.
- **Harness trap (R7d/R11).** The EBX param of WStrFormat is lost (`push ebx; mov ebx,[esp+0x1c]` in its
  prologue, all six args on the stack) when the caller sits below an aligned object: lab5 = lab3 plus a
  `__declspec(align(8))` local in HarnessEntry -> WStrFormat re-homed and TF loses its zero register,
  which is exactly our 0xA6EE0. The `ONL_WSTRFORMAT` stand-in had the same effect (its args constant-folded,
  esc45). Fix used: a `<tu>.wstring.cpp` including `src/cg1/string/string_001.cpp` (rename IntToWStr/WStrNCat
  with `#define` if the TU has stand-ins for them), drop `ONL_WSTRFORMAT`, add the string_001.drv-style
  `HarnessFormat` with three calls (varied args), and call the target from an exported driver function with
  no CVec2/CVec4 locals (`HarnessOpen` in online_004.drv.cpp). 0xA6EE0 then gets EBX zero with `xor ebx,ebx`
  in both arms of its first `if`, as in the game.
- **A zero-filled array bigger than its initialiser** is the extra zero store: 0xA3D80
  `UTF16 space[4] = { 0x20, 0 };` (game: `mov word [esp+x],0x20; mov word [x+2],bp; mov dword [x+4],ebp`,
  frame 0x148) instead of `space[2]` (frame 0x144). Look for a `sub esp` 4 bytes bigger plus a zero dword
  store to a local the source doesn't have.
- **Text-heap bump** `p = g_feTextHeap; g_feTextHeap += n; *row = p;` (read, bump, then store through the
  row pointer) loads the heap once per iteration as the game does. `*row = g_feTextHeap; g_feTextHeap += n;`
  reloads it, because the `unsigned short **` store may alias the global (0xA6EE0 loop).
- Not solved: in 0xA6EE0 and 0xA3D80 the game pops cdecl args after every call (`add esp,4` after each
  WStrNCat/UnicodeToUtf8/strncpy) where ours batches them, and both game frames have 4 more bytes. 0xB3020
  needs SetHelp 0xCA090's `help` in EBX; a local SetHelp stand-in with extra callee-saved locals moved
  `this` to the stack instead (70 -> 108, reverted). The real SetHelp body re-homes `help` because of its
  own CVec2s (see the esc44 forceinline-wrapper rule).


## Callee identity: the harness does not check it (mvp_loop7, 2026-10-07)

`harness.py` masks addresses when it diffs instructions. A function that calls the WRONG function, or stores the
address of the wrong one, still reports MATCH as long as the two callees take the same registers and stack
arguments. Three such bugs were MATCH in src and broke the title screen in the MVP build:
- Draw2DTextA 0x1C2080 called Draw2DRects 0x1C7430 (two corners per glyph) instead of the triangle strip 0x1C7710
  that FeTextRectsA lays out (5 points per glyph). The title texts drew as garbled, stretched glyph-sheet quads.
  The original: `call 0x1C7710` at 0x1C20F5.
- CFeSprite::SetImage 0x1C19A0 stored Draw2DSprite 0x1C1930 (flat colour) as the draw callback instead of
  Draw2DImage 0x1C1A60 (`mov [eax+0x3C], 0x1C1A60` at 0x1C1A48). Every image sprite (the title logo) drew as a white
  box.
- DrawHelpBox 0x0C9990 called Draw2DRects instead of 0x1C7710 (`call` at 0xC9AD5). The harness driver had a
  stand-in named Draw2DRects whose comment said 0x1C7710.

Check: `python tools/mvpcallcheck.py [--only <path>] [--all]` after `tools/mvplink.py`. It disassembles every
FUNCTION in the MVP XBE and in the original, maps our call/jmp targets and imm32 code pointers back to original VAs
(src functions by their annotation, `_f_<va>` blobs, traps by traps.csv) and lists the functions whose sets
differ. Pairs with both an "original only" and an "ours only" entry are the real bugs. One-sided entries are
mostly LTCG inlining differences (Lerp 0x340E0 out of line in ours) or callees we can't map (PlayVoice 0x1CD8D0).
First full run: 1,677 MATCH functions checked, 72 differ, 3 swapped pairs (the three above; all fixed, harness
still MATCH).

Harness corollary: the stand-in's NAME decides which function src calls in the final link. When a driver defines
a stand-in, name it after the function at the address the original calls. In the render2d_005 harness,
`Draw2DPoly` (a one-line declaration with `// 0x001C7710` in feicons.h) keeps 0x1C2080 MATCH. Calling
`Draw2DTexturedStrip` (the same function under its render2d_006 name) drifted, because the driver has no stand-in
for that name.

## match_m6: the loop-test load and asm-escaped locals (0x12C3F0, 0x1C1060; 2026-10-10)

**0x12C3F0 CPartDyn::Func_12C3F0 (MATCH, after esc25/esc28 left it disabled).** esc25 found the int result and the
`box` pointer local but could not get `this` into EAX: the -1 result took EAX. The missing piece was the loop's
source pointer. The game loads `m_owner->m_40` in the loop test (entry and bottom copies) and the body indexes the
boxes off that same register with no reload. Written `for (i = 0; i < ((src = (char *)m_owner->m_40) + 0xC)...; i++)`
the body reuses the test's load, and LTCG then gives `this`=EAX, -1 in EDX, the int `best` spilled to a stack slot,
exactly as the game. 0x12C5F0 (the caller) stays MATCH with the real body next to it. Two more details:
- The box pointer local (`const SPartBox *box = (const SPartBox *)(src + 0xEA0) + i`) makes the `0xEA0 + i*0x20`
  induction variable (`mov edx,0xea0`, `[edx+ecx]`). Indexed forms put 0xEA0 in the displacement.
- The vector whose address TransformPoint's asm takes keeps all its stores. The game stores twice per iteration
  into the same slot (the box centre, then centre-to-v difference), so it is one `CVec4 p` declared before the loop.
  The centre must be one value expression (`p = Vec4Add(box->hi, box->lo) * 0.5f`): the step-wise
  `p.v = hi; p += lo; p *= 0.5f` stores every step, and a `_mm_*` expression or a separate `mid` copied into `p`
  computes the sum in XMM1 (game XMM0).

**0x1C1060 FeWrapLine (score 265 -> 47; NONMATCHING).** The draft walked a new `p = text + 1`; the game advances
the `text` register itself (`add edx,2`). Walking `text` in place gave cursor=ECX/text=EDX like the game (the
separate local had them swapped); `const unsigned short *&p = text` instead made text a stack parameter
(ret 0xC). The game's three "break at the last space" returns are one block that the others `jne` to: a single
`atBreak:` label at the end, reached by `goto`, with the tail written `if (!brk) { if (flag) *next = text - 1;
return best * tex; } goto atBreak;`, reproduces the block layout. `best` is uninitialised in the game (one path
returns its home slot, which is the flag argument's).

**0x129640 Func_129640 (score 21; NONMATCHING).** The last parameter is a float (`k`, pushed as 0), not an int.
The Rotation result is assigned (`rot = CMatrix::Rotation(..)`: copied from the returned EAX pointer) while the
product is copied by name (`CMatrix t = r * rot; r = t;`: copied from `[esp+0xb0]`); `pos.v = m->row[3].v`
(a CVec4 copy-initialisation is four integer moves).

## match_m9: register stand-ins without writes, ICF folding, member conventions (2026-10-10)

**0x1AA990 EntityMgr_Release (MATCH).** The body was right early; the work was its 11 callees' conventions.
harness/debug/entitymgr.release.cpp holds the stand-ins. Two harness traps:
- A stand-in meant to take its parameter in ESI (lone parameter used after an opaque call) took it in EAX and
  copied it to ESI because its last use was `g_rs = (int)f + 1`: the compiler did `inc esi`, a write, so the
  parameter could not live in ESI "direct". The same held for this=EDI (ResetLighting 0x188CF0) and this=EBX
  (CB3HUDManager::Shutdown 0x53660). Plain `g_y = (int)f` uses fixed all three.
- Stand-ins with byte-identical bodies are folded by the linker (ICF). The diff then says "instructions agree but
  addresses map inconsistently: new X <- orig A and B". Each stand-in writes its own sink global.
Source details: `mov ecx,[a]; or ecx,[b]; je` is `if (!(a | b)) return;`; `mov dl,0xff` before byte stores is an
`unsigned char = 0xFF` store (`char = -1` compiles to `or dl,0xff`, one byte longer); six zero stores that use EBX
(the function's zero) and come before the next call's `lea eax,[edi+..]` are an unrolled `for (i = 0; i < 6; i++)
Field<int>(m, base + i * 4) = 0;` (explicit stores were scheduled after the lea; a loop stepping the offset took a
fresh `xor ecx,ecx`).

**0x123790 CVehicle::CastWheelRay (NONMATCHING, regalloc only).** The MVP draft was a free function `bool
CastWheelRay(CVehicle *car, ...)`; LTCG built it caller-pop. The game's `ret 0x10` with car in ESI is R5's
member/stdcall case; both a `__stdcall` free function and a member give the identical body and `ret 0x10`. The
member is used (vehiclesim.h). A single driver call site got it inlined: the driver needs two. Left: the game homes
this/id/i in ESI/EDI/EBX (ours EBX/ESI/EDI), keeps the i*0x40 offset only in memory (ours also in EDX, so `ok`
spills), and loads the id with `xor edx,edx; mov dl,[..]; and edx,0xff` (ours movzx); 0x11FFA0 has the same
unsolved byte-load idiom.

**0x11BE40 PlayerCar_GatherCrashContacts (MATCH).** A virtual slot whose body is `if (car->m_210) jmp 0x122D00`.
The __fastcall stand-in for 0x122D00 must be PIN_FUNC'd: unpinned, LTCG gave it EAX, and the caller turned into
`mov eax,ecx; mov cl,[eax+0x210]`.

## match_m13: `vector constructor iterator` reproduced (FlushFlareA 0x33130; 2026-10-10)

pilot-core.md listed 0x11000 (`??_H`, ptr/size/count/ctor, stdcall `ret 0x10`) as unreproducible. Experiment
(build/agent_m13/vctor*.cpp): compiled at /c without /GL and with `/Ob0`, `VA a[4]` for a struct with an empty
in-class ctor `VA() {}` emits `call ??_H` with the ctor address, so the front end always produces the iterator;
with /Ob1 or under LTCG the backend expands it (loop, then nothing for an empty ctor). It stays a call when the
caller is too big for the inline budget, which is the case for FlushFlareA (0x607 bytes, game thresholds
`/d2:"-inlT56 -inlfcsw20"`). In the harness it then got a custom convention (count=EAX, ptr=ECX, two pushes);
the game's has non-LTCG callers (RW/CRT from 0x24E206), so it keeps stdcall. A native caller in a `.nogl.cpp`
(`#pragma inline_depth(0)`, an array of a ctor'd struct; harness/render/render_006.vctor.nogl.cpp) gives the
harness the same: both `push 0x1A9C40` iterator calls of 0x33130 now agree, including the dead `CVec2 uv[4]`.
The same should apply to 0x4AE40 (C_vt_003AB368: two CVec2 arrays).

Other FlushFlareA findings (score 1181 -> 208): the four Normalise/EnvDirToAngle calls and the per-vertex stores
are unrolled statements in the source; the `1.0f / (float)W * v.x` factor written inline per statement gives the
game's `movaps x,reg; mulss x,[v]`; EnvDirToAngle's declaration is (angle, dir, radial), since the game evaluates
dir (EAX) before angle (ECX) at both call sites (0x18937E, 0x3346A) and 0x189660 stays MATCH with the new order.
Left: the game reloads EAX=&m after MatrixInverse and ECX=0 after BlurSlotSet 0x313A0 though neither callee
writes that register (R6b: they behave as COMDAT/clobber-all callees; our IL bodies let LTCG reuse them), the
colour pack schedule, and the hr==0 branch stores (ours are hoisted above the unsigned-convert `jge`).
Moving the RW stand-ins (RwXbSetVertexShader/PixelShader, RwXbDrawWithState) to a .nogl.cpp was needed to keep
FlushFlareB 0x33F20 MATCH once FlushFlareA called them too (their IL copies were inlined into FlushFlareB).

## match_m15: register-argument order, value vs address-taken vector, tunables in .data (2026-10-10)

- **Register arguments are loaded last parameter first** (confirms m13's EnvDirToAngle). CPool::Init 0x1BEF30 takes
  align=EAX, size=EBX; all four callers (0x1C1881, 0x1C9B60, 0x1CBE26, ...) load `mov eax,align` before
  `mov ebx,size`. Declared (align, size) the harness loaded EBX first; declared (size, align) both 0x1C9B30 and
  0x1CBE00 got the game's order (harness audioengine). The register each parameter lands in did not change.
- **A vector used both through its address and as a value**: in CSlotCar::Func_125100 0x125100 the impulse is
  stored to a stack slot for ApplyForce (ECX=&slot) and, in the other branch, added to +0x110 straight from XMM0
  (`movaps xmm1,[esi+0x110]; addps xmm1,xmm0`), with separate +0x110 stores in each branch. One address-taken
  CVec4 makes VC reload it from memory, hoist the +0x110 load above the branch and merge the stores. Two locals fix
  it: `CVec4 iv = expr; CVec4 imp; imp.v = iv.v;`, ApplyForce(imp, ..) and the add uses iv (32 -> 12 lines).
- `CVec4 pt = m[3]` is the memberwise union copy (4 integer moves); the game's `movaps` copy = `pt.v = m[3].v`.
- A `cond; jne LATER; ...` where the *second* else-if arm is laid out first = `if (!(f & A)) { if (f & B) {..} }
  else {..}` (0x125100: 0x21/0x42 arms).
- Float constants in `.data` (0x41A500 1.2, 0x41A504 10.0) are tunables, not consts: as globals the game's
  `movss xmm2,[k]; mulss xmm2,[scale]` order follows the source; a `static const` folds and swaps the operands.
- A pool/list pop helper whose empty case yields 0 (`xor eax,eax; jmp`) = an inline returning 0 early
  (`if (!node) return 0;`), not an `if (node) {..}` block in the caller (BankNodeTake, 0x1C9B30).

## match_m17: store-before-load ordering, escaped running-best globals, body-shaped stand-ins (2026-10-10)

- Score pending-message tails (CalculateScoreForOncoming 0x196BE0, Drift 0x196E10, Air 0x196940): the game
  stores [p+0x258], [p+0x25C], `mov byte [p+0x134],1` and only then `movsx eax,[p+0x369]` for [p+0x260]. With
  every access written p-relative (RAWF) VC proves the byte store and load disjoint and hoists the movsx above
  [258]. Writing the [134] store through its own pointer local (`bool *posted = (bool *)((char *)p + 0x134);
  *posted = true;`) keeps the load below it; the addresses still fold to [edi+N]. (A volatile-laundered tracker
  pointer also kept the order but cost a register.) Both functions then differed only by the qualifying flag:
  the game's `mov eax,1 / xor eax,eax` is `cond ? 1 : 0` stored to the bool; `? true : false` gives `mov al,1`.
  Both now MATCH (they had been NONMATCHING since wave 2 for this tail).
- Profile_1DBB0 0x1DBB0 (most-used car + best A/B over the 36 track variants, unrolled x9): the game compares
  against registers but stores g_44D134/g_44D13C and the index every pass, and the zero init store comes from the
  running register (xmm1), not the constant's. Source = compare against the globals themselves
  (`if (a->best[i] > g_44D134) { g_44D134 = a->best[i]; g_profileTrackA = i; }`) with the globals escaped in the
  driver: unescaped, VC promotes them and sinks the stores out of the loop; with locals, the init store uses the
  zero constant's register. Escaping g_profileCar likewise gives the first loop's `cmp edx,[ecx]` / reload after
  the store; the pointer walk (`uses++`) declared after `g_profileCar = -1` and `int i = 0` gives `lea ecx,[esi+0x48]`
  in the game's place and keeps record in ESI (the index form moved it to EDX/EDI).
- CInput::Jolt 0x17EC0 has one caller (0x196B86). Its convention (this=EAX, mask=EDX, amount=XMM0; type, player,
  time, delay, fade pushed; ret 0x14) only came out when the score driver's stand-in was the real game_004 body
  plus the real JoltSmall/JoltLarge bodies (so ECX is the switch register), with CONV_STACK(type/player/delay).
  The caller's `movsx ecx, byte [car+0x27D0]` push made Jolt's player parameter an int (include/game/input.h).
- Open: Air's landing totals `[50] += [358]` load [358] first (orig [50] first), unlike Oncoming's identical
  `[58] += [374]` which matches; the difference is the `[354]++` that follows (tried a = a + b / b + a, ++ first,
  pointer locals, tracker .value; a forceinline helper is not inlined under the region's inline_depth(0)).
  Solved in match_m20, below.

## match_m20: operand order of float adds, branchy bool stores (2026-10-10)

- Operand order of a float `a += b` with both operands in memory is not fixed by the source operator: VC picks
  which memory operand to load. Air 0x196940 `[p+50] += [p+358]` (one base pointer p) loaded [358] first in
  every written order (`+=`, `a = a + b`, `a = b + a`); reading the right-hand field through a *copy* of the
  base pointer (`CRaceProgress *air = p; [p+50] += [air+358];`, same EDI after copy propagation) gives the
  game's `movss xmm0,[edi+0x50]; addss xmm0,[edi+0x358]`. Found by the permuter (param_to_local) in 27 s and
  bisected to that one line. Oncoming 0x196BE0's identical `[58] += [374]` matches without it.
- Fx17B690 0x17B690 `field += d` (d a float local): the game loads the field into XMM0 and adds d from a
  register; ours loaded d first. Permuter solution (179 s): the earlier `+0x1FC = g_frameTime + +0x1FC` goes
  through a copy local `float dt = g_frameTime;` declared after the CVec4 temporary, the second add is written
  `+0x200 = +0x200 + d` (not `+=`), and the new-record arm comes first (`if (a != b || !(last = ..) || ..)`).
  Removing the dt local or going back to `+=` each lost the match. Same family as M5's
  `x = *(volatile float *)&g + x` (FxTrackAir 0x17B980): which operand loads first follows the expression
  tree's operand identities, not the written order alone.
- CMaskScreenView::Init 0x87900: the game's `mov al,[flag]; test al,al; mov [m_4c],cl; je L; mov [m_49],cl;
  jmp J; L: mov [m_49],0` (common store hoisted above the branch, then a real branch) =
  `else if (flag) { m_49 = true; m_4c = true; } else { m_49 = false; m_4c = true; }`; `m_4c = true;` followed by
  an inner `if (flag) m_49 = true; else m_49 = false;` is if-converted to setne. The caption allocation
  `t = g_feTextHeap; g_feTextHeap += 0x40; caption = t;` gives the game's single heap load (esc50's bump-allocation
  rule). Left: the fader block's load scheduling (13 lines; a forceinline helper on a fader pointer did not move it).
- Scheduling-only diffs that 600-1800 s of permuter did not move (CSoundBankList::Init 0x1C9B30, CSlotCar::Func_125100
  0x125100, WaitDiscReady 0x21790): in 0x125100 `*(volatile float *)&scale` at the call put the scale load in
  the game's place (after the state byte), but as a float load + `movss [esp]` push, so it stays NONMATCHING.

## match_m21: the online screens' text-box block is an inlined C_vt_003AB550::Func_EDA80 (2026-10-10)

The "g_feTextBoxParams store interleave" notes (0x95F10, 0x96120, 0x98BC0, 0x9A0D0, 0x9A8D0, 0x9C360,
0xA52F0, 0xA5890, 0xA5AA0, 0xA5EE0, 0xAA2F0, 0xB3840) all describe one block: the 0x571DA0 parameter stores,
`g_fe_55496A = 1; g_fe_55496B = 0`, `Alloc(g_fe_554968 + 1, tex)`, SetupTextBox (box height in XMM6), `g_fe_554994 = 0`,
`Alloc(g_fe_554968, tex)`, SetupPanelEx(.., 0x1B, 0). It is `g_widgetMgr.m_w4A30.Func_EDA80(3, ..., 32.0f, true,
boxH, 0x67, 0)` expanded inline together with its Func_EDAF0 (mode = true): 0x554960 = g_widgetMgr 0x54FF30 +
0x4A30, so g_fe_554968/55496A/55496B/554990/554994 are that widget's m_layer/m_active/m_0B/+0x30/+0x34 (interior
aliases, an MVP hazard too). Out-of-line call sites 0x9D77D/0x9E9CD pass exactly these arguments (edi = 0x554960,
eax = 3, 0x42000000, 1). EDA80's `int root = g_feTextureId;` at entry is why the game loads the texture id
before the parameter stores and copies it to a callee-saved register for the panel Alloc.

Evidence (variants, build/agent_m21/): Activate2 0x96120 goes from a wrong convention and frame (ours this=EBX
direct, `sub esp,8`; game this=EAX copied to EBX, `sub esp,0xC`) to 16 diff lines with a static-inline copy of
EDA80 calling a static-inline copy of EDAF0. The nesting matters: one flattened helper gave 93 lines, the
EDAF0 copy without its `if (mode)` 64; the full three-arm body = the one-arm body (16). The box-height global
passed as `unused` must NOT be escaped in the driver (escaped: 19 lines, its XMM6 load is hoisted above the
first Alloc; the game loads it after the call, so the inliner substituted the global at its use).

Left (same in 0x96120 and 0xA5EE0): the texture id lands in EAX (game ECX, with EAX used for the CVec2
temporary) and the game copies the offset's y half first (`movss [ebp-4]; mov eax,[ebp-4]; mov [0x571DA4],eax`).
The out-of-line EDAF0 0xEDAF0 differs in the same block, so the fix is probably one change to EDAF0's
parameter-block statements. Store order (9 orders), a named offset local, `a = b = -1`, a params pointer, a
by-reference SetParams helper: no change (by-value CVec2 params don't compile: align(8)). Removing the root
local: 18.

Why a twin and not `inline` on the widgets_010 definitions: an `inline` definition in a .cpp that its own
module never calls is not emitted, so other modules can't link it (LNK2001 on 0xEDA80 in widgets_010's own
harness). And the game calls 0xEDAF0 out of line from 0xEDA80 while expanding it in the inlined copies, which
bottom-up inlining of one definition can't produce: two definitions (R6e), a header-inline twin used by the
online screens and the plain 0xEDA80/0xEDAF0 in widgets_010.

**Solved (match_m24): the residual was CFeTexDict::Alloc's parameter order.** 0x1C6850 is declared
`(parent, layer)` in the original, not `(layer, parent)`. MSVC evaluates call arguments right to left, so with
`Alloc(layer, parent)` our callers load and push the parent (g_feTextureId) first and compute the layer into EAX
afterwards: the parent load takes EAX and its push is early. With `(parent, layer)` the layer is computed first,
the parent load lands in ECX and is pushed late, which frees EAX for the CVec2 temporary, so the store schedule
follows too. The callee's convention doesn't change (parent stays on the stack, layer in EAX, this in ECX); only
the callers' code does. Evidence (harness, widgets_010 + xblserver):
 - 0xEDC70 MATCH from the order alone (its note: "game al=flag, ecx=root pushed for Alloc; ours cl/eax").
 - 0xEDAF0 MATCH with the order + `int root = g_feTextureId;` after the m_active/m_0B stores (the game pushes it
   once in the entry block for all three arms; R3c's convention swap is gone once the order is right) + the
   stores in the order offset, scale, font, size + g_font escaped in the driver (it is g_graphicsManager+0x10;
   unescaped, LTCG sank the a10 arm's m_30 store below the g_font load). 0xEDA80 stays MATCH.
 - 0x96120 Activate2 MATCH with the header twin `g_widgetMgr.m_w4A30.ShowTextPanel(...)` (include/frontend/
   textpanel.h, the same bodies as 0xEDA80/0xEDAF0). The same store order serves both the out-of-line and the
   inlined copies.
Implementation tried: include/frontend/feheap.h declaring `AllocNode(int parent, int layer)` (the out-of-line
0x1C6850) with `Alloc(int layer, int parent)` kept as an inline forwarder, so no call site changes; a forwarder
evaluates like a direct `(parent, layer)` call (variant exp2 "wrap" = direct, 5/6 in widgets_010). Harness
definitions renamed by tools/feheap_alloc_order.py. **NOT APPLIED (reverted):** the full run gained 0xED090,
0xEDAF0, 0xEDC70, 0x96120 but lost 6: 0xD3AF0 (C_vt_003AB4A0), 0xE41A0 and 0xE4840 (CB3PostEventComponent), 0xB84C0,
0xB8550, 0xB85F0 (widgets_002; their callee AddTallyRow 0xB6D00, already NONMATCHING with a `parent` local,
flips to bool=CL/this=EAX under the new order; variants inline parent / late parent / layer local don't fix it).
The applied state is saved in build/agent_m24/applied/ (feheap.h, widgetmgr.h, textpanel.h, textpanel_stubs.h,
the TU and harness files). Re-apply it together with fixes for the 6 losers (start from 0xB6D00's
convention). Rule: when a pushed argument of a widely used callee
lands in EAX in every caller while the game uses ECX (and computes the register argument first), try swapping
the declared order of a stack parameter and a register parameter: the callee doesn't change, its callers do.
Harnesses using the twin include harness/frontend/online/textpanel_stubs.h (the folded arms' references).

**Landed (match_m26): the forwarder, not the order, cost the 6.** In a scratch tree (copy of src/include/
harness/config/tools under build/agent_m26/tree, run with `B3_INPUT_ROOT` pointing at the checkout and the
main progress cache copied in) M24's applied state lost ShowCentre 0xB84C0 because its own `parent` parameter
moved from ECX to the stack (ret 8). Variants on 0xB84C0 under the new order: `m_dict->AllocNode(parent,
m_layerA)` written directly MATCH; forwarder with a layer local 24 lines, dict local 25, parent-first 37. So an
inline forwarder that only swaps its arguments is not the same as the direct call: the forwarder's parameters
are evaluated (right to left, parent first) into temporaries before the inner call, which keeps the caller's
incoming `parent` live across the layer load. With every call site rewritten to the direct `(parent, layer)`
form (tools/feheap_alloc_order.py `--calls`, 205 call sites in 55 files; then the forwarder removed and
`--rename` back to the name `Alloc`), the whole-tree run gained the 4 (0x96120, 0xED090, 0xEDAF0, 0xEDC70) and
lost none: 0xB84C0/0xB8550/0xB85F0, 0xD3AF0, 0xE41A0, 0xE4840 all stay MATCH. AddTallyRow 0xB6D00 was never
the cause (it is not a callee of 0xB84C0/0xB8550/0xB85F0). Declaration now: `CFeSpriteDef *Alloc(int parent, int
layer)` in include/frontend/feheap.h.
Cluster follow-up: 0x98BC0 (C_vt_003ABE54) written as `if (m_w4A30.m_active) m_w4A30.ReleaseInline();
m_w4A30.ShowTextPanel(3, ...)` (ReleaseInline = header twin of Release 0xEDD80 in textpanel.h) plus a
SetupTextBox stand-in that takes this=ESI (one sink per argument; the summed-argument body gave this=EAX):
store schedule and call set-ups now match; left only callee-saved homes (a zero hoisted into EBX; game text=EDI,
texture=EBX, zeros as immediates). textpanel.h now includes screens_C_vt_003AC0C0.h for g_feTextBoxParams.

**Re-tested and reverted (esc238, 2026-10-18): a callee-only MATCH is not evidence of the declared order.** The
attempt log of 0x1C6850 (hk1, attempts 15/16) showed Alloc itself MATCH with a definition-only `(int layer, int
parent)` (its 2-line residual is only the SIB order `[edx+eax+4]` vs the game's `[eax+edx+4]`). esc238 swapped the
declaration, the definition and all 359 call sites and stand-ins in 98 files together (tools/swapargs.py Alloc
--arity 2 --exclude-file src/vehicle/) and ran the whole tree: 0x1C6850 MATCH (+1) but 20 callers lost (-20; total
3017 -> 2998), the same caller set match_m24/m26 fixed in the other direction: 0x95F10/0x96120/0x962C0 (xblserver),
widgets_010 (3), C_vt_003ABF94 (2), and one each in C_vt_003ABE34/E54/E74/ECC, C_vt_003AC0C0, online_004,
widgets_007, C_vt_003AB490/498/4F0/568/5C8. 0x95F10's diff is the R9 signature: the game loads the parent
(`mov ecx,[0x557a34]`) early but pushes it right before `inc eax` (the layer), ours loads it into EAX and pushes it
early. Reverted with the same script (a 2-swap is its own inverse; all 98 files back to HEAD). Rule: when a
definition-only parameter swap matches the callee, test the callers before believing it; many callers agreeing on
the R9 set-up order outweigh one callee's SIB operand order (pseudo-register numbering follows the parameter order,
so a swapped definition can fix a SIB pair by accident). Alloc stays `(parent, layer)`; its SIB pair is still open.

## match_m23: stored permuter matches, pointer copies for store order, SIB base/index order (2026-10-10)

**Stored matches never applied.** Four exact matches from permuter batch 11 (summary.csv, Oct 8) were still
NONMATCHING in src: `tools/permuter.py --apply-matches --skip <busy TUs>` applied all four with no regression.
Run it at the start of every permuter round. Its bodies were written with LF into CRLF files (fixed in
`B3Adapter.apply`). The reduced forms:
- **CheckForDrift 0x171BE0.** `if (A || B) { x = 1; return; } none: x = 0;` lays the "none" block first with the
  jcc senses reversed. The game's layout (the `x = 1` block first, `ja yes` after the first test) comes from two
  tests with their own bodies: `if (A) { x = 1; return; } else if (B) { x = 1; return; }`.
- **CopyTuning 0x134710.** A ternary store in a loop (`*w = (i < 2) ? a : b;`) swapped ESI/EDI against the game;
  `if (i < 2) *w = a; else *w = b;` matches. The permuter's other edits (declaration order, an inlined constant
  local, a redundant nested ternary) were not needed.
- **InitSlot 0x160840.** The game stores the Look Back zeros before pushing the Register args; ours stored them
  after the pushes. A store chain through a second copy of the pointer fixes it:
  `float *look0 = look; look[1] = look0[0] = 0.0f; f[4] = look[2] = 0.0f;` (and `bumper[1] = bumper[0] = 0.0f` in
  its own block). A chain through `look` alone still differs.
- **FeRowRefreshItem 0xE6D40.** The new node's parent store moved after the pos stores until the node went
  through a copy: `CGt2dFrame *added = FeAddChildInlineOwn(parent); CGt2dFrame *n = added;` in its own block. Dropping
  the copy loses the match. Same family as match_m20's pointer copy (CalculateScoreForAir 0x196940): a second
  name for a pointer changes which loads and stores the scheduler may move across each other.

**FindClosestPlane 0x10C000 (permuter, 98 s).** "Identical code but a 12-byte frame, the game's 8 (the dot
result and the fabs temp share a slot)" was the store order in the new-best arm: `best = d; closest = i;`
gives the game's frame, `closest = i; best = d;` an extra slot. A frame-size-only difference can be statement
order: run the permuter before reaching for alignment or stand-in explanations.

**SIB base/index order (open).** Five NONMATCHING functions differ only in `[a + b + disp]` with the two
registers swapped: 0x119C00, 0x17E030, 0x180520 (and 0x1803C0), 0x1C68C0. Probes (build/agent_m23/sib*.cpp, all
`/GL` harness builds):
- the source form of the address does not matter: `p->flags[i]`, `*((char *)p + K + i)`, `*(char *)(i + (int)p + K)`,
  `i[p->flags]`, a copy local of either operand, a member or a free function, an inline helper returning
  `flags` or `flags[i]`, `(unsigned)i`, `i + 0`: all the same instruction;
- what decides it is how each operand was produced: **a value loaded or converted in the expression becomes the
  base, and a value already in a register (a parameter, a loop variable) becomes the index.** `p->flags[*pi]`,
  `(*pp)->flags[i]`, `g_q->flags[i]` and `p->flags[g_i]` put the fresh load first; an `unsigned char` or `short`
  index (movzx/movsx) puts the index first; with both operands already in registers the pointer is the base.
- In the five game functions the integer is the base while the pointer is either reloaded (0x119C00:
  `mov edx,[ebx+0xCC4]` each iteration) or a parameter (0x17E030: slot=ESI, state=EBX). So the game's index was
  produced in a way none of the probes reproduce yet. A 300 s permuter run each on 0x119C00 and 0x17E030 (after batch 11's) did not find it.
  The FeRowSwap case above (integer arithmetic in a member) is the only known fix.
  (Corrected in match_m25 below: "with both in registers the pointer is the base" was a misreading.)

## match_m25: a bound `const CVec4 &` local takes a register; SIB base = earlier-declared variable (2026-10-10)

**A reference local to a field is materialised as a pointer, and it can steal a parameter's register.**
Func_106630 0x106630 (one caller, 0x106E19 in CVtCar::Func_106D00: `mov eax,esi; call`) takes the car in EAX.
Written `const CVec4 &n = car->m_matrix->row[2]; d = n.Dot(car->m_E0); car->m_E0 = Vec4Sub(car->m_E0, n * d);`
the body computed the row address into a register (`mov eax,[ecx+0x204]; add eax,0x20`), that pointer got EAX
and the car parameter moved to ECX (R3's "first parameter gets EAX" lost to a body temp). Writing the row out
twice (`car->m_matrix->row[2].Dot(car->m_E0)`, `car->m_E0 -= car->m_matrix->row[2] * d`) puts the car back in
EAX; the member `operator-=` (not `= Vec4Sub(...)`) gives the game's late `movaps xmm0,[eax+0xE0]` reload before
the `subps`. MATCH 0x106630 (23 -> 0). Returning the car (R10) also moves it to EAX, but a void control with the
new body matches, so R10 was not the cause. The caller 0x106D00 had the same pattern for `const CVec4 &up =
m_matrix->row[1]` (EBX/EDI swapped in the block after the call) and needed `CVec4 t; t = TransformDirection(..)`
(assignment, not initialisation) for the temp read through EAX: MATCH 0x106D00 (22 -> 0). M23's permuter body
(an `if (m_section != -1)` wrap) was not needed. ClipVelocity 0x11F800 (same maths with a `CVec4 &vel`) gets the
vel reload from the same change; it still differs in the two splat slots.
Rule: when a callee's register parameter lands one register off and its body binds a reference (or pointer local)
to a field or row, write the access out instead; the reference's pointer is a body value that competes for EAX.

**SIB base/index: the earlier-declared variable is the base.** M23's "both in registers -> pointer base" came from
probes whose pointer was always declared first (and ProbeE's result was read with the registers swapped). Probes
`build/agent_m25/sib5.cpp` (each probe returns a distinct constant: identical probes are folded by the linker and
`--dump` then shows one body for all): `f(S *p, int i) { p->flags[i] }` gives `[ecx+eax]` with p=ECX, and
`f(int i, S *p)` gives `[ecx+eax]` with i=ECX: the earlier parameter is the base. Every source form of the add
(`p->a[i+4]`, `((char *)p)[i + K]`, `(i + (char *)p)[K]`, `*(p->flags + i)`, `(char *)(i + (int)p + K)`) is the
same instruction.
- CrashBreakersLeft 0x17E030 (slot=ESI, state the only stack argument, `[esi+ebx+0x4f4]`): declared
  `(int slot, CBreakerState *state)` it MATCHES. With one stack argument the order is invisible elsewhere; the
  callers (hud_001 0x4F630 MATCH kept, score 0x1935F0) only swap their argument lists.
- FxCrashUpdate 0x180520 (`[ecx+eax+0x4ac]`, dmg spilled to the stack and reloaded): a plain local
  `SFxDamage *dmg = car->damage;` declared before the loop gives the game's order, the current
  `struct { SFxDamage *dmg; SFxPoints pts; } s` (a field load) and a copy local inside the loop do not. Not applied:
  the plain local grows the frame 0xC -> 0x14 under the current (drifted) convention of that function (car=EDI,
  fx=EBX against the game's ESI/EAX; M23 saw only the SIB line), so it can't be validated now.
- Not explained by the rule: a value loaded in the loop body (0x119C00's `[ebx+0xCC4]` reload vs the loop counter)
  flips with unrelated code. Probes `build/agent_m25/sib6.cpp`: the same loop gives the game's `[i + ptr]` as a
  plain function (K5, K10, K11 `if (v->u)`) and our `[ptr + i]` inside `if (CarAt<char>(CarAt<void *>(v,0x1580),
  0x19BE))` or `if (g_flag)` (K4, K9); early return, `int i` at the top, a flag local did not change it. 0x1C68C0
  (FeFree, loaded m_layers vs `layer << 4`) stays `[ptr + idx]` as a free function with the dict declared last
  (scratch build/agent_m25/r6.cpp). So for two computed operands the order follows something internal (operand
  numbering after CSE), not the declaration.

### match_m27 follow-up: scale the vector in place (2026-10-10)

Applying rule A across the tree turned up a sibling rule that matched four functions: **a vector scaled inside a
bigger expression (`Vec4Add(a, v * s)`, `x -= v * d * k`) and the same vector scaled in place first
(`v *= s;` on a named copy, or `e = v * s; e += a;`) give different XMM numbers, splat slots and load order.**
The in-place form is a separate statement, so its operator's `float t = s` splat temporary gets its own slot and
the operands are loaded before the multiply; inside one expression the temporaries share a slot and the loads
follow the multiplies.
- ClipVelocity 0x11F800: `CVec4 s = row * d; s *= k; m_E0 -= s;` MATCH (was `m_E0 -= row * d * k`: one splat slot
  for d and k, each splat right before its multiply; the game has d at +0xC, k at +8, both splats first). The raw
  `_mm_mul_ps(_mm_mul_ps(row, load1(&d)), load1(&k))` also matches.
- ClipRayToPlanes 0x10BE70 and ClipRayToHull 0x10BCC0: `CVec4 end = *dir * 100.0f; end += *start;` plus the lerp step
  `delta *= t; end = Vec4Add(*start, delta);` MATCH both (grid of 8 in build/agent_m27/genv.py: only that pair; each
  half alone is 26 / 107 lines off).
- UpdateSparks 0x18AF90: `vel *= dt; newPos = Vec4Add(oldPos, vel);` (vel already a local copy) MATCH; the old
  `Vec4Add(oldPos, vel * dt)` swapped the XMM numbers of pos and vel, a separate scaled copy was 85 lines off.
Not every XMM-role diff is this: CKey::Tangent 0x163D60, MovePartClamped 0x129340, SegmentHitsSphere 0x1B0500 and
CEngineLayers::Update 0x13DCA0 got worse with every in-place form (variant files under build/agent_m27/). Try it as
a small grid (in-place on the copy, `e = v*s; e += a`, original) with tools/variants.py; keep only a MATCH.

Rule A itself has a limit: a reference to an **array element** (`const CVec4 &pl = planes[i]`) is CSE'd to the
same code as writing `planes[i]` out (0x10BE70: identical diff). It applies when the reference's base is a field
load (`car->m_matrix->row[2]`). And the reverse holds too: CollectSurfaces 0x109D20 reads its xyz through
`const CVec4 *pos = &m->row[3]` in the game (`[esi]`, `[esi+4]`, `[esi+8]`), so there the pointer local is right.

`tools/variants.py` replaces everything from the function to the next `// FUNCTION:` line, so statics, structs and
datadefs between them are lost and the variant fails to compile; build/agent_m27/addtail.py appends that tail to
every block.

## match_m28 (near-miss round)

Matched: 0x10B210 (local array size from the frame: `sub esp,0x68` => float depth[22]; the permuter's best variant
differed only in that one line, which it cannot see as a source change), 0x16AEA0 (LapDistance stand-in with the
real body so the argument stays in ECX), 0x16AE20 (m_788 typed char + hoisted `CVec4 *dir`; a local `CVec4 pos`
copy of the driver position spilled through the stack, 14 lines worse). Tried without success (notes updated in
source): 0x10EFB0 (compound ||/&& conditions: same layout, false-return block still last), 0x17A3C0 (operand
order / temp for g_minBoostTime * m_rate: the compiler canonicalises, the game's load of m_rate from memory after
the 0x4C store is unreachable from source order), 0x1BB020 (`if(!p) return;` form: the game's `add esp,4` after the
call vs our `pop ecx` looks like an LTCG-compiled callee vs the pinned cdecl stand-in), 0x2D530 (SeriesAbort as a
CSeries member to get the game's `mov ecx,esi` before the tail jmp: no effect, and it broke CSingleRace::Slot6),
0xCB010 (chained to Refresh 0xCB040, car-pick widget; skipped).
List of drifted-NONMATCHING functions with equiv levels: build/agent_m28/drift.txt (most are "different", not near).

## match_m29 (drifted-NONMATCHING round)

The "annotated as matching but the harness differs ... never matched at its last edit" notes are not all source problems; four causes were found.
- **Over-escaping harness pin (10 + 1 matches).** `harness/cg1/online/C_vt_003AC6F8.drv.cpp` listed `&g_lobbyRecord` in `harness_escape_lobby`. With the address taken, every char/bool store (`m_busy = true` ...) may alias the pointer, so its load stays after the stores; the game loads it before them (FindUserByMail 0x1BBC40: `mov edx,[g_lobbyRecord]` before the flag stores). Removing the pin: 79/95 -> 89/95 in that TU; matches: 0x1BBC40, 0x1BBCA0, 0x1BC250, 0x1BB9F0, 0x1BC150, 0x1BC3A0, 0x1BAD70, 0x1BA310, 0x1BAAF0, 0x1BC480. Same pin in C_vt_003AC0C0.drv.cpp: 0xA6030 matches (9/13). The workaround locals the previous workers tried ("record/lobby locals at five positions") were chasing this. A pin on a global that the original keeps private to one TU is wrong; check the notes of the whole TU for the same symptom.
- **Tail merging (0x67D80).** The game keeps `SetState(138)` in the b==3 arm and the default arm separate and merges the two `SetState(260)` tails; ours did the reverse. `case 2: stores; SetState(260); return;` listed first in the inner switch, `case 3` falling out to the common SetState(260) reproduces it.
- **Not a harness issue (documented in the notes):** CB3TwoPlayerSplitScreenStage::Start 0x209A0 is the same two-return-copies layout as CB3OnePlayerStage::Start 0x1A000; CB3TwoPlayerSplitScreenStage::Render 0x20B30 differs only in `mov ebx, edi` (the game reuses EDI = g_viewCamera2 after the Update call; ours re-materialises it, so the Update stand-in's EDI isn't seen as preserved; a loop-free stand-in made it worse, this moved to ESI); CVehicleAudioMgr ctor 0x134F80 is the known container-constructor ESI/EDX gap (ltcg-conventions.md Open questions); PopMessage 0x1BBAE0 now uses a register dec (local n) but the `lea edx,[ecx+base]` before the text-pointer load is still different.
- Not attempted for lack of a cheap lead (diffs of 100-3900 lines, allocation or constants): 0x765E0, 0x787C0, 0xA6140, 0xB2350 (its `mov esi,[g_promptButtons...]` is loaded before the `jne` in the game), 0xC4620, 0xCD560, 0xD0440, 0xD0610, 0x156300 (FindSound EBX/EDI homes, known open question), 0x19DC60/0x19DDF0 (CTrafficAxle: MVP round files), 0x1A3A80.

## match_m30 (standinaudit fixes)

Applied the `tools/standinaudit.py --all` ASM and NEVER-WRITTEN findings, one TU group at a time, comparing every function's status before/after (`progress.py --no-map <tu>`). Result: **no match gained and none lost.**
- ASM_OPAQUE() added to ~35 plain stand-ins of asm originals: DrawFePanelEx 0xFAE00 (20 drivers in frontend/online, frontend/widgets, net, online), DrawFeMenuText 0xF29B0, Draw2DImage 0x1C1A60, Draw2DSprite 0x1C1930, FeTitleBackDraw, PromptDrawA/B, DrawFeBar, HudDrawFontText 0x1C5330 (shared header hud_text_standins.h), CB3HUDSpeedo::Update, the CLobbyClient slot stand-ins (lobby_slotstubs.h, lobbystubs.h, net/lobby_vstubs.h). All neutral.
- Dropped never-written escapes: g_boostGlowTint 0x3FCB00, g_hudTrafficText 0x3A0970, g_menuBankPath 0x3EC270, g_settingsCaptionIds 0x3EB094, g_globalFontName/g_headFontName 0x3C84C8/CC. All neutral.
- Rejected: ASM_OPAQUE on the ai/C_vt_003B1204.drv.cpp `CVehicle::Func_1204C0` stand-in loses 0x170820 (R6f again; the audit flags it because the src body has asm, but its callers are not affected by that). PackColour 0x1C6920 is hand-shaped for Draw2DRects' convention. ASM?/CALLS-ASM rows whose stand-in already calls a `g_xClob()`/`g_xFp()` thunk are already opaque (false positives).
- Conclusion: the remaining NONMATCHING functions in these TUs are not caused by transparent stand-ins; further audit fixes are fidelity only. Full detail: build/reports/match_m30.txt.

## match_m31 (retry of NONMATCHING functions whose note blames a callee/stand-in)

Input: tools/nmdeps.py (118 functions). Triage: most notes only mention a matched function in passing; about 15 really blame a callee or stand-in.
- 0xB4590 PollExitPrompt MATCH: the 0x63B00 FeStartScreenBack stand-in was a pure sink (flag on the stack, fade=ECX/result=EAX). Two causes: (1) the driver called PollExitPrompt from the aligned helper, so R11 sent the third (byte) parameter to the stack; calling it from the unaligned HarnessEntry gives flag=DL; (2) register assignment follows the stand-in's own use: storing `result` and the flag byte into the fade and testing `result < 3` (like the real body) gives fade=EAX, result=ECX. Evidence: harness/frontend/online/C_vt_003ABE34.drv.cpp.
- 0xC2DF0: the 0x17750 stand-in replaced by the real ActivePadsConnected body fixes the prologue/call/epilogue (the function stays NONMATCHING in the per-player loop allocation).
- 0x173E40 SideFlags: the AILaneRight2/3 blocker is gone (both MATCH); declaring `flags = 0` first fixes the init-store order; 4 lines left (eax/ecx set-up order before the AILaneRight0/1 calls). 0x174AF0: no longer Right2-blocked, but ~60 lines remain (Point 0x174740 call set-up, len merge).
- 0x1354A0 Service: three stand-in shapes for UpdateEngine 0x1CA530 (CONV_STACK on the floats, simplified body) all keep `this` on the stack/EBX instead of EAX; open.
- 0x1BB020: a leaf getter stand-in for 0x1B35F0 (no g_lib clobber) does not change `pop ecx` vs the game's `add esp,4` nor the `jne L; ret` layout.
- 0x1B7D80 is blocked by the inlined SPeerSlot::Reset 0x1B6840 (still NONMATCHING), not by NetPeerAssign.
- Stale annotations: 18 functions had ledger MATCH (and tryfn MATCH) but a NONMATCHING FUNCTION line; tools/unmarkstale.py rewrites the note (no match gained: they were already counted). 0x155f70 (size artifact) left alone.
Full detail: build/reports/match_m31.txt.

## match_m32: frontend first-pass register-home gap (no single shared cause; three harness/shape causes found)

The cluster (0xE21D0/0xE2480, 0x98E80, 0x7B970, 0x72600, 0x72810, 0x72A30, 0xADFE0, 0x80730, 0x82FC0, 0x8BD20)
has no one cause. What the survey found, with evidence:
- **Pinned custom-convention stand-ins (R6f).** harness/frontend/widgets/C_vt_003AB4D0.d80e0.cpp pinned
  `IsEventOnCourse` (original 0x158080: event=ECX, region+course on the stack) and `IsOnCourse` (0x1579A0: region=EAX,
  entry=ECX, course on the stack) with `PIN_FUNC`. A pinned function keeps its declared convention, so
  0xE21D0/0xE2480 pushed all three args (`push ebp; push esi; push edi; call`) and the event index was held live
  differently. Unpinned, with `g_d80Sink[0] <<= event;` (shift count forces ECX; `= event` gives EAX), the call
  sites read `mov ecx,ebp; push; push; call` like the game. `tools/harness.py --dump IsEventOnCourse` shows the
  entry register. This did not by itself match PrevEntry/NextEntry.
- **PrevEntry/NextEntry remaining gap:** game this=EBP, region=EBX (one load after the pos guard), one i=ESI for
  both loops; ours this=EBX, event i=EBP, vehicle i=ESI, region spilled. Allocation order in ours is EBX, EBP, ESI,
  so the game ranks region > this > i and ours ranks this > i_ev > region. An outer `int i;` shared by both loops,
  region/ptr-walk locals at the top, and a 3-minute permuter run (265 -> 213) did not change it. Open.
- **Cached `strings` local and un-escaped `g_textBank` (R6g).** 0x7B970's item stores reload
  `[g_textBank]; [+0xC]; [+off]` each time in the game. Ours cached `g_textBank->strings` in EBP (source local) and then
  g_textBank in EDI (not escaped). Dropping the local and adding `&g_textBank` to the driver's escape array fixed the
  load pattern; the function still differs (screen EAX vs ESI, constant 3 in EDI). Escaping g_textBank in
  online_005's driver changed nothing for 0xADFE0 (63 diff lines before and after).
- **`and esp,-N` frames (0x72A30, 0x72810):** a dead CVec4 in a static inline helper that calls nothing (the
  FeFaderBegin recipe of C_vt_003AC06C.cpp) did NOT realign 0x72A30 (alignaudit: AND-MISSING both ways); the alignscan
  hint lists only 2-4 W callees, and 0x72810 (virtual slot, `and esp,-8`) has one W callee (0xCA090). Open.
- 0x98E80: the game spills a dead `lea edx,[ebp-0xc8]` pointer to [ebp-0xc] and re-zeroes EBX after an EBX-clobbering
  call; ours has no EBX at all. Not attempted further.
Detail: build/reports/match_m32.txt.

## match_m33: two "pure scheduling" near-misses were a call set-up cause (2 recovered, 5 open)

Both recovered functions were filed as "only the push scheduling differs"; the cause was how the callee's
*register* parameters are declared / stood in, which decides WHEN the call site computes them.
- **0x520D0 ShowRaceTime (hud_008) MATCH.** Game: the four constant pushes come before the colour-copy dwords, then
  `&colour`, `&pos`, `this`, and only last `lea eax,[text]; lea ecx,[pivot]` (text=EAX, pivot=ECX register args of
  CHudSprite::SetText 0xF68E0, ret 0x20). Ours pushed `lea eax,[text]; push eax; lea ecx,[pivot]; push ecx` FIRST:
  the hud_008 stand-in (`g_sink = pos + ... + pivot + text`) did not pin them, so LTCG made both stack args. Fix in
  harness/hud/hud_008.standins.cpp: first statement `g_sink521 = (int)text << (int)pivot;` (text=EAX, shift count
  pivot=ECX), the stack args CONV_STACK'd as before. `--dump SetText` must end `ret 0x20` (not 0x24: a pivot used
  only after other statements stays on the stack). No source change in the function.
  General: a callee-saved/scratch register arg is set up LAST at the call (after every push); if the harness shows
  those lea/mov BEFORE the constant pushes, the stand-in has them on the stack. Check `--dump` of the stand-in first.
- **0x1AD7A0 EntityMgr_RenderStreamLit (entitymgr) MATCH.** Game at the RenderWater call: `push refl; (movsx wc;
  reload index from its stack slot; compute list into EDI); fov via xmm0 store/reload; push fov; push this`. Ours
  computed the water list (EDI) before `push refl`. `RenderWater(float fov, CMeshGroupList *refl, CMeshGroupList
  *list)` had the register parameter LAST; declaring it `(float fov, CMeshGroupList *list, CMeshGroupList *refl)` (list
  stays EDI, refl and fov stay on the stack) makes the call site evaluate refl, then list, then fov = the game's order.
  Register params may sit anywhere in the declaration (R-18) and where they sit sets WHEN they are computed relative
  to the pushes: a register arg declared between two stack args is computed between their pushes; declared first, it
  is computed last. Only stack args' order is fixed by the pushes. Changed: include/world/staticworld.h, src/debug/
  entitymgr.cpp (definition + call), harness/debug/entitymgr.drv.cpp (call); no other callers; 0x1AD120 unchanged
  (still NONMATCHING, 120 diff lines before and after).
- **Open, with what was tried (no match lost; budget 8 runs each):**
  - 0xABB90 / 0x7EC80 (shared left/right cue layout): the game keeps the first cue copy right after the CE080 call and
    the CE140 arm jumps back. Tried this round: cue as `#define`, backward `goto cue` into the first arm (identical
    output to the baseline), `lr` flag + one cue after an if/else-if chain (identical output), `if (m_10 || m_1C) {
    if (m_10) .. else .. cue }` (17 -> 109 lines). The three canonicalise to one layout (esc33 rule: IL-identical tails
    end up as the LAST copy). The two copies must differ in source somehow; not found.
  - 0x9FC20 ShowRows: slots game unused+0xC, out+0x10, sz/origin+0x18, spr+0x20 vs ours unused+8, sz/origin+0x10, out
    +0x18, spr+0x20. A 400 s permuter run (2065 variants) stayed at 45; scalar `szx/szy` instead of `CVec2 sz` gave 44;
    sz copied inside the block 64; a 16-aligned local in the FeDrawCellText stand-in changed nothing.
  - 0x163630 CKey::Hermite: the game reads `o.w = v[3]` from memory after TransformVec4 (`mov eax,[esp+0x10]`), ours
    forwards the constant 1.0 (a second use) and hoists it into XMM5. Non-const `float *v` in TransformVec4 (decl, def,
    render2d stand-in), v as CVec4, `CVec4 o = TransformVec4(..); o.w = v[3]`, four store orders and an initialiser list:
    no change (29-42 lines vs 31). A volatile read of v[3] puts the 1.0 load where the game has it but grows the frame
    by 0x10. The reason the game does not forward v[3] is unknown.
  - 0x1F450 ResetTrackRecords: cases 2 and 3 are still merged by the compiler. Tried a shared outer `int i;` for cases
    0-2 with a separate `j` for case 3, a pointer-walk case 3, a counting-down case 3, `default:` for case 3: all
    produce the same merged loop (78 lines) or worse (106-110). The compiler merges even differently-spelled loops.
  - 0xED6C0: not retried beyond the report (three independent clusters: m_18[i] reload, XMM homes, movzx).
Detail: build/reports/match_m33.txt.

## match_m34: applying the M33 rule across the scheduling cluster (1 recovered of ~12 tried)

- 0x1CA790 CPlayerChannel::Init: MATCH. LoadChannelLayer (0x1CA820, obj=EAX, five stack args) was declared
  (obj, handle, a, b, c, p). The game computes `lea eax,[edi+8]` after pushing &m24 and before pushing &handleB
  (`push p, &m2d, &m28, &m24; add esi,0x20; lea eax,[edi+8]; push esi`). Declaring (handle, obj, a, b, c, p)
  fixed the order but ECX/EAX for &m24 stayed swapped; (handle, a, obj, b, c, p) matched both calls. So the
  rule is a position search: the register arg's index in the declaration decides how many pushes precede it.
- Stand-in first-use order did NOT help: CDDD0 (0x92E70: tried show-test form, Touch/show/arg permutations),
  D4700 (0x70ED0: real stores to this+0xA..0x14 then c via the pinned fastcall; c fell to the stack when the
  stores preceded the EDX use), FindListener (0x1481A0: pos[0..2] read then set; identical diff), NormaliseLook
  (0x111230: dropping ASM_OPAQUE; identical diff). Orig push/mov order varies per caller even for the same callee
  (convprobe shows both `push 0; xor al; mov ecx` and `mov ecx; xor al; push 0` for 0xCDDD0), so it is not a
  property of the callee at all in those cases.
- 0x12E3A0 (Func_1293D0 ECX-unused dummy): unpinning the same-TU definition and dropping the dummy removes the
  `xor ecx,ecx` but part then arrives in ECX (not EDX) and the callee pops itself; the pinned form is needed to
  keep EDX. Left as is.
- 0x15E060 / 0x1C8770 GetQuat: the cameratuning note was stale (frame 0x1E4 vs 0x1A4 now), not a call-site diff.
- Not tried (declaration change would touch hundreds of callers): Func_D0890 (flag=CL declared first; 0x7E660).
Detail: build/reports/match_m34.txt.

## match_m35 (2026-10-11): `this` is set up last

- **A member call sets `this` up last.** Where the game sets the object register first (the matrix in EAX:
  `lea eax,[m]`) and the other register argument after (`mov ecx,q`), no member declaration gives that order.
  Declare the callee as a free function with the object after the other argument: `GetQuatOf(CVec4 &q, const
  CMatrix &m)` in include/core/matrix.h. The body must live in the reordered function; a forwarder that calls the
  member still sets `this` last (tried first, no change). 20 of the 24 game callers of 0x11B10 set the matrix
  first. This matched 0x15DCB0, 0x15E060 and CQuatPos::FromMatrix 0x1C8770. Candidates for the same fix: member
  callees whose callers show `lea eax` before `mov ecx` (`python tools/convprobe.py xbe <va> --callers 30`).
- **Operand order of `a.w + b.w`.** The game loads `[ecx]` then adds `[eax]`; reading the second operand through a
  copy pointer gives that order (as match_m20), and a reference pair arriving in swapped EAX/ECX is fixed by
  declaring the parameters (inner, outer). Matched SphereClassify 0x1B0650.
- Tried and still NONMATCHING (notes updated): 0x1B6D40 (one `sub ax,cx` vs `sub eax,ecx`), 0x2D530, 0x1942F0,
  0x1629A0, 0x84B10, 0x1EDB0, 0x12E3A0, 0x1B3CA0. Ranks 26-80 of the near-miss list are mostly still untried.
Detail: build/reports/match_m35.txt.

## match_m36 (2026-10-11): the M35 order rule applied across the tree

- **Generalised.** Register arguments are set up last-declared-parameter-first, for free functions as well as
  members, and the register a parameter gets follows the body's first use. When the game sets the EAX operand
  before the ECX one, declare the callee with the EAX operand last and keep the body in that function:
  `ClampedDotR(const CVec4 &b, const CVec4 &a)` 0xFF0E0 (a=EAX, b=ECX; the real definition in
  net/C_vt_003AC6E8.cpp, callers audio_014/015, crashprops, vehicle_001, net AngleBetween switched) and
  `__stdcall GetEngineParamsOf(out=EDX, const CEngineAudioSource &src=EAX, f18)` 0x1594E0 (callee-pop needs the
  explicit `__stdcall`; the member is gone; callers 0x149730 and 0x14A0D0). Both call sets now match the game's
  order (harness diff lines of `lea eax` / `lea edx` identical). Stand-ins must read the same operand first
  (`_mm_mul_ps(b.v, a.v)`), otherwise the registers swap.
- **Matched:** CTrackAudio::Func_1518F0 0x1518F0 (ClampedDotR plus `return cond ? 1 : 0;` for the
  `mov eax,1 / xor eax,eax` tail; keep the bool type so the callers keep `test al,al`: an `int` return broke four
  matched callers, 0x1516C0/0x14D5F0/0x14D8A0/0x14DB50).
- **Order fixed, function still NONMATCHING for other reasons:** 0x10C3B0, 0xFF160 (xmm1/xmm2 normalise
  schedule left), 0x14A0D0, 0x149730 (frame/home diffs), 0x149DB0 (swapping the arguments of a symmetric
  ClampedDot fixed its lea order: `ClampedDot(d, listenerDir)` is `ClampedDotR(listenerDir, d)`).
- **Failed:** AILaneRight0/1 0x174610/0x174680 (i=EAX unsigned short, v=ECX; the game sets i first at 3 of 4
  sites): declaring (v, i, out) put i in EDX; reverted. Not tried: Draw2DRects 0x1C7430 (60 callers, 26 set EAX
  first; its 5-parameter signature has two register parameters and many callers), 0x13BD0 (8 callers, mixed),
  0x159C90 Solve (4 callers, mixed), 0x34F840 (fastcall D3D, mostly edx first).
- **Finding candidates:** `build/agent_m36/runall.py` + `swaps.py` run tools/tryfn.py over every NONMATCHING TU
  and list adjacent `!!` line pairs that are each other's swap (two `mov/lea e?x` lines in opposite order before a
  call); `order.py <va>...` counts the game's order per callee from convprobe. Only ~15 pairs existed tree-wide,
  so this class is now mostly exhausted.
Detail: build/reports/match_m36.txt.

## match_m37 (near-miss round, ranks 26+ of the permuter list)

Result: 1 recovered (CVehicleAudio::UpdateCommon 0x1372F0), nothing lost (2550 -> 2551 by progress.py). Two causes:
- **Hidden shared tail.** A `jmp` whose displacement is 11 bytes short with every instruction text equal means the
  game's arm jumps to a store our arm does not execute: the m_11EE arm of 0x1372F0 ends with `m_timer = 0.0f` (the
  `xorps xmm0,xmm0; movss [esi+0x98],xmm0` pair that the voice-fade arm falls into), and the compiler tail-merges it
  into the shared block. Writing the store in the arm (also semantically right) matched. Count the bytes of the
  jump difference and find which instructions it skips before touching branch shapes.
- **Register arg order, single caller (M36 rule).** UpdateVoiceD 0x137E20: game `mov eax,edi (racer); mov ebx,esi
  (this)`; declared (va, racer) instead of (racer, va) (the EAX operand last): its caller then matched.
Tried without success (details in the NONMATCHING notes): ClearLists 0x17F6E0 (reading `list.start` twice fixed the
+0x12 base, 7 -> 2 lines; the movzx/add order is left), FindSound 0x1C9E50 (3 more forms), Func_12E450 (5 forms),
Commit 0x152CC0 (3 forms: id-first, local param pointer, handle local), Restart 0x1BED80 (loop zeroing gives no rep
stosd), FeDrawCellText 0x1C4750/0x1C4850 (pivot pointer local, font local), RenderWater 0x3D9E0 (the game stores
[+0x99C] after `push esi`; inline arg / store-after-call forms worse), UpdateVoiceC 0x137D90 (null edge threaded onto
the `m_voiceC = 0` store, three forms), EdgeDots 0x12D280 (own helper with no vector temps: no change),
CompareRacers 0x18E860 (callers of 0x194200 mix ecx-first and edx-first: scheduling, R9b).
Detail: build/reports/match_m37.txt.

## match_m38 (near-miss ranks 81-160): +3

0x109CE0 (volatile byte read masked as int: `movzx; and eax,0xff; cmp eax,K`), 0x17EC0 CInput::Jolt (CONV_STACK on type,
player and the unused delay: ret 0x14 as in the game), 0x10F770 (vehicle_005 Func_104840 stand-in unpinned, noinline, memset
body: the caller no longer sets the ECX dummy). 0x109D20 13 -> 8 lines (matrix pointer local after the count store; the load
still sinks). Failed with causes recorded in the NONMATCHING notes: 0x1BED00 (body decides the ESI/EAX/ECX homes, two
declaration orders identical), 0x1A8EE0 (test eax,eax after add), 0x1BB020 (untested idea: pure-leaf stand-in for the
ECX-preserving getter 0x1B35F0 so the caller can not use `pop ecx`), 0x53DE0 (HarnessEntry stays `and esp,-8`), 0x1B5BC0.
Detail: build/reports/match_m38.txt.

## match_m39 (near-miss ranks 161-240)

Two matches, both cheap source-shape causes (details build/reports/match_m39.txt):
- 0x54BF0 FindAward: a descending search in a 1-based table where the game decrements before the compare
  (`dec eax; cmp edx,ecx; je; test eax,eax; jne`, the hit returned as `lea [eax*4+table+4]`) is `int i = N; while (i--) { if (rows[i + 1].k == key) return &rows[i + 1]; }`;
  for/do-while/pointer forms and `i != 0` all gave 15-17 lines (variants.py, MATCH on the first try of that form).
- 0x23AB0 GetOwnerValue: a compare that the game does NOT constant-fold (`cmp eax,edx` inside the `mode == 2` arm, mode kept in EDX) needs a
  local copy of the member (`int m = mode; if (mode == 2) { if (f < 0 || f == m) ...`), and the layout (`xor eax,eax; ret` BEFORE the last load) needs early
  `return 0`s: `if (type != 0xD) return 0; ... if (c1) return a; return 0; } if (c2) return b; return 0;` (the nested-if form with one final return puts the load first). 12 -> 6 -> 0 lines by the two steps.
Partial: 0x1AE2A0 BeginFrame: `flag = g ? 1 : 0; Prepare(this, flag)` gives setne; two calls in an if/else (`if (!g) Prepare(this,0); else Prepare(this,1);`, the game's `jne L1; xor ebx,ebx; jmp; L1: mov ebx,1`) gives the branch and the `mov byte [..],1` immediate in the loop (the flag is no longer a register); the shared pop/ret of the loop guard is still different.
Failed (cause recorded in each NONMATCHING note): 0x146480 (a g_abFp()-free IsPlaying stand-in keeps XMM0 live but cost one match in audio_014: 28 -> 27, reverted), 0x1B7D80 (NetPeerAssign `(id, table)` order: no change), 0x197920, 0xF30F0, 0x147700, 0x136160, 0x1B4F00, 0x1CE9F0, 0x1637C0, 0x17DF50, 0x1BA00 (see the report).

## match_m40 (near-miss ranks 241-320, 2026-10-11)

Yield 1 (2559 -> 2560): C_vt_003AB568::Next 0xCB010. The cause was in the DRIVER, not the source: Refresh 0xCB040 takes `this` in EBX in the game, and the driver called it from HarnessEntry under `FE_ALIGNED_FRAME()` (a CVec2 local), which re-homes an EBX `this` on the stack (R7d) and makes the callee's caller (Next) emit `push eax; call; pop ecx`. A `static __declspec(noinline)` helper that calls Refresh, and a HarnessEntry without CVec2, fixed Next and also Refresh's convention. Refresh itself went 330 -> 9 diff lines: `if (m_mode != 0) { if (m_mode > 0 && m_mode <= 2) {..} } else {..}` (the game's `je` goes to the track arm), each (pivot, pos) pair in its own sibling block with pivot declared first (frame 0x38 -> 0x20, all stack slots equal). What is left is the XMM number order of the hoisted constants (R8b).

Findings that did not turn into matches (details in build/reports/match_m40.txt):
- 0x197680 RegisterNetworkSlam: declaring the callee SlamImpl with the EAX operand FIRST (`SlamImpl(mine, other, arg, flag)`) reproduces flag=EAX / racer=EDX and the game's push-flag-first, which no other form did, but evaluates theirs' slot before mine's; mine-last evaluates in the game's order but with the wrong registers. The two properties come from opposite declaration positions; a register arg in the middle (`other, arg, mine, flag`) gives racer=ECX.
- 0x1C67D0 CSpriteView::Render: the NONMATCHING note (epilogue pops) was stale; the diff is the Step2DPool call (acc in ECX in ours, EAX in the game; the game's body loads clip into ECX first). 0x1C4950: float height XMM5 vs XMM6 is SetupTextBox's own allocation.
- 0x1BEAE0: hoisting `int localId = session->m_localPlayerId;` above the zero stores gives the game's first load; the float field copy m_817c -> m_restartValue goes through an integer register in the game (a float or int local changes it).
- 0x167BF0, 0x5FFD0, 0x125CF0: variants.py grids (3-4 forms each) all scored worse than the baseline.

## match_m41: applying the M40 driver finding (no new matches)

Audit of every driver with FE_ALIGNED_FRAME / ALIGN_PROVIDER / ALIGN_NEED (build/agent_m41/scan.py lists the ones whose HarnessEntry or a non-noinline function holds the frame, crossed with progress.json). Result: apart from the already-fixed C_vt_003AB568, no driver left an aligned frame in HarnessEntry in front of an EBX-this NONMATCHING target. The FE_ALIGNED_FRAME users (AB4C8, AB4F0, AB500, AB5A0, widgets_010, render2d_005) already keep the frame in noinline helpers; AB530's HarnessEntry frame is faithful (convprobe 0xC7C20: its game caller 0x74C60 has push ebp / and esp,-16) and its only NONMATCHING target (0xC7C20) differs in body shape, not frame.
Experiments (all reverted, scores identical or worse; every touched TU re-run with progress.py --force, total stays 2560):
- screens_022 0x82FC0 (game this=EAX + x on stack, ret 4): calling it from a noinline helper holding ALIGN_PROVIDER leaves it at this-on-stack/ret 8 (score 277 both ways): the convention choice is not the frame.
- AB4D0 0xE0740 / 0xE0250: the game has exactly one caller each, inside a src function (0xE0250 -> 0xE0740; 0xE1F10 -> 0xE0250); removing the driver's extra CallE0740/CallE0250 changes no score (300/104).
- AB4C8 0xEFC60: dropping the driver's ArrowCaller makes 0xEFC60 inline into its only game caller 0xEFF90 and vanish as a target (score '?'): the extra driver caller is what keeps it out of line; keep it.
- ABE54 0x98370 (vtable-only, own `and esp,-8`): calling Slot0 from a non-aligned noinline helper instead of the aligned helper: no change (12).
Rule: a driver caller is only evidence about a target if the game has such a caller; when the real caller is a src function, a duplicate driver caller neither helps nor changes the target, except that it keeps a single-caller function from being inlined.

## Frames exactly 0x10 too big (p486-p490, 2026-10-11)

Several frontend drafts ended with a stack frame exactly 0x10 larger than the game's: B8BC0 0x44 vs 0x34, DAED0 0x64 vs 0x54, E84E0 0x1c vs 0x14 the other way, and A4220's slots were 0x10 off. In C_vt_003ABEA4::Slot2 0x88CF0 (p490_fe) the cause was a CVec4 `a = b` memberwise copy inside an inlined record copy (`rec.m_00 = tmpl.m_00`), which costs a 16-byte temporary. The fix needed three changes together:
- Copy the payload directly (`rec.m_00.v = tmpl.m_00.v`). This drops the temporary but turns the `and esp,-16` realign into -8.
- Add CONV_ALIGN16_OBJ() in the call-free copy helper. This restores the -16 realign, but the dead object still keeps its slot.
- Write the template-record stores after the record copy, so colour, text and centre go straight into `rec` and the template is updated last.

Only then was the frame 0x44. Rule: when a frame is 0x10 too big, look first for a vector struct assigned by value. The store order around it also decides the stack slots.

## p476_near: the equiv.py "reorder/regalloc" near-misses (1 of 10, 2026-10-11)

- AddHit 0x12F9B0 (physics_002) matches. The game computes `idx*0x30` (`shl ecx,4` after `lea ecx,[ecx+ecx*2]`) and a separate `(idx*3+9)*16` lea for one sub-field store. Write that field as float arithmetic on the object, `float *d = (float *)obj + (idx * 3 + 9) * 4; d[0]=dir[0]; d[1]=dir[1]; d[2]=dir[2];`. Take a slot pointer (`SPartHitSlot *h = &obj->m_hits[idx]`) only for the pos store, and write the later w/kind stores through `obj->m_hits[idx]` again. Otherwise the compiler folds +0x80 into `h`, and the offsets become +0x1c/+0x20 instead of `ecx+0x9c/0xa0`.
- Unsolved, shared by 0xB95B0, 0x18D020 and 0xD7F00: the game loads a small constant register (`mov dl,1`, `mov edx,1`, or a float-typed `xor edx,edx`) immediately before its first use; ours hoists it to the head of the store run. Chained assignment, a named local, bool/int/char and store reordering don't move it. Likely the constant is created at a different IL point in the game, for example inside an inlined helper. Try an inline helper that does the store next.

## esc45_thiseax: `this` arriving in EAX and copied, where ours arrives direct (2026-10-11)

**Rule (lab-proven).** A parameter that the function uses itself AND passes to a callee that takes it
*directly* in a callee-saved register R (ESI/EDI/EBX, a custom convention the callee chose because it never
writes R) is allocated to R in the caller and arrives in a scratch register (EAX first) and is copied:
`push esi; mov esi,eax`. This is a second cause of the R3 "scratch arrival copied" form, besides writing R
elsewhere: the game functions below never write R after the copy. A parameter that is only forwarded (no
other use) still arrives directly (R3a). The caller's own call shape does not matter (R7 holds).

Lab: research/phase4/conventions/e45_thiscopy.cpp (`python research/phase4/conventions/run.py
research/phase4/conventions/e45_thiscopy.cpp -s "@W"`): G() takes this=ESI direct. F0
(loop, no G call) gets this=EDI direct; F1 (one G call between two uses), F2/F3 (G after a loop, also through a
forceinline wrapper) and F4 (G first) all get `push esi; mov esi,eax`. F5 (`g_fp(); G();`, pure forward)
gets ESI direct; F7(o) forwarding `o` only gets o=ESI direct and this=EDI direct.

Game cases: CB3TrafficVehicle::Update 0x1A6B40 (`mov edi,eax`; calls Drive 0x1A7910 this=EDI direct),
CRoadNode::Init 0x1A5680 (`mov edi,eax`; calls RefreshTimes 0x1A5790 this=EDI direct), CB3TrafficSystem::UpdateLoad
0x1A13F0 (`mov esi,eax`; calls SetLanesFromData 0x1A2770 this=ESI direct).

**Diagnosis recipe.** If the game copies a param from EAX into R and ours takes it in R (or another register)
directly: list the function's callees (`convprobe.py xbe <callee>`) and find the one that takes the value in R
directly. Then check that callee's convention in OUR build (`harness.py --dump` or its tryfn diff head). If it
is wrong there (stack or another register), fix the callee first; the caller's boundary follows. A probe
that deletes a suspect call (one run, then revert) shows whether a competing fixed-register demand is the cause.

How it played out here (trafficmodels 29 -> 31, nothing lost):
- RefreshTimes 0x1A5790 had `this` on the stack (ret 0xC) because one `float *cell` was computed for all
  three arms; it was a fifth value live across RandomTime next to EBX/EBP/ESI/EDI. The cell pointer as a local
  of the onlyDue arm only (the other arms index `this` directly) MATCHES.
- That fixed CRoadNode::Init's boundary (this=EAX copied to EDI, links=EDX; was ECX/ESI): 68 -> 36 lines, left
  are the m_scripted branchy store and a pointer-based zero pair (bool helper / zero-pair helper / `? 1 : 0` /
  base +0x50 all gave identical output).
- Init's old links=ESI was a fixed ESI demand inside UpdateLoad, which pushed `this` off ESI into EDI direct.
  With it gone, UpdateLoad gets `push esi; mov esi,eax` like the game (737 -> 721 lines; frame 0x14 vs push ecx
  left). A probe that removed the Init call alone gave the same boundary.
- CB3TrafficVehicle::Update 0x1A6B40 got its boundary the same way when p504 replaced the Drive stand-in by the real
  body (this=EDI direct). The p495 note blamed the driver; a single-call driver gives the same EAX copy.
- UpdateModelLoad 0x1A4260 MATCH: `&g_localOwnerId` escaped in harness/world/trafficmodels.btv.cpp. The game
  reloads the owner id after every CLock::TryAcquire (whose `busy = -1` store may alias it); unescaped, LTCG
  kept it in EDX across the call in both UpdateLoad and UpdateModelLoad. Other drivers already escape it.
- EnterBrowse 0x95430 (C_vt_003ABF94) already had this=EAX since esc29; LobbyPromptCb7 0x94F90 matches. The
  PROGRESS.md queue item is stale.

## esc80: score-6 near-misses, negative results (2026-10-15)

None of the score-6 functions matched (report build/reports/esc80_close.txt). What was learnt:
- **The score is the arbiter, not the diff kind.** Moving `g_feCurrentScreen = this` first in Show 0x70B40 (the
  order of the matching sibling 0x818F0) fixed the store order and still read "2 moved", but the weighted score
  went 6 -> 8 (the `this` push moved further away). Re-score with `build/scoreall.py --only <tu>` before keeping
  a change. Caution: `--only` rewrites build/reports/scores.tsv with that TU alone; re-run the full scoreall after.
- **A CONV_STACK-pinned float parameter is always the loaded operand** of a commutative SSE op
  (`movss xmm, [ebp+8]; addss xmm, [member]`), because the pin makes it an address-taken local. The game's
  plain stack-home parameter is the memory operand instead (UpdateFlash 0xC12A0). An int-bits parameter
  (`*(float *)&dt`) unpinned is registerised into XMM2; pinned it is unchanged. No pin that keeps a float on the
  stack without escaping it is known; this blocks every function whose only diff is that operand order.
- **Commutative float sums take their operand order from value numbering, not source order.** In
  CMatrix::GetQuat 0x11B10, writing case 1's `m00` as `row[0].x` instead of `m[0][0]` left case 1 alone and
  FLIPPED case 2's `m00 + m11`: the new expression gets its own value number and the order of the other sum
  changes. The earlier 64 source orderings could not have worked; the lever is which expressions share a value.
- Scheduling ties seen at score 6 and not moved by any source form tried: memset `lea edi` vs `mov ecx,N`
  (0x1BED80: memset of `&arr`, pointer local, inline and forceinline clear helpers), register-argument set-up
  before vs after the last push (0x92E70, 0x7E660: the original's other call sites of 0xCDDD0 use both orders, so
  it is per call site), the text id load vs `g_textBank->strings` (0xD6250: an inline TextString(id) helper;
  ModeTextOn(10 + i, 0) is not inlined), the hoisted-constant order (0x179D0, 0xE4270: int literal 0, `x + 20`,
  member-by-member stores), the comparator's argument loads (0x18E860: an inline CompareProgress(a, b)).

## esc83_close: score 7-12 near-misses (2026-10-15)

Six matched (report build/reports/esc83_close.txt):
- **Base-class `this` blocks load hoisting.** CPlayerCar (vptr at +0) derives from the non-polymorphic
  CCarFields (+0x10). Stores made inside `CCarFields::ZeroForces` go through the adjusted base pointer, and
  the scheduler won't move the later vptr load (Slot7 tail call) above them; the game loads the vptr first.
  The same five stores written as a CPlayerCar member with `.v = _mm_setzero_ps()` (ZeroForcesV) let it
  hoist: 0x10F8A0 MATCH. The reverse holds too: the game keeps `m_matrix` loaded below the B0..BC float
  stores in 0x10F7E0, which needs those stores through a `float *v = &f->m_B0` pointer (2 moved left).
- **A value loaded early to a scratch register, then `lea esi,[eax+k]` at first use** (ours folds it into
  `mov esi,[mem]; add esi,k`) = the value is an inline helper's argument: `BeginSurfaceProbe(&p, mat, w)`
  (0x109D20 MATCH). Same family as esc79.
- **R11 applies to both callers of a 3-register-param callee.** EdgeDots 0x12D280 (EAX/ECX/EDX + 2 stack)
  kept c on the stack until (a) the driver called it from a noinline helper with no CVec4 temporary (the
  sibling call `g_dOut = ClampToBounds(..)` returns a CVec4) and (b) the aligned src caller used an esc44
  `static __forceinline` wrapper. Either alone did nothing.
- **Convert-from-memory `cvttss2si eax,[slot]` after a store of the product to that slot** = inline asm
  conversion (`inline int TruncSS(float f) { __asm cvttss2si eax, f }`, C4035 off): 0x152B00, 0x152B50.
- **A harness-convention near-miss is fixed by the stand-in's callees, not its own shape**: the 0x1CA530
  stand-in got this=EAX->EDI only after its callees had the original registers (voice update this=EAX: use
  this only before the call; player update this=EDI: take the per-iteration stores off `this` so the
  channel walker gets ESI); plus ICF had folded two identical `g_hook()` stand-ins (0x1354A0 MATCH).
- Not solved: 0x111230 (push of a __stdcall arg after the 3rd movaps), 0x111850 (spill-slot swap; a
  no-variable `t->slots[i]` form is far worse), 0x12B280 (damage copied ECX->EAX, loop entered through
  the alignment pad).

## esc79: score 4-5 near-misses (2026-10-15)

One of 15 matched (report build/reports/esc79_close.txt):
- **A load the game schedules above an aliasing store = the store is inside an inlined callee that takes the loaded
  value as an argument.** PollPrompt 0x97EE0 reads `m_persona` and `g_lobbyRecord`, pushes the TagFieldSetString
  arguments, and only then stores `g_lobbyRecord[0] = 0` (0x97F07..0x97F1C). Written as two statements the store
  comes first and the char store blocks the member load. A `static __forceinline TagFieldStartString(buf, size, tag,
  value) { buf[0] = 0; TagFieldSetString(buf, size, tag, value); }` evaluates the arguments first, which also moved
  PollPrompt's `this` from EBX to the game's ESI and matched its caller Slot0 0x97AF0 (callee register = callee body,
  R3c). Left in PollPrompt: both arms' first push (`m_persona`) is now hoisted above `cmp m_mode,1`.
- Open, each seen twice: (1) free-list push `mov ecx,[list]; mov ecx,[ecx+0x10]` ... `mov edx,[list]` (game) vs
  EDX/ECX then ECX (ours) in C_vt_003AB518::Release 0xC3620 and CSoundBankList::Unload 0x1C9DE0; the
  FeFreeRootSprite body shape (no `f` local) gives the same. (2) A constant sub-object offset the game materialises
  (`add edi,8` / `add ecx,8`, then `[reg+off-8]`): FillRecordRow 0x1E5F0 (session+8) and CSeries::LoadStage 0x2D5B0
  (current+8); a multiple-inheritance base at +8 with an inline member getter still folds. (3) CSeries::Slot6 0x2D530
  loads `mov ecx,esi` before tail-jumping to SeriesAbort 0x2D300, which never reads ECX; a thiscall member Abort
  shared by both tasks became a caller-popped stack param (worse). (4) FxImpact 0x184AD0: the second VelocityAt
  temp and vel2 share one slot (copy onto itself); CVec4 can't be a by-value inline parameter (C2719).

## esc78: closest near-misses (2026-10-15)

Five of the 19 functions one to three instructions away matched (report build/reports/esc78_close.txt):
- **Stores through a sub-object pointer keep their order.** 0x84E20 stored `m_list.count` (+6, the constant 2 already in
  EDX) before `m_list.pos` (+4); the game stores +4 first. Both source orders gave ours; `CFeListPos *l = &v->m_list;
  l->pos = 0; l->count = 2;` gives the game's. 0x310F0 hoisted `blob[1].flags` above the store to `blob[0].data`;
  through a pointer to each entry (forceinline `RelocBlob(SData *b, void *f)`, or a block-scoped `SData *b = &f->blob[k]`)
  the order is the game's. `v->a.x` and `f->blob[k].x` are direct fields the scheduler knows are disjoint; a pointer
  local hides that. The list16c0 SIB pair (esc46_sib family) in 0x310F0 also came out right with this edit; it had come
  out right in several unrelated variants, so in this function it moves with any change elsewhere.
- **One-case switch.** `movsx ecx,word [g]; dec ecx; je` with the game's temp in ECX: `switch (w) { case 1: ..; default: ..; }`
  (0x61370). Every `if (w - 1 != 0)` / `!= 1` / local form put the temp in EDX or compiled to `cmp`.
- **Register-arg declaration order (R9) for equal constants.** 0x1C9C80 called BankRead(0, owner, 0, b, 0): ours set
  up EDI (name) before ECX (slot), the game ECX first. Declaring `BankRead(name, slot, owner, bank, size)` (only stack
  `size` is fixed by the pushes) matched the caller; the callee 0x1C9660 kept its MATCH (same registers).
- **Last-epilogue sharing.** 0x137D90: the game's null-voice exit jumps to the epilogue after SetParams (the function's
  last). Nested `if (v) { if (!playing) .. else if (id ==) { ..; return; } v = 0; }` sends it to the clear's epilogue;
  guard clauses (`if (!v) return; if (!playing) { ..; v = 0; return; } if (id !=) { v = 0; return; } ..SetParams;`)
  give the game's.
Unsolved (all temp-register ties after a call or loop, no source lever found): 0x6AE80 vtable temp EDX vs EAX (Slot54
returning int does nothing), 0x8B180 `lea edx,[esi+8]` vs ECX (the matching sibling sites' c/d/b order does nothing),
0x13FA60 replay arm EDX vs ECX, 0x168D60 m_racer reload EAX vs EDX, 0x17DBE0 XMM1/XMM3 constant swap (insensitive to
case order, 6 permutations), 0x1C4750/0x1C4850 pivot lea ECX vs EAX, 0x1B6D40 `sub ax,cx` (5 more forms).

## esc46_sib: SIB base/index order, the remaining cluster (2026-10-12)

State at the start: of the four functions, CrashBreakersLeft 0x17E030 already matched (match_m25: parameters declared
`(int slot, CBreakerState *state)`). This round found the cause of one more, and narrowed the other two down. Probes are in
`research/esc46_sib/` (each probe returns or stores a distinct constant, so the linker doesn't fold them).

**1. Parameter order decides it even against a loaded field: FeFree 0x1C68C0.** `CFeTexDict::Free` computes
`&m_layers[layer].blocks`: m_layers is loaded from `this` (on the stack), and layer arrives in ECX. The game has
`lea edx,[ecx+edx+4]` (layer<<4 as the base). Declared `Free(void *mem, int layer)`, the function gives `[edx+ecx+4]`.
Declared `Free(int layer, void *mem)`, with the same body, it gives every instruction of the game's 0x1C68C0, with
the same registers: mem=EAX, layer=ECX, this on the stack, `ret 4` (research/esc46_sib/freeorder.cpp, `D<int>::FreeR` vs
`D<int>::Free`). Neither operand of the add is `mem`, yet mem's position decides the order. So "the earlier-declared
variable is the base" (match_m25) holds for the whole parameter list, not just for the two operands. A `short`,
`unsigned short` or `signed char` layer adds a movsx/movzx and gives `[ecx+edx]` in either order. That fits match_m23
("a converted value becomes the base"), but the extension isn't in the game. This is the same discovery as Alloc's
`(parent, layer)` (match_m24/m26): the frontend heap API takes the layer before the payload in both directions.
It is **not applied**: it changes include/frontend/feheap.h and about 228 `g_feTexDict.Free(mem, layer)` call sites in
49 files, and harness stand-ins (harness/frontend/online/C_vt_003ABE34.enter.cpp). Arguments are evaluated right to
left, so every caller's code may move as well (the Alloc swap fixed four callers). This is a merge item for one sweep agent:
apply the swap, then run progress on all 49 TUs and compare per function. FreeInline (the header copy for loops) already
matches its inlined sites (0xD3860), because there the layer is a load plus movsx (match_m23).

*Applied in esc47_freeorder (2026-10-12):* feheap.h now declares `Free(int layer, void *mem)`; 230 sites in 82 files
(src, include, harness stand-ins) were swapped with `tools/swapargs.py` (generic: name, arity, receiver regex, dry run by
default) plus three member-pointer typedefs `PFN_FeFree` by hand (the tool only rewrites calls and declarations of the
name). Full progress before/after: 0x1C68C0 MATCH, no other function changed status, so none of the ~200 callers'
right-to-left evaluation moved (convprobe: callers load layer into ECX and mem into EAX either way). FreeInline keeps
`(mem, layer)`.

**2. The enclosing branch decides it for a reloaded pointer plus a loop counter: 0x119C00 (not matched).** The loop
`char *s = &this->ps[i + 0x4B2]` (ps reloaded each pass into EDX, i in ECX) gives the game's `[ecx+edx]` or ours
`[edx+ecx]` depending only on the code before the loop (research/esc46_sib/branchctx.cpp):
- game order: no enclosing `if` (N0); `if (v->c1588)`, `if (v->i1584)` or `if (v->x1580)` (a direct field of the
  same object); `if (v->ps[0])` (a branch through the loop's own pointer);
- ours: an `if` on any global (char/int/short/float/pointer, volatile or not, also as an early return); on
  `v->x1580->flag` (0x119C00's real condition); on `v->other->field`; and `A && B` where the last test is one of these.
- It is not chaotic. In the real context, nothing that leaves the code the same changes it: 13 spellings of the
  condition (accessor, inline bool member, free inline, bool local, `== 0` return, else arm), 10 address forms (member
  array, accessor returning `char &`, `i[p]`, `ps + i` then `[0x4B2]`, `switch`), unsigned i, for vs do-while, the
  count in a local, dead loads or copies before or after the branch, helpers with the index parameter first
  `At(int i, char *p)`, a forced-inline loop helper `Loop(int i, V *v)`, and a `car` copy declared after i.
- Loading `ps` into a local before the branch gives the game's SIB in the real function, but hoists the load above the
  branch (27 lines differ, build/agent_esc46_sib v119b `ps_top`). So the game's source has something before the loop
  that reaches ps or the object directly. A statement that makes no code doesn't do it.
Still open. The next thing to try: what the original's condition was. If it was a test on a direct field of the vehicle
(something LTCG then folded into the `x1580->flag` load), the order would follow. Use the permuter only with
insertions that make code.

**3. FxCrashUpdate 0x180520: the SIB is solved, the convention is not.** A plain `SFxDamage *dmg = car->damage;` local
(match_m25) gives the game's `cmp byte [ecx+eax+0x4ac],3` (re-checked this round). The function still differs in its
homes (game car=ESI, fx=EAX; ours car=EAX->EDI, fx=ECX->EBX) and frame (0x14 with the local, 0xC in the game), so it is
left as it was. That is convention work, not SIB.

Rule: when a SIB pair is swapped and one operand is a parameter, try the parameter order of the whole declaration
first. When both operands are made in the function (a reload and a loop counter), look at the branch around the loop:
its condition's load decides the order, and the address form doesn't.

## esc48_constsched: where a shared constant register is loaded (2026-10-12)

Cluster: Init/Reset store runs where the game loads a shared constant register (`mov edx,1`, `mov dl,1`,
`xor edx,edx` for a float zero, `or edx,-1`) right before its first use, and our build loads it at the top of the
store run. Source order, bool/char/int types, chained assigns, named locals and split stores had all been tried.
Labs: research/esc48_constsched/lab1..lab12.cpp (`--dump Lab`).

What does not move the load (labs 1-6, 9): the constant's type (bool, char, int, enum, float), the number of uses
(2 or 3), an inline member or inline helper setting it (`SetFlags()`, `SetFlag(1)`), a value copied from the field just
stored (`z = y`), a second cast pointer to the same object, a global store before or among the stores, `this` stored
into a global first (the inlined Register() list insert), /G5 or /G7. In a straight-line store run VC 7.1 /O2 always
loads a constant used two or more times at the top of the run (or right after the last use of the same register:
lab2 LabE). `volatile` fields move it only part of the way (lab6). /O1 doesn't use a register at all.

What does move it: a **fully unrolled loop** in the store run (labs 7, 8, 10, 11, 12).
- A loop before the first use: the constant is loaded no earlier than right after the loop's stores
  (lab10: Lab1 puts `mov edx,1` right after an unrolled 4-trip float loop, Lab3 right after an unrolled 2-trip loop,
  which is directly before the first use = the game's 0x18D020).
- A loop after every use: an unrolled loop of 4 or more stores (5 trips; 4 trips; 3 trips x 2 stores) keeps the load
  at the first use; a 3-store loop doesn't (lab12 u1 vs u5/u6/u7; lab11 k2).
- The matched 0x29B40 CModeCOnline::ResetState shows the same thing (lab8: with its 8-trip loop `xor ecx,ecx` and
  `or edx,-1` sit at their first uses; with the loop written out both go to the top). Matched 0x2D3A0 (an unrolled
  loop's `mov dl,k` per trip) too.

So when the game loads a constant at its first use inside a run of field stores and ours hoists it, look in the run
for groups that are arrays (equal strides: +0x24..+0x34 and +0x38..+0x48, +0x133C/+0x1348 at 0xC, +0x30..+0x3C,
+0x1F0..+0x200) and write those as `for` loops with a constant trip count. The loop goes where the game's load
says: right before it for a "loaded after the group" diff. Applied:
- 0x18D020 ResetModelState: +0x133C/+0x1348 (stride 0xC) as a 2-trip loop over a 12-byte struct array: MATCH.
- 0xB95B0 C_vt_003AB478::Init: the trailing +0x24/+0x38 pairs as a 5-trip loop: MATCH.
- 0xD7F00 CB3SatNavComponent::Init: +0x30..+0x3C and +0x1F0..+0x200 as loops (the +0x18C/+0x1C0 float groups already
  were): MATCH (both the float zero and the `or edx,-1` moved).

A game-side scan (build/agent_esc48_constsched/scan.py, game bytes of every attempted function) finds such
"loaded at first use with the register free" sites in 50 non-matching functions against 10 matching ones, so the
rule has more to give; candidates listed in build/reports/esc48_constsched.txt.

The return-value variant (0x1B0820 SphereTest, MATCH): the game sets `mov eax,1` at the head of the crossing block,
before the inline-asm max; ours set it at `ret`. An early `if (!crossing) return result;` and then `result = 1; ...;
return result;` lets the 1 propagate into the return, so it is loaded at the end. Writing the crossing block as an
`if` that sets `result = 1` and falls into the one shared `return result;` makes the return a merge of values, and
the 1 is loaded where it is assigned.

Not this cause (left NONMATCHING): 0x17F6E0 corona ClearLists (loop preheader order of the pointer add and the count
movzx; `while (n--)` is worse, score 30), 0x104840 (store order around the inline memset), 0xF2010 (two induction
variables' zeroing around `push esi`), 0x197260 (mulss operand order).

## esc49_setcc: setcc vs branch diamond (2026-10-12)

What decides whether VC 7.1 (/O2 /G6 /GL) builds a 0/1 value with `setcc` or with branches is the *shape of the
IL when if-conversion and jump threading run*, not the destination type. bool/char/int destination, ternary vs
if/else, `x = c` vs `x = c ? 1 : 0`, signedness and operand width change nothing (labs research/esc49_setcc/lab1-5).

1. **if-conversion** turns an if/else into `cmp; setcc` only when each arm is a single assignment of a constant to
   the *same* lvalue (same access path). `if (s > 1) o->m_0e = 0; else o->m_0e = 1;`, `o->m_0e = s <= 1`, a
   ternary passed to an inline helper and a char local set per arm all give `setle` (lab1 A/B/C/F).
   - A **diamond** `cmp; jle L; mov [x],0(bl); jmp J; L: mov [x],1; J:` = each arm contains MORE than that store
     at if-conversion time: the game called the whole inline initialiser in each arm
     (`if (s > 1) InitChoice(o, .., 0, 0); else InitChoice(o, .., 1, 0);`). The identical stores are hoisted out
     afterwards and the arms shrink to the one store, too late to if-convert (lab1 E). A different access path in
     one arm (`o->m_0e` vs `((char *)p)[0x4a]`) also blocks it (lab1 G).
   - `mov [x],1; jcc; mov [x],0` (no jmp) = `x = 1; if (c) x = 0;` (lab1 D/H).
   - Matched: 0x79880, 0x79A00 (C_vt_003AC0F8), 0x8D330, 0x8D490 (C_vt_003ABF1C), 0xB2E50 (C_vt_003ABE84). Writing
     the other option initialisers through the same inline helper fixed the rest of those functions (store order,
     the shared `mov al,4`, `range->max - range->min` through the pointer).
2. **Jump threading** removes a flag that is only set by branches and later tested: `bool f = true; if (s == 3)
   f = false; ... if (... && f)` threads into the compares and the flag disappears (lab2 B/C/D, lab3 A-E).
   - A surviving branch-built register flag `cmp al,3; mov cl,1; jne; xor cl,cl` (0x11FE90) = the flag's `if` tests
     its OWN load of the field (`if (CarAt<u8>(this,0x215) == 3) f = false; u8 state = CarAt<u8>(this,0x215);`):
     threading sees two different values, CSE merges the loads afterwards. With one `state` local it threads.
     (lab3 F, testing the flag first in the condition, also keeps it but in a different order.)
   - The reverse (ours `setne; test; jne`, game plain `cmp; jne`) = a flag assigned from a VALUE somewhere
     (`again = shade != start`): write every assignment as a branch (`if (shade != start) again = true;`):
     0x5FFD0 MATCH (it also fixed i's EBX/EBP home).
3. **Materialised bool tested once** `test dl,dl; sete al; test al,al; je` = a bool local that the source tests
   TWICE, the second test on a path where its value is already known, so threading removes it after the bool was
   materialised (lab4 B/F: two live uses or a store keep it; lab5 H/J: second use dead after threading). 0x1544C0:
   `bool idle = m_62c == 0; if (idle) { ... } if (idle) goto step; break;` reproduces it (function still
   NONMATCHING elsewhere). A single use, a ternary, `== true` or an inline `return c == 0;` helper fold to `jne`.

Not reached this round (same family, untried): 0x153230-like if/else bit tricks, 0xA01F0 (`sete cl` reusing the
entry test's flags), 0x2AF10, 0x53A10, 0x84CF0, 0x732E0, 0x1CD800/0x1CD620, 0x1A5680 (branchy m_scripted store).

## esc51_xmm: XMM numbering of constants and fields (2026-10-12)

Cluster: ~200 NONMATCHING notes name an XMM number; about 35 say the XMM choice is the only or main diff. Labs:
research/esc51_xmm/lab1..lab8.cpp (`--dump Lab_`). Result: one rule for straight-line code, one partial
application, and a list of things that do not move a multi-block tie.

**Rule (one basic block).** VC 7.1 numbers XMM values in the order the source *first uses* them, each taking the
lowest register free at that point; the scheduler then moves constant loads up and reorders independent stores,
so the emitted load order is not the allocation order. A constant whose first use comes earlier in the source takes
the lower register, even if its load comes out later. Evidence:
- lab4/lab5 (0x1049A0 shape, `FLT_MAX` x2, `0` x2, `-1` x4): source FLT_MAX-first gives FLT_MAX=XMM0, -1=XMM1
  up front, zero reusing XMM0 later (our old build). With the first zero store written before the FLT_MAX stores
  (Lab_14) the result is the game's: FLT_MAX=XMM1, zero=XMM0, -1 loaded into XMM1 after FLT_MAX's last store, and
  the scheduler still emits the stores FLT_MAX, FLT_MAX, racer, zero, zero. Use counts (5 or 7 zero uses, lab5
  Lab_8/9), an inline helper for the zero stores, a local for FLT_MAX, chained stores, int/double literals: no change.
- 0x1049A0 CVehicle::Func_1049A0: `m_155C = 0.0f` moved before the FLT_MAX stores; every XMM instruction and the
  store order now equal the game's. The function stays NONMATCHING on the integer side (zero byte in EDX and slot
  index in ECX in the game, ECX/EAX ours; moving the `true` stores first changed nothing).
- A value's register also depends on how long the other values live: in 0x122500 (C_vt_003B1188) the game's 60000
  and 5000 take XMM2/XMM3 because the zero (XMM0) and the wheel's 29.0 (XMM1) are still live; with the +0x1164 zero
  store after the constant stores ours gives the same registers. Writing the +0xCA0 records as a 2-trip loop (an
  esc48-style unrolled loop) keeps the six constant stores in the game's order; the rest of the schedule still
  differs (0.2 loaded before the +0xC30 store, +0x1352 after the byte stores).
- Caveat, 0x1CC2C0 InitPoolVoice: zero first (any zero field first) gives the game's XMMs (zero=XMM0, 1.0=XMM1,
  22000 loaded into XMM1 later) but the scheduler then emits that zero store right after the 1.0 store, 7 diff lines
  instead of 4; reverted. When the store moves with the first use, look for the loop/grouping (esc48) that keeps it.

**Multi-block functions: not solved.** 0x104890 (ease record: game zero=XMM0 and field values XMM1, ours
reversed) reproduces in an isolated lab (lab1) and does not respond to: `0 < x` / `!(x <= 0)` forms, literal kinds
(int 0, double 0.0, never-written global, const global, static const, `(float)int`: lab7), named zero/k/t
locals, removing every named local (no_t/no_k), a smoothstep helper (local struct static), LerpF for the ease-out,
branch inversion of each test (changes layout, not the numbering), escaping g_frameTime (lab1 -DESCAPE), access
path of the second m_cur read, a volatile flag read, /G7, /GB, /arch:SSE2, /Ox (`fl.txt` runs), and a 7-minute
permuter run (score 45 -> 42). The permuter's best does flip the numbering, and the variant that isolates it
(build/agent_esc51_xmm/v104890f.txt `c0_only`) is one extra value live across the nested branches: `float c0 =
s->m_a;` at the head of the m_on arm, used in both sub-arms. With it the head and the whole ease-out arm take the
game's registers (zero=XMM0, timer/cur=XMM1); the ease-in arm then differs because the game loads m_a late in each
path. So the numbering follows the interference graph, not source order: one more value overlapping the zero's
range makes the zero the first-coloured (most-constrained) value. The game's extra interference is not found yet;
look for a value the game keeps live across the arms that ours does not (or a longer zero range) rather than for
operand or statement order. Lab facts that do hold (lab2/3/6):
- a zero used in the first block next to a field value that is reloaded in the next block (not kept) gets XMM0
  (Lab_B/C, D7); when the field value is kept across the branch, the field value gets XMM0 (Lab_D);
- the number of zero uses (D1, D3, D8) and writing the zero store first (D3) don't move it;
- a loaded field copied into a named local first (`float cur = s->m_cur`, D4) re-homes all three values
  (t=XMM0, cur=XMM1, zero=XMM2), so named locals do change the allocation;
- a zero hoisted out of a loop takes XMM0 (D6).
In the notes of the cluster the game gives the 0.0f constant a LOWER register than ours far more often than the
reverse (0x104890, 0x1049A0, 0x105150, 0x4EF50, 0x1CC2C0, 0x1CC910 vs 0x1CC3E0, 0x16C4B0), which points to a
systematic source habit around zero (unknown) rather than per-function ties.

## esc52_frame16: frames exactly 0x10/0x20 off; CONV_STACK on a pointer parameter escapes the caller's locals (2026-10-12)

Cluster: 100 NONMATCHING functions whose `sub esp` differs from the game's by exactly 0x10 or 0x20 with the same
frame kind (alignaudit SIZE class; list and per-function 16-byte block map in build/agent_esc52_frame16/
members.txt, classes.txt). Ours BIGGER: 44 by 0x10, 8 by 0x20. Ours SMALLER: 39 by 0x10, 9 by 0x20.
Labs: research/esc52_frame16/retslot.cpp, retslot2.cpp, retslot3.cpp (run lines in each header).

**1. The hidden return slot of `x = f()` is coalesced with a CVec4 local (lab retslot.cpp S1-S12).** For a
callee that returns a CVec4 through a hidden slot (EAX), `CVec4 v; v = f();` costs no slot of its own: VC7.1
passes the address of a local that is dead at that point (v itself, or another not-yet-live CVec4) and then
does the (self-)copy `movaps xmm0,[eax]; movaps [v],xmm0`. That is the game's "return slot == vel2's slot" shape
(FxImpact 0x184AD0: both VelocityAt returns at vel2's +0x40; Func_1270D0 0x1270D0: both Transform* returns at
d's slot). Assignment, direct init, `.v =`, __m128 locals and POD locals all gave the same 3-slot frame in the
lab; direct init (`CVec4 v = f()`) drops the copy (not the game's form when the game copies).

**2. The coalescing is lost when the local's address reaches code the compiler can't see (retslot3.cpp).**
LTCG tracks what callees do with the pointers they get. If the consumer only reads the vectors (or stores the
pointer in a global), the slots are shared. If the pointer goes through `CONV_STACK(p)` (the address of the
pointer parameter is taken), through a dead `__asm` that names it (CONV_STACK_ASM), or to an opaque function
pointer call in the real harness chain, the caller's locals are treated as escaped and every hidden return slot
gets its own 16 bytes: L8 (CONV_STACK pins only) and L5 (pins + opaque call) `sub esp,0x40`; L10, the same stand-in
with the pointer parameters declared `T *volatile p` instead, `sub esp,0x20`. The volatile and the pinned stand-in
compile to identical code (the linker folded SpawnVol and SpawnPinRead), and top-level volatile is not part of
the mangled name, so the declaration in the header stays as it is.

**3. Fix: in harness stand-ins, keep pointer parameters on the stack with `volatile`, not CONV_STACK.** Write
`void Stand(int c, const CVec4 *volatile pos, ...)` in the stand-in definition and drop CONV_STACK(pos). Applied:
- 0x1270D0 (physics_001.drv.cpp SpawnDebrisPiece 0x12FA40 stand-in: pos/dir unpinned and copied after the opaque
  call): frame 0x4C -> 0x3C (= game). Left: T1 is shared with pos (game: with d), *a load order, damage pushed.
- 0x58AD0 CB3HUDScoreList::Init (hud_013.drv.cpp CHudSprite::SetText stand-in): frame 0x78 -> 0x68 (= game).
- 0x8A340 (C_vt_003ABF04.drv.cpp CHudSprite::SetPromptText stand-in): frame 0xB4 -> 0xA4 (= game).
None became a MATCH (other differences remain); every TU count unchanged.

**4. Survey (build/agent_esc52_frame16/nopsurvey.sh: every member TU rebuilt with CONV_STACK force-defined as a
no-op through /FI build/agent_esc52_frame16/convnop.h).** 11 of the 100 frames become equal: 0x16AAC0, 0x8A340,
0x8C670, 0xCA3A0, 0xE6320, 0x5A010, 0x58AD0, 0x183EF0, 0x184AD0, 0x186C20, 0x1270D0 (10 of the 44 "ours bigger
by 0x10"). The other 89 keep their difference, so they are not this cause (see the classification in the
report: spills/register pressure, scope packing esc47, inline-helper reference parameters esc51, out-of-line
vs inlined helpers).

**Not solved: the pin is in a real src body.** In corona.cpp the escape comes from CONV_STACKs in real NONMATCHING
bodies (FxSub188600 0x188600, FxSpawnImpact 0x182920, FxGlassSpray183140 0x183140 with CONV_STACK_ASM on
references, SpawnSparksAlongLine 0x181A80). Making those parameters `volatile` fixed FxImpact's slot sharing but
changed the bodies (a volatile parameter is reloaded at each use: FxSub188600 6 -> 62 diff lines, and FxImpact's
car moved from EAX-copied-to-ESI to ESI direct), so it was reverted. A pin that keeps the stack home without
escaping and without per-use reloads is still needed for real bodies.

**Ruled out for the 0x1270D0 / 0x184AD0 shape** (variants in build/agent_esc52_frame16/v*.txt): declaration
order of the two locals, d declared after the first call, `const CVec4 &d = f()` (lifetime-extended temporary),
`CVec4 d = f().v`, reuse of d as the first temporary, `.v` assignment, a block-scoped first part.

## p5_link1: linker facts for the final link (2026-10-12)

Details in final-link.md (`tools/finallink.py`, `tools/finaldiff.py`).
- **`/ORDER` places LTCG-generated functions and ordinary-object COMDATs together, in file order**
  (build/finallink/exp/exp.py). The order file gets an implicit `_` prefix, so C names are written without
  their leading underscore. File-local functions (LTCG internalises them) and functions that only an
  `/ALTERNATENAME` references are not found (LNK4037), and land after the ordered ones.
- **Without `/ORDER`, LTCG emits all `/GL` code as one block before every non-LTCG contribution**, and inside it
  doesn't follow object order (2,708 of 4,152 game functions in relative order). Header-inline out-of-line
  copies move far from the first TU that uses them.
- **Dynamic initialisers go to `.text$yc`**, which sorts after all of `.text`. That's why the original's
  `.CRT$XCU` bodies (`0x257580`–`0x2CC200`) follow RenderWare and the CRT.
- **A function referenced from a non-LTCG object gets the standard convention.** In the hybrid link, 548 harness
  matches are lost this way (59% loss among blob-referenced functions, against 38% for the rest). For example,
  CLoadQueue::Load `0x11240`, called from blob `0x14860`, gets ECX/`ret 0x10` instead of the game's
  this-on-stack/`ret 0x14`. So every blob left in the final link is a convention boundary.

## esc61: linker facts for data placement, and what the harness can't see (2026-10-13)

Evidence: `build/finallink_esc61{a,b,c}` (final-link.md "esc61 data placement").
- **Group order.** Within one section group, non-LTCG contributions keep command-line order, and all LTCG data
  comes after them. So no object or section order puts a `/GL` data item between pieces of a non-LTCG blob.
- **Characteristics are part of a section's identity.** A writable `.rdata` contribution becomes a second PE section
  named `.rdata`, placed after `.data`.
- **A group starts at its largest contribution alignment.** One align-32 contribution moves the `.rdata` group from
  `+0x250` (right after the IAT) to `+0x260`.
- **Only `.idata$5` is merged into `.rdata`.** Any other `.idata$*` group becomes an `.idata` section (CODE class),
  which imagebld drops.
- **A harness MATCH proves only that addresses map one-to-one, not that they are the original's.** With the data
  at its original VA (`finallink.py --data-at-orig --data-redirect`), 13 harness-MATCH functions read the wrong or
  swapped globals:
  - swapped: IsGoalMet 0x1D2C0, 0x269A0, 0xA3420, Slot2 0x18DD20, Init2DState 0x1C7150;
  - wrong address: CModeSlots::V02 0x27700 (`0x4D537C` vs `0x4D5380`), SplineBasis 0x19EBA0 (`0x415BA0` vs
    `0x417390`), InitBoardLayout 0x8A0E0.

  Two kinds of float constant are also invisible to the harness: rounded literals (`3.14159f` = `0x40490FD0`, while
  the game has `0x40490FDB`, at 0xEED30; 21 operands in all), and literals where the game reads a const object
  (160 operands, e.g. 0.15f at `0x384A80`). `build/agent_esc61/moved.py <dir>` lists them.

## esc77: stand-in convention audit (`standinaudit.py --conv`)

`python tools/standinaudit.py --conv [--tu <substring>] [--jobs 4] [--top N] [--all]` checks every harness
stand-in with a known original VA against the original's calling convention, tree-wide, without building:
- It reads the DLL + map that progress.py last built for each TU (`build/harness/src__<tu>/case.{dll,map}`).
  STALE marks a TU whose DLL is older than one of its files (mtime; progress.py skips unchanged content, so
  many STALE rows are only touched files). Run `progress.py --force <tu>` before trusting a STALE row.
- Stand-ins = function definitions in the TU's harness files and the harness headers/.cpp they include
  (not src/, not *.nogl.cpp, not HarnessEntry/Call*/Drive* shims). VA: a `0x...` on the definition line or
  in a comment line directly above it, else a one-line declaration in include/ or a harness header whose
  trailing comment starts with the address (`void F(int);  // 0x1234 ...`), else a unique name in
  symbols.csv / src FUNCTION annotations. The map symbol is found from the C++ name (`?f@C@@`, `_f`, ctor
  `??0`); no out-of-line copy = INLINED, several = AMBIG.
- Conventions come from convprobe's `analyse()` on both images. DIFF parts: `regs` (input register set),
  `xmm`, `ret` (callee-pop size), `stack` (callee-pop slots, or caller-pop slots read). `stack?` = a caller-pop
  stand-in reading a subset of the original's slots: a CONV_STACK'd param it never reads, or a varargs CRT
  stub; usually benign, left out of the ranking. A register the original only forwards into non-LTCG code
  (XAPI/RW/CRT, standard conventions: e.g. a `push ecx` slot in 0x1D1608 under RwStreamSetState 0x1F93C0)
  is not counted as an input. Register *roles* are not compared, only sets (as `convprobe match`).
- nm_callers = NONMATCHING targets of the TU that call the stand-in directly in our build.
- Output: build/reports/standinaudit.tsv (one row per TU x stand-in) and a ranked console list.

First full run (2026-10-15, fresh builds after the fixes below; rows are TU x stand-in): 522 TUs, 9928
stand-ins with a known VA (6798 more without): 4683 SAME, 1636 DIFF (194 of them only `stack?`), 3602
INLINED, 7 AMBIG; 409 DIFF rows have a NONMATCHING caller. convprobe fix found on the way: `or r32,-1` / `and r32,0` were counted as reads (0x155330
starts `or ecx,-1`: 10 TUs' CMusicPlayer::Func_155330 stand-ins were false DIFFs).

Fix recipes that worked (esc77; each checked with `--dump`/the audit, scores from `harness --score all`):
- `this`/param in ESI where the game has EDI: add a later local that lives across the same calls
  (`int v = g_sink[k]; g_fp(); ...; g_sink[k] = v; g_fp(); ...; g_sink[j] = v;`); the later local takes ESI
  (RULES recipe 5). CB3FrontEnd::Func_154A0, C_vt_003AB4A0::Refresh, Func_1E5C0 (flow_003), PushRenderTarget,
  CB3EffectsManager::ResetAnchor, CAppState::DrawDebug, CB3HUDManager::Construct (entitymgr), CB3Score::Prepare (vehiclemodel).
- ESI where the game has EBX: recipe 5's loop (`int *p = g_arr; for (int n = g_k; n; n--, p++) { g_fp(); *p = n; }`
  between two uses of the param, none inside the loop): CB3HUDManager::Setup, CEnvironment::LoadStep, CStreamPool::Open,
  ResetEntityTable (entitymgr; 0x1AA100 411 -> 377).
- A missing CONV_STACK on one param of an all-stack function: LightVolumeDrawInstances (game stdcall ret 0x10,
  ours EAX/ECX/EDX + 1; 0x1ADD60 467 -> 294, 0x1ADA40 229 -> 101), CLoadQueue::Load (name).
- A byte-width first use sent a register param to the stack (SetHelpOne b, ret 8 vs 4): use it as a shift
  count first (CL). Shift count also pins ECX (GetCarId index, CIdList::IndexOf this).
- A `movsx`/byte-store of another param claimed EAX first (CB3FinishedScore::Prepare this=EDX,
  CIdList::GetVehiclePath out=ECX): store the wanted EAX param to a sink first.
- A leaf original stood in for by a `g_fp()` body: copy the matched src body (CLock::TryAcquire 0x18BB0 from
  game/locks.cpp, ClearRecordSpeed 0x10E550 from vehicle/crashprops.cpp).
Not solved by the stand-in: LookBasis 0xBFB50 (hidden return slot in EBX; the real body in carstats.cpp
gets it on the stack too, an alignment-context problem, R7d/esc43), CFeSpriteDef::SetupTextBox in
hud_012 (this EAX instead of ESI; a third use after the call did not change it).

## esc81_close: frontend near-misses (score 7-12)

Two closes, both harness MATCH (build/reports/esc81_close.txt):
- **A constant pushed after a nested call = the inner result was a named local.** `FeVehicleIndexInClass(
  g_vehicleList.GetNthOfClass(cls, n), true)` (CgsID returned in EDX:EAX) gives `push 1; ...; call 0x157440;
  push edx; push eax; call` here; the game has `call 0x157440; push 1; push edx; push eax`. Writing
  `CgsID id = g_vehicleList.GetNthOfClass(cls, n); pos = FeVehicleIndexInClass(id, true);` matches
  (CB3CarouselComponent::Func_BD5E0 0xBD5E0, score 8 -> 0).
- **Identical stores hoisted above a branch into an arm-local slot = the local is declared in each arm.** The
  game stores the button pivot {0.5, 0.5} (and `mov ecx,5`) before `je`, into the slot the text arms' pivot used
  ([ebp-0x1c]). A `{ CVec2 btnPivot(..); if (alt) A(&btnPivot) else B(&btnPivot); }` block got its own slot
  ([ebp-0xc]); `if (alt) { CVec2 pivot(..); A(&pivot); } else { CVec2 pivot(..); B(&pivot); }` matches: VC7.1
  shares stack slots between sibling arm scopes, and the common stores are hoisted afterwards
  (CB3PromptsComponent::Func_D4180 0xD4180, 9 -> 0). One function-scope pivot reassigned was far worse (57 lines).

Also seen: CFeTallySprite::Setup 0xB6ED0 stores +0x28 as a float (`xorps; movss`) although CFeSpriteDef::m_28 is
an int for text/icon sprites: `*(float *)&m_28 = 0.0f` (still NONMATCHING: this on the stack).
Lazy saves (section above), two more cases, both with one path that never uses the register: 0x6A100
(C_vt_003AC1F0::Finish, ESI only for the 0x8C920 this) and 0x6E410 (FlowState170_Mode6, EDI only for
SetState's EDI). Matched siblings that push at entry (0x64500, 0x67880, 0x67B40) use the register on every
path, so they are not counter-examples; the survey script is build/agent_esc81/lazy.py (callers of a
register-param callee, entry pushes, harness status).

## esc82_close: near-misses (score 7-12)

- **A float field compared to a constant and then used in arithmetic: re-read it, don't copy it into a
  local.** 0x197920 (Func_197920, score.cpp): the game does `movss xmm0,[p+0x5F0]; ucomiss xmm0,-1; ...;
  addss xmm0,[g]; movss xmm1,[p+0xC]; comiss xmm1,xmm0; ja skip`. With `float mark = field;` the sum went
  into a new register (`movss xmm1,[g]; addss xmm1,xmm0`). Writing `field` twice (the two loads are
  CSE'd into one register) gives the in-place add. The compare direction comes from the source too:
  `!(p->time > field + g)` gives `comiss time,lim / ja`, while `t <= lim` gives `comiss lim,[time] / jb`.
  Both changes were needed (build/agent_esc82_close/o197920.txt has the variants).
- **The esc79 inlined-helper rule again: a size global loaded before the pointer stores.** 0x151D0
  (CB3FrontEnd::StreamReady): the game loads `g_feStreamBytes` before `read = base`, then computes
  `end = base + size` and reloads `read` for `write`. The fix is
  `FeBufInit(b, base, size) { b->m_read = base; b->m_end = b->m_read + size; b->m_write = b->m_read; b->m_active = true; }`.
  The arguments are evaluated before the helper's stores. `end = base + size` (not through `m_read`) scored 19.
- **A store between `push` and `call`, at every call site of a callee, means an inlined wrapper around
  that call.** All three game callers of UpdateViewBlock 0x40660 (0x135C7, 0x3DA87, 0x1AE7AB) load
  target+0x7C, push gm, then store gm+0x99C right before the call. `RefreshViewBlock(gm, target)` (both
  +0x998/+0x99C stores, then the call, with `0` as the dummy ECX) took 0x3D9E0 from 7 rows to 2. What's
  left is `lea edx,[gm+0x500]` before `push gm`. Under R9 that suggests gm is declared before block in
  the game (or is `this`). It is not tried yet, because the signature is shared with boottask.cpp and
  with harness/app/boottask.render.cpp and harness/debug/entitymgr.lobby.cpp.
- Guard clause, confirmed again: 0x1A38F0 PopPending and 0x1A3A10 AdvanceRouteCursor. The game puts a
  `test; jne body; ret` before the pushes. That shape is `if (!p) return 0;`; the wrapping
  `if (p) {..} return p;` gave one shared epilogue. The earlier note "tried: early return" no longer
  held when re-run.
- Dead ends, so they aren't repeated:
  - 0x24A40: a SetBoostLevel(bar, level) helper gets the game's load and store order but puts size in
    XMM0. Rate first gets the registers right but stores rate first.
  - 0x1B5BC0: the game emits `imul +K; sub` for the year and minute remainders, but `imul -K; add` for
    the others. `%=` gives `div`. Local K, unsigned locals and a negated add written out change nothing.
  - 0x1DFC0: the ECX/EDX swap stays through helpers, a levels pointer and a bool flag.
  - 0x1B7D80: NetPeerAssign declared as (id, table) still emits `mov eax,ebx` before `push esi`.

## esc84_close

- **A register the game reuses after a call = the callee never writes it; make the stand-in a leaf
  that pins the register by use.** 0xB4350 (COnlineScreen3ABE34) pushes ECX after `mov ecx,0x550CB0;
  call 0xD5AD0` (Release, a leaf with FeFree inlined: ECX = this all along). Our stand-in called
  `Touch()`, so LTCG assumed ECX clobbered and re-pushed the immediate (14 rows). A plain leaf
  (`m_active = 0; sink = m_layer`), even with a pointer-to-member pin, became this=EAX. The leaf
  `g_sink[17] <<= (int)this; g_sink[18] = m_layer; m_active = 0;` keeps this=ECX (shift count) and
  never writes ECX: MATCH. The same Release stand-in sits in about 10 other harnesses
  (`grep -rl "CB3PromptsComponent::Release()" harness`); check their callers for a `push ecx` after the call.
- **Frame offsets off by one slot with an unused 4-byte hole = locals the game declared separately.**
  0x6DAC0 HandleResult had `struct { char pad[3]; bool found; SLobbyGameInfo info; } w;` (info at +4,
  hole at the top). The game has found at +7 and info at +8 (frame 0x44, hole at the bottom). Two plain
  locals `SLobbyGameInfo info; bool found = false;` give that layout exactly (all 5 stack-slot rows
  gone). Padding the struct moved the hole and grew the frame.
- **Harness data layout: globals the game indexes as one array must be adjacent in the driver.**
  `(&g_fe_463B70)[slot * 2 + 1]` compiles to `[slot*8 + 0x463B74]`; with `int g_fe_463B70, g_fe_463B74;`
  the harness linker placed them apart, so the address map was inconsistent. `#pragma data_seg(".hpair$a")`
  / `(".hpair$b")` with initialisers keeps them in order (grouped sections sort by the `$` suffix).
- Still open, same symptom in two functions: the first operand loaded for an integer `a + b` of two
  memory fields ignores the source order (0xB0E50 `*start + *first` loads [ef0] whichever way it is
  written; 0xED960 `[+0x1C] + [+0x18]` loads 0x18 first). One of the two fields was stored earlier in
  the function in both. Not a declaration or statement-order effect (4 forms tried at 0xB0E50).

## esc85_close

- **Array indexed from an enclosing struct's base.** 0x1357E0 CVehicleAudioAI::Init (MATCH) and
  0x135F40 CVehicleAudio::Init rebuild the found free slot as `imul eax,i,0xD0; lea eax,[eax+0x40ED88];
  mov byte [eax+0x12D],1; add eax,0xD0` (and the bank `imul 0xC8; lea [eax+0x40ED88]; [eax+0x65]; add eax,8`).
  0x40ED88 is g_vehicleAudioMgr+0xC68, 0xD0 before the slot array and 8 before the bank: the game wrote
  `&pool->m_slots[i]` / `&(&pool->m_bank)[i]` with the pool struct as the folded constant. Indexing
  `g_vehicleAudioMgr.m_slots` (or a local copy of it) folds the array start and drops the `add`. Fix: an
  overlay struct for the enclosing object (include/audio/vehiclesoundpool.h, private, RULES p534b) reached
  through a forceinline accessor. Symptom to look for: a found-path store displacement larger than the field
  offset by exactly one stride or member offset, followed by `add reg,<that amount>`.
- **esc83 rule, reverse direction.** 0x136160 CVehicleAudio::Stop (MATCH): the game zeroes
  m_decel.m_bank/m_sound (+0x14C/+0x150) before `mov edx,[ebp]` (vptr for this->Release()); ours loaded
  the vptr first with the stores written as `m_decel.m_bank = 0` in the method. A forceinline
  `ReleaseDecel(CEngineDecel *)` holding the Unload test and the two stores keeps the vptr load below them.
  It did NOT help the same-looking load-above-store cases where no vptr is involved: 0x147700/0x147CE0
  (m_voice +0x10 load hoisted above the +0x124/+0x00 stores) and 0x17A3C0 (m_rate load above the
  +0x48/+0x4C stores), nor 0x18C2C0 (masked +0x1A22 RMW store sunk below +0x1A24..+0x1A28): helpers,
  bitfields and statement order all leave these unchanged; they are still open.
- **Switch arms follow case order in the source.** 0x168BF0: the jump table (0x168CC0) maps 0x0F, 0x0E,
  0x14, 0x11, 0x16 to arms laid out in that order; writing the cases in that order fixes the arm layout
  (left: one EAX/EDX regalloc in the ENTER arm, shared with 0x168D60).

## esc86_close

- **`x -= q*K` vs `y = x - q*K`.** 0x1B5BC0 CDateTime::FromSeconds (MATCH): VC 7.1 rewrites a compound
  `x -= q*K` (and `x = x - q*K`, same IL) to `x + q*(-K)`: `imul r,r,-K; add x,r`. A subtraction whose
  result goes into a *different* variable or straight into a store (`unsigned rem = seconds - years*K;`,
  `m_second = rem - (rem/60)*60;`) stays `imul r,r,+K; sub x,r`. The game has both forms in one function
  (year and second +K/sub, month/day/hour -K/add). esc82 and M38 tried casts, constant locals and the
  self-assignment form; all keep -K/add because they write back to the same variable.
- **One exit with `break` vs an inner `return`.** 0x1B3210 FindDevice (MATCH): the game pushes EDI only
  after the inner loop's zero-trip test (`jbe` to the outer function's shared epilogue). Ours pushed EDI
  before the strncpy call when the inner loop held `return g_driveDevices[j];` and the arm ended in
  `return device;`. Writing the hit as `device = g_driveDevices[j]; break;` with a `break` out of the
  outer loop and one `return device;` gives the game's push placement.
- **R9 holds for a `__fastcall` dummy too.** 0x3D9E0 RenderWater (MATCH): UpdateViewBlock 0x40660 takes
  block in EDX and gm on the stack (ret 4). It was declared `__fastcall (int unused, void *block, gm)`,
  so the callers pushed gm first. All three game callers set EDX before `push gm`, so gm is declared first:
  `void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *block)` with CONV_STACK(gm). LTCG still gives
  block EDX in the body (0x40660's own diff is unchanged). A stand-in that must keep block in EDX calls a
  pinned `__fastcall Sink(int, void *block)` first (harness/app/boottask.render.cpp).
- Not solved, with what was tried (so the next pass can skip it): 0x48800 InitFlame and 0x485F0 Lerp,
  where the x store of a CVec2 result is scheduled one slot later (the Place helper, a named offset local,
  a pos local, size-first, CVec2 copies, and caller stack locals in the driver: all 4 rows). 0x53DE0 Register,
  where owner is on the stack (R11 open case; a forceinline helper holding Init's vectors did not help).
  0x5FB20, where g_trackList.count is loaded between the event halves. 0x188CF0, where push esi is not
  shrink-wrapped (switch, dir first, pointer select and flags first are all worse or the same).
  0x1587E0, where shl + [ecx+disp] is not reproduced (a short-array view and a struct copy are worse).
  0x101790, ECX/AL vs EAX/CL (a bool type and a typed peer struct change nothing).

## esc87_close: near-misses (score 4-29)

- **A flag read through a typed sub-object pointer.** CSoundBankList::FindSound 0x1C9E50 (final-link blocker):
  the game reads the loaded flag into CL and computes the bank address `lea eax,[esi+8]` in the test block,
  above the `je`. `if (node->loaded) F(id, node->bank, flags)` (char array decay) gave the flag in AL and
  `lea ecx` after the branch, whatever the loop form (p590 and earlier tried 10 forms). With
  `struct Bank { char pad[0x3AA]; bool loaded; }; Bank *b = &node->bank; if (b->loaded) F(id, b, flags)`
  the pointer value exists before the flag load, gets EAX, and the flag takes CL: MATCH.
- **A byte store through a char*-derived address blocks load hoisting.** CB3Game::ShutdownRace 0x16D00: the game
  loads the flow's vptr (`mov eax,[edi+0x28980]`) above the byte store `[edi+0x2E1D8]`; with
  `*(bool *)((char *)this + 0x2E1D8) = false` (RaceField) ours kept the store first (it was hoisted above the two
  following dword member stores only). Declaring `bool quit` at +0x2E1D8 in include/game/raceobj.h (padding
  replaced, same layout) and writing `quit = false` matched. The other RaceField<bool> stores in gameobj.cpp
  (Init 0x15A60 etc.) are candidates for the same change.
- Negative results: the free-list push tie (game `mov ecx,[list]; mov ecx,[ecx+0x10]` ... `mov edx,[list]`) is
  the shape of EVERY widget Release that inlines the root-node free (0xB5AE0, 0xBF860, 0xC3620, 0xD9860,
  0xE99A0, 0xF0910, 0xEA640; all NONMATCHING; scanner build/agent_esc87/pat.py), and of Unload 0x1C9DE0. The
  FreeInline expansions in the same functions (list in EDX or ESI, `edx,edx,edx`) match. The game calls
  FeFreeRootSprite 0x1C1610 out of line from 13 sites, so the inline copies are a different (header inline)
  helper. A harness file with the real 0x1C1610 body was not inlined into Release (plain) and was discarded
  (`__forceinline`, LNK2001). Tried for 0xC3620: real body without helper (4 -> 20 rows), member-function Free,
  `f` local before/after the `block->next` store, next/prev locals; for 0x1C9DE0: free-head local, slot
  pointer, `SBankNode *&next` reference: all unchanged. FillRecordRow 0x1E5F0 / LoadStage 0x2D5B0 (`add reg,8`
  materialised): int arithmetic `(int)p + 8`, `int *p; p += 2`, `&((int *)p)[2]` all fold the 8 (unchanged).
  0x11FE90: the replay block's scratch registers are rotated by one (EAX/ECX/EDX vs ECX/EDX/EAX) through the
  whole block; an id local and an inlined IsHevy helper change nothing; the same block in 0x11FC60 has OUR
  rotation in the game, so it depends on the preceding code. 0x1666A0: swapping the A/B arms of the
  else-if leaves the same layout (canonicalised); its extra `push eax` is the callee 0x166790's e-on-stack.

## esc89_close: near-misses (score 13-23)

- **One variable for the default and the interpolated value.** RoadSpanBetween 0x174BE0 (ai_016, MATCH): the
  game's second inlined DistanceAtNode loads `lo` into XMM0, computes `lo + (d[i] - lo) * t` in XMM1 and copies it
  back with `movaps xmm0,xmm1`, the `i >= n` path jumping straight to the join. That is `db = lo-or-0;
  if (i < n) db = db + (d[i] - db) * t;` (one variable). Separate `lo`/`db` with an else arm gave lo in XMM1 and
  an extra `jmp`; `db = lo; if (..) db = lo + ..` fixed the layout but kept lo and db in two registers.
  Signature: result computed in a fresh XMM then `movaps` into the register the default already sits in.
- **Zero register from guard clauses.** UpdateDriftFlag 0x1787D0 (ai_016, MATCH): `xor edx,edx; cmp ecx,edx;
  ...; mov [eax+0x212],dl` is four guard clauses each with its own `= false; return;` (four zero stores before
  tail merging, the esc50 count), the last test written positively (`if (x > k) { = true; return; } = false;`)
  so the true store is the fall-through. One `&&` chain with a single false store gave `test`/immediate 0.
- **jns/jmp layout of a guarded table read = an inlined helper with an early return.** Span 0x174A90: `if (i < 0)
  fa = 0; else fa = d[i]` is if-converted (`movaps` above a `js`); a forceinline `RoadNodeEnd` with `if (i < 0)
  return 0.0f;` gives the game's `jns; movaps; jmp`. XMM numbering (fa/fb swapped) still open.
- Not solved, recorded: 0x12E450 (term order inside `a*k1 + b*k2` sums is canonicalised; source order,
  a helper, named 0.75 constant 0x3A55F8 and locals give identical code); 0x12C530 (game places a sunk else arm
  after the next if-body's `ret`; both-defaults and inverted-if keep source order); 0x1554A0 (sprintf args as
  forceinline-helper arguments: either all loads move above the stores or the two arms tail-merge);
  0x1049A0 hypothesis, untested: the game keeps EAX out of the index temps after `mov al,1`, as if the virtual
  returned `bool` (`return true;` pulls 1 into EAX, esc rule l.468); needs the vehiclesim.h declaration and the
  playercarrumble stand-in changed together.

## esc88_close: leaf stand-ins for 0xD5AD0, one object for 0x463B0C

- A leaf stand-in must reproduce the real callee's whole register footprint, not only "keeps ECX". The real
  Release 0xD5AD0 keeps ECX but its loop clobbers EAX/EDX. With `sink <<= (int)this;` alone, 0x7F9D0 (screens_019)
  matched (case 5 `push ecx` after the call), but ShowHintForKind 0x801D0 was lost: LTCG kept `kind` in EDX across
  the call (game: ESI). Adding a divide (`sink[a] = sink[b] / sink[c];`, clobbers EAX/EDX, keeps ECX) kept both.
  To find which callers care, scan every original call site for a read of ECX before it is written
  (build/agent_esc88_close/ecxuse.py): only 0x7FA94, the online_004 sites (that stand-in already had this form),
  0xA90BA, 0xB439A/0xB4410 (esc84) and 0xCCEBE reuse ECX. Release reached through the vtable (0x714A0
  `mov eax,[0x550CB0]; call [eax+4]`) is unaffected by the stand-in body.
- Variable-index stores through a pointer derived from global A can alias A; through a separate global B they
  cannot. 0x6DAC0 HandleResult: the game reloads the loop bound 0x463B0C after each per-player store into
  0x463B70+slot*8 / 0x463BB0+slot*4; ours re-read g_netSession.m_numPlayers (the copied value), because
  `(&g_fe_463B70)[slot*2]` was known not to touch g_fe_463B0C. A TU-private view
  `#define g_lobbyRace (*(SLobbyRaceBlock *)&g_fe_463B0C)` (count +0, ids +0x64, raceArgs +0xA4) used for the
  in-loop stores gave MATCH once the harness storage sat at the same offsets: `.hpair$a..$f` grouped sections,
  and arrays there are 8-aligned, so a 4-byte pad first puts the int count at 4 mod 8 like the game's.
- No source cause found (tried, see report build/reports/esc88_close.txt): 0xCD560 (FreeInline vs Free), 0xE2780
  (6 arm shapes), 0x739F0 (v computed before the Kind store: worse), 0x714A0 (mask re-read in the body: worse),
  0xB6D00/0xB6BB0 (parameter order, body first use, removing the driver's spurious direct calls: unchanged).

## esc90_close

- **Push order of shrink-wrapped saves.** RecordBestA/B 0x1BA00/0x1BAF0: the game pushes ESI (holds the car id's
  low half, loaded before the inlined FindCarIndex loop) and then, after `xor ecx,ecx`, EBX (the loop's table
  temp). Ours pushed EBX, ESI together. The scan before it had `if (*p >= value) { best[t] = value; return; }`
  inside the loop; written as `beaten = true; break;` + `if (!beaten) { car lookup }` + one final
  `best[t] = value;` the two saves land in separate blocks and come out in the game's order (variants in
  build/agent_esc90_close/v1ba00.txt: return-in-loop 13 rows, `i == N` test after a break 22, flag 2, flag +
  index form `best[i]` MATCH; the pointer walk put `lea edx` before `xor ecx`). This partly answers "Lazy saves":
  the save order follows the blocks in which each register is first needed, so an extra block boundary from a
  flag/break shape reorders the pushes.
- **Dead test of a bool parameter.** 0xFCC90: `test dl,dl` right before the limit load, nothing using the flags =
  `if (b) limit = X; else limit = X;` with equal arms (two tunables equal in this build); the arms merge after
  the test is emitted. `?:` with equal arms and `limit = X; if (b) limit = X;` do not keep it.
- **Byte-width setcc result.** `cmp dx,ax; sbb al,al; inc al` = one `bool r` assigned in both arms of an if/else
  and returned once; `return a <= b;` in each arm gives `sbb eax,eax; inc eax` (0xFCC90, both fixes together MATCH).
- **12-byte temporary vs 16-aligned.** 0x120800: frame 0x1C vs the game's 0x2C, a CVec3 temporary packed below
  the CVec4 `down`; the game's two probe vectors are both 16-byte aligned 3-vectors (physics_001's CVec3A, the
  same 0x1270D0 calls), so each takes its own 16-byte slot. Same function: `test ecx,ecx; setne cl` before
  pushing a bool argument = the caller's own parameter was already bool (read as `*(bool *)&arg` while the shared
  declaration says int).
- **Not solved:** 0x21790 (&g_dvdDevice CSE'd into ESI over 3 uses; re-reading g_defaultDevice from +0x7BFC
  removes the CSE but adds a load), 0x121EB0 (two Mat3Mul results in separate hidden slots; not the stand-ins'
  asm or escapes), 0x1A2770 (8 -> 2: SIB order only), 0x1BBAE0 (`g_lobbyMsgCount` store hoisted above `*text`:
  the game keeps source order as if the count escaped, but escaping it costs 0x1BB... SetHandler's match, see
  the src note at C_vt_003AC6F8.cpp:154; probably one aggregate with g_lobbyMsgs), 0x29F30 (case 1 returns the
  low byte of b: no lead).

## esc95: LTCG's mod/ref summary is taken before the callee is optimised

Solves esc43 rule 3 / esc44 item 2 (0x1BCA20 LobbyTranslateError vs LobbyGameCallback 0x1BAF10). The callers
show the game's summary of 0x1BCA20 exactly: **it reads memory and writes none**. 0x1BAF10 keeps its
`m_failed/m_busy` stores after the call (a callee that reads memory might read them), and LobbyNewCallback
0x1BC310 keeps `m_46C + 'new0'` in EDX across the call (a callee that writes memory would force a reload). The
emitted body (a compare tree returning constants) touches no memory at all, so the summary must come from the
code *before* optimisation. Variants of the body, all emitting the same 440 instructions (harness, TU
cg1/online/C_vt_003AC6F8):
- `return status;` (plain): memory-free; 0x1BAF10 sinks the call below the stores (zero moves EDX -> EBX). 92/96.
- `int *ps = &status; ... *ps = K;` (write through a pointer to the local): "writes"; 0x1BAF10 MATCH but
  0x1BC310 recomputes the sum after the call. 92/96.
- `const int &result = status; return result;` or `const int *ps = &status; return *ps;` (read through a
  reference/pointer to the local): "reads only"; both callers MATCH. 93/96.
- `return *&status;`, a dead load of a global, a `static const int[1]` initialiser, an empty inline vararg debug
  call, `__declspec(noinline)`: memory-free (no change).
Rule: when a callee with a memory-free emitted body makes its callers schedule differently from the game, find
which callers show "reads" (stores kept after the call) and which show "no writes" (values kept in registers
across it), then give the body an access to a local that compiles away: a reference/pointer read for "reads
only", a write through a pointer for "writes". A reference to a local (`const int &result = status`) survives
into the summary; `*&x` does not (folded by the front end).

## esc96: read a callee's W class off the callers that do NOT align for it

State3 0xB03B0 (COnlineScreen3ABE14, `this` on the stack) differed only in case 1: ours `push ecx` pad + `push edi`
for the whole function + `mov ecx,edi` for Func_CCC90, the game `push edi; mov edi,0x550DA0; call Poll; pop edi`
and `mov ecx,0x550DA0` with no pad. Cause: the harness stand-in of Func_CCC90 0xCCC90 held a CVec2 (W). W makes
every caller NEED; State3 then became AE through the provider Slot0 0xAF960 and our compiler gave it a fixed frame
(pad, EDI kept, constant CSE'd into it). A W callee changes the caller's register allocation, not only its pad.

How to find the real class: alignscan's per-callee marks on the provider. Slot0 (realign8) calls six functions;
exactly the two that call nothing but Poll 0xCD2A0 / CCC90 / Play 0x141010 (State3, PollAccept 0xB0160) are
"MIXED" (not aligned for), the other four (State0/State1 via CDDD0 0xCDDD0, State4 via SetPromptTexts 0xCBE40,
PollPrompt via CDDD0) are AE and pad. So Poll, CCC90 and Play are not W; SetPromptTexts (realign16, `and esp,-16`
with a CVec4) is W as well: OnlineSetLeavePrompt 0xB01F0 and State4 0xB0270 pad for it. The four NEED callees are
also what makes Slot0 a provider (>= 4; in our compiler the count includes callees that are only NEED: removing
the CCC90 CVec2 alone dropped Slot0's `and esp,-8` and 7 more matches with it).
Model: `ONL_FAITHFUL_W` in harness/frontend/online/online_standins.h (CCC90 without the CVec2; SetPromptTexts with
a deleted `double` next to its CVec4). C_vt_003ABE14: 0xB03B0 MATCH, 9/9 others kept (10/12). Two more findings:
- NEED through a callee does not make a caller pad: a CCC90 that is only NEED (calls a W leaf, pads itself) left
  OnlineSetLeavePrompt unpadded; NEED is depth 1 (align.h). A pinned (address-taken) W function behaves the same.
- Switching every frontend/online driver to the faithful model lost 7 matches (0xB44D0, 0xB4520, 0xA98E0, 0xA5E70,
  0xA5E30, 0xA8E60, 0xA93B0): those drivers' aligned helpers were tuned to the W CCC90 (e.g. A5E70 is reached only
  by tail jumps from 0xA5E30; A93B0's NEED comes from 0xA84A0, a `sub esp,8` AE frame = likely W in the game, a
  NONMATCHING src body without that object here). The default stays the old model; per-TU migration is open work.

## esc97: the NEED test runs before inlining (an inline wrapper hides a W callee)

All 15 frontend/online drivers that model CCC90/SetPromptTexts now use `ONL_FAITHFUL_W`; no match lost. The 7 esc96
losers were caused by the source, not by the model:
- **An inline wrapper hides its W callee from the caller's NEED test.** OnlineShowBackPrompt 0xB4520 pads in the game
  (`push ecx`, calls only CCC90 and SetPromptTexts). Ours, written `FeSetPrompt(...)` (a `__forceinline` free function
  in onlinefe.h that ends in `SetPromptTexts`), had no pad under the faithful model, whatever SetPromptTexts held
  (double, named CVec2, with or without its CVec4: four variants, same score 34). The same body written out at the
  call site (button lookups + direct `SetPromptTexts` call) MATCHes; a plain `inline` wrapper fails like the
  `__forceinline` one. So "calls a W function directly" is judged on the call graph before inlining: the caller calls
  FeSetPrompt, which is not W. Form: `FE_SET_PROMPT_DIRECT` (include/frontend/online/onlinefe.h). 0xB4520, 0xA98E0,
  0xA5E70 (and 0xA5E30, which tail-jumps to it) MATCH under the faithful model with it; OnlineShowPrompt 0xAFC00 got
  its pad back (74 -> 26, now regalloc only). Corollary: wherever the game pads for a callee that our source reaches
  through a header inline, either the game wrote the call out or the W object is in the caller itself.
- **The W callee is often a src function, not a stand-in.** Read it off the game: PollLeavePrompt 0xA8E60 pads and
  calls Poll, CCC90, CloseMenuWidget (inline, -> Release 0xF1DB0) and ResetMenu 0xA7FF0: ResetMenu is W
  (`CONV_ALIGN_NEED()` in its body; a W Release instead cost CloseMenuWidget 0xA8B80, a plain tail jump in the game).
  PollPrompt6 0xA93B0 -> Func_A84A0 0xA84A0 W (`CONV_ALIGN_NEED()`). Both MATCH; Open 0xA6EE0 79 -> 27 as a side effect.
- **SetText 0xCAD00 is W** (its callers 0x74750 and 0x81320 pad for it; `ONL_SETTEXT_ALIGN`): with it Func_B3340 is NEED
  and Func_B44D0 (Slot0's callee) pads for B3340 as in the game (0xB44D0 MATCH in C_vt_003ABE34 under the faithful model).
Recipe for a function that loses its pad when a stand-in stops being W: list its direct callees in the game
(`alignscan.py 0x<va>`), find the one that is W in the game (frame with an 8-byte local, or callers that pad for it),
and make that one W, in the stand-in or with CONV_ALIGN_NEED in its src body; check that the caller reaches it by a
direct call in the source and not through an inline wrapper.

## esc98: the esc97 rule across the tree (providers)

- **One-line overload forwarders are inline wrappers too.** `CB3VOptionsSelectComponent::SetItem(int, bool, float)` is a
  `__forceinline` forwarder to SetItem 0xEF600 (W: EBP frame, `sub esp,0x40`). A bool second argument (`x == 0`, `!!v`,
  `false`) picks it, and the caller then does not count 0xEF600 among its W callees. Controller options 0x82FC0 is a
  provider in the game (realign16 + pad; W callees 0xC9240, 0xD3AF0, 0xEF170, 0xEF600). Calling SetItem with an int
  and putting CONV_ALIGN16_OBJ() in its hand-expanded Open block (the real Open 0xB9620 holds a 16-aligned object) gave
  the game's frame: score 262 -> 238. It is still NONMATCHING, because `this` stays on the stack (game: EAX).
- **Setup 0xF0EA0 counts as W for its callers.** All ~30 game callers align for it, including the MIXED-mode ones
  (0x86E70, 0x977D0, 0xADFE0), and the forwarder SetupDefault 0xF0E70 pads for it. Its frame is plain
  (`sub esp,0x10`; with three pushes the parity works out, so it needs no pad of its own). An ALIGN_NEED() in the
  awarddebug Setup stand-in made Activate 0x7ADF0 a provider, as in the game (`and esp,-8`, pad, `add esp,4` after
  each caller-pop Utf8ToUnicode). Score 59 -> 8: only the `m_10 = -1` store position is left. The same W
  Setup (tried with /D, no edit) changed no score in the SS_F0EA0 drivers ABEE4, ABEEC, screens_012, screens_026, ABE9C
  or the ONL_SETUP_F0EA0 drivers ABE04, ABF34, ABF9C, ABFA4: there the provider count is already met, or the
  difference has another cause.
- **Reading alignaudit's PAD class.** A plain function with `push ecx` in the game and none in ours is often only push
  parity. Func_70400 0x70400 saves EBX+EDI in the game and only EBX here. With the return address that is 12 vs 8
  bytes, so the game needs a pad and ours does not, even though both are NEED and aligned. Before you look for a W
  callee, compare the count of callee-saved pushes. alignaudit also reports `push ebp` as "ebp" when EBP is only used
  as a register (0x85700, no `mov ebp,esp`), so check the EBP class by hand.

## esc99: the "suspect: inlining" cluster is mostly not inlining

70 NONMATCHING annotations named an inline helper in `suspect:` (grep `NONMATCHING.*suspect: [^;)]*inlin`). Every one
was re-diffed with tryfn (build/agent_esc99/diffs/). Grouped by what the diff shows, not by the note:
- **Argument set-up order at a register-convention call (14):** the game sets up the EAX argument before the ECX one
  (or a `lea eax,[esi+k]` argument above a run of stores) and ours the reverse: 0x1C2110, 0x1C5230, 0xA8330, 0x1705F0,
  0xFFF00, 0x9E880, 0x165750, 0x165840, 0x99B90, 0xB6ED0, 0x6AE80, 0x89A20, 0x2EBE0, 0x95F10. Two of them were a
  callee's declaration order (below); the rest are scheduler ties with no source lever found yet.
- **Store-run / load scheduling (12):** 0x122500, 0x17A3C0, 0x85700, 0x18C2C0, 0x1A8C90, 0x11A8F0, 0x53AA0, 0x188CF0,
  0x9F7D0, 0xD1E10, 0x12B280, 0x10E610.
- **Frame-slot layout of temporaries (7, the esc51/esc47 class):** 0x1C4320 (27 stack-slot), 0x1C1B20, 0x4E1B0,
  0xE8A70, 0x35A80, 0x86D90, 0x1C63A0.
- **Register-allocation ties only (11):** 0x19E430 (49 regalloc), 0xBF860, 0x175930, 0x152F30, 0xAFC00, 0x1C0890,
  0x109BB0, 0x739F0, 0x29DF0, 0x6AC10, 0xCD560.
- **Control flow / instruction count (the rest, 26):** a branch, block or one instruction more or less (0x1706A0,
  0x175860, 0x1788A0, 0x14B3D0, 0x151B70, 0x15B100, 0x6A7C0, 0x98BC0, 0x7C060, 0x89DC0, 0xB8690, 0x279C0, 0x12C530,
  0x188EE0, 0x189040, 0x1A4150, 0x1A8EE0, 0x2D5B0, 0x1C4510, 0x1C57C0, 0xC9870, 0x1C72F0, 0x164830, 0x97EE0,
  0xEC920). None of the diffs shows a call the game inlines and we don't (or the reverse): `inlin` in a suspect field
  is a guess, not an observation. Look at the diff kind before trying helper shapes.

**Rule found: a callee's declaration order shows in every caller's register-argument set-up, and the callers that
set up EAX first are the ones whose ECX argument is a stack address.** Draw2DTexturedStrip 0x1C7710 and Draw2DRects
0x1C7430 take colour in ECX (forwarded to Pack2DColour 0x1C6920, c=ECX, which pins it) and the corners in EAX. In the
game, 51 of 62 call sites of 0x1C7710 and 47 of 66 of 0x1C7430 set up `mov eax,corners` BEFORE `lea ecx,[esp+x]`; the
exceptions all have a colour that does not depend on ESP (`lea ecx,[esi+0x10]` member colour, `mov ecx,[ebp+8]`),
which the scheduler hoists above the pushes. Ours, declared (corners, colour, origin, count, uvs), set up ECX first
(R9: right to left), and every game function with a stack colour was NONMATCHING (25 of 25 sites; the only MATCHes
were member-colour callers 0x1C2080 and 0xC9990). Declared (colour, origin, corners, count, uvs) (only origin, count,
uvs are on the stack, so their order is fixed by the pushes; colour keeps ECX because of its first use), the callers
come out right: render2d_005 0x1C2110 39->33, 0x1C5230 39->33, 0x1C2210 144->129, 0x1C5330 144->129, 0x1C23E0
371->360, 0x1C5500 268->252, 0x1C3020 225->216, 0x1C2D90 253->250, all 23 MATCHes kept; the callee Draw2DRects 0x1C7430
itself 209->204 (render2d_006 17/35 kept; Draw2DTexturedStrip's body had already shown it: its addss operand order
follows the declaration order). The untextured Draw2DStrip 0x1C7C90 is the same (4/4 game sites EAX first):
declared (colour, origin, pts, count) its own body went 12->6, and render2d_004's 0x1C0BD0 (one call to each)
256->244. The stand-in pins colour in ECX with a shift-count use (`g_s <<= (int)colour`) after
a store of the corners, so the corners take EAX. How to spot it: survey all call sites (`xbedis --callers`, then the
esc99 scratch script build/agent_esc99/argorder.py, untracked) (last write of EAX vs ECX before the call); a majority EAX-first where the ECX argument is
`lea ecx,[esp+x]` = the EAX parameter is declared AFTER the ECX one. Mixed orders where the late argument is a
memory load (SetupAnchoredRect 0x1C32C0: 6/3, the ECX-first ones load `[ebp+0x10]`) are scheduling, not the
declaration (R9b). Tool: `python tools/swapcallargs.py --name F --order 1,2,0,3,4 FILE...` rewrites every call.
Not done (merge item): the other callers still use the old-order overloads kept in include/cg1/twod.h and
include/frontend/feicons.h (game_010, render2d_004, frontend/render/render_001/003/004/005/007,
frontend/widgets/C_vt_003AB490/C_vt_003AB4C0/C_vt_003AB4D0/widgets_002, hud/strikeout, hud/C_vt_003AB32C,
hud/hud_003, render/C_vt_003AB368, render/eatrax, render/render_026, net/net_001/002/004, world/environment; and
Draw2DStrip's local declarations in frontend/widgets/C_vt_003AB490, CB3OnScreenKeyboardComponent, vehicle/vehicle_012);
convert each with swapcallargs + its harness stand-in, then delete the old declarations.
**Done in esc100** (build/reports/esc100.txt): all 24 caller TUs converted, the old-order declarations deleted
(twod.h, feicons.h Draw2DTexturedStrip/Draw2DPoly, hudwidget.h HudDrawPoly); full progress run: no MATCH lost, no
new build errors. Score moves were small (mostly -2..-48, e.g. render_004 0xF6B40 400->352, 0xF7C20 1118->1075;
three small rises: hud_003 0x4FCA0 547->567, vehicle_012 0x18F060 1886->1896, environment 0x1891F0 287->289,
none at the call sites, whose register set-up now follows the game's). Lessons: (1) HudDrawPoly(spr, n, uv, pos,
colour) was 0x1C7710 with origin=spr, so its real order is `--order 4,0,3,1,2`, not the corners-first one: check
which stack slot each old parameter really fills before choosing an order. (2) Several harnesses had no stand-in
for the callee at all (render_004, render_005, hud/C_vt_003AB32C, all `/FORCE:UNRESOLVED`): an unresolved callee
gets plain cdecl, every argument pushed, so the caller's register set-up can't be compared; add a stand-in.
(3) Harness files that `#include` another TU's src (C_vt_003AB5C8.meter.cpp -> net_001, C_vt_003AB5D0.drv.cpp ->
render_001, C_vt_003AB5C0.drv.cpp and hud/C_vt_003AB374.standins.cpp -> widgets_001) carry their own copy of the
stand-in: grep `#include "../../../src/<tu>.cpp"` when changing a callee's declaration.

## esc101: argument set-up order, tree-wide (tools/argorder.py)

**Rule: a call's register arguments are set up in reverse declaration order; the first-declared register parameter
is written last, next to the `call`.** (Stack arguments are pushed right to left as usual; the register writes
interleave with the pushes where the scheduler puts them.) Evidence, every case a callee re-declared and the
callers re-diffed with the harness:
- Draw2DRects/Draw2DTexturedStrip (esc99): (colour=ECX, origin, corners=EAX, ...) -> EAX set up first, ECX last.
- SetupBoostFx 0x179FD0 (racer=EAX, view=EBX, fx on the stack): all 4 game sites `mov eax,racer` before
  `mov ebx,view`; declared (view, racer, fx) the callers 0x1AD00 (6->0) and 0x20B30 (8->0) MATCH, 0x1A6A0 26->25.
  (sv66_09 had found it from 0x1AD00 alone.)
- AxisAngleBetween 0x12D310 (out=ESI, a=EAX, angle=EDI, b on the stack): game `lea edi; lea eax; lea esi` at
  3/3 sites; declared (out, a, angle, b) the three sites in 0x12D640 agree (1579->1574), the callee stays MATCH.
- C_vt_003AB488::AddPoints 0xB6E70 (idx=EAX, this=ECX, mode=EDX): game eax, edx, ecx(this) at 3/3 sites;
  declared AddPoints(mode, idx) (this is first, so last): 0xB5D80 1541->1525, all three sites agree.
- DrawFadeQuads 0x5DD40 (dir=EAX, span=ECX): declared (base, span, dir, ...): the callee itself 217->196 (its
  body's register homes follow the declaration too), the 3 sites agree.
- **The hidden return slot is a parameter.** CRandom::PointInRange 0x17E600 / Vec4InRange 0x17E6E0 return a CVec4
  (slot=EAX, rng=ECX, range on the stack, ret 4). As members, the hidden slot follows `this`, so ours set up the slot
  first at 25/25 and 6/6 sites; the game sets up `mov ecx,rng` first and `lea eax,[slot]` last at all of them. Made
  free functions `CVec4 __stdcall RandPointInRange(CRandom *rng, const SFxRandRange *volatile range)` (the slot is
  then the first parameter), every site agrees and the callers drop (corona 0x181A80 670->656, 0x182920 231->220,
  0x1834E0 477->467; world_001 0x189D50 386->375). `__stdcall` is needed to keep `ret 4` (plain cdecl lost it: the
  callee went 0->3). The member names stay as `__forceinline` wrappers in core/random.h, with a NON-volatile
  parameter (a volatile wrapper parameter adds a store and a reload at every site).
When not to act: the order has to be unanimous (or nearly) in the original. FeFitText 0xEC920 (2 of 5 sites
change, the other 3 hoist EDX early) and RoadRangeClear 0x173C40 moved no score and were reverted; NextList2
0x628D0 (current order) and NextList3/4/6 (reverse) disagree with each other with the same body, because EDI is
still busy at the NextList3 sites (`mov [ecx+0x20],edi` just before): scheduling (R9b), not the declaration.
TransformPoints 0x48090 is a false positive: the EAX/ECX writes before its calls copy CVec2 floats through integer
registers, they are not its arguments. CONV rows (our callee takes a different register set, e.g.
FxGlassSpray183140 0x183140: tbl in EDX, game EAX) are convention problems for `tools/standinaudit.py --conv`.

**Tool.** `python tools/argorder.py [--jobs 8] [--top 40] [--tu SUBSTR] [--min-sites N]` reads progress.py's
harness builds (build/harness/src__<tu>/case.dll + case.map), pairs each target's direct calls with the original's
(k-th call of a callee <-> k-th; our symbol -> original VA learned by voting over targets whose call lists have the
same length), and writes each site's set-up order: the last write of every argument register of the original
callee (convprobe analyse) and its stack pushes (s1 = last push = [esp+4]), `*` = a `lea r,[esp+k]` stack address.
It prints callees ranked by the number of NONMATCHING callers with a REG-DIFF site, with the original's order over
ALL its call sites (raw E8 scan) next to ours; every paired site goes to build/reports/argorder.tsv. `--callee 0xVA`
prints both slices of every paired site (the quickest way to judge a candidate). ~40 s tree-wide.
First run (2026-10-16, before the conversions; 521 TUs, 626 callees with >= 3 original sites): unanimous reversals
were PointInRange (25/25), Vec4InRange (6/6), SetupBoostFx (4/4), DrawFadeQuads (3/3), AxisAngleBetween (3/3),
BreakerScale 0x17DCA0 (4/4: game ecx<eax<edx, i.e. BreakerScale(b, a, mode), sv59_03's suspicion; not converted
because src/fx/C_vt_003B122C.cpp and src/net/net_013.cpp had other sessions' uncommitted edits), FxSub188600
0x188600 (4/4), InitSpriteView 0x1C6660 (3/3; __fastcall, untried), AddPoints (3/3). Mixed, look before acting:
CMatrix::GetQuat 0x11B10 (game 20/24 eax*<ecx, ours 9 of 22), CB3VOptionsSelectComponent::SetItemEnabled 0xF0D30,
SetupAnchoredRect 0x1C32C0 (esc99: scheduling).

## esc102: more set-up-order fixes; `this`/slot placement decides member vs free; explicit __fastcall

Seven more callees converted from tools/argorder.py findings (build/reports/esc102.txt), every callee kept its
MATCH and its registers, every paired site's register order now agrees with the game's:
- BreakerScale 0x17DCA0 declared (b, a, mode) and BreakerKind 0x17DC40 (state, a, b) (game state=EDX last at 4/4):
  ProgressReplayHook 0x198390 22 -> 4 -> MATCH (the last 4 were the linked arm's `if (g_fe) goto done; goto swap;`,
  game `jne done; jmp swap`); HandleJoinInfo 0xFDBA0 148 -> 138.
- AccumulateVoiceJitter 0x149150 (state=ECX, acc=EBX, racer=EDI): game edi<ebx<ecx: 0x149730 169->163, 0x14A0D0 75->68.
- ClipRayToPlanes 0x10BE70 (plane=EDI, start=ESI, dir=ECX, numPlanes=DL, planes): 0x10AC20 484->483.
- **Where `this` / the hidden return slot sits tells member from free function.** A member's `this` is the first
  parameter (set up last, nearest the call); a member's hidden return slot comes after `this` (set up before it); a
  free function's slot comes first (set up last). Three opposite cases converted:
  RecipExtent 0x162350 (`lea eax,[slot]` BEFORE `mov ecx,seg` at 2/2 sites) is a member,
  `CVec4 CMoveSegment::RecipExtent() const` (math_001 0x1AF980 324->319, 0x1AFC90 289->284);
  CCarControls::Unpack 0x18FEF0 (`mov ecx,controls` BEFORE `lea eax,[pkt]` at 2/2) is not a CCarControls member but
  a free `UnpackControls(in, controls)` (sites agree; 0x118410);
  PushRec 0x103F50 is `CNetRecQueue::Push(d, c, a, b)` (this=ESI).
- **Explicit `__fastcall` sets EDX up before ECX** (the first-declared ECX parameter last, the same reverse
  order). Game call sites that set up ECX before EDX for an ECX/EDX callee mean the game's callee was not
  `__fastcall (ecx-param, edx-param, ...)`: PushRec was `__fastcall (c=ECX, d=EDX, q=ESI, ...)`; as a member with no
  `__fastcall` and d declared before c, LTCG still put d in EDX and c in ECX (by use) and both sites agree
  (0x1020A0 318->313). Not every case converts: KeyNodeFlags 0x174050 (node=CX, seg=EDX) as `__stdcall` with seg first
  went all-stack (node's first use is word-width, R2), callers worse; its "ecx<edx" game sites were only
  reg-to-reg copies (`mov ecx,ebp; mov edx,esi`) while the one computed site sets EDX first like ours. Check that
  the late writes are computed values, not copies, before acting. InitSpriteView 0x1C6660 (game ecx<edx 3/3, all
  constants) is the best remaining __fastcall candidate (its harness target is "symbol not found" today).
- Not the declaration: a register-SET difference at the call (ours EAX/ECX swapped against the game's, e.g. the
  Func_10E580 0x10E580 stand-in in harness/vehicle/surfaces.drv.cpp) is a stand-in convention (argorder CONV);
  int-vs-XMM relative order (FxFadeByte 0x1805B0) does not follow the declaration rule.

## esc103: callee memory effects vs. store/load scheduling around calls (tools/storesched.py)

Question: how many NONMATCHING diffs are stores/loads scheduled across a call because a stand-in's memory effects
(pure / reads / writes) differ from the original callee's (the esc95 mechanism)? **Tool** `python tools/storesched.py
[--tu S] [--all-calls] [--max-score N]` (~15 s tree-wide, reads progress.py's harness builds): cuts both listings of
every differing target into segments at its `call`s (equal call counts only), keys each non-stack memory access
(mnemonic, R/W, operand shape with registers and image addresses masked), and reports a key that sits in different
segments as MOVED across the calls between (same total count), or as `reload:` when one side loads it again after
a call and the other does not (load present before the call on both sides). Each crossed call gets its callee's
**emitted** effects on both sides, transitively over direct calls: `-` pure, `R`, `W`/`RW`, `X` (indirect call or
non-LTCG code; CRT helpers like _ftol2/_allmul count as pure). Classes for scheduling: `-` < `R` < `W`=`RW`=`X`.
`--effects 0xVA` prints one original function's class. Output build/reports/storesched.tsv.

Findings (2026-10-16 tree, 1010 differing targets with equal call counts):
- **Moves across a call are rare.** Pure moves of a memory access across a call: 717 crossed calls in 160 functions,
  12 of them with score <= 60; most of those are block-layout or call-order differences that carry accesses with
  them (0x122500, 0x9F7D0, 0x5FB20/0x5FD30, 0x1CD620, 0x85DB0 is a callee convention). esc99's "store scheduling"
  class is mostly order WITHIN a block (no call between), handled by the store-order rules, not by effects.
- **Effect mismatches are mostly R/X:** over every paired call of a differing target, 237 calls have a different class;
  151 are `R/X`: the game's callee only reads (a table lookup: FindVehicleIndex 0x157720, FindCarIndex 0x158A60,
  FindEvent 0x157E60, FindTrackIndex 0x158640, GetCarId 0x158AA0, WorldSectionAt 0x1AD4A0, CountKind1 0x1CC110,
  CDistancePath::ParamAt 0x19E160, ...), ours is the stock opaque stand-in `g_sink = x; g_fp(); return g_sink;`.
  Next: X/R 24 (orig calls CRT/virtuals, ours reads only), -/X 20, R/RW 15.
- **An R/X fix helps only where the caller shows a `reload:+n` at that call** (ours loads a field/global again after
  the call, the game reuses the value): WorldSectionAt made read-only (loop over the stream reading `pos`, no calls,
  no stores, CONV_STACK kept) -> vehicle_001 0x105BD0 370 -> 328 (two `reload:movss [G]` rows), playercarrumble
  0x11F890 432 -> 425 (its `reload:movsx [r+0x217]` row gone; 0x11A490 182 -> 184, a call-order case); FindEvent +
  FindVehicleIndex read-only in profile_001 -> 0x1C340 1195 -> 1179. Where the caller showed no reload, the same
  change was score-neutral everywhere and was reverted (vehicle_005, vehicle_006, vehiclemodel, C_vt_003B1108
  WorldSectionAt; audio_020 CountKind1; the IsReady 0x153A40 callee 0x17310 made opaque in flow_013.music.cpp, 11
  TUs, 0 score change). So a faithful effect class is necessary but rarely sufficient: the remaining scheduling
  differences come from block layout, call order and register pressure.
- Tool limits: the class is the emitted body (esc95: LTCG uses the pre-optimisation summary, so an orig `-` can be
  `R` for its callers); `jmp [table]` dispatch is skipped, so a forwarder into one reads as `-` (RwSoundSetParam
  0x1FBB40); a naked-asm stand-in (CTexDict::Find's `_stricmp` in C_vt_003AB568) reads as R though LTCG treats asm
  as opaque; call pairing is by index, so a different call order shows false EFF-DIFF rows (0x11A490).
Recipe: run storesched, look for `reload:` rows with a `+` count at an EFF-DIFF `R/X` call in a NONMATCHING caller,
replace the stand-in's g_fp() body by a read-only lookup with the same convention (keep CONV_STACK/PIN_*), and keep it
only if the caller's score drops.

## esc104: `volatile` in src/ and include/ vs. the CONV_* idioms

Census (non-comment uses, 2026-10-16): 82 = 12 link-escape arrays (`__declspec(selectany) void *volatile
g_linkEscape*[]`), 38 parameter/cast forms (`T *volatile p` params, `*(volatile T *)&g` reads), 31 locals/members.
Each param `volatile` in a NONMATCHING function was swapped for CONV_STACK (harness score via tryfn, lower = better):
- KfsLoadStep 0x161DE0 `void *volatile buf` (CONV_STACK(buf) already present): 266 -> 238, removed.
- CPartFx::NearestParts 0x128A20 `CVec4 *volatile pos` -> CONV_STACK(pos): 106 -> 85, removed.
- BreakerSlotShare 0x17DB20 `volatile int slot` -> CONV_STACK(slot): 44 -> 41, removed.
- FxUpdate_1839E0 0x1839E0 local `CB3EffectsManager *volatile fx = fxArg` -> param + CONV_STACK(fx): 195 -> 162 (plain 171), removed.
- Func_2A180 0x2A180 `CModeCOnline *volatile mode`: plain or CONV_STACK 286 -> 720 (ours 295 insns vs 183: without the
  volatile LTCG inlines the 0x1B8DE0 call into it). Kept.
- CarMgrCall 0x115130 `volatile bool wide, narrow` (+CONV_STACK): CONV_STACK alone 917 -> 949. Kept.
- RandPointInRange 0x17E600 (MATCH) `const SFxRandRange *volatile range`: CONV_STACK(range) or CONV_STACK_ASM(range)
  load range at entry into EDI (`mov edi,[ebp+0xc]`) and push the hidden return slot onto the stack too (ret 8 vs
  the game's ret 4); plain loses EDI and shrinks the frame 0x24 -> 0x18. The game reads range from its stack slot
  only at the final `base + scale * s` (`mov ecx,[ebp+8]`) while EDI serves the PRNG temporaries. Only volatile gives
  "stack param, read once, late, with no register reserved for it". Kept (RandVec4InRange 0x17E6E0, same shape, kept).
What volatile does that the idioms don't: CONV_STACK/CONV_STACK_ASM only make the parameter address-taken; LTCG then
still loads it once into a callee-saved register at entry (or, for Func_2A180, the body gets small enough to inline a
callee). A volatile param is re-read from its slot at each use and never occupies a register, and a volatile
read also counts as a side effect that changes the inliner's view of the body. No idiom reproduces that; RULES.md's
"parameter reloaded from its stack slot at every use: volatile" stays the sanctioned exception.
Note: top-level cv on a pointer param is part of the MSVC mangled name only where the FIRST declaration has it
(`RBU` vs `PBU` for RandPointInRange); a definition adding `volatile` to a header declaration without it keeps the
header's name, so dropping it never breaks callers.

## esc105: "game passes in a register, ours on the stack" (build/scan/conv_game_passes_in_a_register_ours_on_the_st.txt)

73 NONMATCHING functions where the game takes an argument in a register that ours takes on the stack. 10 looked at
(smallest first), 4 improved, none matched. Causes found:
1. **A callee-saved (EBX) param re-homed on the stack by a 16-aligned caller TWO levels up** (esc43/esc44 shape, but
   through an intermediate function that is not itself aligned). CTrackAudio::Func_150040/Func_150260 take pos in
   EBX direct in the game; ours did `push ebx; mov ebx,[esp+0x5c]` (ret 8). Their only caller 0x14E780 is not
   aligned, but ITS caller 0x14E960 is `and esp,-16` with its own CVec4 pos copy. Calling 0x14E780 from 0x14E960
   through a `static __forceinline` wrapper with no aligned object (CueDispatch, src/audio/audio_015.cpp) gave
   pos=EBX in both callees (108 -> 92 each), and 0x14E780's own stack layout/ret 0xc (36 -> 9) and 0x14E960
   (17 -> 15). So when an EBX/ESI/EDI param is re-homed and the direct callers are clean, walk up the call graph
   to the first aligned-body caller and wrap THAT edge. FeRowSetLabel 0xE4340 (24 callers, `push ebx;
   mov ebx,[ebp+8]` against the game's EBX direct) has the same signature: not yet done.
2. **CONV_STACK on a word-width param shifts `this` instead** (LaneState 0x178520): with CONV_STACK(node) both
   `this` and node were on the stack (ret 8); without it (24 -> 20) node arrives in ECX and `this` on the stack,
   the game has this=ECX and node on the stack. The unsigned short's first use (`movzx ecx, word ptr [esp+8]`)
   should keep it on the stack by itself (R2); ours still wants ECX for the scaled index, so the allocator
   swaps them. Open.
3. **`this` on the stack in the game with pos/vel in registers** (CSparkPool::Add 0x43FC0: this +4, pos=EAX,
   vel=EDI, height=XMM5): CONV_STACK_THIS (225 -> 216) gets `this`; pos/vel still arrive on the stack. Removing the
   driver's `__declspec(align(16)) float tmp[4]` (an R11 candidate) made it worse (221), reverted.
Not caused by the convention (skipped): 0xFC3D0 (LTCG expands the `vector constructor iterator` ??_H call of a
tiny constructor; the game keeps `call 0x11000`; see match_m13), 0x179FD0 (depends on ComputeBoostFx 0x179C90,
a 344-score draft).
Driver experiments that did NOT change the convention (all reverted): calling Func_E47B0's provider from
HarnessEntry instead of the FE_ALIGNED_FRAME AlignedHelper (CB3PostEventComponent: E47B0/E48E0 keep the third param on
the stack, the game has this=EDX, index=ECX, third=EAX), and moving camera_003's CVec2 locals out of HarnessEntry
(GetLayoutBoxEndAt 0x1588A0 keeps index on the stack; its game caller 0xE12D0 is 16-aligned too, so R11 as
"any aligned caller above limits to two scratch params" does not hold for W-class callees).

## esc106: block-by-block work on big near-misses (tools/blockdiff.py)

Trial of blockdiff on 8 functions (5 with differing blocks, 3 flagged "mapping-only"). 3 MATCH (+1 look-alike),
1 halved, 2 unchanged.

1. **Which merged epilogue goes last = the function's last statement.** In a bool function whose `return false`
   copies are tail-merged, the game laid the merged false epilogue inline at its first user and ended with the
   true epilogue. Ours put the false epilogue last because the source ended `if (linked) return true; return
   false;`. Ending with `return true;`, the earlier exits as early `return false`s and the loop's hit as `goto` to
   that final `return true` matched Func_1E1A0 0x1E1A0 (64 -> 0) and its look-alike Func_1E2B0 0x1E2B0 (5 blocks
   -> 0; it also needed an index loop `for (k = 0; k < 4; k++) keys[k]`, not a pointer loop). `return a == b` gives
   setcc and `if (!(a == b)) return false; return true;` lets the compiler fold it the same way: only the goto
   form keeps the `cmp; jne false` + true epilogue.
2. **Identical tails: a `return` inside one copy stops the early merge; copies that fall to the end merge at
   the LAST one in source order.** OnMessage 0x649E0: the ENTER arm's `FlowRequestState(this); return;` and the
   NOTIFY arm's (falls out of the switch) stayed separate in ours, and the cross-jump then kept the ENTER copy.
   Writing the ENTER test as `if (!g) FlowRequestState(this); else { ... }` (both copies fall to the end) merged
   them at the NOTIFY copy, which is laid out first (MATCH, with a stand-in ICF fix: CEventRequest::Start and
   ApplyProfile folded into one function; tryfn printed "new X <- orig A and B"). The same experiment on
   FeProfileMenuKey 0x7DBD0 (case 5 `break` instead of `return`) merged the 0x31 copies, but at case 5's position
   (last in source), where the game keeps case 0's (first): that one is still the late cross-jump of esc33.
3. **A store through a second base pointer defeats store-to-load forwarding.** InitEngine 0x1CA350: the game
   reloads `ls->m_obj` after zeroing the listener head (`mov [edi+0x10],eax; mov [edi],0; mov [edi+4],0; mov
   eax,[edi+0x10]`); ours forwarded EAX and moved the pushes above the stores. Zeroing the head through a
   this-based pointer (`int *head = (int *)((char *)this + 0x520); head[0] = head[1] = 0`) instead of `ls`
   produced the reload, and codegen still uses EDI (80 -> 42). Storing m_obj through `this` instead gives the
   reload but with an `[esi+0x530]` operand (59).
4. **Load order before stores:** `mov dl,[esi+0x1c]` before `mov [esi+4],9` = the byte read into a local before
   the state store (`char slot = screen[0x1C]; state = 9; g_options[0x3F] = slot;`): 0x7DBD0 B38 identical, B33
   still a DL/AL tie.

Blockdiff itself: useful when the function has many blocks (all four of the gains above came from reading
1-3 differing blocks); not useful when one block holds most of the code (SubjectEye 0x162D70: one 69-instruction
block, InitEngine: 83 of 95 instructions in B0; there the diff is the plain instruction diff). Its
"mapping-only" flag came from a stale build/reports/scores.tsv: 0x170100, 0xB31D0, 0xFC420 were harness MATCH.

## esc107: block-level matching, second batch

Eight near-misses (scores 40-50, 2-4 differing blocks each). 3 MATCH, 3 improved, 2 unchanged.

1. **Store order follows the pointer variables, not the fields.** The scheduler may reorder stores through ONE
   base (same pointer, different offsets: they cannot alias) and sinks constant stores below computed ones; stores
   through two different pointer variables may alias, so they stay in source order even when both pointers end
   up in the same register. When the game stores in plain source order where ours has sunk or hoisted stores of
   one object, write each group through its own pointer (what an inline member like `rect.Set(x, y)` or
   `SetUV(u, v)` gives after inlining):
   - CB3HUDManager::SetViews 0x53700 (50 -> 23 -> 0): `CB3HUD *a = &players[0], *b = &players[1]` (23), then
     `CVec2 *amin = &a->rectMin, *amax = &a->rectMax` for player 0 (MATCH). Stores straight off `this`
     (`players[0].rectMin.x = 30.0f`) let the scheduler sink rectMin below the computed rectMax.
   - CB3HUDLapTimer::Init 0x51650 (16 -> 0): `float *uv = &bar->u; uv[1] = 0; uv[0] = ...;` keeps the u store
     before the inlined Place's pos/size stores (through `bar`); `bar->u = ...` was sunk past them.
   - Same family as esc106 rule 3 (a store through a second base stops forwarding) and sv81_04's note on
     0x1705F0 (scheduling follows the store base register).
2. **Global loaded after this-> stores = R6g escape.** CB3HUDLapTimer::Init 0x51650 43 -> 16: the game loads
   `g_textBank` / `->strings` after the m_totalText stores, ours hoisted it; `void *volatile harness_escape[] =
   {&g_textBank};` in the driver (harness/hud/hud_007.drv.cpp).
3. **XMM loads at the end of each if/else arm, subtract at the join = float scalar locals set in each arm.**
   CB3SatNavComponent::Func_E1AF0 0xE1AF0 (41 -> 0): `float x, y; if (..) { CVec2 p = LayoutPointOff(..); x = p.x;
   y = p.y; } else {..same..}` then `(CVec2(x, y) - corner) * t`. A CVec2 p assigned in each arm stores p to
   its slot and reloads it after the join (41).
4. **A sum built in the x register = reassign x.** FeWrapLine 0x1C1060 B39 (40 -> 15): the game's flag/limit
   return computes `x - advance + offset + uvSize` into x's own XMM2; `x = (x - g->advance) + g->offset.x +
   g->uvSize.x; *next = text - 1; return x * texSize;` instead of one return expression (XMM0).
5. **Mask test kept in AX = no casts.** DrawPart 0x31AB0 (42 -> 32): `((unsigned char)mask & (unsigned
   char)arg) & 0xFC` re-reads the byte from memory; `(part->mask & (unsigned)arg) & 0xFC` reuses AX from the
   earlier `mask & 2` test (game `mov cl,al`). The game still ANDs in CL (byte) where ours ANDs ECX; byte casts on
   either operand re-read the byte (77-78).

Tried and not kept: 0x14F130 (and its family 0x14EEA0/0x14F3E0/0x150480/0x14F690: params.m_sound reloaded after
Jitter): passing a non-constant `this` to the callers in the driver changed nothing; 0x16FB50: frac after the dot
store, frac inlined, a `float *pd` store, a `static __forceinline` Dot helper (68, under inline_depth(0) it
inlines with fewer instructions); 0x86F70: reading g_feTexDict.m_textureId up front in FeFaderBegin (as Open
0xB9620 does) puts the load early but in ECX (game EDI), 48 -> 53.

Tool note: tryfn --variants could not replace a function whose `// FUNCTION:` line sits above a static helper
(0xE1AF0: every variant "no score"); move the helper above the annotation.

## esc108: block-level matching, third batch

Result: +2 MATCH (0x9F7D0, 0xABB90), 0x9C910 40 -> 16; 5 others unchanged (report build/reports/esc108.txt).

1. **Identical tails of an if / else-if chain merge at the FIRST copy; with early `return`s they merge at the
   last.** The lobby button handlers 0x9F7D0 (CB3OnlineLobbyPage) and 0xABB90 (COnlineScreen3AC0F0) have two arms
   ending in the same `g_sfx.Play(channelB, 0x880224A458A40000, 0.3, 1, false, 0)` + epilogue. The game puts the
   shared tail right after the first arm (m_10/CE080), and the second arm (m_1C/CE140) does `call; jmp` back to it.
   Written as `if (..) { ..; return; } if (..) { ..; return; }` (and with a `goto` into the first arm's tail) ours
   kept the tail after the second arm (2 MOVED blocks, score 41). One `if / else if / ... / else` chain with no
   `return` in the arms (the pad loop's own `return` may stay) gives the game's layout: both MATCH. This refines
   esc106's rule ("identical tails merge at the last copy when none has its own return"): that holds for sibling
   if/else blocks that fall to the function end; in an else-if chain where every arm falls to one join, the merge
   lands at the first copy. `if (m_10 || m_1C) { if (m_10) A(); else B(); Play(); }` is far worse (187).
2. **A bool callback whose exits share one `mov al,1; ret` = early `return true`s, not nested ifs.** 0x9C910
   OnlineListGameCb: the game's three exits (before any push, after `push ebx/ebp`, after all pushes) fall through
   `pop esi / pop ebp / pop ebx / mov al,1 / ret` in turn. Nested `if (..) { if (..) { .. } } return true;`
   tail-duplicated `mov al,1; ret` into each exit (40); `if (!..) return true;` guards: 16, the epilogue blocks all
   identical.
3. Not a fix, but evidence: a by-value 8-byte parameter (CgsID or a two-int struct) for 0x9C910's (i, j) gives the
   game's `mov eax,[arg]; mov [esi+edx*8],eax; mov eax,[arg+4]; ...` copy addressing, but the scheduler then hoists
   j instead of `players` (41 vs 16), so the pair stays two ints.

Tried and not kept: 0xE53E0/0xE4340 (FeRowSetLabel's string in EBX in the game, on the stack here): moving the
driver's direct FeRowSetLabel call out of the ALIGN_PROVIDER helper into a plain one, and dropping `__fastcall`
from the declaration (plain cdecl), both left the `push ebx; mov ebx,[ebp+8]` re-home (27-29); the frame is also
8 bytes larger (0x18 vs 0x10). 0xBFCB0: per-arm `dist` (50, branch inverted), a forceinline
SetView(turn, 1, 1, 9.0f) helper (42, constants fold, no right-to-left hoist). 0x117240 PackQuat: the game
computes `polar * 2/pi * 511` as two mulss and `t * 2k` as `fld az; fmul 2/pi; fimul [2k]`; t before k (46),
no t local (54), `(float)(k * 2)` (46).

Tool note: `tryfn --variants --apply-best` drops the comment lines between the `// FUNCTION:` line and the
definition (it replaces the whole annotated block); re-add the description after applying.

## esc109: block-level matching, fourth batch

Yield: 0x21D60, 0x7EC80, 0x938C0 MATCH; 0x59850 59 -> 19; 0x164DB0 (Reach, the callee of 0x164C80) 84 -> 52.

**Tail calls and pointer capture (0x21D60 C_vt_003AADFC::OnMessage).** The game's two
`g_saveFlow.m_current->OnMessage(NOTIFY, ctx, 4|0, 0)` arms are tail calls that overwrite the caller's own four
incoming argument slots (`mov [esp+0x10],0; mov [esp+0xc],4; mov [esp+8],eax; mov [esp+4],5; jmp [edx]`).
The same function passes `&msg` (an incoming slot) to CSaveDevice::Poll. Ours did `push..; call [edx]; ret 0x10`.
A tail call that reuses the slots is legal only if no pointer into the frame can still be live, so LTCG has to
see that Poll does not capture its `outSize` pointer. Experiments (harness/profile/profiles.drv.cpp):
- passing 0 instead of `&msg` gives the tail calls at once (score 35, register differences only);
- the Poll stand-in had `CONV_STACK(outSize)` (`const void *p = &outSize`), which counts as capture: no tail call;
- `CONV_STACK_ASM(outSize)` (dead inline asm naming it) also blocks the tail call;
- dropping the pin gives the tail calls, but outSize moves to EDX (R3);
- keeping it on the stack by USE matches: one store `*outSize = r;` after the stand-in's last call (R2 "used
  once after a call"). The real Poll stores through it on one path after calls. All 9 functions of the TU MATCH.
Rule: a stand-in pointer parameter that a caller fills with `&local`/`&param` must not be pinned with
CONV_STACK/asm when the original caller tail-calls (or otherwise treats the frame as non-escaping); shape its
convention by use instead. Other stand-ins pin pointer params with CONV_STACK in about 2000 places; only
callers that tail-call after passing a frame address are affected. A batch could look for them: game `jmp [reg]`
or `jmp <fn>` after a `lea r,[esp+N]` argument in the same function, ours `call; ret`.

**esc108's chain rule, two more matches.** 0x7EC80 C_vt_003AC09C::Slot0 (52 -> 0) and its look-alike 0x938C0
COnlineScreen3ABF94::PollPageInput (lookalike 0.707, 59 -> 0): the shared `g_sfx.Play(...)` tail sits after the
first arm and the later arms jump back to it. Write the button dispatch as one if / else if chain, each arm
with its own Play call and no `return` (the pad loops keep theirs inside the final else). In 0x938C0 this
replaces a `goto playBack` into the first arm. Chaining only the arms that share the tail matches too.

**Store order through a second pointer, again (0x59850 CB3HUDSpeedo::Init, 59 -> 19).** esc107's rule fixed B12:
`float *uv = &bar->u; uv[0] = ..; uv[1] = ..;` keeps the u/v stores before the pos/size stores. In B13 the
`m_numberPos` y-then-x stores need x and y computed into locals first and y stored through `float *npy`. The
XMM numbers are still left: the game has y=XMM0, x=XMM1, ours the reverse, and the declaration order changes nothing.

**Not solved.**
- 0x164C80: the callee Reach 0x164DB0 has this=ESI with pa/pb on the stack in the game. Ours gives the register
  to pa and pushes `this`, with any pin. Without CONV_STACK(pa), and with `m_dir` read in the d3 line instead of
  the loop's dir copy, Reach goes 84 -> 52 but the swap stays.
- 0x76110: the game re-aligns (`and esp,-16; sub esp,8`) and ours pads (`push ecx`). The FeFaderBegin helper with
  CONV_ALIGN16_OBJ removes the frame entirely (61).
- 0x3A840: _MM_TRANSPOSE4_PS + `((r2 + r3) + r1) + r0` 54 -> 51; the row-0 hoist into XMM7 stays.
- 0x1BB6B0: a test-before-pointer form (`if (*(int *)(g + i*0x64 + 0x1c0)) { char *player = ..`) reorders the
  blocks (136) or worsens the registers (76).
- 0xC5670: moving `m_active = false` or re-reading m_layer did not change the prologue order (48-52).

## esc110: block-level matching, fifth batch

Yield: 0x1A3EA0 CB3TrafficSystem::Init MATCH (27 -> 12 -> 0); 0x6D100 25 -> 22. Six others unchanged (0x97B40,
0xED140, 0xF8480, 0x1B6310, 0x87900, 0x141D0); build/reports/esc110.txt has the attempts.

**A fresh zero register for one group of stores = that group was a narrower-typed loop the compiler widened.**
0x1A3EA0 clears `unsigned char m_removedRing[0x20]`. The game emits `xor edx,edx` and then 8 dword stores of EDX,
while the stores around it (the pointers m_removedHead/Tail, the byte fields) keep using the ECX zero set up at
the top. A dword loop (`unsigned *ring; ring[i] = 0` for 8 trips) or explicit dword stores share ECX (27), and
memset(ring, 0, 0x20) comes out worse (51). A byte loop `for (i = 0; i < 0x20; i++) m_removedRing[i] = 0;`
gives the game's fresh EDX zero and dword stores (27 -> 12).

**Constant stores the game emits before the prologue's zero setup = stores through their own pointer.**
0x1A3EA0 starts `push esi; mov [eax+0x3634C],imm; mov [eax+0x36348],imm; xor ecx,ecx; push edi`. With plain member
stores (`m_seedB = ..; m_seedA = ..;`) ours sinks the two immediate stores below `xor ecx,ecx; push edi` (score
12). An __int64 store, swapped order and unsigned casts all stay at 12. `int *seed = &m_seedA; seed[1] = ..;
seed[0] = ..;` (the generator state written through one pointer, as an inline Seed would) puts them first: MATCH.
This is the esc107 two-pointer rule seen from the other side: stores through a second pointer variable keep
their place against the surrounding `this` stores, and here that includes the zero register's setup.

**Two 64-bit copies in a row use only EAX/ECX.** The game's 0x6D100 state-1 arm loads 9C and B0, stores lo, loads
B4, stores hi, loads B8, then stores the event pair: two CgsID copies back to back. Building the track in a
`CgsID track` local from its two halves (they are not adjacent in the request) and assigning it whole goes 25 ->
22. With `m_mode = 2` moved up to where the game stores it (just after g_fe_463B00), the mode store lands right
but the copies spread to EDX again (26; 35 together with the local, which also moves the msg-0 arm's registers).

**Not solved.**
- 0xF8480 MeasureFontText: the game realigns (`and esp,-8; sub esp,0xc`) although its only caller 0xF8590
  `and esp,-16`s and calls it at an aligned esp. Ours treats the entry as aligned (`sub esp,8`). alignscan says
  "entry not aligned". Calling 0xF8590 from an ALIGN_PROVIDER helper in the driver (so it enters aligned, as from
  0xC8F10 in the game) changes nothing (26). It is not address-taken (no dword 0x000F8480 in the XBE). So a
  realign16 caller does not make an 8-class callee aligned in the game, and does in ours. Open.
- 0x1B6310 RecvFrom: the game keeps a zero in EBX (`xor ebx,ebx` at entry, push ebx for every 0/NULL argument,
  `cmp edi,ebx`, final `mov eax,ebx`) and gives the n path its own tail-duplicated epilogue (`mov eax,edi`). Every
  form that returns n directly (return 0 / return n / return result, early `!= 1` return, a `zero` variable for
  every 0 use, if/else on n >= 0) loses the zero register and drops to immediates (83-93). Only `result = n`
  falling into one `return result` keeps EBX (26), and it merges the epilogues.
- 0x87900 (and every FeFaderBegin-like block: 0x76110, 0x8B210, 0x828F0, 0x871D0, 0x72600, 0x769F0, 0x88890,
  0x89DC0, 0x54700): the block is CB3BackgroundComponent::Open(8) (case 8 = `if (m_64) { Start(0); Update(); }`)
  expanded inline. The game loads m_layer after the `m_active = true` (CL=1) store, with both layer+1/+2 leas up
  front. Six store/load orders, a pointer or reference, Open's own statement order and the dead texId read all
  give the same 28, so the source order is not what decides it.
- 0xED140: `not cl; movzx edi,cl; shr edi,4; and edi,1` (the game keeps the byte zero-extension). A bitfield view
  of the inverted byte, an int start local and `/16%2` give 25-45. The fold to `shr ecx,4` stays.
- 0x97B40, 0x141D0: register choice only. Moving or splitting the help-text store, or using operator+= (which
  returns by value) for the line endpoints, leaves the score where it was.

## esc111: the inlined fader block (CB3BackgroundComponent::Open(8)) is register allocation, and source-invariant

No match (0x87900 28, best attempt 25; 0x8B210 19). Report build/reports/esc111.txt. What is known now:

**The difference is one allocation decision, the same in every copy.** The game puts `layer + 1` in EAX through its
own `lea`, and `layer + 2` in the layer register (`add ecx,2` when nothing else needs the register, otherwise
`lea esi,[ecx+2]`). `layer` itself never gets EAX in an inlined copy: it gets ECX in 0x8B210, 0x88890, 0x76110 and
0x649E0, ESI in 0x72600, and ECX in 0x87900 even though CL still holds the `m_active = 1` constant there. Ours gives
`layer` EAX, `lea edx/ecx,[eax+2]` and then `inc eax` for +1 (+1 is layer's last use). Everything else in the block
follows from that choice through anti-dependences: in 0x87900 the game cannot load m_layer before the CL store,
nor g_feTexDict.m_layers before the flag's CL store. Those are register reuses, not aliasing (the m_layers load
still comes before the other fader stores). So esc110's reading ("the game loads m_layer after m_active")
describes a symptom. 0x8B210 shows the same preference after the block: the game reloads `screen` into EDX, ours
into EAX.

**The source does not change it (34 builds, harness tryfn variants, build/agent_esc111/).** In 0x8B210 every one of
these gives 19 with the same block: index forms `m_layers[layer + 2]`, `(m_layers + layer + 2)`, a byte offset
`((layer + 2) << 4)`, unsigned indices, `lo`/`hi` locals declared at the top in either order, `int lo = layer + 1;
layer += 2;` (an in-place web for +2), `layer += 1` for +1, a pointer local per layer entry, an m_layers local
reloaded per store, Start/Update unconditional or behind `goto`, the condition read straight from
`g_widgetMgr.m_w0000`, a forceinline helper taking (hi, lo) or (lo, hi), and a forceinline copy of Open with a
`switch (mode)` (cases 2/7/8/default/11, an extra dead `sub = layer + 1` CSE, the texId read) called with 8. In 0x87900
the same forms give 28 (`layer + 1` as the base with `[l + 1]` folds the two shl into one `[eax+ecx+0x10]`: 30).
Only a `short layer` local moves the score (0x87900 25, 0x8B210 23), by changing the load (`mov eax,dword; movsx
eax,ax`), not the allocation. It is not applied.
**Nor does the harness context we could reach.** Start/Update stand-ins with the real memory effects (read
m_layer and g_feTexDict.m_textureId, write +0x24/+0x38 instead of m_style/m_fade) or in flow_003's shape (no CVec4,
sink `this`), or no SetText/Refresh call before the block, all leave 0x8B210 at the same allocation. The only copy
where ours gets the game's allocation is FlowBOnMessage 0x649E0 (flow_003, MATCH), with the same source text. The
cause is therefore outside the block's own source and outside the Start/Update/Refresh stand-ins. Dropping ABF04's
`// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` (flow_003's driver has no inliner options) changes nothing either.
Still untested: SS_ALIGNED_CALLEE (defined in ABF04's driver, not in flow_003's; undefining it needs
SS_ALIGNED_FRAME replaced in 8 stand-ins) and the function-wide live ranges (0x649E0 keeps ESI/EDI/EBX/XMM6 busy
across the block).
Next step: put 0x8B210's body, renamed, into a copy of flow_003's TU under build/, and swap driver properties one
at a time until the allocation flips.
(Superseded by esc112: 0x649E0 has no fader block, and the cause is the block's source form.)

## esc112: the fader block is a source form after all (separate `m_layer + 1` / `m_layer + 2` reads, +1 first)

Report build/reports/esc112.txt; scratch build/agent_esc112/ (mk.py variant runner, gen*.py, scanlayer.py).

**esc111's reference was a false positive.** FlowBOnMessage 0x649E0 contains no fader block. esc111's source scan
matched the static forceinline FlowBFaderSetup, whose text follows 0x649E0's `// FUNCTION:` line. Every fader copy
our tree compiles has the INC shape, including flow_003's 0x64BD0, 0x655A0 and 0x65BF0. A scan of the game's .text
(build/agent_esc112/scanlayer.py: every block storing through `[0x557A4C]` near a `+1`) finds about 45 copies,
all in the game shape. So there was no context to bisect. The body reduced to just `layer = m_layer;
m_layers[layer+2].mode = 16; m_layers[layer+1].mode = 8;` also keeps the INC shape, which rules out the context.

**The cause.** The game reads the member once per index, at the top of the block, +1 first:

    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = ...; fader.m_active = true; ...           // the fader stores, through the reference as before
    g_feTexDict.m_layers[hi].mode = 16;
    g_feTexDict.m_layers[lo].mode = 8;

Both reads CSE to one `movsx`. Because each local's value contains a memory read, it can't be forward-substituted
past the stores (the m_layers store might alias m_layer), so `lo` stays computed at the top. The +1 is then a
long-lived value with its own register (EAX, `lea`), and the +2 is the last use of the loaded value (`add ecx,2`
in place). Measured on 0x8B210 in its real harness (Func_8B210 variants, mk.py):
- `int layer = fader.m_layer;` then `[layer + 2]`, `[layer + 1]` (the old form): 19.
- lo then hi through the global or a `CB3BackgroundComponent *` pointer: 0 (MATCH).
- lo then hi through `fader.m_layer` (the `CB3BackgroundComponent &` local): 7. The allocation is right but `add ecx,2`
  is scheduled two instructions later.
- hi before lo through the global: 19, the old shape. lo alone (+2 written inline at its store), or `layer` plus a
  separate lo: 7. hi alone with `[hi - 1]`: 35, folded into a displacement. `short` lo/hi: 32.

**Placement.** Put lo/hi where the game's `movsx` is. 0x87900 stores `m_active` (the shared CL=1) first: lo/hi
after that store gives MATCH, before it 79. 0x88890's game store order is m_active, m_0B, m_style, m_64, the fades,
m_68 (CB3BackgroundComponent::Open's own order); with that order and lo/hi at the top: MATCH (34 -> 8 with lo/hi alone).
Read the store order off the game's block before writing it.

Results: 0x8B210 19 -> MATCH, 0x87900 28 -> MATCH, 0x88890 34 -> MATCH. C_vt_003ABF04.cpp 15 -> 16 of 21 and
screens_026.cpp 17 -> 19 of 24 (progress.py, no other function changed). Still to apply, same rule: 0x76110,
0x72600, 0x89DC0, 0x828F0, 0x871D0, 0x769F0, 0x54700, flow_003's 0x64BD0/0x655A0/0x65BF0 (FlowBFaderSetup and the
inline copy at line ~652), 0x67EB0 (flow_007 StartStep, `FieldAt` form), and the other fader copies in
build/agent_esc112/scan.txt.

## esc113: the fader rule applied across the copies; the layer-kept-live variant

Report build/reports/esc113.txt. The esc112 form (lo/hi through g_widgetMgr.m_w0000 at the block top) improved
every copy where the rest of the function is close: 0x89DC0 43 -> 31, 0x76110 52 -> 36, 0x787C0 405 -> 167,
0x82FC0 238 -> 186, 0x83500 154 -> 132, 0x778D0 173 -> 122, flow_003 0x655A0 307 -> 294, 0x65BF0 319 -> 270,
flow_007 0x67EB0 257 -> 228. The fader block itself then matches in 0x89DC0, 0x76110, 0x83500 and 0x787C0's
second copy. Two new MATCHes (below).

**When the function uses the layer after the block** (an `Alloc(textureId, layer)` follows; the game keeps
`movsx eax,[m_layer]` live and forms `lea esi,[eax+2]` early and `lea ecx,[eax+1]` late), write three reads
through the global, in this order: `int layer = G.m_layer; int lo = G.m_layer + 1; int hi = G.m_layer + 2;`
(G = g_widgetMgr.m_w0000). Also read `g_feTexDict.m_textureId` into a local BEFORE the block when the game loads
it ahead of the fader stores (it does in every Alloc copy seen: the m_layers stores might alias it). Evidence:
- 0x86F70 (C_vt_003AC06C Show, helper FeFaderBegin used twice): 48 -> MATCH. Reads through the inline helper's
  `w->m_layer` parameter instead of the global: 54-82; layer then `layer + 1`: 20; the triple through the
  global: 0. The same triple serves the call whose layer is dead.
- 0x77BC0 (C_vt_003AC014): 36 -> 23 (triple) -> 6 (m_textureId read before the triple) -> MATCH (m_handle stored
  before `CVec2 pos` is built).
Where it doesn't help: 0x72600 (lo/hi through the global flips Show's convention from this=EBX to this=EAX, 27 ->
109; blocked first by the SetupFull stand-in), 0x717B0 (459 -> 463), the out-of-line Open 0xB9620 itself
(879 -> 892 with the triple through `this`; its +2 goes to a stack slot), 0x64BD0 (unchanged: the game inlines
FlowStartMovie three times and ours doesn't, 596 vs 378 instructions).

## esc114: block-level matching, sixth batch

Report build/reports/esc114.txt. +2 MATCH (0x1A8220, 0xA4900); 0x29140 38 -> 24, 0x197040 37 -> 31; 0xC9240,
0xCFA90, 0x85700, 0x71F30 unchanged.

1. **A scaled vector copy: copy first, then scale in place.** 0x1A8220 CB3TrafficVehicle::InitaliseTrailerPosition:
   the game loads the parent's row 2 into XMM1, `movaps xmm2,xmm1` and multiplies XMM2. `CVec4 prod = at * k;`
   put `at` in XMM2 and the product in XMM1 (31). `CVec4 prod = at; prod = prod * k;`: MATCH. Making the product
   from `p->m_matrix.row[2]`, a float `k` local first, no prod local or operand swaps all stay at 31.
2. **A flag stored and then tested through a second byte register = the test reads the field back.** 0x29140
   C_vt_003AA240::ResetForRace: game `mov dl,[g_fe_463C65]; mov al,dl; test al,al; mov [bar+m_full],dl`. `bool
   full = g; bar.m_full = full; if (full)` gives `mov al,[g]; test al,al; mov [..],al` (38). `bar.m_full = g; if
   (bar.m_full)`: the load is forwarded from the store into a copy, which gives the game's DL/AL pair and also
   moves the following vcall's vtable register from EDX to EAX (24). `if (full != false)` stays at 38.
3. **Virtual in the game = address-taken stand-in.** 0xA4900 COnlineScreen3AC08C::Activate: the game sets `mov
   ecx,&m_lobby` before CLobbyClient::ListBuddies (vtable slot 37). The stand-in, defined but not address-taken,
   got a custom convention that dropped `this` (R1: virtuals keep the declared convention).
   `PIN_METHOD(CLobbyClient, ListBuddies, ListBuddiesFn)` with `typedef void (CLobbyClient::*ListBuddiesFn)
   (CLobbyClient::BuddyListCb, void *)` restores it (36 -> 27; the earlier "type not visible" failure was the
   nested typedef inside the macro's declarator). Then the help text read into a local and stored in the game's
   order (pos, text, count), and the list pointer declared after the m_state/m_count stores: MATCH.
4. **Two walkers vs one induction.** 0x197040 CalculateScoreForTakedowns: the game forms the racer address from
   the time walker (`ecx = &racers - 0x4D8 - p`, victim `[ecx+eax]`). Separate `fp++`/`rp++` walkers: 37.
   `float *times = &RawAt<float>(p, 0x4D8);` and `times[i]`, `g_raceState.racers[i]`: 31 (the difference is
   taken against `times` instead of p). Raw `p + 0x4D8 + i*4` forms index everything off EBX (70-77).

Not solved:
- 0xC9240 (and the AddChild cluster 0xC4170, 0xC9F50, 0x53AA0, 0xD0150): the inlined AddChild/FeResetRect
  constant stores. The game emits parent, pos zeros, then ones in source order; ours hoists the ones and sinks the
  XMM1 zeros. Writing pos through its own `CVec2 *` changes nothing (31).
- 0xCFA90: the WStrNCat/WStrNCpy calls. The game computes the ECX src argument, then loads and pushes the size;
  ours loads the size first. 10 forms all give exactly 32 (forceinline wrappers reading the size inside, `text +
  n`, char* offset, locals first, a size local).
- 0x85700 (and 0x85AC0, 0x85DB0): the Func_85880 call. The callee 0x85880 (96) takes `a` in EAX and `this` on
  the stack (EBP home) in ours; the game takes this=EAX and `a` on the stack (word-width first use, R2). The
  header-pointer count store, columns before count and an int copy of `a` change nothing. Fixing 0x85880's entry
  would help all three callers.
- 0x29140's Add tail: the game keeps `amount` in XMM0 at the join after the GetBoostEarnScale arm; ours reloads
  it from its slot. 9 tail forms give 24-40.

## esc115: the AddChild/FeResetRect store order is set by what FOLLOWS the block (alias edges of the next loads)

Report build/reports/esc115.txt; scratch build/agent_esc115/ (run.py: harness on a scratch copy of a TU;
scanxbe.py: every inlined AddChild in the game's .text, build/agent_esc115/scan.txt).

**The game always emits the 16 node stores in source order** (parent, pos zeros, size/colour ones): all 26
inlined AddChild copies found by scanxbe.py, and the out-of-line 0x1C1530. Ours hoists the ones above the zeros
(and in 0xC9240 sinks the parent store too). The helper's own statement order, `inline` vs `__forceinline`, and the
real `CGt2dFrame::AddChild()` member inlined instead of the static helper all change nothing (0xC4170 stays 24).

**The cause is the code after the block, in the same basic block.** Cut 0xC4170 right after `FeResetRect(m_root)`
(a branch follows) and ours stores in source order; keep `FeSetPos(m_root, g_fe_570510, 120.0f)` in the block and
the ones go first. The ones live in XMM0 and the next instruction reloads XMM0 (`movss xmm0,[g]`): the store
order is a scheduler priority from the following loads. If the next global loads are not alias-dependent on the
node stores, they can move up, the ones (which free XMM0) gain priority and are scheduled first. If every load
after the block depends on all the stores, the stores tie and keep source order. Evidence, 0xC9240 (31):
- the three globals of the following FeSetPos/FeSetSize (g_fe_570710, g_fe_5707f4, g_fe_570774, plain `float`s
  defined in C_vt_003AB490.cpp, never address-taken) put into a `void *volatile[]` escape array: the whole 16-store
  block matches (20). Escaping only g_fe_570710: 28; two of the three: 34-36.
- the same three as elements of a global array (`float t[3]`, read as `t[0]`, `t[1]`, `t[2]`): 20, identical
  to the escape. An array element is aliasable by a pointer store; a scalar global whose address is never taken
  is not. Giving the scalars dynamic initialisers (as the game's 0x2A78C0/0x2A78E0/0x2A7900 do) or an exported
  writer: 31, no change (being written is not what matters).
- then the tail: `CVec2 pos(t[0], 0.0f); float sx = t[1]; m_18->pos = pos; FeSetSize(m_18, sx, t[2]);`: 18 (each
  global load one slot earlier than the game's, after the m_18 reload in the game). All 6 MATCHes of the TU
  kept with every use of g_fe_570710 moved into the array.
The game's loads of these floats are plain `[abs]` operands (no immediate address anywhere), so in the game they
are aliasable without being address-taken: most likely members of a table or struct of front-end layout floats
(0x570700-0x570800 here, each with its own dynamic initialiser), not separate scalars.

0xC4170 (24) is the counter-case: its g_fe_570510 is already escaped (harness C_vt_003AB4B0.prompt.cpp) and the
load does wait for all the stores (un-escaping it hoists it above the zeros), yet the ones still go first. A
second priority source remains there (the rdata 120.0f load reusing XMM0, or the m_root reloads); not solved.

Rule: when an inlined block of independent constant stores comes out in a different order from the game's
source order, look at the loads that FOLLOW it in the same basic block: globals the game treats as aliasable
(table/struct members) but ours defines as private scalars let our scheduler reorder the stores. Fix the
globals' declaration (array/struct member), not the block. Not applied in src/ yet: it needs the real layout of
the 0x5707xx float table.

## esc116: block-level matching, seventh batch

Report build/reports/esc116.txt. +1 MATCH (0x1706A0); 0x97520 94 -> 15, 0xFDE90 39 -> 24, 0x12F8E0 39 -> 37;
0x16A360, 0x1C2110, 0x87F40, 0x14F3E0 unchanged.

1. **esc110's byte-loop rule, a second case, on a float array.** CB3AICar::Slot0 0x1706A0 clears
   `float m_19e0[8]` with eight dword stores of a fresh `xor ecx,ecx` while every other zero store uses BL/EBX. A
   float 0.0f loop gives movss stores (38); int/pointer/__int64 loops, eight statements, memset and struct copies
   were all tried before. `for (i = 0; i < 0x20; i++) ((unsigned char *)m_19e0)[i] = 0;` (or a 0x10 short loop):
   MATCH. So the fresh zero register marks a widened narrow loop whatever the field's declared type.
2. **`a | b` of two globals: ours loads the SECOND operand first.** Same function: `(g_raceState.f0c |
   g_raceState.f10) == 0` matched in instructions but tryfn's DATA? check showed `mov eax,[f10]; or eax,[f0c]`
   where the game has `mov eax,[0x73A190 = f0c]; or eax,[f10]`. Writing `(f10 | f0c)` fixes it. Masked-address
   diffs can't see this; read the DATA? lines on every MATCH.
3. **A 4-byte field the game copies with movss is a float.** COnlineScreen3ABF84::Refresh 0x97520: the template
   copy of CFeTextRecord (`g_fe_56D850` -> `g_fe_56D250`) moves m_40 by `movss xmm0,[0x56D890]`, the other dwords by
   integer registers. CFeTextRecord declares `int m_40`. `*(float *)&rec.m_40 = *(const float *)&tmpl.m_40;`
   plus the game's store order (m_00, m_10, m_40, m_14, m_18, m_1c, m_38, m_3c, m_44, m_4c, m_text, m_30, m_34,
   m_20) gives 94 -> 23 -> 15. BoardShow 0x8BD20 also moves m_40 by movss (`movss xmm1,[0x56D890]; movss
   [eax+0x40],xmm1`): the field is a float (merge item; 0x88CC0 MATCHes with the int copy, so the header type change
   has to be checked against it).
4. **An unrolled copy loop keeps ascending load/store pairs only through its own pointer.** HandlePeerList
   0xFDE90: the game copies the eight peer ids `load k+1, store k` in ascending order; `p->m_peers.ids[k] = ids[k]`
   let ours reorder the stores (same base, esc107 rule 1). `SPeerList *dst = &p->m_peers; int *d = dst->ids;
   d[k] = ids[k];`: the block matches (39 -> 24).

Not solved (attempts in the report): 0x16A360's false-epilogue placement is invariant over 14 source forms
(early returns, chains, do/while break, nested ifs, `||` returns); 0x87F40's load order and 0x1C2110's
g_2dTexture compare are scheduler ties that no statement order changes; 0x12F8E0 (the two sign unions pack into
two slots and the second folds into ucomiss; 9 forms); 0x14F3E0's params.m_sound reload after Jitter is not the
Play stand-in's const escape (a non-const `CSoundParams *volatile` escape changed nothing).

## esc117: a callee's register-argument order can push a caller's `this` onto the stack

C_vt_003AC0E0::Func_85880 0x85880 (game: this=EAX copied to EDI, a on the stack, ret 4) came out with `this` on
the stack (loaded into EBP) and a in EAX; its three callers 0x85700, 0x85AC0, 0x85DB0 differed at the call.
Its last statement is `SetItemEnabled(m_multi, 0)` (0xF0D30: this=ESI, on=AL, item=EDI).
1. **Cause: the order in which LTCG's IL writes a callee's register arguments.** With `SetItemEnabled(bool on,
   int item)` the reverse-declaration set-up (esc101) writes item's EDI (`xor edi,edi`) BEFORE it reads `on`
   (`this->m_multi`), so `this` is live across a write of EDI and cannot be homed there. It got EBP, and a
   parameter homed in EBP arrives on the stack (no register can carry it). The emitted code hides this: after
   allocation the scheduler still prints `mov al,[ebp+0xb8]; xor edi,edi`, i.e. the game's order. Bisect in
   build/agent_esc117/v3.txt: the body without SetItemEnabled had this=EDI direct; without the zero stores
   (EBX free) this=EBX direct; with both, this on the stack. A `bool multi = m_multi;` local first changed
   nothing (copy-propagated).
2. **Fix: `SetItemEnabled(int item, bool on)`** (header, definition 0xF0D30, 20 call sites, 6 stand-ins).
   `on` is read first, then EDI is written, and `this` gets EDI (arriving in a scratch register and copied,
   because EDI is written later: R3). 0x85880 96 -> 35. The game's own call sites agree with the new order
   at 4 of the 5 three-register sites (`eax<edi<esi`: 0xB2DC3, 0x9C20A, 0x8FD55, 0x85AB2; 0x8D2F1 is
   `edi<eax<esi`); the two-register sites are mixed, which is why esc101 had left it alone.
   No harness MATCH lost in the 7 TUs; 0x9BF20 220 -> 214, 0x995F0 294 -> 288.
3. **`a` is an int in the game.** Callers do `movzx ecx,word [..]; push ecx`, the body `mov ax,word ptr
   [esp+0x14]`. As `unsigned short a` it took EAX (and `this` ECX); CONV_STACK(a) put it on the stack but the
   callers then built it with `xor edx,edx; mov dx,[..]`. `void Func_85880(int a)` with no CONV_STACK: a stays
   on the stack by itself (its first use is a word store, R2), `this` takes EAX. 0x85880 35 -> 15; 0x85AC0
   (72 -> 0) and 0x85DB0 (10 -> 0) MATCH, 0x85700 36 -> 30.
Recipe: a `this` (or any long-lived param) on the stack in ours while the game has it in a register that the
function later writes as a callee's register argument: look at the call that writes that register and its
other register arguments. If one of them is read from the param (a member load) and is declared BEFORE the
register being written, swap the callee's declaration so the param-reading argument is set up first.
Left: 0x85880's call set-up of Func_EF170 (two stores before `push ecx` in the game, after in ours) and
0x85700's shrink-wrapped pushes; both scheduling.

## esc118: argorder.py's top callees revisited after esc117

Each candidate from `python tools/argorder.py --top 80` (2026-10-17) re-judged by esc117's test: at the game's
sites where an argument is a memory load or computed (not a register copy or a constant), which register is
set up last, and does a declaration swap explain it? (build/reports/esc118.txt)
- **NextList0..6 0x62830-0x62A10 (req=ESI, plain=AL, cur=EDI): converted to (req, cur, plain).** All 11 game
  call sites, over all seven functions, are the same three instructions `mov al,[0x4A1D44]; mov edi,[ebx+0x28];
  mov esi,0x463C78`: plain first, cur next, req last = declared (req, cur, plain) by the reverse-order rule.
  esc101 had rejected it as scheduling because OUR NextList2 sites agreed and NextList3/4/6 did not; the game's
  own sites are unanimous, and that is what counts. flow_003 0x655A0 294 -> 287, 0x65BF0 270 -> 261, 0x64BD0
  1371 -> 1364; the seven callees keep MATCH (loadscreen 39/44 kept). Lesson: judge by the game's sites over
  the whole family of same-bodied callees, not by which of OUR sites happen to agree.
- **CMatrix::GetQuat 0x11B10 (mixed, 20/24 matrix-EAX first): not the declaration; the caller writes the pose
  through the quat pointer.** At every REG-DIFF site the game computes `lea esi,[out+0x20]` (or `add esi,0x20`)
  into a callee-saved register and copies it to ECX last (`mov ecx,esi`), then stores pos through that
  register (+0x10). Ours computes `lea ecx,[out+0x20]` directly and re-derives out->pos after the call. The
  quat pointer is live across the call, i.e. the game wrote `CQuatPos::FromMatrix` (core/matrix.h, inlined)
  with `this = &out->quat`. Added `CQuatPos &CCamOut::Pose()` (camera/C_vt_003A93D0.h) and wrote
  `out->Pose().FromMatrix(m)`: 0x15DA10 38 -> 23, 0x159A80 126 -> 123, 0x160080 327 -> 319, 0x15F5E0
  1141 -> 1126, 0x15F0A0 155 -> 154, 0x15E550 641 -> 640, 0x15F270 255 (=). FillPose 0x15DB50 (MATCH) and
  0x15DCB0 (MATCH, `CQuatPos *pose = (CQuatPos *)&out->quat`) already had this shape. Not everywhere: the game's
  0x15B270 (MATCH) does `lea ecx,[esi+0x20]` directly, and 0x15C130 was neutral (reverted). So a "mixed" order
  where the late register is a COPY of a callee-saved register means: that value is used after the call.
- Rejected (scheduling or not a declaration question): CHudSprite::SetPromptText 0x5AA60 (the two memory-load
  sites disagree: 0xE44B4 ECX last, 0xB9095 EAX last; ~90 files would change); SetPromptTexts 0xCBE40 (109/138
  agree with ours; the 4 REG-DIFF sites all have the constant `push 2` scheduled after `mov ecx,0x550DA0; xor
  al,al`); SetText 0xC9240 (94/109 agree); CMatrix::Rotation 0x11900 and SetFontText 0x1C1B20 (int-vs-XMM
  order, esc102); FeFitText 0xEC920 (5/5 game sites row-EAX first: (table, row, ...) trialled again: 0xEAC60
  1237 = and 0xEC920 18 =, reverted as in esc101: the caller keeps k and `this` in different registers, so the
  order alone moves nothing); RoadRangeClear 0x173C40 (esc101); InitSpriteView 0x1C6660 and FindListener
  0x1CA270 (game ECX before EDX at an explicit `__fastcall` callee: needs a non-fastcall declaration whose
  first-declared parameter still gets EDX, which R3 does not give a free function; untried).

## esc119: a CMatrix returned by value is assigned to a declared local (`CMatrix rot; rot = f(...);`)

Report build/reports/esc119.txt; scratch build/agent_esc119/ (sites.py: every call site of a callee with the
caller's status and the next instructions). The blockscan cluster "movaps x7 / add esp,4 / lea push lea push lea
movaps / call 0x116E0" (13 functions) and its "movaps x5 add movaps x2" twin are one source form.

**The game copies every by-value CMatrix result out of the return slot before using it.** All 70 call sites of
CMatrix::Rotation 0x11900 (sites.py 0x11900) start with `movaps xmm0,[eax]`: the four rows are read through the
returned pointer (EAX) and stored to a separate local, and that local is passed to operator* (0x116E0). The same
holds at 13 of 17 CQuatPos::ToMatrix 0x13E50 sites and at radialblur's BuildDirectionMatrix 0x302A0. That is
CMatrix::operator= (user-defined, matrix.h) inlined with `o` bound to the call result: the written form is
`CMatrix rot; rot = CMatrix::Rotation(axis, deg);`. Ours had three other forms, each without the copy:
- the result as a temporary operand, `m = m * CMatrix::Rotation(...)`: the slot itself is passed as `b`;
- copy-init, `CMatrix rot = CMatrix::Rotation(...)`: RVO, the slot is rot;
- the assignment under `#pragma inline_depth(0)`: operator= becomes a call (0x11AF0), or, as `const CMatrix &rt =
  f(); rot.row[i].v = rt.row[i].v;`, the copy reads the slot off ESP (`[esp+N]`, not `[eax]`); a __forceinline
  copy helper is copy-propagated away entirely (the forms that work under depth 0 are below).
Evidence (tryfn variants and harness scores):
- 0x15B750 C_vt_003AA118::Update (no pragma): `m = m * Rotation(..)` x3: 272. `CMatrix rot; rot = ..; m = m *
  rot;`: 175. Plus `CMatrix r = m * rot; m = r;`: 72; all three Rotation blocks then in the game's shape.
  Copy-init `CMatrix rot = ..`: 256.
- 0xFF830 MatrixSlerp (under inline_depth(0)): `rot = ..` (operator= call): 152; `const CMatrix &` row copy: 146
  (reads ESP); `const CMatrix *rt = &CMatrix::Rotation(..)` then `rot.row[i].v = rt->row[i].v`: 119, block
  identical except slot offsets. Taking the address of the temporary is the MSVC C4238 extension; it is what
  makes the copy read through EAX, the call's returned pointer.
- 0x15C130 (players.cpp V04; five sites in the inline_depth(255) body, three in the forceinline Turn helper
  defined under depth(0)): 1102 -> 1039 (assign form at the five) -> 992 (pointer form in Turn).
- copy-init -> assign: 0xC0960 318 -> 191, 0x12AC0 853 -> 810, 0x303D0 1926 -> 1873 (BuildDirectionMatrix),
  0xF2E70 155 -> 135 (the game then keeps only the rows it uses: `movaps xmm0,[eax+0x10]`), 0x12D640
  1574 -> 1489, 0x12E4D0 714 -> 689, 0x118410 826 -> 817, 0x11D460 2763 -> 2738.
- Counter-case: 0x126520 1542 -> 1555 (its body is 76 instructions long already; kept copy-init).
Where the source already had the assign form (cameratuning 0x15E060 MATCH, 0x160080, 0x15E550, 0x15F5E0;
fe3d 0xF31E0), the block's instructions agree and only frame slots and the `add esp,4` placement differ: those
are frame-layout questions of each function, not this rule.

Rule: write a CMatrix (more generally a by-value struct with a user-defined operator=) returned by value as
`T x; x = f(...);` and pass `x` on, never `f(...)` as an operand or `T x = f(...)`. Under inline_depth(0), spell
the copy as `const T *p = &f(...); x.row[i].v = p->row[i].v;`. Not yet applied: the CQuatPos::ToMatrix sites
(sites.py 0x13e50) and other by-value CMatrix callees.

## esc120: the SSE asm point transform inlined; inline find/region helpers; cross-jumped switch cases

Report build/reports/esc120.txt; scratch build/agent_esc120/. Two blockscan clusters (build/reports/blockscan_clusters.txt).

**Cluster A (`movss shufps mulps addps` x3, `movaps add add dec jne`; 5 functions, 6 copies) is hand asm.** Every copy
is the body of render_008's TransformPointsSSE 0x38C00 (`mov esi,m; movaps xmm4..xmm7,[esi..]; mov esi,src; mov
edi,dst; mov ecx,n; ...; dec ecx; jnz`) with the pointers loaded from EBP-frame locals. An `__asm` block that
names locals forces the `push ebx; mov ebx,esp; push ecx; and esp,-16; add esp,4; push ebp; mov ebp,esp` frame,
which is why each member's prologue differed too. VC 7.1 does not emit this loop from C (it counts up and
compares), so the C loops and intrinsics forms the drafts had could never match. vehicle_008's DrawHulls 0x1170B0
(MATCH) already used it through an `inline` helper in vehicle/debugdisplay.h. That helper is now
`TransformPointsInline(m, dst, src, n)` in core/matrix.h (HAND-ASM, the asm-original exception), and every member
calls it:
- 0x156F20 DrawMeshNormals: in place on `ends` (`dst == src`, both `[ebp-0xc]`/`[ebp-8]` = &ends), then
  `line.a = ends[0]; line.b = ends[1];`. With the frame fixed, the rest followed by the usual forms: `CMatrix view;
  view = ...ToMatrix();` (esc119), `Vec4Sub` + `LengthSq` for the range test, `CVec4 zero` hoisted, `ends[0] +=`,
  `* (1.0f / 3.0f)` / `n * 0.5f` (CVec4::operator*(float), the `lea reg,[t]; movss` loads), and the normal read
  first as `n.v = normals[t].v`. 389 -> 244 (block only) -> 88.
- 0x11AC30 AddContactTriangle: `TransformPointsInline(&acc->m, p, tri->v, 3)`: 341 -> 174; the
  ClipTriangleToBox stand-in then had to be rewritten to give tri=EAX, out=EDI, box=ESI (tri read once before
  the first call, out and box used after the calls): 116.
- 0x1239C0 CVehicle::Func_1239C0: twice in place, `(m_matrix, top, top, m_numWheels)` and the same for bot (the
  game re-reads m_numWheels with movsx as the count): 2333 -> 612. Both blocks identical.
- 0x107950 BoxContactTriangles: `(&inv, poly, tri, 3)`: 1615 -> 1122, block identical.
- 0x3AAD0 LightVolumeDrawInstancesLit: `(&C, corners, lv->corners, 8)` before FrustumTest: 862 -> 691, prologue
  and block identical.
vehicle_004's CollideHulls 0x10AC20 still uses its own TRANSFORM_POINTS_ASM macro (labels per site); it could call
the helper too (untried).

**Cluster B (`mov mov push push lea call mov add cmp je`; 10 functions) is GetTrackRegion 0x1586A0 inlined**:
`CgsIDToString(g_trackVariants[k], buf); if (buf[0] == 'A') ...`. In most members the block itself already
agreed except for slot offsets and register names (whole-function frame and allocation). Three causes where it
did not:
1. **Not inlined at all: /Ob1 expands only functions marked inline.** profile_001's `static int TrackRegion` and
   CB3GlobeComponent's `static int FeRegionOfVariant` were out-of-line calls. `static inline` (TrackRegion, now taking
   the variant index as the game does) and `static __forceinline` (FeRegionOfVariant; plain `inline` was still
   declined): 0x1D4C0 1120 -> 1022, 0xC5B20 1410 -> 1288, block present in both.
2. **FindTrackIndex 0x158640 inlined in its own return form.** The game's copies fall out of the loop into
   `or ecx,-1` with the loop counter as the index, and `found` jumps past it. `int index = -1; for (..) if (eq)
   { index = t; break; }` adds a jmp and a second register. A forceinline `for (..) if (eq) return t; return -1;`
   (FindTrackIndexInl in widgets_004/C_vt_003AB4D0, FindTrackIndexInl5 in widgets_005, FeFindVariant in
   CB3GlobeComponent): 0xE21D0 265 -> 181, 0xE2480 237 -> 22, 0xD8530 1586 -> 1538, 0xD80E0 496 -> 497 (block now
   identical, 17 -> 24 identical blocks; the +1 is elsewhere).
3. **Cross-jumped switch cases.** NextEntry 0xE2480's vehicle loop switches on the region and compares name[6]
   with U/E/A. The game lays out A and E as `cmp; je ok; jmp skip` and U as `cmp; jne skip` falling into ok. With
   `case 2: if (name[6] != 'A') continue; break;` VC jumps from the A compare to the U case's `jne` (the flags
   are equal), dropping two `je`. `case 2: if (name[6] == 'A') break; continue;`: MATCH (22 -> 0). The `bool
   match = ...` form gives setcc (32). camera_004 and CB3SatNavComponent already had the mixed form (U `!=`, E/A `==`).
4. PrevEntry 0xE21D0 (twin) with the same switch, and m_region read once: 181 -> 166 -> 8 (`int region =
   m_region` before the for) -> MATCH with the read inside `if (pos >= 0) { ... for (; pos >= 0; pos--) }`: the
   game does `dec; js` on m_pos - 1 first and loads m_region after it. A plain `for` lets ours hoist the load
   above the guard; an early `return false` guard duplicates the exit (85).

Rules: (a) the TransformPointsSSE block shape = call TransformPointsInline (core/matrix.h); (b) a helper the game
inlines must be marked inline under /Ob1; (c) an inlined lookup that falls through to `or reg,-1` is the
function's `return t; ... return -1;` form; (d) switch cases that the game lays out as `je ok; jmp skip` are
`if (c == X) break; continue;`.

## esc121: the online text-box block is ShowTextPanel inlined (two texture reads); SetupTextBox stand-ins

Report build/reports/esc121.txt; scratch build/agent_esc121/ (tb.py: only the text-box blocks of a blockdiff;
sites.py: every 0x1C2790 call site with its function's status). Blockscan clusters "mov mov mov xorps ... movss
call" (28 insns, 5 functions) and "movss push x7 mov mov call" (11 insns, 13 functions) are one source form.

**The game's 28-instruction block is the same in every copy** (0xB3840, 0xAA4D0, 0x9D580, 0xA5AA0, 0x962C0,
0xA5EE0, and the MATCHing 0x95F10/0x96120): text load, `mov ecx,[g_feTexDict.m_textureId]`, the offset
stores, `mov ebx|edi, ecx` (a copy of the texture id), `push ecx` for the text Alloc, and stores in the order
offset.y, a, b, offset.x, scale, font, size. The copy is the signature: two variables hold the same value, the
panel's `root` read in ShowTextPanel (live to the second Alloc) and BuildText's own `root` (pushed at once).
That is C_vt_003AB550::ShowTextPanel (include/frontend/textpanel.h) expanded with BuildText inside it. Our
drafts had one `texture` local and their own store orders.
- Where the header inline expands, call it: `g_widgetMgr.m_w4A30.ShowTextPanel(3, &pos, &pivot, &anchor,
  &panelPivot, &size, (int)text, 32.0f, true, height, a9, 0)` (flags | 0x18 = the 0x1B pushed). 0x962C0
  144 -> 94, 0x98E80 229 -> 132, 0xA9590 554 -> 234, 0x9C360 307 -> 195, 0xAA2F0 139 -> 128. It also moves the
  CVec2 offset temporary into the inline helper: the esc66 "scalar stores to keep the frame unaligned"
  workaround is not needed.
- In the large Slot0 functions (0xAA4D0, 0x9D580) the inliner declines it (a call; 200 -> 409, 144 -> 326, also
  with `-inlT56 -inlfcsw20`), although the game expanded it. There, write it out in its order: `text = ..;
  int texture = tex.m_textureId; m_active = true; m_0B = false; int root = tex.m_textureId; offset =
  CVec2(0,0); scale; font; size; a; b; box = Alloc(root, layer + 1); Raw30 = box; box->SetupTextBox(..);
  Raw34 = 0; panel = Alloc(texture, layer); ...`. 0xAA4D0 288 -> 200, 0x9D580 210 -> 144, 0xB3840 105 -> 98:
  the block is then identical except register names.
- Harness side, found on the way. (1) SetupTextBox 0x1C2790 is this=ESI, height=XMM6, seven stack args, ret
  0x1C; stand-ins that read `this` once, or before the opaque call next to a long sum of the arguments, got
  this=EAX (ABE74, AC0C0, ABE7C) or a stack `this` (ABECC): read `p = this` after the call two or three times
  and store each argument on its own (the ABE34 form). (2) SetupPanelEx 0xFAD30 takes `this` on the stack in
  the game (R11: some caller writes a CVec2 in its own body). When a TU's last such caller moves its CVec2
  into ShowTextPanel, its other functions lose the `push eax` (xblserver 0x95F10/0x96120 lost MATCH until
  fixed): put the `HarnessPanelAligned` exported caller (C_vt_003ABE54.help.cpp) into the harness.
- Left (all copies): the game homes text in EDI and the texture copy in EBX, ours text in ESI (shared with the
  box, `mov esi,eax`) and the copy in EDI; with EBX then free, ours makes one function-wide zero register
  (`xor ebx,ebx` at entry, `cmp al,bl`, `push ebx`), where the game has regional zeros only (`xor esi,esi`
  inside the Release block after its first Free, `xor edi,edi` after the SetupTextBox call). The out-of-line
  Release 0xEDD80 has a function-wide EBX zero, so the regional form comes from the caller's allocation, not
  from the release's source. Unsolved; it is the main residual of 0xB3840, 0x962C0, 0x977D0, 0x98BC0.

Rule: the 0x571DA0 store block with a `mov reg,ecx` copy of the texture id is ShowTextPanel; call it, or where
the inliner declines write it out with the two m_textureId reads and BuildText's store order. A SetupTextBox
stand-in must give this=ESI (check with standinaudit.py --conv).

## esc122: stand-ins that read the pointee; argument-list reads; a product in its own local

Report build/reports/esc122.txt; scratch build/agent_esc122/ (mkvar.py: a tryfn --variants file from
old/new replacement pairs in a JSON spec). +2 MATCH (0x149270, 0xD2C40); 0xA5EE0 6 -> 4, 0xECA20 8 -> 6.

1. **A stand-in that never reads the object passed by pointer lets the caller schedule (or reorder) the stores
   that fill it.** The real callees read them. BuildPanel 0xD2C40: the game stores the title's `tpivot` (x, y)
   right before `call 0xF68E0` (CFeSprite::SetText); with the stand-in only storing the pointer
   (`g_sk[1] = (int)pivot`) ours put the two stores before the pushes. `g_sk[1] = *(const int *)&pivot->y;`:
   MATCH. Func_ECA20 0xECA20: the second `back = *size` copy (x then y in the game, overwritten y after the call)
   stored y first while the leaf stand-in of FeTextCharSize 0x1C34A0 read no memory at all; reading
   `text + 0x10` (the real one is a leaf that reads the text sprite) gave the game's order, 8 -> 6. Counter-case:
   in screens_024 the Func_EF170 stand-in reading `body[1].m_04` moved its own register parameters (header
   EAX -> ECX; 15 -> 46, or 80 with the read after the opaque call), so the read must not change the stand-in's
   first-use order; reverted there.
2. **A value read in the argument list loads into its register after the pushes; a named local loads before
   them.** BuildPanel's `const unsigned short *text = g_textBank->strings[0x9AB];` before the call gave
   `mov ecx,[edx+0x26ac] ... push eax; mov eax,ecx` (title still in EAX for its push); passing
   `g_textBank->strings[0x9AB]` as the argument gives the game's `push eax; mov eax,[edx+0x26ac]`.
3. **`g * w * wob` and `gw = g * w; gw * wob` differ in the multiply operands.** VehicleSlotEngineStep 0x149270:
   the game's `mulss xmm2,xmm0 (w); mulss xmm2,xmm1 (wob)` after `movss xmm2,[gain]` came out with the operands
   swapped for every single-expression form (`g*w*wob`, `g*wob*w`, `w*g*wob`, `+=`); a separate
   `float gw = g_slotStepGain * w;` then `params->rpm = gw * wob + params->rpm;`: MATCH. Before that, the
   else-arm's `wob = sinCur` had to be the first statement of the arm (R8b: the copy at the top of the arm,
   13 -> 2).
4. **A one-site register callee is declared in the order its only call site sets the registers up.**
   CLobbyClient::SendSpam 0x1BA620 (this=ESI, ECX, EDX): its only caller 0xA5EE0 loads CL (m_accepted) then
   DL (m_agreed), and the body writes the DL flag first ('SPAM' = agreed, accepted). Declared
   `SendSpam(bool agreed, bool accepted)` (esc101: first-declared set up last): 0xA5EE0 6 -> 4, 0x1BA620 kept.

Not solved (attempts in the report): 0x14E780's flag/type registers (ECX/EDX in the game; ours swaps them
whatever the declaration order, the driver's constant, or a flag copy: the body's allocation decides), 0x85880's
EF170 set-up order, 0x97520's frame slot order (dead CVec2 in four positions, a name temporary, CVec4 copies:
all invariant), 0x9C910's (i, j) stores (int index, row struct, pinned params: invariant), 0x59850's g_hudFont
in ESI, 0x1C1060 (not attempted).

## esc123: harness escapes, a callee's convention from its last `this` use, compound release, unnamed reads

Block-level batch, eight functions at score 15-16. Results: +5 MATCH (0x31800, 0x9FE30, 0x14C80, 0xB6BB0, and
the callee 0xB6D00, which was not assigned), 0xA01F0 57 -> 43 as a side effect; 0x509B0, 0x18C510, 0x1B09C0 and
0x8DCA0 unchanged.

1. **A harness escape array can cause the mismatch.** `harness/frontend/online/C_vt_003ABF34.a01f0.cpp` defined
   the pop-up float globals `g_fe_56EB58/56EB20/56EBB8` and put their addresses in a `void *volatile` escape
   array. Ours then treated them as aliased by the `CFeListPos` word stores through `this`, so the width load
   and its `push edx` came after the stores. The game loads it before them. With the addresses removed from the
   array, 0x9FE30 15 -> 8 (load moved up) -> MATCH (all three gone; the push also moved up). The sibling
   0xA01F0, with the same block, went 57 -> 43. Before blaming the scheduler for a global load that sits too late
   past stores through a pointer, grep the harness for `&global` in escape arrays. Escape a global only when the
   game really takes its address.
2. **The register a callee gets for `this` comes from where its body last uses `this`.** AddTallyRow 0xB6D00:
   the game has this=ECX and first=AL. Ours had this=EAX and first=ECX, because ours used `this` last in the Alloc
   layer argument (`movsx eax,[this+8]`), so `this` coalesced with EAX. The game's last use is the slot address
   `lea edi,[ecx+esi*4+0x7C]`, after the layer read. The fix: read the layer into a local after `parent`, and
   compute `slot = &m_rows[col][n]` after the three CVec2 constructors (48 -> 12, only moves left). Then put
   `col = k` before `sign = n` in each arm (-> MATCH). Its only caller, 0xB6BB0 (16), matched with no edit of its
   own. The esc117 reverse-order rule covers the caller's set-up order; this rule covers the callee side: which
   register LTCG gives a parameter depends on the body's last use of it.
3. **D3D refcount release:** the game's `mov ecx,[r]; add ecx,0xFFF80000; mov eax,ecx; test eax,0x78FFFF;
   mov [r],ecx` is the compound assignment tested in place, `if (((*r -= 0x80000) & 0x78ffff) == 0)`
   (0x31800 MATCH). A local (`common -= 0x80000; *r = common; if (common & ..)`), `*r + 0xFFF80000` and a signed
   local all give `sub eax,0x80000` (15).
4. **A vcall on a member pointer with a null test:** game `mov eax,[this+0x1B8]; test eax,eax; je; mov ecx,eax;
   mov edx,[ecx]; call [edx+8]` = the member expression written twice with no named variable:
   `if (*(T **)(p + 0x1B8)) (*(T **)(p + 0x1B8))->V2();` (0x14C80 MATCH). A pointer local or a `T *&` reference
   loads ECX directly (16). Note that CBootTask::Update 0x12AC0 loads ECX directly in the game for the same
   shape, so treat this as a candidate to try, not a law.

Not solved (attempts in the annotations): 0x509B0's pool+2 spill (eleven forms, including the real Alloc body
as the stand-in: all 15 or worse); 0x18C510's `xor ecx,ecx` byte push after Func_10A960 (a returning, opaque or
real-body stand-in: no change); 0x1B09C0's n in ESI (an `if (n > 0)` guard moves the dst load below the guard as
in the game but scores 19); 0x8DCA0's Func_EF170 push placement (a stand-in that reads body[0] costs 0x8F080 its
MATCH, so it was reverted; an if/else title: no change).

## esc124: a store pair through its own pointer stays above a loop guard; a stand-in's last use picks EDX; one flags word

1. **Two member stores the game emits BEFORE the loop guard's load (ours sinks them below the `cmp`) = the
   pair written through its own pointer.** CSoundBankList::Init 0x1C9B30: game `xor edx,edx; mov [edi+0x30],esi;
   mov [edi+0x34],edx; mov eax,[edi+0x14]; xor ebx,ebx; cmp eax,edx; jle`, ours loaded the count first and sank
   both stores below the compare. `SBankFree **fl = &list->free; fl[0] = pool; fl[1] = 0;` (or
   `int *fl = &self[0xC]`) matches; storing the head first (18) or a second struct-pointer copy (7) does not.
   Same family as esc107/esc110 (stores through the base pointer get scheduled freely; through their own
   pointer they keep their place), here against a following load rather than other stores.
2. **A stand-in that uses an argument after its opaque call gets that argument in a callee-saved register.**
   surfaces.drv.cpp's SetCarMatrix (game 0x10A440: m=EAX, car=EDX) copied the matrix into `car` after
   `g_clob`, so LTCG gave car ESI and 0x114D10 lost `mov edx,esi` (16). The vehicle_001.standins.cpp form (read
   m, pass car to a fastcall sink, nothing after) gives EDX: 0x114D10 MATCH. When a stand-in for the same callee
   exists in several drivers, check they agree with the original's convention (`tools/standinaudit.py --conv`).
3. **A byte flag `flags2` at +0x25 next to `flags` at +0x24 may be one `unsigned short`.** SetTypeB 0x3A3C0
   tested `test byte [esi+0x25],2`; with `flags2 & 2` the inlined stage-state block allocated ECX/EDX swapped
   (17). Declaring flags as `unsigned short` (as the sibling SLightTypeA already did) and testing
   `flags & 0x200` emits the same byte test and fixes the block: 17 -> 6.

Not solved: 0x1CE9F0 (`and [mem]` tail, 9 more forms), 0x117520 (XMM temp choice), 0x12C530 (0.25 split-edge
block; a goto to a block after the return scores 19), 0x9FC20 (stack slots; inline helper forms all 18),
0x17D1F0 (4th set's xmm3/ECX), 0x3A3C0 (`mov ecx,0x63` before `lea edx`; the D3D8.h dispatcher scores 10).
Attempts are in each annotation.
Tool fix: `tryfn.py --variants` now prints the build error of a variant that fails to compile.

## esc125: x87 offset in its own statement, a forwarded member re-read, the pushed parameter declared first

Eight near-misses (scores 19-22). +2 MATCH (0x11A020, 0xA5890), 0x1544C0 20 -> 6; five unchanged. Report
build/reports/esc125.txt.

1. **An x87 `fsub`/`fmul` constant scheduled one integer op too early = the offset is its own statement.**
   CCrashObj::Init 0x11A020: three random velocity components, each `(float)(unsigned)rng.Int() * scale - 0.5f`
   (and `* 0.5f` for y). The game issues the `fsub 0.5` after the NEXT generator step's `add eax,edx; add eax,ecx`,
   ours before them (3 blocks, 6 moved rows, score 21). Writing `vel.x = (float)(unsigned)rng.Int() * scale;
   vel.x -= 0.5f;` (and `vel.y *= 0.5f;`) matches. Component locals stored afterwards were far worse (179), and a
   `CRandom *` local / dropping the `(unsigned)` cast changed nothing. The same family as esc114's copy-then-scale
   (`prod = at; prod = prod * k;`), on x87 this time.
2. **`mov edx,[g]; mov eax,edx; mov [obj+N],edx; call f` = the argument is read back from the member just
   stored.** PollDownload 0xA5890: `m_download = g_fe_57C1C4; text = SkipBlockHeader(g_fe_57C1C4);` loads once into
   EAX (22). `SkipBlockHeader((char *)m_download)` is store-to-load forwarded: the forwarded value is a separate
   web, so the allocator copies it into EAX, and the rest of the block (`mov ebx,eax` before the size `lea eax`)
   falls into place: MATCH. A plain `buf` local, an assignment inside the call, a size local all stayed 22.
3. **Which parameter LTCG pushes is set by declaration order: keep the stack one first, then order the
   register ones by the set-up order (esc101).** PickTrackBank 0x155630 (a=EAX, b=EDI, path on the stack; one
   caller, 0x1544C0) was declared (a, path, b): the caller set up EDI before EAX, the game EAX before EDI.
   Declaring (b, path, a) or (b, a, path) moves `path` into EDI and pushes b (the callee then differs, 48);
   (path, b, a) keeps the game's split, gives the game's set-up order and keeps 0x155630 MATCH: 0x1544C0 17 -> 6.
   In these three builds `a` (the first one the body writes) kept EAX each time, and the pushed parameter was the
   first-declared one that was not `a`.
4. Applied again: p606's `x & 0x80` (test al,al / jns) instead of `(signed char)x < 0` (jge) on 0x1544C0's
   flags byte (20 -> 17).
5. Data fix found by reading addresses: 0x1544C0's volume scale reads 0x3EC95C = `g_sfxScaleDefaults[9]`
   (base 0x3EC938); the source had `[0]`. The harness masks data addresses, so check them with tryfn's DATA?
   lines or by hand when a table index is a guess.

Not solved: 0xD1440 (EDI pushed at entry and popped after the last call in the game, shrink-wrapped in ours:
"Lazy saves"), 0x1481A0 (FindListener ECX/EDX set-up order and one `lea` in the inlined Dot), 0x7C060 (list
pointer kept in ESI for the inlined Prev), 0x18EF10 (DrawTagSprite 0x18F060 takes pos in EDX in the game, EAX in
ours; that callee scores 1882), 0x29DF0 (level index copied EAX->EDX->ECX across the three table reads),
0x1544C0/0x154800 (`mov ecx,[m_5e0]` between the movss and the mulss of the volume in the game; six forms tried).
Tool note: a `=== variant` block that defines a helper before the function must repeat the `// FUNCTION:` line
right above the definition, or tryfn reports "symbol not found".

## esc126: real leaf bodies for register stand-ins, a provider for an aligned-mode target, helper store order

Report build/reports/esc126.txt. +3 MATCH (0xB23F0, 0xB3A80, 0x1788A0); 0xA6EE0 26 -> 1; 0xD3D00, 0x189040,
0x106F20, 0x56570 unchanged.

1. **A sink stand-in for a register-argument leaf can come out with the wrong register; use the real body.**
   FormatRankField 0xB23F0 (22) calls IntToWStr 0x1B2EF0 (dst=EAX, value=ECX in the game). The harness stand-in
   (`sink = dst; sink2 = value + minDigits + separator; clob();`) came out value=EDX, which moved the caller's
   `mov ecx,edx` copy and minus-sign load. IntToWStr is a self-contained MATCHing leaf (src/cg1/string/
   string_001.cpp): pasting its body into harness/frontend/online/C_vt_003ABF9C.rank.cpp gave MATCH. When a
   callee is a matched leaf, prefer its body to a sink stand-in before tuning the stand-in.
2. **A target whose game frame is the aligned-mode kind (fixed `sub esp`, no `and esp`) needs an aligned caller,
   and a provider works where esc50 feared it would not.** COnlineScreen3ABDF4::Open 0xA6EE0: the game's caller
   0x6EEE0 is realign8 and Open is NEED (it calls Func_A86D0, which holds a CVec2). HarnessOpen (kept outside
   HarnessEntry's CVec2 frame for esc50's EBX zero) now starts with `ALIGN_PROVIDER();`: the realign prologue goes
   and WStrFormat's arg4 stays in EBX (26 -> 3). The leftover frame 0x1E8 vs 0x1E0 with every slot offset equal
   was an array 2 elements too long (`wide[102]` -> `[100]`, -> 1). Equal offsets + a bigger frame = the top
   local is too big.
3. **The emitted store order of an inlined screen-exit block is not the source order.** PollUserState 0xB3A80:
   the game stores 557A6C first, then 557A68, 55927F, the timer, the phase, and loads g_sfx.m_started after the
   first store. Writing the stores in that order by hand (and every other order tried) hoists the m_started load
   above the 557A6C store (23). Calling the header's OnlineScreenAccept() (source order 557A68, 55927F, 557A6C)
   gives MATCH. Escaping g_sfx / g_fe_557A6C in the harness changed nothing (esc123 does not apply here).
   Other hand-inlined copies (0x9D580 ABE7C Slot0, 0xB2860 ABE84) may want the helper too.
4. **`out->v = src.v` versus `*out = src` (CVec4::operator= returns `*this` by value).** Direction 0x1788A0: the
   game reloads `racer = [this+0x154]` right before `movaps [out]`; with `*out = racer->m_1c50` ours reused the
   condition's EDX, with `out->v = racer->m_1c50.v` it reloads (14 -> MATCH). Same function: `out->v =
   _mm_add_ps((*out * 80.0f).v, d.v)` forwards *out where the game reloads it; `*out = *out * 80.0f; out->v =
   _mm_add_ps(out->v, d.v);` (27 -> 14).

Not solved: 0xD3D00 (the game's `p` copy has no home slot: the int->float move of p.x uses the result's [esp];
every `p - CVec2(0, off)` form gives the exact instruction shape but a second slot pair, frame 0x10 vs 8),
0x189040 with 0x188EE0/0x188F80 (the flare entry address: game `shl; add esi; ...; add 0xb0`, ours one fused
`lea [eax+esi+0xb0]` in every address form tried), 0x56570 (two CVec2 slot pairs swapped), 0x106F20 (scheduler
ties in the matrix copy and InitBoxHull's leas).

## esc127: stand-ins shaped like the game's body; aligned-mode callers re-home a register param

Report build/reports/esc127.txt. Convention-DIFF stand-ins of the top-ranked callees (`standinaudit --conv`,
build/standinrank.py), scored per TU with `harness --score all` (build/agent_esc127/sc.py). 0 MATCH gained, none lost
(full progress before/after: no status change); three callees now SAME with lower scores:

1. **A stand-in that does the original's first memory work with its register parameters gets the original's
   registers.** FlowShotSetup 0x159E80 (race_001; game ECX=one, EDX=pos, XMM0=fov, 13 stack, ret 0x34): the old
   body forwarded ECX/EDX to a fastcall sink untouched. Storing `one` (as a shift count `1 << one`: a plain store
   swapped one/pos to EDX/ECX), copying `*pos` and the look matrix into `out`, and using `out` after the opaque call
   (game: out in EDI) gives the game's set: 0x1654F0 28 -> 3, 0x1664E0 121 -> 87 (race_001 3516 -> 3457).
   C_vt_003AB478::Setup 0xB8850 (flow_003): stores of mode/arg/flags through this, then a call, this unused after:
   EAX/ECX/EDX like the game (the leaf `arg << mode` pushed arg, ret 4): 0x655A0 287 -> 279, 0x65BF0 261 -> 246.
2. **A recursive original keeps its declared thiscall (R1); recurse in the stand-in too.** CB3TrafficVehicle::Remove
   0x1A75A0 (this=ECX, recursive through +0x110): the opaque stand-in came out this=EAX, a tail jump. A body that
   sets +0x17A, calls out, recurses on +0x110 and clears +0x174 gives ECX (copied to a callee-saved register as in
   the game): trafficmodels 8716 -> 8705 (0x1A3110 205 -> 197). The same body in surfaces.drv.cpp: SAME but
   score-neutral (8505), not kept.
3. **One aligned-mode caller re-homes a register parameter of a non-aligned leaf (IntToWStr).** esc126's real
   IntToWStr body gives dst=EAX only where no caller is aligned-mode (C_vt_003ABF9C). In worldtime, ABED4, AB500,
   AB580, widgets_002 every caller is a realign16/ebp8 frame (0x1A1E0, 0x84570, 0xE68F0, 0xB6F90, 0xCD5E0) and LTCG
   gives the callee three stack dwords: the real body pushes dst (`push ebx; mov ebx,[esp+0x28]`), a no-loop
   shift-count stand-in pushes value. Standalone repro build/agent_esc127/exp2.cpp (EXP=0..3: a caller with an
   escaping `__m128` local re-homes it; adding an unaligned caller with varied minDigits/separator does not undo it).
   The game keeps EAX/ECX + 2 stack slots with the same realign16 callers (alignscan: callee "-", call sites ":A"),
   so the harness differs from the game in how it classifies the callee; open (R7d family). The no-loop stand-in
   (harness/common/inttowstr_leaf.h) is kept only in CB3PostEventComponent (7544 -> 7509).
4. Negative results: CFeSpriteDef::SetupFontText 0x1C1B20 in widgets_007: the CB3ScrollVSelectComponent real-body form (SAME)
   costs 0xE9DA0 598 -> 705; an XmmBusy2 form (XMM2) is neutral; neither kept. hud_text_standins.h's HudFontTextWidth
   noinline (height XMM3 -> XMM2): all 8 includer TUs score-neutral, not kept. C_vt_003AB4A0::Refresh in flow_007:
   this stays ESI with the esc77 later-local recipe and the caller 0x67EB0 is unaffected. LookBasis 0xBFB50 not
   attempted (esc77: alignment-context problem).
5. Tool note: standinaudit takes a stand-in's VA from the first address on the line above it, so a comment naming a
   caller (online_standins.h `// Not W: ... CloseMenuWidget 0xA8B80`) made CB3VSelectComponent::Release a false DIFF
   ranked #6 (5 callers); the comment lines are now ordered so 0xF1DB0 is directly above.

## esc128: a local's address passed through a pointer local; `this` kept in EAX by `this`-relative tables

Report build/reports/esc128.txt. +2 MATCH (0x1654F0, 0xA6EE0); 0xA76D0 29 -> 16, 0xA86D0 483 -> 407,
0x165750/0x165840 12 -> 8, 0x1664E0 87 -> 84; 0x1CB5B0, 0xE66B0, 0x13DBC0, 0x1C5230 unchanged (attempts in their
annotations), 0x1A000 not attempted beyond reading (its sibling 0x1A930 has the same block order).

1. **`mov eax,esi; push eax` where ESI still holds a local's address from an earlier call = a pointer local.**
   CFlowEntryShot::StartShot 0x1654F0: CCamCtl::Select 0x162EF0 takes this=ESI (= &ctl); the game later passes
   &ctl to FlowShotSetup as `mov eax,esi; push eax`, ours as `lea eax,[esp+0x74]`. `CFlowShotCtl *pc = &ctl;
   ((CCamCtl *)pc)->Select(..); FlowShotSetup(.., pc, ..)`: MATCH (also a `CCamCtl *` or `CCamCtl &` local, or reading
   the look matrix through pc: all MATCH). `&ctl` written twice is two address computations; one named pointer is
   one value that stays in the callee-saved register, and the copy to EAX is its push.
2. **A callee's `this` register is decided by its body: pointer locals to `this`'s own tables moved `this` from EAX
   to EDX.** Func_A86D0 0xA86D0 (this=EAX in the game) kept `cols`, `extra`, `fns`, `styles` as pointer locals and
   came out this=EDX; its caller COnlineScreen3ABDF4::Open 0xA6EE0 differed only in that `mov edx,esi` (score 1).
   Addressing every table from `this` (`RawAt<SMenuCol>(this, 0x78).a = ..`, `(&RawAt<SMenuStyle>(this, 0x160))[i]`)
   gives this=EAX and the game's this-relative stores ([eax+0x180], [eax+0x1a0], ...): 0xA86D0 483 -> 407 and
   0xA6EE0 MATCH. Pointer locals for only cols/extra/fns: 480. Same family as esc123 rule 2 (the body's uses of
   `this` pick its register); check the callee's body before its declaration or stand-in.
3. **`mov eax,[p+0x204]; lea esi,[eax+0x30]` (ours `mov esi,[p+0x204]; add esi,0x30`) = the loaded pointer in its own
   local, the member address formed in the argument list.** CFlowSnapshot::Build 0x165750 / Build2 0x165840:
   `CFlowKeyLive *live = car->m_live; ok = part->Func_166C90((CKeyCtx *)&live->m_ctx);` 12 -> 8 each (a `kc`
   local or the whole chain in the argument: 12), and Func_1664E0 87 -> 84 with the same edit. Compare esc122 rule 2
   (an argument-list read loads after the pushes).
4. **An inline helper whose result the game reuses from a register returns it.** Func_A76D0 0xA76D0: the game adds the
   clamped list position still in CX (`mov dx,cx; add dx,[m_scroll]`); with a void SetCount helper ours re-read
   m_gameList.pos. Returning `p` from the helper and writing `m_24 = p + m_scroll`: 29 -> 16 (the Release vcall's
   regalloc fixed too). The remaining `mov ax,[m_scroll]; add ax,cx` and the m_24/m_26 store order were invariant
   across eight forms.
5. Tool note: with static helpers between the `// FUNCTION:` line and the function (0xA76D0 had two), tryfn
   `--variants` builds failed with "identifier not found" for a helper whether or not the variant repeated them.
   Keep helpers above the `// FUNCTION:` line (done for 0xA76D0); then variants work.
6. Negative results: a /GL stand-in that never reads the request block was suspected for 0x1CB5B0's store order;
   moving Rw1F9350 to a .nogl.cpp changed nothing (reverted). 0x13DBC0's first zero block (own `xor edx`, ebp+disp
   stores) fits no memset/store form tried; the memset intrinsic always takes a lea'd base.

## esc129: block-level matching, thirteenth batch (score-8 near-misses)

Report build/reports/esc129.txt; scratch build/agent_esc129/ (variant specs for build/agent_esc122/mkvar.py, cmp.py).
+1 MATCH (0x1554A0); one cause confirmed but not kept (0x5FB20); eight unchanged.

1. **Two register params swapped (game a=EAX/b=EDX, ours a=EDX/b=EAX) = swap them in the declaration.**
   CMusicPlayerImpl::Func_1554A0 (this pushed, a/path/b in EAX/ECX/EDX in the game, one caller 0x154A70 that
   sets up EAX, EDX, ECX, all `lea`s) was declared (a, path, b) and LTCG gave a=EDX, b=EAX. Declared
   (b, path, a) (header, definition, the call site, the driver): MATCH, the caller unchanged at 212. The register
   each pointer got followed its declared position, not its name, with `path` kept in the middle; the
   sv56/esc89 work on stores and helpers could not move it. Check the param registers first when a
   function's whole diff is a swap of two callee-saved homes copied at entry (`mov ebx,edx; mov esi,eax`).
2. **A global load hoisted above stores through a set-up pointer: the base symbol decides (confirmed, not kept).**
   SetupTeamCrash 0x5FB20 loads g_trackList.count (0x4D3004) after both halves of the data->event store in the
   game; ours loads it between the halves. Addressing the set-up from the same symbol,
   `setup = (CRaceSetup *)((char *)&g_trackList + (0x4D4798 - 0x4D3000))`, gives MATCH (the masked harness
   accepts it, and the final address is the same): with one base symbol the compiler can no longer prove the
   stores and the count disjoint. In the game g_trackList and both set-ups lie inside g_game (0x4A71A0, which
   spans 0x4D3000-0x4D5400). Not kept: it costs SetupMultiRace 0x5F4A0 its MATCH (its lo/hi data->track loads
   swap registers, score 2; rebasing that function's data the same way: 10), with either form of the offset
   (taking &g_crashSetup1P or a constant), so the effect is whole-program (g_trackList written through a
   pointer). A count read rebased on the set-up symbol instead (129-139) is worse. The real fix is probably
   g_trackList and the set-ups as members of one object for every user; that is a header-wide change.
3. Unchanged, with new negative results (tryfn attempt logs): 0x14470 (the X self-store: `+= 0.0f`, `/= 1.0f`,
   pointer pairs fold away; under inline_depth(0) even __forceinline helpers stay calls, and without the pragma
   the frame grows by 0x10; Clamp 0x13B80 is a call in the game, so the pragma is right); 0x84CF0 (screen
   local, int/bool mode forms, a reference to m_9B8: always 8); 0xAB850 (short/int/wchar/signed-char count
   casts: always 8); 0x104A90 (pulse/blend split, inline pulse: the g_worldTime load stays after the first
   addss); 0x111230 (NormaliseLook's real hand-asm body as the stand-in: no change); 0x1705F0 (a planner-relative
   helper swaps the homes, 20; `mov eax,esi` always follows the store through EDI, whatever its position; the
   arg read back from a member just stored, 8; a store-only ResetModelState stand-in, 8); 0x5FB20 own-pointer
   event stores, 8. 0x8AB50 and 0xBA990 were not retried (their notes list 20+ forms).

## esc130: globals that are members of a bigger object (HUD palette, g_game interiors)

Report build/reports/esc130.txt; scratch build/agent_esc130/ (score.py: `harness --score all` per TU under any
tree via $B3_SRC_ROOT; before/ = HEAD's sources, exp/ = the g_game experiments). New tool tools/renameident.py
(whole-word renames across files; drops the old definitions and puts one container definition in their place).

1. **The HUD palette is now CB3HUDManager members; codegen unchanged.** The six colour globals 0x54FA00..0x54FA5F are
   g_hudManager+0x100..0x150 (CB3HUDManager::Construct 0x526C0 fills this+0xF0..0x160, 8 CVec4s; CB3HUDManager is players[2] (0xE0),
   the letterbox byte at 0xE0, the palette at 0xF0, layoutMode 0x170; the old players[3] overlapped the
   palette). The game's users address them absolutely (`push 0x54FA30`), so they are plain `g_hudManager.white`
   members. Converted every user (22 src TUs, 24 harness files): no MATCH lost, no MATCH gained; of 89
   non-matching functions in those TUs only two scores moved (0x4FCA0 567 -> 562, 0x4B4D0 1336 -> 1334). These
   functions pass the colours' addresses or read them before any store, so whether the colours alias the
   other HUD stores never comes up. Keep the member form for correctness (one object in the MVP link instead of
   six interior aliases), but do not expect matches from such conversions unless the function **stores through a
   pointer between reads of the interior global** (esc129's 0x5FB20 shape).
2. **g_game interiors: which members share a base decides, per member, and the game's choice is not
   uniform (eventrecords harness, src/game/eventrecords.cpp).** Real CB3Game members (CIdList trackList at
   +0x2BE60, CRaceSetup tracker/crashSetup1P/crashSetup2P/onlineSetup at +0x2D0F0/+0x2D430/+0x2D5F8/+0x2D7C8)
   and `*(T *)((char *)&g_game + off)` casts give identical code in every variant tried (the member form is not
   more "separable" than the cast). Per variant (0x5F4A0 SetupMultiRace / 0x5FB20 SetupTeamCrash scores):
   all separate (HEAD) 0 / 8; trackList+1P+2P on g_game 2 / 0; trackList only 0 / 8; set-ups only (trackList
   separate) 2 / 8; trackList+1P 2 / 0; **trackList+2P on g_game, 1P separate: 0 / 0**. So 0x5FB20 needs
   g_trackList and g_crashSetup2P on one base (the count load stays below the data->event stores), and 0x5F4A0's
   lo/hi data->track loads come out in the game's order (lo first) only when g_crashSetup1P is its own symbol:
   with 1P on g_game the two hoisted loop-invariant loads swap (hi first), whatever the trackList base, the
   FindTrackIndexInList form (pointer local, const&, macro helper), a real SRaceSetupData member for Data(), or
   escaping &g_game.trackList in the driver. 0x5F4A0 with 1P on g_game and everything else separate is still 2
   (so it is local to the function, not whole-TU). Note 0x4D4798 (2P) is also raceobj.h's g_special CLink, so
   the game reaches that set-up as part of g_game; how it reaches 1P (0x4D45D0, inside the same extent) is not
   known. Not applied tree-wide (budget; ~30 TUs, and raceobj.h would need eventrequest.h's CRaceSetup, which
   clashes with track/series.h's struct CRaceSetup in the TUs including both): recipe in the report.
   (Applied by esc131, below.)

## esc131: g_trackList and g_crashSetup2P as g_game members, tree-wide

Report build/reports/esc131.txt; scratch build/agent_esc131/ (before/ = HEAD sources, sc_*.json = `harness
--score all` per TU via build/agent_esc130/score.py, cmpscore.py compares them).

1. **Applied esc130's recipe.** include/game/raceobj.h: `CIdList trackList` at +0x2BE60 (0x4D3000, was
   `char trackList[0x1000]` plus the separate global g_trackList) and `CRaceSetup crashSetup2P` at +0x2D5F8
   (0x4D4798), with layout checks; raceobj.h now includes assets/idlist.h and game/eventrequest.h. The
   externs `g_trackList` (idlist.h) and `g_crashSetup2P` (eventrequest.h) are gone; g_crashSetup1P,
   g_tracker and g_onlineSetup stay separate symbols. track/series.h's placeholder `struct CRaceSetup`
   (the bytes at CB3Game::current + 8) is now `CLinkSetup`. 30 src TUs and 31 harness files converted
   with tools/renameident.py (harness definitions -> `CB3Game g_game;`, then by hand: 9 files where a shared
   stand-in header or another case file already defined g_game lost the inserted definition; 9 src/harness
   files gained `#include "game/raceobj.h"`).
2. **Result: +2 MATCH, none lost** (full progress, 2885 -> 2887 of 4250 attempted): 0x5FB20 SetupTeamCrash
   (8 -> 0, as esc130 predicted) and **0x2D5B0 CSeries::LoadStage (20 -> 0, not predicted)**: the game keeps
   `current + 8` in ECX (`add ecx,8`) and uses small offsets; with g_trackList as its own symbol ours folded
   the 8 into every offset. With the track list on the same base as g_game.current it matches. 0x5F4A0 stays
   MATCH. Other score moves in the 34 TUs: 0x1AE340 281 -> 279, 0x1A13F0 973 -> 968, 0x19AE10 74 -> 76.
3. Rule: when a NONMATCHING function reads an interior global next to a member of the same container
   (g_game.current and g_trackList here), make it a member before trying source variants: the base symbol
   decides how the compiler forms the pointer arithmetic, not only the alias order (esc129/esc130).

## esc132: more interior globals as members (g_menuFlow, g_localPlayerKey, g_sfx)

Report build/reports/esc132.txt; scratch build/agent_esc132/ (users.py: src functions naming a global and
their status; sc_*.json: `harness --score all` per TU via build/agent_esc130/score.py).

1. **g_menuFlow's interiors are its members (converted tree-wide, codegen unchanged).** g_netEventSink 0x567174
   and g_netEventArg 0x567178 are CStateMachine::m_current / m_context of g_menuFlow (CMenuFlow 0x567170): the
   "event sink" call is the current state's OnMessage(kind, m_context, code, value) (kind 5 is
   CStateMachine::Notify 0x1B4230 inlined). Users now write `g_menuFlow.m_current->OnMessage(...)`;
   class CNetEventSink is gone and net/netsession_min.h includes frontend/menuflow.h. g_fe_567820 / 0x567821 /
   g_fe_567822 are m_state630 (C_vt_003AC170) +0x80/+0x81/+0x82: real bool members m_80/m_81/m_82, m_state630
   public, with layout checks. The game addresses all of them with absolute operands. Scores in the 20 affected
   TUs: every total identical (e.g. gameobj 1324, loadscreen 2669, CB3SatNavComponent 13973). Kept for faithfulness:
   as separate globals they were separate objects in the non-MVP final link (menuflow.cpp's MVP comment: the
   per-frame message 4 was never delivered when m_current lived in another copy).
2. **g_fe_57C3CA is g_localPlayerKey.m_32** (CPlayerKey already had the member): C_vt_003ABF34 3461 and
   flow_019 504, unchanged. **g_feSfxChannel 0x4115DC is g_sfx.m_channelB** (CSfxPlayer +0x7C):
   0xD5180 1212 -> 1210, 0xD4C80 unchanged (both pass it beside `this = &g_sfx` to Play).
3. **Skipped:** g_raceKfsLoad's six interiors (race_003 only; trial with g_47A100/g_flow47A104/105 as
   `&g_raceKfsLoad + off`: 0x1674B0 502 -> 504, the rest unchanged; the owner probably spans 0x47A0D0-0x47A138
   with g_raceCamStep/g_raceCamData, since CKfsLoad's own fields stop at +0x48). g_flareCorners is a false
   positive of tools/nestedglobals.py: it is a view of the u,v of the vertices at 0x4D9198 (+0x10), so its
   declared extent (4 x 0x18 from 0x4D91A8) overshoots the real array (ends 0x4D91F8) and g_flareScreenW/H
   (0x4D9200/4) are separate.
4. Rule (confirms esc130): converting an interior global that the game reads with absolute operands and with no
   store through a pointer between its reads changes nothing; do it for the final link's sake (one object, no
   interior aliases), not for scores. Only the esc129/esc131 shapes (a pointer store between reads, or pointer
   arithmetic off the container) move scores.

## esc133: block-level matching, fourteenth batch (score 9-11 near-misses)

1. **A pointer stored into a member and then null-tested: test and use the member, not a local.**
   CPartEffects::FlashPart 0x12B280 (11 -> MATCH): the game's `mov eax,ecx` before
   `mov byte [eax+ebp+0x101C],1` (damage copied into a fresh register) and the loop-head padding without a
   `jmp` came from `m_b = CarDamage(car); if (!m_b) return; m_a = CarDef(car); if (!m_a) return;
   m_c = ((CCarDef *)m_a)->m_layout; ... ((unsigned char *)m_b)[part + 0x101C] = 1;`. With
   `damage`/`def` locals for the tests, re-reading only m_b in the store stayed at 11: the forwarded member
   read has to be the only path to the value (tests included). This is the esc125 "argument re-reads the
   member just stored" shape, for a chain of `m_x = f(); if (!m_x) return;` guards. Look-alikes:
   PlayEffect 0x12AD60 and Func_12FEE0 0x12FEE0 (same guard chain, still far off for other reasons).
2. **Dead incoming parameter homes reused as spill slots follow the IL order of the parameters' first
   reference.** GetChannelRisk 0x16FCD0 (`__fastcall`, stack params a, b, c): the two inline MaxF asm
   spills reuse a's home (+0x1C) and c's (+0x24). Separate `*a = 0; *b = 0; *c = 0;` swaps them against
   the game; chained `*a = *b = *c = 0.0f;` (c stored first) gives the game's homes, 9 -> 6, but then the
   stores come out c, b, a (the game's are a, b, c). `*c = *b = *a`, `*a; *c = *b`, `*b = *a; *c`,
   `*c = *a; *b`, a `float *c0 = c` copy: 9 or worse. So the game's source references c before a without
   storing through it first; the form is open (the permuter's 6 is the same trade).
3. **Open, shared cause (GetTrafficCar after a join):** the game keeps `add eax,0x63DCB0; test eax,eax; je`
   (no flag reuse) wherever the car index comes from `c != NONE ? g_trafficCars[c].ahead : path->firstCar`
   (0x1A8F76 in UpdateLink 0x1A8EE0, 0x19C2AC in FirstCar 0x19C250, 0x19E9CA in QueueCars 0x19E860), and
   folds it in the walk loop (`car = GetTrafficCar(car->ahead)`, 0x19EB27). Ours folds all of them. Tried
   in esc133 on 0x1A8EE0 (each 10 or worse): early `return` on !car, `if (CTrafficCar *car = ...)`,
   `car && gap < 3` in one condition, a pointer chain from the lane car, and four local GetTrafficCar
   shapes (ternary both ways, if/else into a local, `__forceinline` ternary), each for the final lookup only
   and for both lookups. Whatever fixes one should fix all three.
4. **Ties left as found** (each ~10 variants plus earlier permuter runs): 0xCB040 (XMM numbering of the
   hoisted 1.0/0.5/Y across SetImage, whose real body only touches XMM0, so the clobber set is right),
   0x1EFE0 (EBX/EBP swap in time rows 4-5 only; a per-event `int base` local moves the swap to other
   rows, 12), 0x11FE90 (the replay block's EAX/ECX/EDX are ours rotated by one; 8 variants around and
   before the block: none moved it), 0x169D70 (slot-car pointer EAX vs ECX; replacing inline_depth(0) +
   hand asm with AbsInt and a member-pointer Dot call leaves the registers as they are and pins Dot to
   the standard convention, 29), 0xB5AE0 (ECX/EDX tie).

## esc134: block-level matching, fifteenth batch (score 8-12 near-misses)

Report build/reports/esc134.txt; scratch build/agent_esc134/ (mkvar.py / mkvar2.py: build a tryfn --variants
file from the current function plus snippet replacements). +3 MATCH (0x1666A0, 0xA4BC0, 0x1B0330), none lost.

1. **A register param of a callee's callee pushed to the stack: wrap the calls one level further up.**
   Func_166790 (realign16, this=EDI, e=EAX in the game) took e on the stack in ours; its only caller
   Func_1666A0 is a plain function, but every caller of 1666A0 (0x165750, 0x165840, 0x165FA0, 0x1662A0) is
   realign16 with its own aligned locals. Calling 1666A0 from them through
   `static __forceinline int PickShot(CFlowPartState *, ...)` (no aligned object; esc44/esc105) gives e=EAX:
   1666A0 9 -> 5, 166790 412 -> 375. Declaring e last instead: still on the stack (398).
2. **"A after the compare chain" (else-if canonicalised to the wrong order) = a flag the test clears.**
   1666A0's `else if (state < 3 && (replay || !byte)) B else A` always placed B first (inverted ||, goto,
   `== 0`: 5). `bool wide = true; if (state < 3 && (...)) wide = false; if (wide) A else B` gives the game's
   `je B` / fall into A: MATCH.
3. **A reload after short stores = the shorts are stored through a view pointer.** OnlineListEntryCb 0xA4BC0:
   the game reloads m_filled (+0x1784) after storing m_pos/m_last (+0x177C/E, two unsigned shorts) and again
   before the `== 100` test. `CFeListPos *l = (CFeListPos *)&s->m_pos; l->pos = 0; l->count = n;` (keeping the
   `int n = ++s->m_filled` local) gives both reloads: MATCH. Member stores forward the value. Same family as
   esc129/131: a store through a pointer with another base stops the forwarding.
4. **A returned bool live across the last stores keeps EAX out of the parameter set.** SlabClip 0x1B0330
   (game tMax=ECX, tMin=EDX, EAX unused, `mov al,1` scheduled above the asm MaxF/MinF stores):
   `bool hit = t1 >= *tMin && *tMax >= t0; if (hit) { stores } return hit;` with the two float* declared
   (tMin, tMax): MATCH. With the old (tMax, tMin) order the hit form is 6 (registers only); `return true`
   inside the if gives tMin=EAX (11). The swap keeps the type signature, so it is a names-only header change.
5. Unchanged: 0x1CE290 (m_wrap load vs m_available sub, ECX vs EDI temp; 8 variants: 8 or worse), 0x1C72F0
   (the real d3d8ltcg.lib cannot join this harness: LNK1179 duplicate COMDAT with d3d.standins.cpp), 0xB0E50
   (an inline `SetListPos(list, *start + *first, *total = rows)` gives the game's store order, total then pos
   then count, but the add still loads +0xEF0 first, 14; short/pointer/declaration-order forms all 12-14),
   0x168FC0 (the 64-bit `|= 0x400` hi-dword load stays hoisted above the lo store: pointer, cast, signed,
   early pointer all 12; dword halves drop the hi store, 54).

## esc135: the GetTrafficCar `test` cluster narrowed; a store kept late by a pointer local

1. **Where the game keeps `test reg,reg` after `add reg,g_trafficCars`** (all sites, by byte search of
   `b0 dc 63 00`): 0x19C014/0x19C071 (0x19BF30), 0x19C2AD (FirstCar 0x19C250), 0x19C423 (UpdateLane
   0x19C3B0, MATCH), 0x19E9CB (QueueCars 0x19E860), 0x1A6122 (RunLink 0x1A6070), 0x1A8F77 (UpdateLink
   0x1A8EE0). It folds the test into the add's flags at 0x19C1C1, 0x19C386 (NextCar 0x19C2D0), 0x19EB28
   (QueueCars' loop step), 0x1A6956, 0x1A6A1B. Every unfolded site except 0x19C423 sits right after a
   join of two INDEX values (`mov al,[car+0x45]; jmp` / `mov al,[path+0x46]`, or the null/non-null join at
   0x19C05A); every folded one tests an index loaded on one path. 0x19C423 (matching) is a join of POINTER
   values (`car = 0; if (lane == 3) car = GetTrafficCar(..); else if (lane == 2) car = ...; if (car)`).
   Ours folds every index-join site. Tried in esc135 on 0x1A8EE0 (all 10 or worse, after esc133's list):
   two GetTrafficCar calls, one per branch (if/else or ternary; 17-23: the test comes back, because the
   two copies are tail-merged with the test in the join block, but the null result is no longer threaded
   to the exit: `xor eax,eax; jmp test`), the same with an early return (17), an `if (next != NONE)` guard
   around the lookup, `&g_trafficCars[next]` under that guard, `car = 0; if (next != NONE) car = ...`, a
   pointer ternary chain from the lane car, an `int` index (14), `car && next != NONE`, the m_linkDist read
   hoisted, and GetTrafficCar defined `inline` in a separate harness module so that LTCG inlines it across
   files (10, unchanged). Still open; the next things to try are the source of a matching index-join site
   (none yet) or a compiler-level cause.
2. **The lane car's `ahead` read is `GetTrafficCar(c)->ahead`, not `g_trafficCars[c].ahead`.** The game
   computes the car pointer (`lea; shl 4; add r,0x63DCB0; mov al,[r+0x45]`) where the array form folds the
   table into the displacement (`mov al,[r+0x63DCF5]`): FirstCar 0x19C250 51 -> 41, QueueCars 0x19E860
   290 -> 281 (UpdateLink already had it). 0x19BF30 does not want it (225 -> 227, left as it was).
3. **A store that the game keeps late among same-object stores goes through a pointer local taken
   earlier.** Func_11A8F0 0x11A8F0: `m_1440 = m_1430` came out next to the `m_1430` store; the game has
   it after the 0x152B byte stores, just before the memset. `char *state = (char *)this + 0x14E0;` right
   after the `m_1430` store, and `*(int *)(state - 0xA0) = m_1430` in the old place, gives the game's
   placement (13 -> 6). The same store through the `basis` pointer declared just before the memset: 11;
   a local copy of the value, a forceinline store helper: no change. What is left is the game's
   `mov ecx,eax` copy before the store.
4. **Left as found:** 0xCD560 (the game hoists only `layer*16` and keeps `+4` in the loop's lea; FreeInline,
   a layer pointer local, a byte-offset list, a `CFeHeapLayer *` local, layer read after m_active: all 13;
   the inline Free is already in another module (the driver), so cross-module inlining does not explain
   it), 0x9E880 (the fmt chain is loaded before the dst member; fmt through g_game.textBank (+0x2E18C, the
   game's actual base) and inline arguments are all 14), 0xED960 (the second index sum's loads; operand order,
   a sum local, pos.x -= 2 moved: 14 or worse), 0x21790 (not retried: 20+ forms on record).

## esc136: block-level matching, sixteenth batch (score 13-51 near-misses)

Report build/reports/esc136.txt; scratch build/agent_esc136/ (s*.txt specs for build/agent_esc134/mkvar.py;
mkvar3.py, which keeps a static helper above the `// FUNCTION:` line, does not survive tryfn: the variant's
copy of the helper is dropped, so a helper variant has to be a local struct with a static `__forceinline`
member plus `#define Helper L::F` inside the function body). +2 MATCH (0x106290, 0x5A3F0), none lost.

1. **Pushes of a following call interleaved with an inline helper's stores = the helper's base class.**
   CPlayerCar::Func_106290 (14 -> MATCH): the game pushes 0x11F890's two 0 arguments before all five
   zero-force movaps; with CCarFields::ZeroForces (stores through the base-class `this`) ours put the pushes
   after the 3rd/4th store. CPlayerCar::ZeroForcesV (the same stores as a derived-class member, esc83) or an
   open-coded `__m128 z = _mm_setzero_ps(); m_impulse.v = z; ...` both give MATCH. esc83 found the same
   split for a vptr load after the stores (0x10F8A0); it also decides where argument pushes go.
2. **Stores kept above a later member load = stores through a pointer local (esc134 rule 3, again).**
   CB3HUDBoostBar::Init 0x4BFC0 (48 -> 25): the game loads m_flame (+0x560) for `m_flamePos = m_flame->pos`
   after the m_rng seed stores (+0x554/+0x550); `CRandom *r = &m_rng; r->b = ..; r->a = ..;` keeps it there.
   A `CBoostFlames *` local for the m_flames stores is worse (34). CB3HUDTimer::Init 0x5A3F0 (51 -> MATCH):
   `float *uv = &bar->u; uv[1] = 0.0f; uv[0] = ...;` keeps the v store and the texel scale above the inline
   Place's position temporaries (esc107/esc109's bar u/v rule, as in hud_014 0x59850). A second
   `CHudSprite *b2 = m_sprites[BAR]` loaded with `bar` and used only for Place also matches; calling Place on
   `m_sprites[BAR]` after the stores gives 21 (the reload costs one instruction).
3. Unchanged, with new negative results: 0x125100 (the state byte `cmp byte [esi+0x215],1`; a stand-in for
   0x151490 that tests the flag first moves pos onto the stack, 24), 0x132D10 (record in ECX instead of
   EAX; a driver entry shaped like AcquireTuning 0x11A85E, a record copy, name/car/id locals: all 14, so it is
   not the call site), 0x127CC0 (the four FitBoxX divisions: `* 1.0f`, `+ 0.0f`, `-num / -den`, c0[1] for c1,
   reordered adds: 32; `(c0.z - p.z) / (c0.z - c1.z)` gives the game's load order with its operands swapped,
   so the order follows the operands, not the statement), 0xA0EA0 (the shared kick-prompt tail: case 12
   first, case 12 `break` + `return` after the switch, no default, a text/index local with a goto into case
   10: 42-51; the goto form keeps case 10's full copy but places the case 12 stub before the tail),
   0xFBF50 and 0x4BFC0's m_slidePos (y or both through a CVec2* local, y first, a CVec2 ctor, the copy
   moved around the m_msgList/m_partner and white2 stores: 25 or worse) left as found.

## esc137: block-level matching, seventeenth batch (score 5-6 near-misses)

Report build/reports/esc137.txt; scratch build/agent_esc137/ (snippet specs s*.txt for
build/agent_esc134/mkvar.py, the generated variant files v*.txt). +1 MATCH (0x1A68D0), none lost.

1. **SIB base/index order of `p->arr[i]` tells a member from a free function.** AssignLinkCars 0x1A68D0
   (node=EDI, link=ESI) stores and reads `m_cursor[link]` (byte array at +0x10C) as `[esi+edi+0x10c]`:
   base = the index, index = the object. As a free function `(CRoadNode *node, int link)` ours always
   gave `[edi+esi+0x10c]` (base = the object), whatever the address arithmetic (`(int)node + link`,
   `link + (int)node`) or the parameter order. Declared `void CRoadNode::AssignLinkCars(int link)`
   (this=EDI, link=ESI; header roadnet.h, the one src caller in 0x1A3AE0 and the driver call converted):
   MATCH, 5 -> 0, the caller TU 36 -> 37. The game's NextTable 0x1A6860 (a member, this=ESI, i=ECX) shows
   the same `[ecx+esi+0x10c]` form. Even the forceinline TakeTable helper, which still takes
   `(CRoadNode *node, ...)` and is called with `this`, now emits the game's order, so it is the `this`
   pointer's IL form (not the declared parameter) that orders the SIB. Use it: an `[index+obj]` SIB on a
   byte/char array of an object in a register = that object is `this`.
2. **Two-arg register call loaded in reverse (R9) needs the declaration swapped; pending.** 0x8DA30
   (C_vt_003ABF14 Slot0) matches with `CInput::ButtonAPressed(bool edge, char player)` (sv67_09); a
   non-additive change of include/game/input.h plus 5 TUs and 4 drivers: a merge item, not done here.
3. **Float param on the stack read as the second operand (0xC12A0 UpdateFlash):** as `int` bits (as the
   caller 0xC14D0 pushes for its three dt callees: `push edi`) and unpinned, LTCG passes the int in XMM2 and
   drops the `ret 4` (14): the bit cast `*(float *)&arg` does not keep the parameter in memory. Func_C1350
   in the same TU keeps the same form on the stack only because its one use sits in one switch case (R2,
   "first used on one branch"); UpdateFlash's use under `if (m_flashing)` is not enough.
4. Unchanged, with the new negative results (attempt logs in build/attempts/): 0x17450 (shared `i`,
   racerPool indexed directly, while form, car/colour reference locals, a slot-last or colour-before-car
   FillCarSlot parameter order, unsigned i (12): the loop-1 IV increment order stays slot before cars);
   0x56300 (the post-SinCosVec2 reload order of 0.5f/t: pos.y first (12), scalar k products (67), k inline,
   a CVec2 offset add (46), a half-size local, `pos` assigned, t re-read (79); the real SinCosVec2 only
   touches XMM0, but the game reloads XMM5-7 anyway, so the stand-in's XmmBusy8 is right); 0xA7FF0 (items
   pointer as `(CMenuItem *)((char *)this + 0x30)` 6, reference locals 18, an `it = &m_items[2]` pointer
   18, items for [2] only 11, mixed member/pointer stores 12-25); 0xC9870 (explicit CVec2 result, pivot
   temporary, const& off: all 6; the CONV_STACK pins on text and c are not needed: without them still 6);
   0xD6250 (`((CTextBank *)g_game.textBank)->strings[id]` with g_game in the driver: 6, no change);
   0x158120 (while form 28, `courses[i]` 19, count local 65, start local 6, courses before the id call
   136). 0x137F50 not retried (13 kB; its note lists 12 neutral forms).

## esc138: block-level matching, eighteenth batch (score 6-7 near-misses)

Report build/reports/esc138.txt; scratch build/agent_esc138/ (s*.txt specs; mkmulti.py applies several
old/new snippet pairs per variant, for a change that touches two places). +3 MATCH (0x106150, 0x99E20,
0x1CB480), none lost.

1. **A store (or a neighbouring read-modify-write) that the scheduler moves past independent work: write
   it through a pointer local.** This is esc134 rule 3 / esc135 rule 3 / esc136 rule 2 made general, and it
   works in both directions. A store through a pointer local stays where it is in the IL; a plain member
   or global store is free to move, and the scheduler moves it.
   - CPlayerCar::Func_106150 0x106150 (7 -> MATCH): the game stores the second `m_212 = 0` after the
     `m_flags1353 |= 0x1F` byte store, but ours hoisted it above the `or`. `unsigned char *flags =
     &m_flags1353; *flags |= 0x1F;` matches. So does `char *p212 = &m_212;` taken earlier, with `*p212 = 0`
     in the old place. `((char *)p160)[0xB2] = 0` scores 1; `v->m_212` (another view) stays at 7.
   - COnlineScreen3ABECC::Func_99E20 0x99E20 (7 -> MATCH): the game loads g_fe_557838 below OrMid's byte
     store, but ours hoisted the load two instructions higher. The fix is OnlineScreenAccept written out
     with `float *timer = &g_feScreenTimer;` as its first statement and `*timer = g_fe_557838;` in place of
     the store. The pointer is on the timer store's destination, not on the load: a `const float *` to
     g_fe_557838 scores 8, and moving the tail statements around scores 7-31.
   - PoolElemInit 0x1CB480 (7 -> MATCH): the game stores m_16c (the Rw1F9050 result) before g_onlineAlloc's
     two pushes, but ours put it after them. `int *effectsOut = &elem->m_16c; *effectsOut = Rw1F9050(...)`
     matches. So does `float *f = &elem->m_15c; f[0] = f[1] = ...`, which puts the two float zeros
     through a pointer instead. A table local or a function-pointer local scores 14-25.
   Limits: the pointer has to cost no register. Where the pointer stays live (CB3HUDTimer::Refresh
   0x5A640: `float *shown = &m_shown` at any position scores 81; 0xCFDE0's `UTF16 **pcc` scores 26), the
   rule does not apply. Pointer locals on the destination of a vector copy do not reorder loads
   (FxCrashSparks 0x186D50: 6).
2. **Left as found** (new negative results; each note keeps the older list): 0x5A640 (the m_shown store
   one instruction early; a float `rem` local, the store between `text[]` and _snprintf, a 1/60 split: all
   6, and the source order has no effect); 0x186D50 (the vel/pos movaps order: `CVec4 x = ...` copy-init
   105, declarations first then vel 26 (the load order is right but XMM0/XMM1 swap), pointer locals on the
   source or destination 6, `length` first 66); 0x89A20 (the down-arm movzx register: chained `m_68 = m_0c =
   row`, `l->pos = ++row`, member `m_0c++` 7-20); 0xCFDE0 (the loop-head add: assignment inside the compare
   59, `cur + 1 == D0` 8, `D0 - 1 == cur` 38, pointer locals 26-32); 0x101790 (EAX/ECX/EDX rotated; the
   +0x210 byte read as uchar, bool, a NET_FIELD index or `== 0`: all 7); 0x9EE60 (the m_state cmp vs the dt
   load; a timer pointer in both arms 90, one update through a pointer 12, the state through a uchar* 6);
   0x26C20 (session EDX vs EAX: the driver call written like the game's 0x675F5 site
   (`g_session->+0x1B8` as `this`) without PIN_METHOD gives 9 (vtable in EDX); with the pin, 7; pointer
   locals on the mode slot, m_51 or b2E21E: 7-9).

## esc139: two R9 declaration swaps landed (ButtonAPressed, SetupAnchoredRect)

Both are the esc99 rule (game sets up the EAX argument before the ECX/EBX one at most call sites =
the EAX parameter is declared after the other), applied to shared declarations:

- `CInput::ButtonAPressed` 0x179D0: `(char player, bool edge)` -> `(bool edge, char player)`. The game's
  0x8DB53 site loads `or al,0xff` (player) before `mov ebx,1` (edge). 0x8DA30 6 -> MATCH (sv67_09 had
  measured it). The three gamemodes_007 sites (0x2533F, 0x2663C, 0x2700F: `mov bl,1; mov esi,g_input`,
  player from a register) set up nothing in AL, so they say nothing about the order and stay as they
  were. gamemodes_007.cpp was owned by another agent, so it keeps calling a transitional
  `(char player, bool edge)` overload (declared in input.h, a one-line forwarder in game_002.cpp, no
  FUNCTION annotation); overload resolution picks it for `(p, true)` / `(0, true)` and the real one for
  `(true, 0)`. Remove it once those three calls are swapped.
- `CFeSpriteDef::SetupAnchoredRect` 0x1C32C0: `(size, pivot, data, anchor, colour)` -> `(pivot, size,
  ...)`. 7 of 10 game sites set EAX (size) first: 0xA83A3 `mov eax,0x405878; lea ecx,[esp+0x18]`,
  0xBADCA, 0xA822F, 0xA8C5E, 0xCDC07, 0xD27CD; the other three (0xECA74, 0xECBD1, 0xECEAE) load ECX from
  `[ebp+k]` early and are hoisted (the esc99 exception). 0xA8330 6 -> MATCH with its plain body (an
  inline copy of Func_ED090 was not needed: 6 without the swap, MATCH with it). Measured neutral:
  widgets_007 (0xED090 MATCH kept; 0xECA20 263, 0xECB60 119, 0xECE60 0-insn-diff unchanged). The
  stand-ins must be swapped with the declaration: the register a stand-in parameter gets follows its
  use in the body, not its position (with only the call sites swapped and the old stand-in, 0xED090
  went to 121). The definition 0x1C32C0 (NONMATCHING, register roles) moved 22 -> 24 in its own TU.

## esc140: block-level matching, nineteenth batch (score 6-14 near-misses)

Report build/reports/esc140.txt; scratch build/agent_esc140/ (s*.txt specs for build/agent_esc138/mkmulti.py).
+2 MATCH (0x1CD800, 0x279C0), none lost.

1. **A switch case that ends `test ...; jmp <other case's jne>` = that case leaves on its own condition
   (`continue`/`return`), not by setting the flag the other cases set.** CVoiceSlotPool::AllocStream
   0x1CD800 (8 -> MATCH): cases 0/1/3 set `busy = RwSoundHandleBusy(h) != 0` (the game's `setne al;
   test al,al; jne next`), case 2 is `if (s->paused) continue;`. Its own `test [esi],8; jne next` is
   cross-jumped onto the busy test's `jne`, which is the game's `test; jmp`. With `busy = true` in case 2
   (or `busy = s->paused`) the case gets its own `je`/`jmp` pair (8, or 27-29). The used-bit test that
   follows is `s->used <= 0` on the unsigned 1-bit field: that gives `test [esi],1; jbe`, and `!s->used`
   gives `je`. Each half on its own scores 3 or 9.
2. **A dead push/pop of a callee-saved register around a body that never uses it = an inlined helper
   called with a constant, whose dead arm used the register.** SModeSlot::Release 0x279C0 (11 -> MATCH;
   the game pushes EDI and never touches it): the "out" block is SetModelOut 0x18CB60 (vehiclemodel.cpp)
   inlined with on = false. A TU-local `static __forceinline` twin with the WHOLE body, including the dead
   `if (on) { m_19d0 = CVec4(_mm_setzero_ps()); m_planner.Reset(); return; }` arm, matches. The twin
   without that arm, or with only the call in it, stays at 11, so the register comes from the CVec4 store.
   The dead arm's call still needs a symbol for the link (a CAIPlanner::Reset stand-in in the driver).
   This was esc5's "an EDI use the optimiser deleted", now with its cause.
3. **The order of a scalar store among a local struct's member copies follows the statements.**
   CTrackAudio::Func_151B70 0x151B70 (14 -> 8): the game stores `active = 0` between pos.y and pos.z
   (the z load comes first, the store comes after). Writing `active = 0;` between the y and z copies gives that.
   Its sibling 0x151D30 takes 0x151B70's `const CVec3f &p = racer->m_pos` form (26 -> 20).
4. Left as found, with new negative results (each note keeps the list): 0x1B4CF0 (wait ECX/EDX tie:
   `WaitIO(mode == 0)` 134, bool wait 126, `wait != 0` 57, int wait 6), 0xA0BF0 (the tail's `lea edx,[eax-1]`
   / `add ecx,edx`: 17 forms incl. a CFeListPos view, 7 or worse), 0x188CF0 (push ESI placement: the owner
   chain as a forceinline helper under inline_depth(1) with Normalise behind a forceinline wrapper still
   12), 0xEEFD0 (four list-shaped Free twins: `(layer<<4)+4` is always hoisted whole, 16), and the stop tail
   of 0x151B70 (`mov edi,eax` copy: by-value/ref/member helpers, getters, early returns: all 8).

## esc141: strength-reduced loop bases, a dead float home, the help-bar text local

Report build/reports/esc141.txt; scratch build/agent_esc141/ (s*.txt snippet specs for
build/agent_esc134/mkvar.py). +2 MATCH (0x85440, 0x125BF0), 0xADFE0 84 -> 52, 0xC1630 21 -> 20, none lost.

1. **The base register of a strength-reduced loop follows the source's pointer variable.**
   C_vt_003B1188::Reset 0x125BF0 zeroes five CVec4 per part (+0xD40..+0xD80, stride 0xC0); the game keeps
   `lea eax,[esi+0xD50]` and stores at `[eax-0x10]..[eax+0x30]`, then `add eax,0xC0` BEFORE `inc ecx`.
   `CVec4 *w = this + 0xD50 + i*0xC0; w[-1..3]` or `w = this + 0xD40 + i*0xC0; w[0..4]` (and struct/CMatrix
   element shapes) all give base +0xD60 (23); `char *b = this + i*0xC0` with absolute offsets
   `b + 0xD40..0xD80` gives +0xD50 but `inc ecx` first (6); the same `char *b = (char *)this;` declared
   before the loop and stepped in the loop (`b += 0xC0, i++` or `b += 0xC0;` at the end of the body): MATCH.
   A pointer walked from an earlier declaration (`w = this + 0xD50; w += 12`) is worse (37-44). So: a
   pointer IV you step yourself gives the game's add-before-inc order, and the base the compiler picks
   follows where the walked pointer points (`this`) plus the smallest offset that VC centres from.
   The same function's wheel loop: `void **p = this + 0x894;` declared before `for` puts its `lea` above
   the loop guard's `jle`; the index form inside the body with an if/else store
   (`void **p = this + 0x894 + i*0xC0; if (i < 2) *p = A; else *p = B;`) puts it after, as the game does
   (14 -> 6; the indexed ternary is 35).
2. **A float local passed only as a stack argument in a realigned frame can get a dead store to its frame
   slot; copy it as its int bits.** C_vt_003ABFE4::Activate 0x85440 (`and esp,-8; push ecx` frame):
   `float width = g_fe_56C238; ... Setup(.., width, ..)` emitted `push edx` plus `mov [esp+0x2c],edx`
   (the game: push only). `const float`, a `const float &`, a pointer read: the same 4. Reading the global in
   the argument list moves the load below the item stores (16). `int widthBits = *(int *)&g_fe_56C238;
   ... *(float *)&widthBits`: MATCH.
3. **The help-bar block (`g_fe_46889C` text/list stores before SetHelp 0xCA090): the text is read into a
   local before the stores, and stored between pos and count.** The game loads `strings[k]` into EAX before
   `mov word [0x4688A0],bx` (pos) and stores the text after it. `const unsigned short *help =
   g_textBank->strings[k]; g_fe_46889C.list.pos = 0; g_fe_46889C.text = help; g_fe_46889C.list.count = 1;`:
   0x85440 15 -> 6, OnlineListOpenOn 0xADFE0 84 -> 52 (its part (a)). Pointer locals on the text or the list,
   and the other two orders, are 15-29. The same block appears in about 10 more TUs (`grep -rln
   "g_fe_46889C.text = g_textBank" src`); untried there. In 0x85440 the list count store also needed its own
   pointer (`unsigned short *count = &v->m_list.count; *count = 2;`, esc138 rule) to stay after pos.
4. Left as found, with new negative results: 0x1B3150 WStrCmp (loop rotation: `c != d` then ternary,
   eq-continue, result+break, two pointer locals, a `while (*a && *b && *a == *b)` loop: 35-98, index form
   22 stays best); 0xD1E10 (the case 6/default tail: f computed in a nested `if (type == 6)` inside
   default 145, a `g` local per arm, a forceinline Rows helper, `2.0f * g` operands: all 19);
   0x6D9C0 (ebx pushed before the `jl`: a switch with case 3 / case 0-2 21, `!(result < 0)` 21,
   `result < 0 || result > 3` early return 33); 0xC1630 (h between the first copy's hi load and store:
   h after the first copy 20, componentwise first copy 107+, h at the end / A8 first / A8 pointer 44-60;
   the pivot*size y operands: `pivot * size` 20, `CVec2(size.x, size.y)` 25, per-component with a size
   pointer 76-80); 0x1270D0 (a `const CMatrix *m = m_matrix` local scores 16 but moves `a` from EAX to
   ECX, a convention change, so not kept; frac pointer, frac in `local`, a diff local, `.v` assigns: 21);
   0x242E0 (the racer param loaded at entry: the game nests one push per guard level; the racer tests as a
   separate nested `if` (one or two levels) 25, an `if (CRacer *r = racer)` copy 29).

## esc142: the help-bar form across frontend/screens; the shared SetHelp stand-in's convention

Report build/reports/esc142.txt; scratch build/agent_esc142/. No new MATCH; 9 of 14 assigned improved, none lost.

1. **Check the SetHelp 0xCA090 call's register set-up before tuning the help-bar stores.** The shared
   `SS_CA090` stand-in in harness/frontend/screens/screen_standins.h (body: `help->text + ... + this` in one
   expression after a clobber) came out as this=EDI, help=EAX in the screens_002, C_vt_003ABEDC,
   C_vt_003ABEE4 and C_vt_003ABF44 builds (the game: this=EAX `mov eax,0x550c38`, help=EBX
   `mov ebx,0x46889c`). The body of C_vt_003ABE9C.drv.cpp's own stand-in (`this` used first and dead, help
   used last after two clobbers) gives this=EAX, help=EBX; it is now the opt-in `SS_CA090_HELPEBX` branch of
   the shared stand-in (the default branch is unchanged for the other drivers, online_003 among them). On in
   seven drivers: 0x80290 180 -> 59, 0x77DC0 185 -> 96, 0x722C0 97 -> 62, 0x74750 204 -> 171, 0x7BE00
   156 -> 149, 0x71000 151 -> 145, 0x72810 123 -> 122, 0x82350 205 -> 202, 0x74C60 956 -> 952; no other
   function of those TUs moved. In two TUs (C_vt_003ABEDC 0x72810, screens_021 0x82350) it gives this=EAX
   but help on the STACK (`push 0x46889c`), still not the game's: the game re-zeroes EBX after the call
   (`xor ebx,ebx` at 0x7289E), i.e. the original SetHelp does not preserve EBX; keeping `this` live to the
   end of the stand-in made both worse (131, 204). Open: a stand-in that clobbers EBX.
2. **The help-text local (esc141 rule 3) helps where the game loads the text first, and not elsewhere.**
   With the right convention it took 0x813B0 32 -> 28 (its help block now matches), 0x722C0 62 -> 54 (the
   game stores text BEFORE pos there, `mov [0x46889c],eax` ahead of `push 0x4688a0`; the local form gives
   that too, the block is down to two temp registers), 0x87DE0 128 -> 115, 0x80290 59 -> 53,
   0x71000 145 -> 128 (moviegains: it already stored pos, text, count but read the text inline).
   It made 0x72810 193 (it lost the `and esp,-8` frame), 0x7BE00 150, 0x74750 177 (pos, text, count with a
   text that is already a local `b`) and 0x82350 204 worse: reverted. So try it per site, keep by score.
3. Help blocks with the constant `kFeBlankText` (C_vt_003ABE4C 0x707E0/0x70400/0x6FDA0, flow_003's
   OpenSaveFlows in 0x64580) already match block for block; those functions differ elsewhere (0x707E0: the
   SetHelpOne `b` bool/int merge item; 0x64580: epilogue tail duplication).

## esc143: the help-bar form across frontend/online; SetHelp's help on the stack is the caller's alignment

Report build/reports/esc143.txt; scratch build/agent_esc143/. +2 MATCH (0xB3020, 0xADFE0), 6 more improved, none lost.

1. **SetHelp 0xCA090 taking help on the stack (`push 0x46889c`, stand-in `push ebx; mov ebx,[esp+8]`) is
   R7d: the SetHelp caller is reached from an aligned driver frame.** COnlineScreen3ABE34::Activate 0xB3020
   (no `and esp` frame of its own) was called from the driver's `ONL_ALIGNED_FRAME` AlignedHelper. With
   `SS_CA090_HELPEBX` (esc142) and the call moved to the plain HarnessEntry, plus esc141's help local in the
   source: MATCH (70 -> 0; each of the three alone or in pairs 31-64). The game's per-arm `xor ebx,ebx`
   (EBX re-zeroed after the call and in both arms of the entry `if`) came right with it, so esc142's "the
   original SetHelp does not preserve EBX" reading is not needed for this case: EBX holds help at the call
   and the zero register is rebuilt after it. Not solved for FeStatsScreenStart 0xB4770: the game has an
   EBP frame without `and` (an aligned callee, R7b), so it must stay under ALIGN_PROVIDER; without it 98,
   without SS_R7B and with a second plain SetHelp caller both unchanged (76).
2. **The help-text local helped at every online site tried** (esc141 rule 3): 0x97B40 25 -> 2 (the game stores
   text BEFORE pos there; text-first and count-pointer forms stay 25, the local with pos, text, count gives
   2; it also fixed the next block's ReportPlayer register order), 0xB3020 (above), 0xB4770 108 -> 76,
   0x98E80 132 -> 125, 0xA52F0 154 -> 129, 0x9C360 195 -> 181, 0xA9590 234 -> 199. 0x977D0 (132) and
   StartConnect 0x962C0 (94; its block is the TU-local ShowHelpOne inline) unchanged: their differences are a
   hoisted zero register.
3. **A join flag that only selects a tail block: test the status value itself.** OnlineListOpenOn 0xADFE0's
   lobby-tracker tail: `bool started = true; ... if (status != 1) started = false; ... if (started) {..}`
   inlined a second epilogue (52); `started = status == 1` gave setcc (30); `int status = 1; ... status =
   lobby->GetRequestStatus(); ... if (status == 1) {..}`: MATCH (the game's single shared epilogue after the
   state=3 block, the failure arm laid out at the end).
4. **A CFeTextScale (CVec2 without constructors) member written from a CVec2 temporary** gives the game's
   `movss [ebp-8],xmm1; mov edx,[ebp-8]` int copies and its EBP frame: `*(CVec2 *)&caption->textScale =
   CVec2(1.0f / size.x, 1.0f / size.y);` (0xB4770 118 -> 109 before the help changes; per-component 118).
5. 0x98E80 (OpenOnlineScreen98E80, `void *volatile request` param): a `SLobbyCreateParams *p = params;`
   local for the tail with the PAL flag read into a bool first and `*(char *)&p->m_params[3] = 0;` 125 -> 72
   (the game holds request in ESI there and reloads it from [ebp+0xC] only in the NTSC arm).

## esc144: block-level matching, twentieth batch (score 16-32); the SetHelpOne bool merge item

1. **A rotate written as one expression folds the game's redundant `and 1`.** UpdateFlash 0x16A8C0: game
   `mov edx,ecx; and edx,1; shr ecx,1; shl edx,0x1F; or ecx,edx`, then `test byte [m],1` and an immediate
   `mov byte [..],1`; `m = (m >> 1) | ((m & 1) << 31)` (and `% 2`, `(m << 31)`, a signed copy) gives
   `shl edx,0x1F; or edx,ecx` and the 1 kept in CL (26). Three statements MATCH:
   `unsigned bit = m & 1; m >>= 1; m |= bit << 31;`.
2. **The esc107/esc138 pointer-store rule fixes a whole inline reset block.** CGearbox::Init 0x1214A0 calls
   the header inline ClearState twice; the game stores 54,58,5C,60,40,6C,68,74..80 (the second copy
   5C,60 first), ours sank 74..80 above 54/58/40 in the second copy and loaded m_38 after the xorps in the
   first. ClearState with the four zeros through `int *z = &m_74; z[0] = .. z[3] = 0;` (carview.h) fixes
   both copies: 32 -> MATCH. Writing the floats or m_40 through a pointer instead: 31, 22.
3. **A stand-in that must give a caller's param EBX: copy the real callee's register footprint, not
   recipe 5.** OnV21 0x26A70 (16): the game's Func_111750 never writes EBX or ESI (racer=EBX, mgr=ESI
   direct) and keeps two own values in EDI/EBP across its calls. Stand-in: two int locals read before the
   first opaque call and used after the second (they take EDI/EBP), racer and mgr used after both calls,
   mgr three times so it takes ESI (two uses: mgr=EDI, 23). Plus the caller's CVec4 in a forceinline
   helper (esc44; without it 27): MATCH. harness/gamemodes/gamemodes_007.drv.cpp.
4. **R9 on a single site** (0x101C90 32 -> 30): RemoveEntry 0x101080 set up `mov eax,e; mov ebx,ring` in the
   game: declared (ring, e); RemoveEntry keeps its MATCH. **A field read twice in different widths**
   gives the game's `mov eax,[f]; cmp eax,-1; ...; mov cx,ax` copy: `*(int *)(b+0x5DC) == -1 ||
   IsStampNewer(e, *(unsigned short *)(b+0x5DC))` (an `int old` local loads straight into ECX): 28 -> 20.
5. Counters updated through one `int *c` (ScoreTakedownEvent 0x197A20): 28 -> 6; the game's ESI for
   `[588]+1` and the `mov eax,edx` copy for the max appear only with the pointer.
6. Negative: the unrotated loader wait loop of 0xD9730 (pointer test, pointer store, SFeLoaderData view,
   for/break/continue; `#pragma optimize("s", on)` 160) and the MeasureFeText 0xF67B0 tail (5 forms, all 29).
7. **Merge item, not applied: SetHelpOne's and SetHelp's `b` turn bool together.** SetHelpOne (0xC9F10)
   with `bool b` alone MATCHes 0x707E0 (`xor cl,cl`) but loses 0xC9F10 itself: it passes b on to SetHelp
   (declared `int b`) and gains a `movzx ecx,cl` the game does not have (it pushes ECX raw). SetHelp's
   stand-ins in harness/frontend/online/* (7 files) must change in the same step.

## esc145: per-arm screen exits; where a deleted alignment double sits; source-invariant ties

Report build/reports/esc145.txt; scratch build/agent_esc145/ (gen.py / genh.py / gen3.py build tryfn
variant files from a shared prefix, tail or core plus small per-variant pieces).

1. **Screen exits with a common prefix are written per arm.** When both arms of `if (m_mode == 1)` set the
   exit result and then share the flag/timer/phase stores, the game's source is each arm doing its own whole
   exit (`if (m_mode == 1) { result = 0x25; flag = false; timer = g_fe_557838; phase = 3; StartSound(); } else
   OnlineScreenBack(3);`); the compiler merges the common stores above the branch itself. Hoisting them by
   hand with a `mode` local keeps the mode in a callee-saved register (0x97B40: EBP vs the game's EAX, 2).
   Per-arm forms: 0x97B40 MATCH (back path), 0x97E30 MATCH (accept path, arms = 0x25 exit /
   OnlineScreenAccept()). A timer local read before the `if` gives 6, the flag store outside the `if` 14.
2. **A CONV_ALIGN_NEED that serves the caller can live on any of the caller's stack-argument callees.** In
   C_vt_003ABE04, Slot0 0x97AF0 realigns (`and esp,-8; push ecx`) because one of its stack-`this` callees
   (PollList / PollDone) needs an aligned stack; the deleted double sat on PollDone and changed PollDone's
   own code (15 with the right body, 0 without). Moved to PollList, which it does not change: Slot0, PollList
   and PollDone all MATCH (TU 2/6 -> 4/6). PollPrompt (this in ESI, no stack args) being NEED does not make
   Slot0 realign. When a CONV_ALIGN_NEED function is a near-miss, try it without the macro and move the
   macro to a sibling callee of the same aligned caller.
3. **Source-invariant this batch (do not re-try the forms):** 0x3A3C0 (`mov ecx,0x63` / `lea edx` order: the
   d3d8.h dispatcher `D3DDevice_SetVertexShaderConstant(3,&v,1)` with a NotInline stand-in, a float[4],
   a pointer local, `&v.x`, a ternary x: all 6); 0x1544C0 (m_5e0 load vs mulss: swapped operands, a stream
   reference, a scale local or pointer: all 6); 0xECA20 (root push vs [ebp+8] spill: layer local 6, root
   first / direct read / flags first worse); 0x151B70 stop tail (`mov edi,eax` copy: slot reference + cast,
   assignment in the condition, a CVoice* test, a sound local: all 8); 0x14E780 flag/type ECX/EDX (a type
   local, a pinned flag/pos copy, labels at the end: 9; the driver call shaped like 0x183E1C's `movsx edx;
   xor cl,cl`: 9); 0x11A8F0's 0x1390/0x1430/0x1440 are floats (0x1440 is the slide blend), but float-typed
   copies go through XMM (19-29): keep the int copies. 0x16FCD0 zero-store forms (a then chained b/c 20, a/b
   chained then c 11, a zero local / comma / k after: 9; chained a=b=c plus a re-store of a: 6).

## esc146: SetHelpOne/SetHelp `b` as bool in one step (esc144's merge item)

The game's `CB3HelpBarComponent::SetHelpOne` (0xC9F10, b=CL) forwards `b` to `SetHelp` (0xCA090, b on the
stack), which forwards it to `CFeHelpBox::Setup(text, bool, bool, float)`. All three take bool. esc144
found that SetHelpOne alone as bool matches its caller 0x707E0 (the game's `xor cl,cl`, ours `xor ecx,ecx`
for an int) but costs 0xC9F10 itself a `movzx ecx,cl` before the push to an int SetHelp. esc146 changed the
whole chain together: the declarations in include/frontend/C_vt_003AB4C0.h, both definitions in
src/frontend/widgets/C_vt_003AB4C0.cpp, and every harness stand-in (the two SS_CA090 bodies in
harness/frontend/screens/screen_standins.h, 9 driver-local SetHelp bodies in frontend/{flow,online,screens},
4 SetHelpOne bodies). The ~55 call sites all pass a constant and needed no edit (`0` converts to false).

Result (incremental progress.py, 179 TUs rebuilt, compared per function against the saved ledger): 0x707E0
MATCH (1 -> 0), SetHelpOne 0xC9F10 kept MATCH, SetHelp 0xCA090 43 -> 24 (its raw push of b to Setup now
agrees; left: the inlined AddChild colour stores and `mov al,1`, i.e. SetHelp returns bool, another
all-stand-ins step), no other function changed status (2910 -> 2911).

Rule: when a narrow parameter is forwarded, type the whole forwarding chain at once; a half-converted
chain moves the widening `movzx` from one function to the next and hides the fix.

## esc147: a callee's store through a plain pointer kills the caller's forwarding (Jitter's `int *seed`)

Report build/reports/esc147.txt; scratch build/agent_esc147/ (t.sh: scores of a scratch copy of the TU with a
scratch driver, a015.cpp; dlldis.py: disassemble a function of build/ltcgfull/game.dll).

The blockscan cluster `fmul mov mov mov fild test jge` (11 functions of audio_015) is the sample-rate read
`(float)params.m_sound->m_data->m_sampleRate` after `Jitter(0.1f)` (0x14A6B0). The game reloads `params.m_sound`
from its stack slot (`mov ecx,[esp+N]`, the first of the three movs); ours kept the FindBankSound result in a
callee-saved register (EBP/EDI/ESI) and read through it.

**Cause: the callee's mod set, not the caller.** Probes in a scratch copy (0x14F3E0):
- params escaping earlier (`g_probeEsc = &params` before FindBankSound, or `g_probeFn(&params)` passed to an
  opaque function before FindBankSound or after Play): still forwarded. `SOUNDCORE_PLAY_NOESCAPE`: much worse.
- the caller's `this` from an unknown pointer (`ta->` instead of `g_trackAudio.` in the driver): no change.
- Jitter writing a plain global (`g_probeInt = 0`): no change. Jitter writing through an unknown pointer
  (`*g_probeP = 0`): 0x14EEA0, 0x14F130, 0x14F3E0 MATCH.
- Jitter's own generator step through `int *seed = &m_randA;` (seed[0], seed[1]) instead of the named
  members: the same three MATCH and **Jitter still matches** (its code is identical). Also `(int *)((char *)this
  + 0x520)`: identical results.
So LTCG summarises a member store `this->m_randA = ..` as a write to that field (field-typed: it cannot hit
a CSoundParams field of an escaped local), but a store through an `int *` as "may write any escaped object":
every caller then has to reload the escaped `params.m_sound` after the call. The callee's source form decides
the caller's code; the full LTCG link (build/ltcgfull/game.dll, 0x1002bf90) forwarded too with the member form.

Other forms the members needed once the reload was right:
- `float rateScale = Jitter(k) * pitch; params.m_frequency = rateScale * (float)rate;`: the game's
  `fmul st(1)` / `fstp st(0)` product (one expression gives `fmulp` and a late `fmul [pitch]`). 0x14FC80,
  0x14FE60 MATCH.
- `#define SOUNDCORE_FINDBANK_NOGL` in the audio_015 driver: the FindBankSound stand-in calls a .nogl.cpp
  helper (the real 0x1C99D0 calls non-LTCG 0x244A20), so callers spill the x87 pitch before the out-of-line
  CgsSoundParams ctor as the game does.
- One `Play(&params)` after `if (replay) {...} else {...}`: the compiler duplicates the call and epilogue into
  both arms by itself; two Play calls in the source hoist the shared `mov esi,player; lea edi,params` above the
  branch and push EDI in the prologue (0x14EB00 62 -> MATCH, 0x14ECB0 12 -> MATCH).
- The volume as a multiply per arm (`if (flag) v = a * level; else v = b * level;`): `(flag ? a : b) * level`
  is sunk past the ctor call; per arm it is computed before the pitch (0x150480 18 -> MATCH). With
  `m_volume`/`m_20` stored before FindBankSound and a `jitter` local: 0x150040, 0x150260 77 -> MATCH.

Results: audio_015 21 -> 31 of 48 (progress.py; nothing lost). 0x14F690 276 -> 139 (its two in-line generator
steps through the same seed pointer: 142 -> 139; left: the in-line step's register choice and a [voice+0xC]
reload), 0x14D2C0 132 -> 122, 0x14E510 156 -> 145, 0x14DDF0 474 -> 455 from the Jitter change alone.

Rule: when the game reloads a local struct field after a call that ours forwards across, look at what the
callee writes: a store through a plain pointer (not a named member) in the callee is what makes LTCG assume
the call may modify the caller's escaped locals. Check the callee still matches with the pointer form.

## esc148: the ClearAhead block (`movzx lea mov and add cmp je`): an unsigned short counter decremented first

The blockscan cluster "movzx lea mov and add cmp je" (15 blocks in 9 functions) is one inlined function:
CRoadTrack::ClearAhead 0x173C60 (MATCH, ai_016.cpp), the "no type-5 node in the next `count` nodes" walk
over 10-byte road nodes:

    movzx eax, cx / lea eax,[eax+eax*4] / mov al,[nodes+eax*2+3] / and al,7 / add edx,0xffff / cmp al,5 / je

Its source form is `while (count != 0) { count--; if ((nodes[from].m_flags & 7) == 5) return false; from++;
if (from >= m_count) { if (!m_loops) return true; from = 0; } } return true;` with `unsigned short count`.
Two details make the block:
- `add reg,0xffff` is an `unsigned short` decrement; a `short` counter gives `dec reg` in the same slot
  (race_001 FlowRouteHasType5 had `short ahead`: 0x165FA0 165 -> 63, which also removed the ESI-held
  constant 6 its note blamed).
- The decrement sits between `and` and `cmp` because it is the first statement of the body. A
  `do { ... } while (--n)` puts it at the loop bottom (0x15EF20 CChaseState::Setup had that: 79 -> 71).
  With a constant count (1 at every call site) the entry test folds away and `mov edx,1` precedes the block.
- Where the game shows the whole loop, the source is ClearAhead (inline copy or call), not a single
  `(flags & 7) == 5` test, even with count 1 (same semantics, different code): UpdateCurrentSegment
  0x176290's lane hop 1227 -> 1169 with ClearAheadInline. CalculateEdgePosition 0x177B90 has two expanded
  copies too (0x177CB4, 0x177DA0), but its EdgeNodeClear with the full loop scored 858 -> 896 (its walks'
  loop shape is still wrong: the game's loop is not rotated), so it keeps the one-test form for now.
- Inline vs call per site: the game mixes them in one function (AILaneAfter 0x178B80 calls ClearAhead
  for the peeled first step, 0x178BEF, and expands it in the loop; 0x16D420 calls it 5 times and expands
  it 3 times). Write each site as the game has it: AILaneAfter rewritten that way (first step peeled, the
  pass-through as `*out = *at` for the game's `and esp,-16` frame) 315 -> 192.

In CB3AICar 0x170B30, ai_014 0x16F6C0/0x16D420, ai_016 0x1742F0/0x178B80 the block already had the
game's shape; their remaining differences in it are register names (counter in ESI/EDX vs the game's
EDI/ESI) from the rest of the function, plus layout in 0x16D420/0x1742F0 (the copies exist in ours at
other offsets).

## esc149: a register `this` set up last = a member function; one source-invariant free-list tie

Block batch of ten score-4 near-misses (plus 0x97EE0 at 27). One MATCH plus its two callees:

- **Member call, `this` set up last.** SideFlags 0x173E40 differed only in the set-up of its calls to
  0x174610/0x174680: game `push out; mov eax,ebx; mov ecx,esi; call` (i in EAX first, the view in ECX last),
  ours the reverse with `bool __stdcall AILaneRight0(unsigned short i, CAILaneView *v, CVec4 *out)`.
  R9 (right to left in declaration order) would want `(v, i, out)`, but that declaration moved the callee's
  registers (v=EAX, i=EDX). Declared as members, `bool CAILaneView::Right0(unsigned short i, CVec4 *out)`,
  the callee keeps this=ECX, i=EAX, out on the stack (ret 4) and every call sets `this` up last: SideFlags,
  Right0 and Right1 all MATCH (tryfn). Precedent in the same class: SegLength 0x1748D0 (this=ECX, i=EAX).
  The six other game call sites (sv65_08) were mixed (three ECX last, one EAX last), so read the set-up
  order off the function you are matching, not a vote over all sites, when one of the registers is the
  object. Rule: an ECX pointer param set up *after* a lower-numbered scratch param, with R9's swap breaking
  the callee, is a `this`: make the function a member.
  Merge item: C_vt_003B1204.cpp (0x170B30, one call each) and
  cameratuning.cpp (2 + 2 calls) still call the free forms; they compile against the transitional free
  declarations in include/ai/airoad.h (no address, nothing defines them) and their harness stand-ins.
  Switch them to `v->Right0(i, out)` / `v->Right1(i, out)` (stand-ins too) and delete the free declarations.
- **The free-list push tie (four functions, source-invariant).** 0xC3620, 0xEA640, 0xB5AE0 and 0x1C9DE0 all
  end with the same inlined push `block->next = list->heap->freeList; if (block->next) block->next->prev =
  block; list->heap->freeList = block;`: the game loads the heap into ECX and the head into ECX again
  (`mov ecx,[x]; mov ecx,[ecx+0x10]`), then the final store's heap into EDX; ours EDX/ECX then ECX. Scored
  with tryfn --variants on 0x1C9DE0 (40 instructions): `old` declared at the top, a heap local, next/prev
  copy locals, assignment inside the `if` - all 4; on 0xC3620 the real FreeChildren 0x1C1740 body in the
  driver instead of the stand-in - 4. The matched FeFreeRootSprite 0x1C1610 has the same source but a
  list pointer in ECX, so it never meets the choice. Treat it as an allocator tie until something outside
  the function is found to move it.
- **Head-merged first pushes.** PollPrompt 0x97EE0: both arms of `if (m_mode == 1)` start by pushing
  m_persona and ours hoisted the push above the compare. A `char *rec = g_lobbyRecord;` local used only by
  the first (inlined TagFieldStartString) call makes the arms' first IL differ and the game's per-arm loads
  come back (27 -> 22); rec used for all three calls is worse (40).
- **Callee-side causes found, not fixed.** MeshClosest 0x1309F0 (4): TriProject 0x130700's own body loads
  its stack v0 into EAX at entry so n takes ECX (game v0=ECX, n=EAX; identical live ranges); fix TriProject
  (91) first. FxSub188600 0x188600: all four game call sites set tbl (EAX) then vel2 (ECX) last, but the
  R9 declaration `(vel2, tbl, arg, ...)` scored worse (10 -> 12, FxImpact 4 -> 12), so that order is
  scheduling, not the declaration.

## esc150 (block batch of near-misses)

- **A float constant the game compares from memory without folding is opaque to LTCG.** SnapToGround
  0x1630D0 and SnapToGroundShort 0x1631E0 keep `best = FLT_MAX` in XMM4 from entry and still run
  `ucomiss xmm4, [0x3B172C]` on the no-hit path; with the literal `3.402823466e+38f` (or an `extern const
  float` defined in the /GL driver, which LTCG folds the same way) our build jump-threads the no-hit path
  past the compare (46). Declaring `extern const float g_k3B172C;` and defining it in a harness file built
  without /GL (`harness/camera/cameratuning.fltmax.nogl.cpp`) brought 46 -> 27; a mutable `float` in the
  driver gave the same 27. Rule: when the game compares a register against a .rdata float it also loaded
  that register from, and our build folds the compare away, reference the constant as a `g_k<hex>` object
  LTCG cannot see (rdataconst.h convention; the final link aliases the name to the original address).
  Caveat: 0x3B172C lies inside the LTCG float pool (0x3B1684-0x3B2354), so the game's source probably had
  some other unfoldable FLT_MAX (a value the compiler could not prove constant); the opaque object
  reproduces the code, not necessarily the original spelling.
- **`&g[i]` written in each call vs one pointer local.** The rest of the same two functions (27 -> 0):
  `WorldSectionAt(&g_worldStreams[stream], pos)` and `g_worldStreams[stream].ReadyB(slot)` give the game's
  `imul ecx, ecx, 0x1cc` in place + `lea esi, [ecx + base]`; a `CWorldStream *ws = &g_worldStreams[stream]`
  local gives `mov esi, ecx; imul esi; add esi, base`.
- **A dead store kept by the game = the overwriting store goes through another access path.** Func_86D90
  0x86D90 has `mov word [esi], 0; mov word [esi+2], 7; ...; mov word [esi], bp` (the first store is dead).
  Writing all three through `list` (= `&view->m_list`) lets our build drop the dead store and swap the
  this/list registers (40); writing the last one as `view->m_list.pos = pos` keeps the dead store and the
  registers (40 -> 4).
- **Clamp of a global against a cap: read the cap into a local after the add.** BreakerAddHit 0x17E150:
  `g += n; int cap = Cap(p); if (g > cap) g = cap;` gives the game's `add total, n; mov cap; cmp; store total;
  jle; store cap` with total in the first register (40 -> MATCH). `if (g > Cap(p)) g = Cap(p);` (re-read in the
  store) and `int t = g; t += n; g = t; if (t > Cap) ...` both swap the total/cap registers.
- **float -> signed char store = cvttss2si; float -> unsigned char = x87 + _ftol2.** Func_117F90 0x117F90:
  the steer byte `((signed char *)m_pack)[1] = (signed char)(m_1408 * 127.0f)` gives the game's
  `mulss; cvttss2si` (33 -> 27); the same store into an `unsigned char` field with an `(int)` cast goes
  through `_ftol2`.

## esc151: the SetupTextBox cluster (`movss xmm6; push x7; mov esi,eax; mov [m_30],eax; call 0x1C2790`)

The block differed the same way in 8 online front-end functions: the game pushes the text from EDI and keeps
the panel texture in EBX, ours pushed ESI / held the texture in EDI, and in several a spare EBX cached 0
(`push ebx` for SetupTextBox's last argument, `mov byte [..], bl`).

- **Cause: the sprite variable.** BuildText (include/frontend/textpanel.h, inline twin of 0xEDAF0) wrote
  `CFeSpriteDef *spr = Alloc(...); m_30 = spr; spr->SetupTextBox(...)`. The game writes
  `m_30 = Alloc(...); m_30->SetupTextBox(...)` (the member is store-forwarded, so the bytes look the same:
  `mov esi,eax; mov [0x554990],eax`). With the member form the sprite value becomes a web that wants ESI over
  the whole Alloc-to-call range, and since the text pointer is pushed after Alloc returns, the text moves to
  EDI and the texture copy to EBX, leaving no free register for a 0 constant. With the local, the sprite was
  a short EAX temporary copied into ESI at the call and the text took ESI. One header change: 0xA5EE0 4 ->
  MATCH, 0x98BC0 39 -> 4, 0x962C0 94 -> 33, 0x977D0 132 -> 102. The same form in the written-out copies:
  0xB3840 98 -> MATCH (with a harness fix, below), 0xB3E70 111 -> 95, 0xAA4D0 200 -> 196, 0x9D580 144 -> 140.
  Rule: when the game stores an allocation into a member and then calls through it, write it through the
  member; a local for "the same value" changes which web gets the callee-saved register.
- **A harness global storage too small for the class** (online_standins.h `g_widgetMgrStorage[0x7640]`, but
  m_w7634 sits at +0x7634 with m_panel at +0x764C): the next harness global (0xB3840's g_fe_56F598) overlapped
  it and the harness reported "addresses map inconsistently" (`new X <- orig 0x56f598 and 0x55757c`). Size
  raw storage from the class (sizeof or a bound past the last member). 0xB3840 2 -> MATCH.
- **Data identity: anchor/size statics swapped.** 0x98BC0 passed s_helpAnchor (512,96) as the panel anchor;
  the game passes 0x405180 (64,304) in ESI (anchor) and 0x405188 (512,96) in ECX (size), and the box height
  is size.x - 16 (`movss xmm6,[0x405188]; subss`). The harness flagged it the same way ("orig 0x405188 -> new
  X and Y"). 4 -> MATCH.
- **A char parameter fed from an int global: declare it int.** 0x962C0 pushes `g_language` straight from EAX
  for CBuddyClient::Create 0x1BDA80 (which stores it as a byte). With `char language` our build reused EAX
  for the next argument first and copied the byte with `xor ecx,ecx; mov cl,al`. `int language` (header,
  definition in online_007.cpp, still 12/12) gives `push eax`: 33 -> MATCH.
- PollTermsText 0xA5AA0 178 -> 16: cdecl library stand-ins (LobbySessionGetId, TagFieldSetNumber,
  LobbySessionSend) had picked up register conventions (standinaudit DIFF); `PIN_FUNC` them. The scroll arms
  load `pos` before NumRows and store pos/count after it: `int pos = m_list.pos; int n = NumRows();
  m_list.pos = pos - 1; m_list.count = n;`. Left: the game releases m_w0D80 through the vtable; the
  `CFeWidget *w` form gives the call but a function-wide EBX zero.

## esc152: callee-first on three blocked callers (TriProject, PickOffset, FxSub188600)

No MATCH; one rule, two open ties recorded with what does not move them.

- **One address-taken temporary per dot store.** TriProject 0x130700 expands its dots by hand
  (`TRI_DOT`) and stores each through `_mm_store_ss(&d, x)`. The game re-forms the address before every
  store, `lea eax,[esp+0xc]` / `lea ecx,[esp+0xc]` / `lea edx,[esp+0xc]` in rotation (all dots share one
  slot), where one reused `float d1` let our build keep `&d1` in EAX and copy it (`mov ecx,eax`, +0x147).
  Storing through a fresh block-local temporary inside the macro (`float r_; _mm_store_ss(&r_, ln_); out =
  r_;`, the shape an inlined `float Dot()` returns) gives the game's per-store `lea` (91 -> 82, harness
  physics_002). A `static __forceinline float TriDot()` instead was far worse (412: the function's own
  `#pragma inline_depth(0)` keeps it out of line). Rule: rotating `lea reg,[same slot]` before each store =
  distinct address-taken temporaries sharing one slot, not one variable.
- **Open tie: register pointer param vs a stack pointer param loaded at entry.** TriProject (game n=EAX, the
  stack v0 loaded into ECX; ours v0 -> EAX, n=ECX) and FxSub188600 0x188600 (game vel2=ECX, stack vel1 ->
  EDX; ours vel2=EDX, vel1 -> ECX) are the same tie: the two pointers have identical live ranges, the game
  gives the register parameter the lower scratch register, ours gives it to the stack load. On TriProject
  none of these moved it (scores with the new dots): declaration (v1,n,v2,out) and (n,v1,v2,out) (82; the
  second makes MeshClosest 0x1309F0 9), CONV_STACK order, CONV_STACK_ASM, no pin at all (82-85), v0 or n
  read into a local early or late (82-192), sum operand order (82-98), separate locals for each vector
  temporary (82). MeshClosest stays 4 until the tie moves.
- **PickOffset 0x1A6680: `this` arrives in EAX and is copied to EDI; the game takes it in EDI direct and
  never saves EDI.** The extra `push edi` shifts every stack slot (33 of the stack-slot rows). Ruled out by
  probes (build/agent_esc152/probe.py, `--dump` of a TU copy): the CRandom::Float stand-in (an opaque
  noinline function-pointer call in its place still copies), the driver's second direct call (removed:
  same), and six tail forms (ternary, return local, `k = 0` reset, `<`/`>=`, count local). Removing the
  arms' third Float call does not change it either; removing the tail moves `this` to the stack (different
  shape). The condition chain written as `numLinks == 1 || m_scripted || t >= *pos || rnd * r <= t` with
  `*pos = t` as the then-arm gives the game's block layout (fall-through into `*pos = t`, the loop after;
  208 -> 201).

## esc153: the online text-box cluster, second pass (ShowTextPanel written out and by reference)

- **A written-out ShowTextPanel reads the texture twice.** 0x9A3A0/0x9A8D0 (C_vt_003ABECC) expand
  ShowTextPanel by hand: the header inline is declined there (with it the call stays out of line, 186 vs 223
  instructions). The game's block is `mov ecx,[0x557A34]; ... mov ebx,ecx; push ecx; call Alloc`: two reads
  of g_feTexDict.m_textureId (ShowTextPanel's `root` for the panel, BuildText's own for the box) that CSE into
  one load plus a copy. Writing them as one `texture` local left text in ESI, texture in EDI and a spare EBX
  caching 0 (`push ebx` for the zeros); with `int root = tex; { m_active..; int texture = tex; params..;
  m_30 = Alloc(texture, ..); m_30->SetupTextBox(..); m_34 = 0; } panel = Alloc(root, ..)` the block is
  the game's: 0x9A8D0 82 -> 6, 0x9A3A0 99 -> 28. Rule: hand-expanding a header inline, keep every local the
  inline declares, even duplicate reads of the same global; the copy between them decides the registers.
- **The same data mix-ups as esc151, in another TU.** C_vt_003ABECC had its panel statics the wrong way round
  (0x405300 (64,304) is the anchor in ESI, 0x405308 (512,96) the size in ECX, height = size.x - 16) and the
  pivot is 0x4A2F90, not 0x4A3000 (tryfn's `DATA? WRONG orig 0x4a2f90` line). Fixing those and taking
  `sel = &m_6f0` before the lo/hi loads in case 2: 0x9A8D0 MATCH.
- **A global height passed to an inline is read where the inline uses it: pass it by const reference.** In
  0xAA2F0, 0x98E80 and 0x9C360 the game loads the box height g_fe_56F024 (`movss xmm6,[..]`) after the text
  sprite's Alloc returns, right before SetupTextBox. A by-value `float` parameter of the inline ShowTextPanel /
  BuildText is read at the call, before the Alloc (a call may change the global, so it cannot sink). With
  `const float &a8` the load moves to the use; callers that pass an expression (`s_helpSize.x - 16`, 0x98BC0)
  get a temporary and still load early (MATCH kept). 0xAA2F0 72 -> 64, 0x98E80 72 -> 64, 0x9C360 181 -> 173,
  0xA9590 201 -> 193; no frontend/online MATCH lost.
- **Harness stand-ins that changed a whole function's convention.** ShowJoinProgress 0xAA2F0 took `this` on
  the stack (ret 4) because the ONL_WSTRFORMAT stand-in took dst/fmt/arg1 in EAX/ECX/ESI (standinaudit DIFF);
  the real WStrFormat body (C_vt_003ABE74.wstring.cpp, as the ABE04/ABE34 harnesses do) gives this=ECX and
  128 -> 72. The online_002 / ABE7C harness lacked the R11 SetupPanelEx caller (sv36_05) that makes the panel
  `this` a stack argument (`push eax`): 0x98E80 64 -> 60. The Login stand-in (AC0C0 driver) had `this` on the
  stack (ret 0x10) with Touch() as its only use; a first use of `this` gives ECX: 0xA52F0 129 -> 124.
- Open: dead stores into stack slots the game keeps and ours drops: g_profile into region's home before
  PickRandomTrackInRegion (0x9A3A0, the same in 0x79590), `&name` and `spare[0] = 0` around WStrFormat
  (0xAA2F0 [ebp-0x4C]/[ebp-0x88], 0x98E80 [ebp-0xC]/[ebp-0x48]), two at [ebp-8] before CreateIdentGame
  (0x98E80). Tried for the first: an inline member wrapper on g_profile (by value and const ref), an unused
  `prof = g_profile` local, `region = (int)g_profile` first; none kept the store. These look like
  address-taken (memory-homed) locals of a shape not yet found.

## esc154 (block batch of near-misses): driver call-site count, virtual stand-ins, `a || b` as an int

Report build/reports/esc154.txt; variant files build/agent_esc154/v*.cpp.

- **One driver call site propagates constant stack arguments.** C_vt_003AB5B0::Setup 0xCB470 (count=EAX,
  colours=EDX, seven stack args, ret 0x1C) had the right convention but the game's prologue schedule only
  once the driver called it from two noinline helpers with different pointer arguments (the game has three
  sites, 0x7CC63, 0x817A9, 0x82695): 28 -> MATCH. One helper with a stack-local `ids` array (the game's first
  site) was still 28, so the cause is the single site, not the argument kinds: with one site LTCG knows the
  pointer values (constant globals) and schedules Setup's entry around them. Rule: when the game has several
  call sites with different arguments, the driver needs at least two.
- **A virtual override stand-in gets a register `this` unless its vtable is emitted.** NextSoundtrack 0x84BA0
  calls CB3HeadingComponent::Release 0xC97F0 directly (`mov ecx,0x5509C8; call`); the stand-in, a virtual override
  never address-taken in the harness (no object of the class is ever built), took this=ESI (standinaudit
  DIFF), and the caller kept `&g_widgetMgr.m_w0A98` in ESI for the following SetText instead of reloading the
  constant. PIN_METHOD did nothing: `&C::Release` of a virtual is a vcall thunk. Defining `CB3HeadingComponent
  g_nsPinWidget;` (plus its Slot0) in the stand-in file emits the vtable and pins Release to thiscall: 29 -> 25
  (harness/frontend/screens/C_vt_003ABED4.widgets.cpp). The rest is scratch rotation (EAX/ECX/EDX).
- **`test al,3; jne; xor eax,eax; jmp; mov eax,1` = an int-valued logical or.** CRoadNode::Init 0x1A5680 stores
  that 0/1 into a byte. `(f & 3) != 0`, a switch, `? 1 : 0`, if/return helpers all give `and al,3; neg al; sbb
  eax,eax; neg eax`; `(f & 1) || (f & 2)` (the compiler merges the two tests into one `test al,3`) gives the
  branchy form; as a bool it materialises `xor al,al / mov al,1` (8), as an int (helper return, int local or
  `? 1 : 0` around it) `xor eax,eax / mov eax,1`: 34 -> MATCH.
- **Array element written at each use vs a pointer local.** CGraphicsManager::SetView 0x2F380: the game's
  `lea esi,[edx+edi]` (edx = view*0xA0) with +0x90 folded into each field displacement (`[esi+0xF0]`) comes from
  `((SGmViewSlot *)(self + 0x90))[view].field` written out at every use; `SGmViewSlot *v = &arr[view]` and an
  array-pointer local `views[view].field` both give `lea esi,[edx+edi+0x90]` (36 -> 17).
- **A constant sub-expression the game computes first = a named vector local.** CB3HUDCrashCombo::UpdateTransition
  0x4EF50 computes `kLetterboxBottom - 32` before `t * 0` and `height * t`; `CVec2 base(0, bottom - 32)`
  declared after the fade flip, with `p.x = t * 0; p.y = height * t + base.y` gives the order (26 -> 16; left a
  pure XMM rotation). Declared at the top or before the flip: 31-35.
- Not moved (recorded in the notes): FlowState170_Mode6 0x6E410 (lazy save; the callee 0xA4900 does preserve
  EDI, so it is not a clobber), Func_12E450 0x12E450 (an opaque g_k3A55F8 fixes the second mix's load order
  only, 18), V67 0x24400, CVoicePool::Init 0x1CBE00, UpdateCarParts 0x23DE0 (forceinline detach helper 68).

## callsiteaudit.py (single-call-site specialisation)

Under /GL + /LTCG a function with exactly one call site in the linked program is specialised to that site
(the prologue schedule changes; esc156 showed the arguments play no part, see "esc156: call-site lever results"
below; esc154, 0xCB470 Setup: game 3-4 sites,
driver 1 site, score 28; two noinline driver helpers passing different pointers -> MATCH). `python
tools/callsiteaudit.py` lists every non-MATCH function in `src/` that the game calls from >= 2 direct sites
(`build/map/calls.csv`) while our TU build has <= 1: our sites are the E8/E9 targets in the last built
`build/harness/src__<tu>/case.dll` (symbol from `case.map`; post-inlining, which is what LTCG sees), with a text
count of call expressions in the src file and `harness/<tu>.*.cpp` as the fallback (`via` = txt; over-counts
same-named methods). `game_args` says whether the game's sites pass different push/`mov reg, imm` constants
(`diff`: reproduce them with distinct noinline helpers; `same`/`none`: a second site may still be needed, but
its arguments need not differ). Since esc157 it counts only the pushes the callee's stack arguments account for
(`ret N`, else the caller's `add esp, N`, counted back from each call) plus the `mov reg, imm` within a few
instructions of them, closest write wins; before, the caller's unrelated pushes made identical sites read `diff`
(0x115FC0, 0xEA640, 0x509B0 now `same`). **`pushlate`** is the lever's signature (esc156): YES when the game's
function pushes all its callee-saved registers (ESI/EDI/EBX/EBP, those it pops) before its first conditional jump
and ours (the function in the built `case.dll`) pushes at least one after it, or saves fewer before it than it
restores; `pushinfo` = `game / ours` as `before[+Nlate]`. `--pushlate` lists only at-risk rows that are pushlate
(apply the second-site lever there first); `--pushlate-any` lists every NONMATCHING function that pushes late
whatever the site counts (written to `build/reports/callsiteaudit_pushlate_any.tsv`; the shape has other causes
too, e.g. 0x6E410 FlowState170_Mode6 has game 1 site / ours 2 and still pushes EDI late). 2026-10-17: 1317
NONMATCHING checked, 180 at risk, 10 at risk AND pushlate, 51 pushlate-any. `--dll-dir DIR` takes `case.dll` and
`case.map` from another build directory. Validation: with the pre-fix driver of 0xCB470 built (harness.py on the
src file + `git show 3dfb09e8~1:harness/frontend/widgets/C_vt_003AB5B0.drv.cpp`) the row reads game 4 / ours 1,
AT RISK, pushlate YES, `4 / 3+1late`; with HEAD's driver, ours 2 and `4 / 4`. Output `build/reports/callsiteaudit.tsv`,
sorted by `scores.tsv` score, ~7 s.
**`alignfix`** (esc161 tool work; `--alignfix` lists it, `build/reports/callsiteaudit_alignfix.tsv`) automates the
esc160 rule. It is computed for pushlate=YES rows only (and for any `--va`, to inspect a MATCH). Skipped: our entry
block already saves as many registers as the game's (`ours before >= game before`: 0xA0BF0, 0x6AAC0 shape), game
`alignscan` mode not ALIGNED (MIS / `-`), realign16, or no aligning caller in the game. A game caller aligns when its
`alignscan --callers` row is `A` at the call and it has a realign8/realign16/ebp8 frame, a `push ecx` pad, or is itself
mode ALIGNED (a plain frame, e.g. 0x14D80 for 0x188CF0; such a row alone is flagged `[weak: plain ALIGNED callers
only]` in `alignnote`), or a code function that is aligned takes the function's address (datarefs.csv; 0xFAC70 via
0xDDCF0). The missing half in our build is then read from the DLL by running alignscan's esp simulation over the DLL's
code (alignscan's `insns()` is redirected to `case.dll`, the cdecl helpers' stack-argument bytes are taken from the
`add esp, N` after their call): **`caller`** = no direct caller (or address-taker, the ALIGN_TAKE shape) of the
target has an aligned frame / pad / ALIGN_PROVIDER leaf calls with an `A` call to it (fix: ALIGN_PROVIDER() helper in
the driver, ALIGN_TAKE for an address-taken one); **`callee`** = no callee of the target in the DLL is W (an
aligned frame in the DLL, or ALIGN_NEED / `*_NEED` / ALIGN_PROVIDER / `double` / `CVec2` in its definition in the src
file, driver or harness headers the TU includes; stand-ins generated by a macro are not seen) and the target has no
`*_NEED` marker of its own; `alignnote` lists the game callees that have padding callers (the stand-ins to give
ALIGN_NEED) or says to put CONV_ALIGN_NEED() in the body when none has (0x188CF0's case); **`both`**. ~10 s
tree-wide. 2026-10-17 run (after esc160): 1310 NONMATCHING checked, 40 pushlate-any, **5 flagged**: 0x1C8510
Set2DScissor `callee` (Flush2D 0x1C69C0; esc160 only tried the caller half), 0x142CD0 AmbientLoopStartSkid `callee`
(weak aligner, CONV_ALIGN_NEED body), 0xA30D0 UpdateHints `callee` (0xD4700), 0x1AA720 Func_1AA720 `both`,
0x1AA100 EntityMgr_LoadStep `caller` (weak). The other 35 are skipped (17 entry pushes equal, 8 no aligning caller,
4 realign16, 3 MIS, 3 mode `-`). Validation (old DLLs cannot be rebuilt, so game side plus
the current build): `--alignfix --va 188cf0 --va d1440 --va fac70 --va 85700 --va 18ee10` gives game-side aligners for
all five (0x14D80; 0x64580/0x68620/...; 0xDDCF0 takes the address; 0x6B380; 0x1AE340) and "both halves present" in
ours (ReleaseIfShown provider, ALIGN_TAKE Take(), W callees Free / FeViewPassA/B / SetText... / HudBeginBatch),
i.e. none is flagged now; a pre-esc160 build lacked the provider helper and the NEED stand-in, which is `both`.
**`alignpad`** (`--padshape`, `build/reports/callsiteaudit_padshape.tsv`, ~10 s tree-wide) automates esc187's shape
(a bigger local area by exactly one slot is the alignment pad, see "esc187"): for every NONMATCHING function with a
built DLL it compares the game's and our frame (`sub esp,N` before the first call/jump, plus a leading `push ecx` pad;
after the `and` in realigned frames) and the sorted `[esp+k]` displacements. Flagged when game = ours + 4 (exactly;
"4 mod 16" in realigned frames was tried and only matched unrelated big frames such as 168/20), at least 75% of the
displacements (of the longer list) are ours + 4 and more of them match shifted than unshifted (needs >= 2 operands:
0x86D90 has just +0x17/+0x18 vs +0x13/+0x14), and `alignscan(va).mode` is ALIGNED. The missing half is then named by
the same code as `--alignfix`: `caller` / `callee` / `both`, `present` = both halves exist yet the pad differs (the
shape has other causes), `padnote` = frame numbers, game aligners, our callers, W callees and the game callees to give
`ALIGN_NEED()` (or CONV_ALIGN_NEED in the body) plus "call the target from an ALIGN_PROVIDER() helper". Side fix in
`ours_side`: a callee's W test now reads the qualified definition (`CB3VSelectComponent::Setup`) before the bare name, whose
key merges every same-named method of the TU (0xF0EA0's Setup was read as W through C_vt_003AB580::Setup's CVec2);
`--override REL=FILE` is also honoured by the source-side checks. Validation: harness.py on a copy of the src file +
the pre-esc187 driver (`git show b8849bf0~1:harness/frontend/screens/C_vt_003ABEEC.drv.cpp`, built under
`build/agent_padshape/`; `/I harness/frontend/screens` for its includes) then `--padshape --tu
frontend/screens/C_vt_003ABEEC --dll-dir <that build dir> --va 86d90 --override
harness/frontend/screens/C_vt_003ABEEC.drv.cpp=<the old driver>` flags 0x86D90 (frame 12/8, disp+4 2 of 2, `callee`:
give Setup 0xF0EA0 ALIGN_NEED); the current build (MATCH, frame 12/12) is not flagged. 2026-10-18 tree-wide: 1292
checked, 4 flagged (caller 2, callee 0, both 1, present 1): 0x1C0790 UpdateUiList (score 12, frame 4/0, `present`),
0x174960 KeyAcquire (95, 8/4, `caller`, game aligners realign16 0x18D0E0/0x18D790), 0x1CCED0 PoolVoiceUpdate (100, 8/4,
`both`), 0x149B30 CVehicleSoundBank::Stop (161, 84/80, `caller`, no game aligner: weak).
Treat it as a candidate list, not a verdict: a site in the game that was itself inlined away, or a callee that
the game reaches through a vtable, does not need a second driver site. Validation: `--va 0xcb470 --tu
widgets/C_vt_003AB5B0 --override harness/frontend/widgets/C_vt_003AB5B0.drv.cpp=<the 3dfb09e8~1 driver>` reports
game 4 / ours 1, `diff`, AT RISK; HEAD's driver reports ours 2 (DLL and text agree).

## esc156: call-site lever results

Report build/reports/esc156.txt; scratch drivers build/agent_esc156/cb_*.drv.cpp. Twelve of callsiteaudit's top
candidates (scores 2-20) got game-like second driver sites; **none moved** (0 new MATCHes, every score unchanged).
A controlled experiment on 0xCB470 then corrected what the lever is:

- **It is the number of call sites, not the arguments.** C_vt_003AB5B0::Setup 0xCB470 (harness
  `src/frontend/widgets/C_vt_003AB5B0.cpp` + a scratch driver): one site with the game's constant tables 28; one
  site with every argument a run-time value (this, colours, count, five table pointers all loaded through a
  parameter) 28; one noinline helper called twice (still one `call Setup` instruction) 28; two distinct helpers
  with the same all-variable arguments MATCH. So "constant arguments are copied in" (esc154) is not the mechanism:
  LTCG treats a function with one call site differently whatever it is passed.
- **The single-site signature is a late callee-saved push.** At one site our Setup pushed ESI/EDI after the
  first test (`push esi; mov esi,[esp+0x2C]` moved past `test eax,eax`, `push edi` past the loop set-up, every
  stack slot 4 lower in between: 4 stack-slot, 2 moved, 2 missing/extra); with two sites both are pushed at
  entry as in the game. Use the lever when ours saves ESI/EDI/EBX later than the game and the driver has one
  site. Diffs without that shape did not respond in any of the twelve (SIB operand order, ECX/EDX ties, store
  order, a `push esi` the game schedules *later* than ours).
- **Identical noinline helpers fold.** Two copies of the same helper (`InitLetterbox` / `InitLetterboxAgain`,
  0x509B0) were merged by /OPT:ICF and the DLL still had one site; make the second helper's body differ (one
  extra store) and confirm with `python tools/callsiteaudit.py --all` (our_sites column) after the build.
- **callsiteaudit's `game_args` over-reports `diff`.** 0x115FC0 (both sites `push 0x64B310`, index from memory),
  0xEA640 (all four `mov ecx, 0x555A88`) and 0x509B0 (both `push 0; mov eax,6; xor ecx,ecx; mov esi,0x3FF2C8`)
  are identical but report `diff`: `args()` walks up to 96 bytes back to the previous call/jump and keeps every
  push and `mov reg, imm` in that window, including the caller's prologue saves (`push edi` before 0x11FEA8),
  unrelated stores' set-up and register pushes (None), so tuples of different length compare unequal. Its
  site counts (game and ours) were right for all twelve. Fix: keep only as many pushes as the callee has stack
  arguments (convprobe's `stack[...]`) and only its argument registers. (Fixed in esc157, see the tool's section above.)

| va | function | game sites (constants) | before | after |
|---|---|---|---|---|
| 0x115FC0 | CEntityTable::ResetRacerSlot | 2, same (push 0x64B310) | 2 | 2 |
| 0x1C67D0 | CSpriteView::Render | 3, same (Render(0, numPools)) | 2 | 2 |
| 0x1C6850 | CFeTexDict::Alloc | 380, differ (layer 0 vs computed) | 2 | 2 |
| 0x1C7710 | Draw2DTexturedStrip | 67, differ (stack arrays vs globals) | 6 | 6 |
| 0x1C7C90 | Draw2DStrip | 5, differ (count 4/3, global pts) | 6 | 6 |
| 0xEA640 | C_vt_003AB520::Release | 4, same (this 0x555A88) | 4 | 4 |
| 0x1C9DE0 | CSoundBankList::Unload | 16, differ (global vs member list) | 4 | 4 |
| 0x40660 | UpdateViewBlock | 3, differ (global vs ESI manager) | 6 | 6 |
| 0x122500 | Func_122500 | 4, none (car = ESI) | 11 | 11 |
| 0x509B0 | CLetterboxWidget::Init | 2, same (0, 0, 6) | 15 | 15 |
| 0x1BEF30 | CPool::Init | 4, differ (EBX 0x50/0x40/0x3B0/0x198) | 17 | 17 |
| 0x18EF10 | CHudCar::DrawTag | 2, differ (0.5 vs memory scale) | 20 | 20 |

The second sites stay in the drivers (they are how the game calls these functions; no MATCH changed in the nine
TUs). Draw2DStrip 0x1C7C90 was already at 6 (the addss order now matches); it and 0x1C7710 share one leftover,
the join copy's `[edx+0x14]` load scheduled before the `[+0x10]` store.

## esc158: late pushes (answers "Lazy saves")

Report build/reports/esc158.txt; labs build/agent_esc158/lab*.cpp; survey script build/agent_esc158/entryscan.py.

- **Where VC7.1 puts a callee-saved push (lab5).** In a function with no stack-alignment frame, the save of a
  register goes into the nearest block that dominates every block using it: one use deep in an arm -> the push
  sinks into that arm (shrink-wrap); uses in two sibling arms (Mode5 0x6E3E0's two cases, an if/else that calls
  an ESI-this callee on both sides) -> the push stays at their branch point. Caller context does not change it
  (lab3: one site, three callers, in a loop, in a nested loop, on a cold branch: all sink), nor do /EHsc /GX /Oy-
  /Os /O1 /Ox /Ob2 /G7 /Zi /GS (lab1, lab5).
- **An aligned frame keeps every save at entry.** A function in stack-alignment mode (it calls a NEED callee, or
  a caller aligns for it; R7b) has one fixed frame and pushes all its callee-saved registers in the entry block,
  whatever the dominators say. In the game 326 MATCHed functions push above the dominator of their uses
  (entryscan.py); the small ones all show it (`push ecx` pad at 0x6EBA0, 0xAC720, 0x42AD0, 0x90EB0). The
  frame need not have a pad: `ret + push esi` is already 8-aligned (Finish 0x6A100).
- **So a late push in our build where the game saves at entry = our function is not aligned and the game's
  is.** Check `python tools/alignscan.py 0x<va>` (mode=ALIGNED, `calls: x:A`) and give the stand-ins of the
  aligned callees `ALIGN_NEED()` (or `W4A_NEEDS_ALIGNED()` in the flow drivers). Results: C_vt_003AC1F0::Finish
  0x6A100 11 -> MATCH (both Start stand-ins), FlowState170_Mode6 0x6E410 12 -> MATCH (OnlineListOpen 0xA4900
  stand-in), CLobbyFlowState::ApplyHostResult 0x6D9C0 21 -> 12 (Open 0x9EA20 stand-in; the `struct { int pad;
  SLobbyGameInfo info; }` that had been added to get the 0x40 frame without alignment had to go back to a plain
  local). The esc23 "Lazy saves" cases (0x7DEE0, 0xB15A0, 0xAB750) and esc81's 0x6A100/0x6E410 are this.
- **The second-site lever (esc156) does not fix this shape.** Second distinct driver sites raised our_sites to 2
  for 0x188CF0, 0xD1440 (0 -> 2: the driver called Release through the vtable), 0xA6140, 0xEF170, 0xCE140,
  0x7A030: no pushinfo or score changed. 0xCB470's two-site fix was a different mechanism: with one site its
  Setup allocated one callee-saved register fewer (no EDI at all in the entry block), so the "late push" was a
  register-allocation difference, not save placement. In high-score functions (0xA6140 85, 0xCE140 136: ours
  pushes 2 registers where the game pushes 1) a late push is usually a missing or extra variable in the body.

## esc160: the alignment fix for late pushes needs both halves

Report build/reports/esc160.txt. The esc158 rule applied to the --pushlate-any list: +5 MATCH.

- **An aligned entry needs two things: the function is NEED, and an aligned caller aligns for it.** R7b: a
  callee is AE only if an AE (or provider) caller makes an aligned call to it, and callers align only for NEED
  callees (W itself, or a direct call to a W). So check both in the game: `alignscan.py 0x<va> --callers`
  shows whether a caller aligns for it (`realign8`/`ebp8` callers, `pad=yes`); `alignscan.py 0x<callee>
  --callers` with `pad=yes` rows says which callee is W/NEED. Then in the harness: ALIGN_NEED in that callee's
  stand-in (or CONV_ALIGN_NEED in the body when no callee explains it) AND call the target from an aligned
  driver helper (`noinline` helper with ALIGN_PROVIDER(), or a NEED helper called from a provider). Either half
  alone changes nothing (0x188CF0: CONV_ALIGN_NEED alone 12, provider alone 12, both MATCH).
- Cases: CEnvironment::ResetLighting 0x188CF0 12 -> MATCH (CONV_ALIGN_NEED: no callee explains it, Normalise
  0x11640 is 16-class; caller 0x14D80 aligned); CB3MessageBoxComponent::Release 0xD1440 19 -> MATCH (CFeTexDict::Free
  0x1C68C0 stand-in ALIGN_NEED; its callers pad); FeEndView 0xFAC70 20 -> MATCH (FeViewPassA/B 0x41480/0x41EC0
  NEED: 0x42AD0 pads for both; the address is taken in aligned code, so ALIGN_TAKE instead of PIN_FUNC, R7c);
  C_vt_003AC0E0::Activate 0x85700 30 -> 6 (SS_R7B) -> MATCH (indexed loop); DrawHudCarTags 0x18EE10 56 -> MATCH
  (HudBeginBatch 0x1C72F0 NEED: 0x1AD00/0x20B30 pad for it; caller 0x1AE340 realign8); NameEntryActivate
  0x7A4F0 49 -> 25 -> 8; COnlineScreen3ABDFC::Activate 0xA6140 85 -> 29 -> 15 (ONL_SETUP_F0EA0_NEED, esc98's
  "Setup is W").
- **Once the frame is aligned, the rest of a high score is often small.** The late push moves every later
  instruction; 0x85700, 0x7A4F0 and 0xA6140 were 30-85 and dropped to 6-29 with no source change. Fix the
  alignment first, then read the remaining blocks (blockdiff.py).
- **Not alignment:** 0xA0BF0 (pushes already at entry; the pushlate flag comes from a tail register choice),
  0x6AAC0 (pad present in ours; a CSE'd zero), 0x15790 (alignscan mode=MIS: a constructor loop unrolled in the
  game, a loop in ours), 0x1C8510 (aligned caller added: 120 unchanged; frame 0x1C vs 0x14, a body difference),
  0x175190 (leaf, no calls), 0x13B270 (MIS), 0x15C070 (realign16, not AE).
- Second driver sites that only existed for the site lever (esc156/esc158) were replaced by the aligned
  callers (0x188CF0, 0xD1440, 0xA6140).

## esc163: validating callsiteaudit --alignfix on its five flagged rows

Report build/reports/esc163.txt. Each flagged function got the half the tool named, was rebuilt, and was
re-checked with `callsiteaudit.py --va <va> --alignfix`. All five late pushes went away (the entry pushes now
agree with the game's) and every score went down, but the named half was right in only 3 of 5:

| va | tool said | what fixed the entry | score |
|---|---|---|---|
| 0x1C8510 Set2DScissor | callee, mark Flush2D 0x1C69C0 | CONV_ALIGN_NEED in the body | 120 -> 108 |
| 0x142CD0 AmbientLoopStartSkid | callee, CONV_ALIGN_NEED body (weak) | as said | 201 -> 191 |
| 0x1AA720 CB3World::Update | both | as said (NEED alone: 235, tested) | 235 -> 224 -> 181 |
| 0xA30D0 UpdateHints | callee, mark 0xD4700 | as said | 248 -> 218 -> 203 |
| 0x1AA100 EntityMgr_LoadStep | caller (weak) | both halves (caller alone and NEED alone: 377, tested) | 377 -> 370 -> 368 |

- **A realign16 callee is not W.** The tool counts any callee whose DLL frame is `realign16` as W
  (`W_KINDS = ('ebp8', 'realign8', 'realign16')`). R7b says W is an 8-aligned object (CVec2/double), not a 16-byte
  one, and the test agrees: EntityMgr_ComputeBounds 0x1AB1A0 (CONV_ALIGN16_OBJ, `and esp,-16`, also realign16 in
  the game) did not make 0x1AA100 NEED. With the aligned driver caller added the late pushes stayed (377); with
  CONV_ALIGN_NEED in the body as well they went (370). So `realign16` should come out of the tool's W kinds for the
  callee test, which turns 0x1AA100 into `both`. (It can stay in the caller test: a realign16 frame aligns its
  calls.)
- **"Game callees with padding callers" names the wrong callee when a co-callee explains the pad.** Flush2D's
  padding callers 0x1AD00/0x20B30 pad for HudBeginBatch 0x1C72F0 (NEED since esc160), which they also call;
  Flush2D itself is mode MIS in the game and a src body that matches, so it was not marked. The callee half
  was still the missing half: CONV_ALIGN_NEED in Set2DScissor's body moved its pushes to the entry. Before
  naming a callee, the tool should check that the padding caller has no other NEED/W callee (or that its pad
  falls at that callee's call).
- **A late push in the game too.** 0x142CD0's game frame pushes EBX at +0x35, EBP at +0x46 and ESI/EDI at
  +0x102, so not "all saves at entry". After CONV_ALIGN_NEED the frame totals agree (game sub 0x48 + 4 pushes,
  ours sub 0x4c + 3); the remaining push difference is a body difference (the game keeps the CSoundParams ctor's
  dead x/y/z/volume/looped stores and a zero in EBX for them).
- Body findings on the way: two dword fields read as `a | b` for a zero test load in the game's order only as
  one 64-bit compare (`Field<CgsID>(m, 0x12B790) == 0`: `mov edx,[+790]; or edx,[+794]`; the int form loads
  +794 first whichever way round it is written; 0x1AA720, 0x1AA100). A bool member compared with
  `status == 2` (`xor edx,edx; cmp eax,2; sete dl; cmp ecx,edx`) is the comparison written inline, not an int local
  (ours used the `sub/neg/sbb/inc` idiom; 0xA30D0 218 -> 203). Undefined externals in a harness keep default
  conventions: three stand-ins for 0x1AA720's callees (GetPads this=EDX/out=EDI/player=AL as a copy of the matched
  body, CEnvironment::Update, CTexAnimator::Update; harness/debug/entitymgr.update.cpp) took it 224 -> 203.

## esc155: dead stores to stack locals

Three online functions keep stores into stack slots that nothing reads; our sources dropped them. Two different
causes, one solved.

- **An aggregate whose address escapes keeps every member store (solved).** The WStrFormat callers' dead
  `&name` and `spare[0] = 0` stores are members of one struct local. The matched 0x9EA20 (C_vt_003ABF34 Open)
  already wrote it: `struct { UTF16 empty[0x1E]; UTF16 *name; UTF16 out[0x40]; } s; s.empty[0] = 0;
  s.name = <text>; WStrFormat(s.out, fmt, s.name ? s.name : s.empty, 0, 0, 0);`. When `name` is the struct's
  own buffer the ternary folds to the buffer, but the stores to `empty[0]` and `name` stay: a local
  aggregate whose address escapes to a callee is not dead-store-eliminated member by member, while separate
  scalars and arrays are (esc153 had `UTF16 name[0x20], spare[0x20]` and lost both stores and the frame
  size). The member order follows the game's offsets: ShowJoinProgress 0xAA2F0 `[ebp-0x88]` empty (0x3C
  bytes), `[ebp-0x4C]` name, `[ebp-0x48]` buf[0x20] (frame 0x8C); OpenOnlineScreen98E80 0x98E80
  `[ebp-0xC8]` buf[0x40], `[ebp-0x48]` empty, `[ebp-0xC]` name (frame 0xCC). The struct alone: 0xAA2F0
  64 -> 50, 0x98E80 60 -> 93 (worse: the dst load moved). Then read fmt and dst into locals before the stores
  (`const UTF16 *fmt = ...; UTF16 *dst = ...; s.empty[0] = 0; s.name = s.buf; WStrFormat(dst, fmt, ...)`), as
  the game loads both before the pushes: 0xAA2F0 50 -> 9, 0x98E80 93 -> 31 (tools/tryfn.py --variants, six
  orders; build/agent_esc155/alts_wsf.txt). The same block (`mov word [x],0; mov [y],ptr; jne; lea eax,[x]`)
  shows in 0xB3E70 (C_vt_003ABE34) with a real ternary.
- **What does not keep a dead store** (0x98E80's two `mov [ebp-8],eax` of g_tourTrack/g_tourEvent's low
  dwords before CreateIdentGame, slot shared with ShowTextPanel's CVec2 temporary, so a block- or
  inline-scoped memory local): CgsID locals read through `(unsigned *)&id` casts, `>> 32` shifts, one reused
  CgsID, an `SIdPair` struct copy, a union, an unsigned local, a CgsID store into the params, const struct
  references. All are eliminated (none escapes). Open.
- **A dead store of a hoisted call argument (lead, not solved).** 0x9A3A0 stores `g_profile` into region's
  home `[ebp-0xC]` just before the region store, and 0x79590 stores g_goalSet (same address 0x44CFBC) into
  the slot `i` uses later. IsTrackOpen 0x1BCC0 has exactly two callers, 0x9A660 and 0x797A6, which are in these
  two functions, while 0x8D020 and 0x78DD0 run the same track loop without IsTrackOpen and have no store.
  So the stored value is IsTrackOpen's dropped profile argument (or `this`): loop-invariant, hoisted into the
  loop preheader, given a spill slot, then left behind when the argument went away. Harness stand-ins
  (thiscall and __stdcall members called on g_profile, a stand-in with a dead `*(int *)this` read, a free
  function with an unused first pointer parameter) all have the argument removed before the caller is
  optimised, so the load goes too (20 unchanged). Next to try: the real 0x1BCC0 body as a profile member, or
  a body whose use of `this` dies only late.
- **A stand-in that clobbers a register the real callee keeps changes the caller.** The game's caller of
  CNetSession::Func_1B81B0 copies `this` with `mov edi,ecx` after the call (the real body never writes ECX, so
  LTCG lets the caller reuse it). The stand-in called Touch() and clobbered ECX. A leaf body (one store
  through `this`) plus `PIN_METHOD` to keep this=ECX gives `mov edi,ecx`: 0x98E80 31 -> 28. Without the pin
  the leaf took `this` in EAX.
- 0xAA2F0's last difference is WStrFormat's arg4 on the stack instead of EBX. It is the harness context: with
  ShowJoinProgress's call removed, the HarnessFormat sites alone give EBX. These did not help: 3 more arg4=0
  sites, ALIGN_PROVIDER in the plain caller, and a separate export outside HarnessEntry's CVec2 frame.

## esc157: the esc155 name struct on the other WStrFormat callers; the IsTrackOpen lead

- **The struct rule carries over where the dead stores are missing.** 0xB3E70 (C_vt_003ABE34): `none[32]` + a
  `name` scalar became `struct { UTF16 empty[0x1E]; const UTF16 *name; } s` (game `[ebp-0x54]` / `[ebp-0x18]`):
  the `mov [ebp-0x18],eax` spill is back, 95 -> 89. 0xC8CD0 (CB3HeadingComponent FeTitleApplyStyle): the same struct
  gives the dead `mov [ebp-0x18],0x73bb54` next to `push 0x73bb54` (the ternary folds the constant, the member
  store stays): 284 -> 257. Keep `buf` outside the struct when the game's buffer is not adjacent (inside: 263).
  0xD6250 and 0x615D0 already had the struct (their diffs are elsewhere). 0xA3D80's game layout is the
  struct `{ empty[0x1E] [esp+0x18]; name [esp+0x54]; buf[0x80] }` overlapping `info`, but its harness WStrFormat
  takes dst/fmt differently, so no form scores (306 every way); fix the harness first.
- **An EBP frame without `and` in a WStrFormat caller = CVec2 locals (R7b).** FeTitleApplyStyle's pos/pivot
  were `CVec2f` (no alignment); as `CVec2` (align 8) the function gets the game's `push ebp; mov ebp,esp`
  frame: 257 -> 195. `tools/alignscan.py 0x<va> --hint` said so ("EBP frame without and esp: entry-aligned").
- **A leaf stand-in can pick the wrong argument registers.** The Utf8ToUnicode leaf stand-in in
  CB3HeadingComponent.apply.cpp took src in ECX (game EDX); including the real body (`#include` of
  src/cg1/string/unicode.cpp in a harness file) gives `lea edx,[eax+4]` like the game.
- **WStrFormat's arg4 leaves EBX by R7a parity, not by a missing caller.** With the CVec2 frame,
  FeTitleApplyStyle saves only ESI/EDI (game EBX/ESI/EDI) and our WStrFormat re-homes arg4
  (`push ebx; mov ebx,[esp+0x1c]`, six pushes at the call). That is R7a: the callee fixes the stack parity of
  an aligned caller by moving a register parameter onto the stack. Both states are self-consistent (EBX arg4
  forces the caller to save EBX, which makes the call aligned), so the harness lands in the other one. A
  HarnessFormat caller with real %1..%4 args (as in C_vt_003ABE74.wstring.cpp) and a second CopyToNextArg
  caller did not change it. 0xAA2F0's arg4 on the stack (esc155) is likely the same thing. Open.
- **Tool trap: `tools/harness.py` without `--flags` builds without `/Ob1`.** Its DEFAULT_FLAGS lack `/Ob1`;
  tryfn and progress pass the project flags. A `--dump` without `--flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"`
  shows inlined callees that the real build keeps out of line (CopyToNextArg inside WStrFormat).
- **IsTrackOpen lead (0x79590, 0x9A3A0): not reproduced.** Tested in C_vt_003AC0F8's harness with the real
  body as a member of a struct cast from g_goalSet: (1) `this` passed only to an out-of-line member: kept,
  passed as a stack argument, loaded inside the loop (49, not the game's hoist+dead spill); (2) the same
  member `__forceinline`: `this` dropped with its load (51); (3) a folded `self != this` use: dropped (51);
  (4) g_goalSet not escaped and written in HarnessEntry: still not hoisted, because the loop's stand-ins call
  through clobber pointers that may write any global. The game's hoist of `[0x44CFBC]` above
  PickRandomTrack*InRegion needs LTCG to know none of the loop's callees writes g_goalSet, so a harness
  reproduction needs real (non-clobbering) bodies for every callee in that loop. Reverted.
- 0x71F30: `FormatOneString(arg, dst, fmt)` parameter order (to evaluate fmt first) left the score at 36.

## esc159 (block batch of near-misses): field reloads, x87 constant folds, bool params

Ten near-misses (score 19-53); no new MATCH, four improved. Evidence is the tryfn attempt log
(build/attempts/0x<va>/).

- **A field the game loads twice.** EngineListenerResponse 0x149DB0: the game loads `m_speed` ([esi+0x64]) into
  the `m_vel * m_speed` scale early and again into XMM5 after the squared-length `mulps` for `Abs(speed)`; ours
  had one `float speed` local before the product and the compiler shared the load. Writing the product as its own
  statement (`CVec4 rel = SRC->m_vel * SRC->m_speed; rel.v = _mm_sub_ps(rel.v, listenerVel.v);`) and reading
  `float speed = SRC->m_speed;` after `rel.Length()` gives both loads in the game's places (49 -> 12; speed read
  after the subtract 32, no local at all 25/60). Left: two `movss xmm0,[esp+0x10]` in the CVec3f-to-CVec4
  listener copies scheduled one load earlier than the game.
- **x87 constant fold.** CPartDyn::Func_12C670 loop 2: `MinF((r + 1.0f) * 0.5f * a * 0.02f, 0.5f)` compiled to
  `fmul a; fmul [0.01]` (VC7.1 reassociates the two constants); the game multiplies by 0.5, a and 0.02 in turn.
  `float t = (r + 1.0f) * 0.5f; MinF(t * a * 0.02f, 0.5f)` keeps them apart. With that, the game's `mov ecx,edx`
  copy of the part table before the second loop came from re-reading `m_owner->m_40` in the test and the loop
  bound instead of reassigning the `src` local, and `((float *)(pose + 0xf78))[i] += bump` replaced
  `*f = *f + bump` (45 -> 9). Left: base/index order in three SIB operands ([edi+esi] vs the game's [esi+edi]);
  `(i << 6)`, `i*0x40 + pose`, a `struct SRows { CVec4 r[4]; }` index, `m_f90[i-6]` and named offset induction
  variables (81) don't move it.
- **bool param from the push.** UpdateEffects 0x1803C0 stores `m_210` with `mov byte [esp+8],al` and later pushes
  the whole dword `push dword [esp+0x10]` for FxWheelEffect's flag; ours had `movzx ecx, byte [..]` because the
  flag was declared `int`. Declaring it `bool` (corona.h) gives 45 -> 35 and FxWheelEffect 0x1807C0 itself
  509 -> 438. UpdateEffects' remaining gap is FxUpdatePoints 0x181900's convention (game car=EAX, pts=EDI
  direct, fx on the stack; ours keeps pts on the stack and car in EDI), so fx lands in EDI instead of EBX.
- No effect: removing PollBack 0xB15A0's direct driver call (the game's only site is in Slot0; the `pop edi` at
  every exit stays shrink-wrapped in ours, esc23 "Lazy saves" still open); a second driver call site for
  CBoostBar::Update 0x17A480 (game 2 sites, callsiteaudit at-risk, but no push-late shape: 48 -> 48, as esc156
  predicts); string locals loaded before the g_eaTraxDisplay stores in 0x1530D0 (the compiler sinks them again, 50).

## esc161: large functions (two front-end functions with a bigger budget)

Report build/reports/esc161.txt; variant files and generators build/agent_esc161/ (gen.py applies a JSON list of
text substitutions to a base copy of the function and writes a `tryfn.py --variants` file; mkp.py / mkt2.py are
the generators used here). Results: Func_C0960 0xC0960 (carstats, the showroom intro camera) 191 -> 58,
CB3EventSummaryComponent::Show 0xC4AC0 626 -> 364 (instruction count 697 -> 715 = the game's). No MATCH; nothing lost.

**Method that worked.** Read the full aligned diff once (`harness.py --show --full --only`, to a file under
build/), list every differing region by cause, then test several hypotheses per build with `tryfn --variants`
(three to six variants per run, about a minute each). Ghidra's pseudo-C was decisive for one semantic error (the
Lerp argument order). Fix causes in order of the regions they touch, re-read the full diff after each kept change:
a fix early in the function often moves later registers (Show's per-case `extra = 0` changed the footer's whole
register set).

Rules found:
- **Product read from its slot = a named copy.** After `call 0x116E0` (CMatrix::operator*, hidden slot) the game
  reads the product with `movaps xmm0,[esp+k]` (the slot), ours with `movaps xmm0,[eax]` (the returned pointer):
  `cam = cam * r2;` reads through EAX; `CMatrix r = cam * r2; cam = r;` reads the slot (the matched Fill 0x15E060
  writes it so: `CMatrix r = b * rot; b = r;`). In 0xC0960 it also gave the game's frame size (0x37C -> 0x33C).
  Check the callers of a hidden-slot callee with `xbedis --callers` and the instruction after each call: both
  forms exist in the game (0xC05FB/0xF34C0 through EAX, 0x15E221/0xFF8E9 from the slot).
- **A load scheduled before inline asm was written before it.** MinF/ClampF are asm blocks; the game loads
  `b[2]` (`movss xmm3,[edi+0xe88]`) before the MinF slot stores and adds it after, so the source reads it into a
  local before the MinF call (`float bz = b[2]; ... m = MinF(..); y = m + bz;`), 191 -> 124 -> 72 in three cases.
- **Constant-zero register = a variable assigned 0 per path.** Show's game code re-zeroes EBX (`xor ebx,ebx`)
  after FeSplitTitleText and after the row loops, even where EBX was already 0 (case 12, after a loop that compared
  against BX): that is a fresh `extra = 0;` at the end of each case, and the compiler then uses that register for
  the case's other zero stores (`mov [esi+0x64],ebx`). With one `extra = 0` at the top, extra was spilled and the
  zero went to EDI: per-case assignments 545 -> 438 and the footer's `test ebx,ebx` / `push ebx` / `[esi+4],ebx`
  now match.
- **A position built twice.** FeTitleLine's shrink reloads `kCentreA` after SetPromptText and the game keeps `y`
  in a stack slot (`movss [esp+0x18],xmm1` in both arms): the pivot/position are constructed again in the shrink
  block (block-scoped locals for the call, new ones after), not one pair of locals reused: 438 -> 364.
- `CVec2 size = (*slot)->size;` + `(*slot)->size = size;` (integer struct copies, a `*slot` reload before the pos
  store) instead of a sprite local and a two-float constructor: 626 -> 614.
- A call result passed as an argument after constant pushes in the game (`call AddTime` before `push 0;
  push str`) = the result was a local first (`s = AddTime(t); BuildRow(i, s, ...)`): 614 -> 594.

Open (recorded in the NONMATCHING notes): 0xC0960's four Lerp result temporaries get frame slots in the reverse
order of the game's (case 0 at the highest address in the game, lowest in ours; named locals, a wrapper, `.v`
copies and reordered cases do not change it) and its case-3 zero stays live in XMM2 across the Lerp/StartFlash
calls (both callees leave XMM2 alone, real bodies), which breaks the shared `m_ec = 0` tail; Show's entry zero
(EDI vs EBX), and the title loop's text[i], which the game reloads at every use (three loads, one with no call in
between) while ours caches it: the game behaves as if `text` were globally escaped.

## esc162: the buddy list (CB3BuddyDisplayComponent) Prepare and SetupBuddyData

Report build/reports/esc162.txt; variant files and the generator specs build/agent_esc162/ (s*.json / sb*.json
for build/agent_esc161/gen.py; promote.sh applies one variant and writes its full diff). Results: Func_BAB00
0xBAB00 691 -> 254, Func_BBB90 0xBBB90 713 -> 70 (all but one loop), Slot0 0xBB320 1240 -> 1235 (stand-in only).
No MATCH; nothing lost.

- **A stand-in with the wrong convention costs a whole function.** The harness GetBuddyState 0x1BDCD0 stand-in
  (this=ECX, name=EAX, out=ESI in the game) used `this` in arithmetic and took it on the stack; the game's
  callers do `lea esi,&state; lea eax,name; mov ecx,0x57C1CC; call`. The real body (online_007.cpp) in the
  stand-in file fixed the call sites (713 -> 698 alone, and the rest of the work only scored once it was in).
  standinaudit flags these; read every call site's set-up in the full diff first.
- **Row index written at every use.** 0xBBB90 recomputes `i - m_scroll` from a fresh `[edi+0xE80]` load before
  every row access (`mov edx,[edi+0xe80]; mov eax,ebx; sub eax,edx; lea/shl`): the source indexes
  `m_names[i - m_scroll]` each time, no `row` local (the stores through `this` may alias m_scroll). Where the
  game keeps the row in a stack slot (`mov [esp+0x20],ecx` before the name comparison) that block has a local.
- **Bool locals in stack bytes = address-taken outs of an inlined helper.** `pending` lives in `[esp+0xB]`
  (`mov [esp+0xb],al` on both arms) because it is GetBuddyFlag 0x1BDD50's `bool *out`, inlined here and called
  out of line from 0x93FA4 (R6e twin: a static inline copy in the TU). The `known` byte (`sete [esp+0x1f]`) is
  the result of a second inlined helper (status text + GetBuddyState + "Offline" fallback).
- **WStrNCpy inlined.** The `saved` name copy (`mov cx,[edx]; ... sub edx,esi; ... cmp eax,ebx; mov [eax],cx;
  jb`) is WStrNCpy 0x1B2E20's body (`*dst = *src; while (dst < last) { if (!*src) return; *++dst = *++src; }
  *last = 0;`), not a for loop with the bound test first (713 -> 698 together with the stand-in).
- **An else-if arm the game lays out last.** `test eax,eax; je <state0>; jle; cmp 5; jg` with the state==0
  block after the 1..5 block = `else if (state != 0) { if (state > 0 && state <= 5) ... } else { state 0 }`.
  The plain `else if (state == 0) ... else if (1..5)` chain lays it out first, and listing the 1..5 arm first
  tests it first (176 -> 78; that order 109).
- **A clamp whose constant store the game shares** (`cmp eax,9; mov pos,cx; jge <the other branch's
  mov word [..],9>`) is `if (count < 9) m_list.count = count; else m_list.count = 9;`, not `count < 9 ? count :
  9` (182 -> 176).
- **Kept dead stores through the same register.** 0xBAB00 initialises the new root node twice (pos, size,
  colour) and the game keeps both sets of stores through EAX. Two `ResetSprite(root)` drop the first pos/size
  (dead-store elimination); `ResetSprite(root); m_root = root; ResetSprite(m_root);` keeps them, because the
  load of m_root (forwarded to EAX, no instruction) may alias the first stores (392 -> 349). esc150's
  "another access path" rule, with the path folded away after DSE.
- **Hoisted white temporaries.** `movss [esp+0x60..0x6c],1.0` x4 before the loop and `movaps xmm2,[esp+0x60]`
  / `movaps [eax+0x210],xmm2` inside = a block-local `CVec4 white; SetWhite(white); ic.colour = white;`
  (the constant stores are loop-invariant and hoisted; operator= copies `.v`). Four scalar stores into the
  member (349) or a function returning CVec4 (int copies through EBX/ESI, 377) are other code (349 -> 269).
- **Data fixed by reading the stores:** the table anchor is (0, 1) (`movss [esp+0x5c],xmm0` with XMM0 = 1.0,
  Ghidra `local_44 = 1.0`), the name/state text pivots are (0, 0.5), and `name` is `char[0x10]` (the slot
  ends at the frame top; 269 -> 254). Func_BAB00 returns bool true (`mov al,bl` / `mov al,1` at its exits)
  and Func_BBB90's flag is a bool (`mov al,[ebp+8]`).

Open: (1) the name comparison in 0xBBB90 and WStrCmp 0x1B3150 itself: the game's loop is not rotated (test at
the top, `jmp` back), ours always is (pointer, index, hand-written, while/goto, result-variable forms); one cause
for both. (2) 0xBAB00's panel invSize: the game divides x, stores and copies it out, then divides y; every
CVec2-building form divides y first. (3) 0xBAB00's strength-reduction bases in the row loop (names+0x20,
icons+0x30, rows+0x28 in the game) and its EBX zero re-materialised per j iteration.

## esc164: loop rotation

Report build/reports/esc164.txt; labs build/agent_esc164/ (vv.cpp: WStrCmp variants selected with
`/DV=n` in `--flags`; wait.cpp: a wait loop, read with `--dump _Wait`; loopscan.py / loopcmp.py: scanners).

**c2 rotates every `while`, `for` and `for (;;)` loop**, and goto loops too: the head test is copied in
front of the loop and the loop ends in a backward conditional jump. Flags do not change it (/O1, /Os,
/O2 /Os, /Og alone, /Ox, /G5, /Op: WStrCmp lab, all rotated, 22-36). `do { } while (1)` rotates as well
(38). **A loop stays unrotated (test at the top, `jmp` back) when it is a `do { } while (cond)` whose
`cond` is already decided by an exit inside the body**: the bottom test folds into an unconditional
`jmp` to the top. WStrCmp 0x1B3150: `do { c = *a; if (!c) {...} d = *b; if (!d) return 1; if (c < d)
return -1; if (c > d) return 1; a++; b++; } while (c <= d); return 1;` MATCH (`c > d` returned, so
`c <= d` is true: `ja exit; add; add; jmp top`). `while (c == d)` is NOT folded (27: c2 does not derive
== from !< and !>); `while (c >= d)` and `while (!(c > d))` fold (4). For a wait loop the same shape is
`int s; do { s = g; if (s == K) break; Poll(); } while (s != K);` (wait.cpp V2: `cmp [g],0x17; je;
call; jmp`), where `while (g != K) Poll();` and its goto/for-break forms rotate (V1, V4, V5).

Side findings on WStrCmp:
- With `d = *b` loaded before the `!c` test (and `return d ? -1 : 0`), LTCG gives b the EAX home
  (copied to ESI) and a EDX, the reverse of the game (score 4). Loading d after the test, with
  `if (*b) return -1; return 0;` in the `!c` arm, gives the game's a=EAX->ESI, b=EDX: MATCH (vv.cpp
  V21; a `const UTF16 *q = b` copy for the walk also fixes it, V16/V19/V20). c2 still schedules the
  single *b load before the `je` out of line.
- The two returns of the `!c` arm also matter inlined: `(d ? -1 : 0) == 0` after inlining keeps a
  `neg ax; sbb eax,eax; test eax,eax` (0xBBB90 66), the two-return form folds into the game's
  `cmp word [esi+eax],0; jne`.

Open (0xBBB90, 70 -> 61 with the do-while WStrCmpInline twin): ours pads the unrotated loop's head
(`jmp +n; lea ebx,[ebx]`, c2 aligns the head of the folded do-while; the wait lab pads too) and walks
`saved` with the roster name as the offset; the game neither pads nor walks saved. The do-while form
with d loaded before the c test walks the right pointer and does not pad (64), so both follow the
loop-head block's contents. Whether the game's form is a different source shape (no padding in the
game anywhere in these loops: 0xD97E1, 0xBC1B6) is open. A guess not confirmed: the game's unrotated
loops are rotated loops whose peeled head test and bottom test came out identical and were
tail-merged; in our wait lab the two never come out identical (`mov eax,[g]; cmp eax,ecx` vs
`cmp [g],ecx`), so it could not be tested.

Scanner (build/agent_esc164/loopcmp.py, could become a tool): for each NONMATCHING function, count
unrotated loops in the game (a backward `jmp` to a head T; no backward conditional jump into [T, jmp);
a conditional exit inside; no `ret` or outward `jmp` inside, which removes cross-jumped tails) and in
our harness build (build/harness/src__<tu>/case.dll), and list those where the game has more. Result:
0x16D420, 0x175B10, 0xD9730, 0xD9860, 0xDD9C0, 0xDAED0, 0xDB4E0, 0xEAC60 (plus 0xBBB90 before this
batch). loopscan.py lists every game function with an unrotated loop (116, 30 of them MATCH; most of
the MATCH ones are `for (;;)` loops whose head test is not an exit, e.g. 0x1BEFF0, which c2 does not
rotate either).

## esc165: the track-region cluster (CgsIDToString 0x1AECC0 + `cmp al,'A'/'E'/'U'`)

Report build/reports/esc165.txt. The blockscan pair `mov mov push push lea call mov add cmp je` /
`xor cmp sete dec and mov jmp` is the expanded GetTrackRegion (0x1586A0) or CIdList::GetRegion
(0x157630): CgsIDToString (0x1AECC0, id on the stack, buf=EDI, cdecl; its convention was already right in
every harness: the stand-ins are the real valuedb_001 body) into a 16-byte stack buffer, then the first
letter of the track variant's name ("US_C1_V1", g_trackVariants 0x39EBC0, 36 x 8 bytes): 'U' 0, 'E' 1,
'A' 2, else 3 (ETrackRegion). The helper block itself was already right in 0x158400, 0xB2520 and
0xD8530 (only its stack offset differed, i.e. the frame); the cause was in the helpers around it:

- **The game expands plain functions at some sites and calls them at others** (R6e dual helpers):
  GetEventTrack 0x1582D0 is called from 0x158400 but expanded in CountCourseEvents 0x157CE0; CIdList::Find
  0x1575F0, FindTrackIndex 0x158640 and CIdList::GetRegion are called from Func_8D020 but expanded in
  Start 0x8C920 (same TU). The expanded copies now come from one header of inline twins,
  include/assets/trackregion.h: IdListIndexOf, TrackIndexOf, TrackIdRegion, TrackRegionAt, EventTrackOf,
  TrackVariantRegion (index + region), EventTrackRegion (event -> track -> index -> region).
- **Write the chain through named locals, not nested arguments.** In 0x157CE0
  `TrackRegion(FindTrackVariant(EventTrack(EventId(e))))` scored 73 (the index in ESI instead of ECX,
  `lea eax,[esp+..]` instead of the game's `mov eax,edi` for CgsIDFromString's buffer, other byte-load
  order); `CgsID track = EventTrack(..); int index = FindTrackVariant(track); TrackRegion(index)` (in
  the caller or inside a wrapper inline) matched. Same bodies, `static inline` vs `__forceinline` made
  no difference.
- **A call result used as a subscript of a read-modify-write**: `g_courseEventCount[GetEventCourse(..)]++`
  keeps the element address (`lea eax,[eax*4+base]; mov [eax],edx`); the game indexes twice
  (`mov edx,[eax*4+base] .. mov [eax*4+base],edx`) = `int course = GetEventCourse(..);
  g_courseEventCount[course]++;`. 0x157CE0 7 -> MATCH.
- **Index-or-default text as one ternary**: `int text = 0x4E9; if (v > -1) text = tbl[v];` puts the
  `cmp -1` on the loop exit; the game's not-found exit loads 0x4E9 directly and the found path tests
  -1 out of line = `x = v > -1 ? tbl[v] : 0x4E9;` with v from the return-form TrackIndexOf. 0xB2520
  62 -> 12.

Results: 0x157CE0 113 -> MATCH; 0xB2520 83 -> 12 (only the frame left: 0x20 vs 0x18, two dead dwords;
suspect the `int &` field references); 0x8C920 778 -> 613; 0xD6D20 1468 -> 1328; 0xC5B20 1288 -> 1224
(its this=EBX entry is the main cause). 0x158400 (94), 0xD8530 (1538) and 0x1D4C0 (1022) were not caused
by the helper: 0x158400 keeps the profile in EBP and `best` on the stack, with
`movsx eax,byte [esi+ebp+0x386]; test eax,eax` where ours tests AL; 0x1D4C0 zeroes its count tables with
unrolled stores where ours has memset (rep stosd), and adds per region through a switch.

## esc166: loop-head padding and the merged pointer walk

Report build/reports/esc166.txt; labs build/agent_esc166/ (pad.cpp: a wait loop behind P byte stores,
`/DP=n /DV=1|2`; walk.cpp: an inlined WStrCmp, `/DV=1..10`, read with `--dump Find`; padstats.py).

**Loop-head padding follows the head's offset, not the loop's shape.** pad.cpp moves the esc164 wait loop
by 7 bytes per step: c2 pads the head to 16 exactly when <= 8 bytes are needed (need 1 `nop`, 3 `lea
ecx,[ecx]`, 4 `lea esp,[esp]`, 6 `lea ebx,[ebx]`, 7 `lea esp,[esp+0]` (7-byte form), 5 and 8 `jmp head` +
lea), never at need 9-15; rotated loops (V1) behave the same. Over the game (`python tools/loopcmp.py
--padrule`, ~4,700 heads in the LTCG regions) the rule is statistical: heads reached by fall-through are
padded ~95% of the time at need 1-7, 43% at 8, 20-30% at 9-10 and almost never at 14-15; bigger loops
pad at larger needs more often (padstats.py: loops <= 16 bytes pad 5/43 at need 8, 0/33 at 10; loops >
64 bytes 51/97 and 27/82), and heads behind a `jmp`/`ret` or also entered by a forward jump are almost
never padded. So the exact threshold depends on something we have not modelled (loop size/weight), but
the practical rule holds: **padding in ours that the game lacks means the bytes in front of the loop
differ.** 0xBBB90 SetupBuddyData: the WStrCmp loop head sits at +0x626 in the game (need 10, no pad);
ours had one extra `mov ecx,eax` (2 bytes) in front, need 8, `jmp; lea ebx,[ebx]`. Fixing that
instruction removed the padding. loopcmp.py lists PAD/NOPAD functions; read them as size differences.

**c2 merges two pointers walked in step into one register plus an offset and keeps the SECOND one.**
WStrCmp's `a++; b++` inlined into a caller becomes `b` in a register, `a` as `[off + b]` (walk.cpp: ten
forms, all the same: increment order, declaration order, local copies p/q in either order, int c/d,
both loads at the top, swapped call arguments (then the other string is `b`), reversed parameter
declaration). The kept pointer is the one the body dereferences second (`d = *b`), whatever its value
or position in the parameter list. 0xEAC60's two copies follow this (`WStrCmp(g_defaultRecordName,
name)`: name walked). 0xBBB90's copy walks the FIRST-loaded string (the roster name, `mov dx,[eax]`
first, `cmp word [esi+eax],0` in the `!c` arm), which no two-pointer form gives (61, or 40 with the
call swapped). Written with one walked pointer and a byte offset (`int off = (const char *)b - (const
char *)a; ... d = *(const UTF16 *)((const char *)a + off); a++;`) it gives the game's code with only a
register swap left (9: off/m_scroll in EDX/EAX vs the game's ESI, c in SI vs DX; off declaration order,
`UTF16 d, c`, int-cast offset, `i - m_scroll` inline: all 9). Treat the offset form as the recipe for a
game walk whose first-loaded pointer is the register one; the original source probably differs
(another string helper), but no natural form was found.

**Applying esc164's do-while to the listed functions.** 0xEAC60 FeListScroll (widgets_007): the two
inlined copies are the mode 1/2 tests in front of the `L"$ "` copy, not the mode 3/4 ones; with a
TU-local do-while WStrCmpInline there both loops come out unrotated, 1237 -> 1190 (at mode 3/4: 1350,
the loops land at the end). 0x16D420 AIAddSweptBox (ai_014): `for (;;) { f = KeyNodeFlags(); if (f == 0
|| ++iter == 0x80) break; ... }` peeled the call; `do { ... } while (f != 0);` keeps one call at the head
like the game (1936 -> 1945: the game sets the call's arguments up in a shared latch block, from stack
slots, ours at the head). Its other three unrotated game loops are `while (id != 0xFF)` walks whose
condition changes at the end of the body, so the esc164 fold does not apply; open. 0x175B10
UpdateTarget (ai_016): the draft has 2 of the game's 5 loops (291 vs 363 instructions), so the loop
shape is not its first problem; not attempted. For CB3SatNavComponent's loader waits (0xD9730, 0xD9860,
0xDD9C0, 0xDAED0, 0xDB4E0, held by esc165) use esc164's `int s; do { s = FeLoaderRaw<int>(0x23C); if
(s == 0x17) break; WidgetStreamPoll(); } while (s != 0x17);`; in 0xD9730 the game loads 0x17 into EDI
before the loop (`cmp [g],edi`), and any padding there will follow the bytes in front.

**tools/loopcmp.py** (from build/agent_esc164/loopcmp.py): per NONMATCHING function, unrotated loops
(the LAST backward branch to a head is an unconditional `jmp`, a conditional exit inside, no `ret` or
outward `jmp` in the range; esc164's version also rejected any backward conditional jump into the
range, which hid loops with a `continue` edge or an inner loop) and padded heads, in the game and in
our last harness DLL. Output build/reports/loopcmp.tsv; `--va` lists every head with its pad and need;
`--padrule` prints the game's statistics above. First run: 1304 NONMATCHING functions, ROT 16 (0x16D420,
0x16F6C0, 0x1742F0, 0x175190, 0x175390, 0x175B10, 0x176290, 0x178630, 0x1B7EF0, 0x93B60, the five
CB3SatNavComponent waits, 0xEAC60), PAD 143, NOPAD 149; after this batch ROT 14, PAD 143, NOPAD 148.

## esc167: trackregion.h consolidation and the loader wait loops

Report build/reports/esc167.txt (docs/research/batches/esc167.md).

**trackregion.h takes every private copy without a score change.** widgets_004/005 (EventRegionOf ->
EventTrackRegion), CB3SatNavComponent (TrackRegionOf -> TrackVariantRegion), C_vt_003ABECC and C_vt_003AC0F8
(TrackRegionOf -> TrackIdRegion), profile_001 (TrackRegion -> TrackRegionAt, FindVariantIdx/TrackVariantSlot
-> TrackIndexOf) and camera_004 (`GetTrackRegion(FindTrackIndex(GetEventTrack(e)))` with harness inline
copies -> `CgsID track = GetEventTrack(e); TrackVariantRegion(track)`, GetEventTrack stays a call there):
every MATCH kept, every score equal (0x1D4C0 1022 -> 1021). The switch-form TrackIdRegion and the
`default:`-inside-switch or if-chain private bodies compile the same; `inline` vs `__forceinline` too.

**The game's unrotated wait loops are rotated loops whose two tests were cross-jumped.** Evidence in the
game: 0xD97DC, 0xDA05F and 0xDDCBC load the constant into a register first (`mov edi,0x17; cmp
[0x4D4244],edi; je out; mov esi,..; call StreamReady; jmp back`). c2 puts a constant in a register only
when it is used more than once at register allocation (as with 0x1A in ESI in the same functions, used by
the `!= 0x1A` test and the store), so these loops had two `cmp [g],0x17` (peeled + bottom) that a late
pass merged. 0xDB891 (Func_DB4E0) is the same loop left rotated: the guard `cmp [g],0x17; jne` jumps
straight into the body, and the peeled test has other instructions scheduled between it and its `je`.
0xDB080 (Func_DAED0) is reached only by jumps from both if/else arms and is padded (`lea ebx,[ebx]`), so
esc164's "the game never pads these heads" does not hold there. In our builds the rotated forms
(`while`, explicit peel `if (g != K) do Poll(); while (g != K);`, a `while` on a separate symbol for the
state) keep `mov edi,0x17` too, but the peeled load is scheduled above the preceding 0x1A store (`mov
eax,[g]; mov edi,0x17; cmp eax,edi; mov [+0x240],esi; je`), so the two tests differ and nothing merges
(0xD9730 28). Why the game's scheduler kept `cmp [g],edi` behind the store (it does at all four sites) is
open; it is not volatile in our forms, nor the store through a separate symbol.

So esc164's do-while is the closest form, not the original one: 0xD9730 28 -> 11, 0xD9860 208 -> 154,
0xDD9C0 141 -> 133. What is left in each is the same three-row tail: the game's `mov edi,0x17` (5 bytes)
where ours has the immediate in the cmp, and therefore head padding in ours (esc166: the 5 missing bytes
move the head to need <= 8). 0xDAED0's wait loop already matched (its head is a join point).

Side finding (0xDAED0 568 -> 455): the movie chosen for the picked vehicle was inverted in our draft (the
game stores 0x80 for a LOCKED entry: `movzx edx,[sel]; ..; cmp eax,-1; je m08; mov dl,[eax+g_unlocked];
test dl,dl; sete al; test al,al; jne 0x80` = `if (!IsLocked(entry re-read)) m_08 else 0x80`, the
re-read because two calls intervene); `CVec2 box = GetLayoutBoxPos(..)` before the quotient sum (the
game calls first); the 0x571740 and 0x571750 pairs are stored as CVec2 copies (integer moves). Left: the
game also copies the call result and the quotient pair into temporaries with integer moves before the
`addss` (a by-value sum; by-value CVec2 parameters do not compile, C2719 align(8)). The padding register
also differs at 0xDB07A (game `lea ebx,[ebx]` 6 bytes, ours `lea ecx,[ecx]` 3 bytes after a 3-byte-larger
block), i.e. a size difference in front, per esc166.

## esc168: three scheduling/convention near-misses closed

Report build/reports/esc168.txt (docs/research/batches/esc168.md). Three MATCHes from three different causes.

**A pointer made from raw byte arithmetic is an alias barrier; a member access is not.** NameEntryActivate
0x7A4F0 (score 8): the game loads `view->name[0]` (+0x40) after the two word stores to the menu header
(+0x48/+0x4A) and the title chain; ours hoisted the load above the stores. Written as `view->header.count =
0` the compiler knows the stores and the load are different fields of one object and may reorder them.
Written through `SMenuHeader *header = (SMenuHeader *)((char *)screen + 0x48);` (the form the look-alike
ShowMenu functions 0x8D330/0xB2E50 use, `header = (SMenuHeader *)(p + 0x18)`), the stores go through an
unrelated pointer, the load can't pass them, and the function MATCHes. `SMenuHeader *header =
&view->header` (a typed member address) was worse (31): the address-of keeps the field identity. Use it when
the game keeps a load below stores that ours hoists above them (the reverse of the "store forwarded" cases).

**c2 emits the last of a run of independent global copies first.** ApplyHostResult 0x6D9C0 (12, all
instructions agree, only "addresses map inconsistently" over three globals): the source `tour = s[0x28]; b70
= s[8]; b74 = s[0xC];` came out in the order b74, tour, b70; the game's order tour, b70, b74 comes from
writing `b70; b74; tour` (MATCH). When only the address mapping of a block of `g = x` copies disagrees, rotate
the statements: the game's first copy is the source's last.

**esc44's wrapper also covers a non-aligned callee's EBX param under a body-local CVec2 temporary.**
ShowJoinProgress 0xAA2F0 (9): WStrFormat's arg in EBX (`xor ebx,ebx` before the call) went to the stack
in ours; esc155 had shown that the HarnessFormat call sites alone give EBX. The cause was ShowJoinProgress's
own body: the inline ShowTextPanel's CVec2 temporary makes it an aligned caller (R11/esc43). Calling
WStrFormat through `static __forceinline void JoinFormat(dst, fmt, name) { WStrFormat(dst, fmt, name, 0, 0,
0); }` (no aligned object) gives the game's code (MATCH, the other 9 MATCHes in the TU kept). Other
WStrFormat callers with an inline CVec2/CVec4 and `push ebx`-style arg setup (the "ebxhunt" final-link
losses) are candidates for the same wrapper.

Not closed: 0xBBB90 (9, pure register swap off/m_scroll ESI vs EDX/EAX; a name local and split c/d
declarations: 9); 0xB2520 (12, frame 0x20 vs 0x18: the `int &` field references were not the cause, a
TU-local SSelectionView struct gives the same 12; without the TrackIndexOf line the frame grows to 0x28, so
the two dead dwords are spill-allocation leftovers); 0x12C670 (9, SIB base/index order does not follow the
source's operand order: three address forms all 9); 0x149DB0 (12, a by-value CVec3f helper and a reused temp
both 12); 0xA6140 (15 -> 14 with C_vt_003ABDEC's named `items = m_items` copy after item 0; the list/items
EAX/ECX swap remains); 0xC0960 (58) not attempted.

## esc169: the done-flag wait loop

Report build/reports/esc169.txt (docs/research/batches/esc169.md); labs build/agent_esc169/ (w2.cpp: a wait
loop behind a store, `/DV=n`, read with `--dump _Wait`; tu.cpp: CB3SatNavComponent with `/DV= /DW=` variants).

**An unrotated loop with its constant in a register is a done-flag loop.** The game's waits at 0xD97DC
(Slot0), 0xDA05F (Release) and 0xDDCBC (Func_DD9C0) are `mov edi,0x17; L: cmp [0x4D4244],edi; je out;
mov esi,0x4D4008; call StreamReady; jmp L`. The source is

    bool idle = false;
    while (!idle) {
        if (state == 0x17)
            idle = true;
        else
            Poll();
    }

(`do { ... } while (!idle);` gives the same code). c2 threads the flag away: both tests of `idle` become the
same `state == 0x17` compare (so 0x17 has two uses at register allocation and gets a register), and the
two identical compare blocks are merged afterwards, leaving the test at the top and a `jmp` back.
w2.cpp, all behind a `g_req = 0x1A` store:

- `while (g != K) Poll();`, explicit peel `if (g != K) do Poll(); while (g != K);`, goto with two tests,
  `for (; g != K;)`, `for (;;) { if (g == K) break; Poll(); }`, `int s = g; while (s != K) { Poll(); s = g; }`:
  all rotated, and the peeled test is always split (`mov eax,[g]; mov ecx,K; cmp eax,ecx`) even with
  nothing in front of the loop or at a join point; only the bottom test is `cmp [g],ecx`. So esc167's
  "the peeled load is scheduled above the store" was a symptom: c2's rotated copy never folds the load,
  whatever the aliasing (volatile store and load: still split).
- esc164's `int s; do { s = g; if (s == K) break; Poll(); } while (s != K);` and `do { s = g; if (s != K)
  Poll(); } while (s != K);`: unrotated, `cmp [g],K` immediate (the bottom test folds before register
  allocation).
- `do { if (g == K) break; Poll(); } while (g != K);` and a do-while on an inline `IsIdle()`: rotated,
  both loads split, immediate (c2 CSEs the bottom load into the next top test).
- `bool idle; do { idle = g == K; if (idle) break; Poll(); } while (!idle);` (and `for (bool idle = false;
  !idle;)`, `bool busy = g != K`): unrotated, K in a register, but the flag stays (`sete al; test al,al`);
  as `int`: `xor eax,eax; cmp; sete; test eax,eax`.
- `if (g == K) idle = true; else Poll();` inside `while (!idle)` or `do .. while (!idle)`: `mov ecx,K; L:
  cmp [g],ecx; je out; call; jmp L` = the game.

Results: 0xD9730 Slot0 11 -> MATCH (with the case-2 colour reset written through a `CGt2dFrame *node =
m_228` local: `node->colour` keeps the node in EBX and adds 0x10 with `lea`, where the `(CVec4 *)(m_228 +
0x10)` cast form loaded into EAX and `add eax,0x10`; `&node->colour` through a CVec4 pointer local also
4). 0xD9860 Release 154 -> 148 (its wait loop now equal, no head pad). 0xDD9C0 133 -> 129 (loop equal
except a `lea ecx,[ecx]` pad caused by the register differences in front, esc166). 0xDAED0 455 = 455: at
0xDB080 the head is a join of two if/else arms and the game's 0x17 is an immediate; the done-flag form
gives exactly that too, so all four sites now share one source form. 0xDB4E0's loop (0xDB891) is a
genuine rotated `while` (guard threaded into the body from an earlier `state == 0x17` test, immediates)
and stays a while.

What the loops wait for: CB3FrontEnd +0x240 is the background movie index, +0x23C its state (0x18 closed,
2 buffer set up, 0x17 open; StreamReady 0x151D0 advances it one step per call). Movie 0x1A is
`D:\tracks\_FEMain.xmv` (g_feMovieNames 0x383600[0x1A] -> 0x3A8E04), 0x80 is `D:\tracks\Static.xmv`
(0x3A8480), 0x1B `D:\ovid\complock.xmv`. Slot0/Release/Func_DD9C0 switch the background back to the
front-end main movie when it is not already playing (Func_154A0 closes the current movie, StopMovie
stops its soundtrack) and block until it is open; Func_DAED0 switches to the picked vehicle's preview
movie, or static noise for a locked one.

Scan for more: a game loop head preceded by `mov r,imm` and tested as `cmp [mem],r` with a `jmp` back
(tools/loopcmp.py --va lists unrotated heads) is a done-flag candidate.

## esc170: the WStrFormat1 wrapper and the other WStrFormat callers

esc168 matched 0xAA2F0 by calling WStrFormat (0x1B2FF0: 5 stack args + arg4 in EBX, caller pops 0x14)
through a TU-local `static __forceinline` wrapper. esc170 checked the seven NONMATCHING WStrFormat callers
left by esc155/esc157 for the same symptom: ours pushes a sixth argument and pops 0x18 (`push eax; push eax`
zeros, `add esp,0x18`) where the game has `xor ebx,ebx` and pops 0x14.

1. Only FeTitleApplyStyle 0xC8CD0 had it (its body holds two CVec2 locals: an AE W function, R7b). Through
   the wrapper, 195 -> 138. The other six already pass arg4 in EBX (0x98E80, 0xD6250, 0x71F30's caller
   pattern, 0xB3E70, 0x615D0, 0xA3D80); in 0x615D0 and 0xB3E70 a wrapper changes nothing (104, 89), so a
   wrapper is not a general cure for differences near a WStrFormat call.
2. The wrapper is now shared: `WStrFormat1(dst, fmt, arg)` in include/cg1/wstring.h; 0xAA2F0 (esc168's
   JoinFormat) moved onto it and still matches. Use it only where the symptom above shows.
3. `heap += n` versus `heap = p + n` (a bump allocator): `UTF16 *t = g_feTextHeap; g_feTextHeap += 0x40;`
   gives the game's `mov ecx,[g]; mov esi,ecx; add ecx,0x80; mov [g],ecx` (load, copy, add on the loaded
   register). `g_feTextHeap = t + 0x40` gives `mov esi,[g]; lea ecx,[esi+0x80]` (0xC8CD0 91 -> 38). In
   0x71F30 the game shows the same shape and `+=` was already there; `= dst + n` cost 10.
4. A common load hoisted above a two-arm branch in the game (`mov ecx,[g_textBank]; mov edx,[ecx+0xc]`
   before `cmp eax,2; jge`) = a local read before the branch and used by both arms (`const UTF16 **strings =
   g_textBank->strings;`): 0xC8CD0 118 -> 101; with the per-arm `fmt = strings[752]` read before the name
   stores, 91.
5. A call argument the game loads before another one (`mov ecx,[tex]` before `movsx eax,[w+8]` for
   `Alloc(g_feTexDict.m_textureId, w->m_layer + 2)`) = that argument read into a local first (0xC8CD0 38 -> 22).
6. 0x615D0: the game's flagB arm pushes its own WStrFormat args and jumps into a shared `lea edi; xor
   ebx,ebx; push edi; call` tail = two source calls (one per arm, each with its own fmt local), cross-jumped
   by c2 (135 -> 104). 0xA3D80 is the opposite: the game keeps two near-identical calls apart (the text in
   ECX in one, EAX in the other) where ours cross-jumps them into one (264 vs 286 insns): open.

Left in 0xC8CD0 (22): the `strings` local lands in ECX (game EDX) and the pivot push / `w->m_14` store
schedule before SetPromptText.

## esc171: the done-flag form for walks and pumps

Report build/reports/esc171.txt (docs/research/batches/esc171.md); labs build/agent_esc171/ (tu16.cpp,
tu16b.cpp, tu14.cpp, abf94.cpp, onl1.cpp: TU copies with `/DV=n` variants; run.sh / run2.sh).

**esc169's done-flag loop is the general source of the game's unrotated loops, not only of wait loops.**
The value tested need not be a constant in a register: a NULL test of a call result (PollDialog10 0x93B60
`name = BuddyApiNameAt(..); if (!name) ...`), a `size <= 0` test (receive pump 0x1B7EF0) and the AI's
`id == 0xFF` road walks all come out top-tested with a `jmp` back when written as

    bool done = false;
    while (!done) {
        id = nodes[node].m_seg[link]; next = ..;    // loads at the head (0x175190, 0x93B60, 0x1B7EF0)
        if (id == 0xFF)
            done = true;
        else {
            ...                                     // break / return / goto for the other exits
        }
    }

or with id/next loaded in front of the loop and again at the end of the else, when the game's head is the
compare alone (`cmp al,0xff; je`: the kind-4 walks of 0x16F6C0, the three walks of 0x16D420). esc164's
do-while (`do { ..; if (id == 0xFF) break; ..; } while (id != 0xFF);`) gives the same code where the test
follows the loads (0x175190 91 = 91, 0x93B60 106 = 106, 0x1B7EF0 59 = 59), and `do .. while (!done)` too.
`while (id != 0xFF)` with the loads at the bottom, `for (;;) { ..; if (id == 0xFF) return; .. }` and the goto
loop all rotate.

**In the AI walks the segment address comes after the ClearAhead test.** The game indexes
`g_roadSegs[id].m_track` for the expanded ClearAhead (`shl esi,3; mov ebx,[esi+0x60EA30]`) and makes
`&g_roadSegs[id]` (`lea edi,[esi+0x60EA2C]`) only after it. `if (!ClearAheadInline(g_roadSegs[id].m_track,
n, 1)) break; CRoadSeg *s = &g_roadSegs[id];` instead of `CRoadSeg *s = &g_roadSegs[id]; if
(!ClearAheadInline(s->m_track, ..))`: 0x16F6C0 293 -> 220 (with the done flag; 327 before), 0x16D420 1837 ->
1789 (but 1953 without the done flag: the two changes go together).

Results: 0x1B7EF0 158 -> 2 (also a harness fix, below), 0x93B60 173 -> 106, 0x16F6C0 327 -> 220, 0x16D420
1945 -> 1789, 0x178630 193 -> 157, 0x175190 123 -> 91. Not taken: 0x1742F0 AILaneLength (189; the done flag
is unrotated but c2 merges the id load into the head as well, 196-244) and 0x175390 AILanePoint (108; the
done flag flips the LTCG parameter homes to lane=EAX/seg=ECX, 111). 0x176290 (its two lane-hop walks are
written as one `for (link)` loop over MvpLinkSeg; the game has two `id == 0xFF` walks) and 0x175B10 (draft
has 2 of the 5 loops) need restructuring first.

Limits seen:
- **A second flag loop in the same function may not be threaded.** 0x178630 RoadLinkReaches: the link-0
  walk comes out right, the link-1 walk (loads at the head, exits `return false` / `goto step`) keeps its
  flag as a stack byte (`mov byte [esp+0x1c],0 .. test al,al`), with the same or a separate flag variable;
  esc164's do-while there duplicates the walk (302).
- Harness: 0x1B7EF0's CheckPacketParity stand-in (g_sink body) was given pkt=EAX/len=ECX by LTCG where the
  game has ECX/ESI; with the real body (src/cg1/online/C_vt_003AC7CC.cpp, copied into
  harness/cg1/online/online_001.drv.cpp) the convention is right and 59 -> 2. What is left there is the
  order of the two argument moves before DispatchMsgSlot (`mov ebx,ebp; mov esi,eax` in the game, reversed in
  ours; `if (CNetPlayer *p = ..)` and a msg copy local: same).
- 0x93B60: with the loop right, ours pads the loop's exit block (`lea esp,[esp]` before the m_150 test) and
  the game pads a later loop head (+0x14F); one EDX/EAX choice in the 0x4D text arm.

## esc172: the two esc161 large functions, second session

Report build/reports/esc172.txt (variant specs build/agent_esc172/*.json for build/agent_esc161/gen.py).
Results: Func_C0960 0xC0960 (carstats, showroom intro camera) 58 -> 0 MATCH; CB3EventSummaryComponent::Show 0xC4AC0
364 -> 298. Nothing lost (progress.py on both TUs: only 0xC0960 changed).

- **An out-of-line header inline needs a COMDAT stand-in (R8 applied to a harness).** 0x340E0 is the out-of-line
  copy of vec4.h's asm `Lerp`, so the game's callers assume it clobbers every XMM register (R8 "COMDAT callees
  hide their clobbers"). The carstats driver defined the stand-in as a plain function; LTCG then knew it writes
  only XMM0/XMM1, and 0xC0960 kept case 3's `c.z = 0.0f` in XMM2 across Lerp and StartFlash and reused it for
  `m_ec = 0` (so case 3's tail was not shared with cases 1/2, and the zero sat in XMM2 instead of XMM0). Defining
  the stand-in `inline __declspec(noinline)` (with one driver call so the COMDAT is emitted) gave the game's code:
  58 -> 28. A quick diagnostic was `xorps xmm2..xmm7` in the stand-in's asm (also 28; only xmm2: 91, the zero moved
  to XMM3). Symptom to look for: a float constant or value kept in XMMn (n >= 2) across a call where the game
  re-materialises it, with the callee being an out-of-line header inline (Lerp 0x340E0, CVec4 operators, ...).
- **A scaled member assigned in two statements.** Case 4's `cam.row[3].y = (s*0.4f + 0.75f) * (lo - hi);` gave
  `mulss xmm0,xmm1` and the s/lo/hi spills in other slots; `cam.row[3].y = s*0.4f + 0.75f; cam.row[3].y *= lo - hi;`
  (or a local `y` with `y *= ...`) gives the game's `mulss xmm1,xmm0` and all three slots: 28 -> 4. The operand
  swap, `hi` first, folding the scale into s and a `k` local (esc161) all gave identical code.
- **Block-scoped vector locals reorder the call-result temporaries.** The last 4 points were the four Lerp result
  temporaries (no direct reference, only `lea eax,[esp+k]`) in the reverse order of the game's (game: case 2 lowest,
  then 1, 3, 0). The a/c argument vectors were function-scope; declaring `CVec4 a, c;` inside each of cases 1-3
  gives the game's order: MATCH. Neither the temporaries' own form (named, assigned, wrapper, case order: esc161)
  nor `c, a` order or a/c before `cam` moves them; the scope of *other* locals does.
- **Show: a variable's initial value is the entry's constant register.** The game zeroes EBX first and stores
  `m_0B`, `m_68` and `big` from BL, then uses EBX for `m_rows = 0` in the call-free cases. That is `extra`'s
  initialiser: `unsigned short *extra = 0;` with no assignment in cases 3/8/9/17 (which reach the footer with the
  initial 0) and the per-case `extra = 0;` (esc161) kept only after loops/calls: 364 -> 304. Removing every per-case
  assignment instead: 587. One function-scope `int i` for the six row loops (the title loop keeps its own): 298.
  Left: a separate constant-zero web in EDI (free-list compares/stores, m_rows = 0 in 3/9/17/15) where the game
  uses EBX; extra declared first, assigned after the flag stores, `big` assigned late: no change.
- **Show's text[i] reloads are not an escape.** Storing `text` into a global (a hard escape) keeps the reloads
  CSE'd (`lea edi,&text[i]`, then `cmp word [eax],0` on the loaded value), while the game reloads `text[i]` even
  between `test` and `cmp` with nothing in between. So the escape idea of esc161 is ruled out; the two loads are
  separate expressions to the compiler (a source shape not yet found).

## esc174: audit of stand-ins for out-of-line header-inline copies

Report build/reports/esc174.txt. Follow-up of esc172's COMDAT finding (R8, ltcg-conventions "COMDAT callees hide
their clobbers"): the game's callers of an out-of-line header-inline copy (a COMDAT) assume the full standard
clobber set, EAX/ECX/EDX and every XMM register. A stand-in that LTCG can see through gives the caller a narrower
set, and the caller then keeps values in those registers across the call.

**Where the plain stand-ins were.** Most out-of-line copies are reached through the real header inline, which is
a COMDAT already: `#pragma inline_depth(0)` around the call, or a harness side file that includes
src/core/vec4.cpp or src/app/app_001.cpp under inline_depth(0) (harness/*.vec4.cpp, *.max.cpp). The audit found
the plain ones only where src calls the copy under **another name**:
- `Min_114E0` (extern "C", aliased to `?Min@@YAHHH@Z` with /alternatename; screens_030 BoardApply 0x8BFF0 and
  CB3SatNavComponent Func_DC3E0 0xDC3E0). Its driver bodies were `{ sink = a; return b; }`. The fix is the driver's
  opaque clobber call added to the body: 756 -> 741 and 1458 -> 1393. So the full-clobber rule matters for
  integer registers too, not only XMM.
- `Vec4LengthPlain` / `Vec4NegPlain` / `Vec4LerpPlain` (camera/C_vt_003AA0C4, CFlowTimer::Update 0x15D340).
  These stand-ins already ended in `g_fp()`, which gives the full clobbers, but they were plain functions, so LTCG
  gave them register conventions. As COMDATs with the originals' bodies (Length from the header, the
  operator- asm, the carstats Lerp asm; `inline __declspec(noinline)` plus an EmitPlain driver function that
  calls all three, reached through a volatile function pointer so the COMDATs are emitted) they gave
  195 -> 171. The original's call order in the
  acc update then gave 171 -> 160 -> 125 (`pull = d * gain; len = Length(d);
  acc = Vec4Add(Vec4Add(acc, pull * len), Neg(vel) * damp)`). What is left: LTCG schedules the side-effect-free
  Length COMDAT call after the Neg call, while the game calls Length first.
- src-side wrappers `static __declspec(noinline) float LengthOf(const CVec4 &v) { return v.Length(); }`
  (vehicle_012 0x18EA50, audio_015 0x150D40) stand for the out-of-line Length 0x13C10. `static` makes them
  local functions that LTCG can see into. Making them `inline __declspec(noinline)` gives 0x18EA50 323 -> 284.
  For 0x150D40 the harness reports "symbol not found", so its score can't be read; nothing else in audio_015
  moved.

Classified as already clobbering (no change): carstats Vec4LerpPlain (esc172), race_001/traffic_003
NormaliseLength (`g_fp` calls), and every real-body include. C_vt_003AAE48 ClampTop calls MinF under
inline_depth(0), so it is a real COMDAT. render_022's LengthV is called only by the driver and doesn't matter.

**Not resolved: is NormaliseLength (0x2C0D0) a COMDAT?** Our src defines it as a plain member
(gamemodes_016, intrinsics with no asm), and 11 harness side files include that real body. world_009.vec.cpp,
however, adds `xorps xmm4-7` to its copy because 0x19DF4A's caller spills its XMM values across the call.
The original's body writes ECX, EDX and XMM0-3. If the game's copy is a header inline (symbols.csv calls it "CVec4
header inline; out-of-line copy"), then all 54 callers assume full clobbers, and the 11 real-body includes give
them a narrower set. Test: make the copy `inline` in one TU's side file (e.g. a local
`inline __declspec(noinline)` definition in place of the include) and score that TU.

**Detection (scriptable).** For every harness function definition, or src declaration plus harness
definition, whose VA (from a comment on its line or the line above, a src
`/alternatename`, or a symbols.csv name match) is a header-inline out-of-line copy, flag it if its body is
none of the following: (a) `inline` together with `__declspec(noinline)`; (b) a call to a real header inline
under `#pragma inline_depth(0)`; (c) an indirect call through a volatile function pointer (`g_fp()`). The VA
counts as a header-inline copy when it has a `HEADER_INLINE(...)` marker under a `// FUNCTION:` line in src, or
its symbols.csv note says "header inline ... copy" or "out-of-line copy" (but not "plain copy"/"plain twin": the
R6e plain copies are real non-COMDAT functions with exact clobbers). Also flag src `static __declspec(noinline)`
wrappers whose whole body is one call to a header inline (`return v.Length();`). Form (c) is enough for
clobbers, but (a) also gives the original's convention.

## esc173: volatile policy

User policy (2026-10-17, docs/RULES.md): `volatile` in game code is a documented exception like hand asm. It is spelled
`MATCH_VOLATILE` (include/core/conv.h, `#define MATCH_VOLATILE volatile`; a PC build may define it empty) and only where
it is the only form found that matches, with a comment. Sweep of src/ + include/ (list: docs/research/batches/esc173.md):
all 58 code uses were rebuilt without it; 11 stayed plain (MATCH or the score equal/better: e.g. audioengine.cpp spill
0x1CCED0 100 -> 76, SyncSnapshotToSession `changed` 0x2AF10 126 -> 116, race_001.cpp 0x164FB0 95 = 95), the rest went
back as MATCH_VOLATILE after the plain form lost a MATCH or raised the score (e.g. 0x2A180 286 -> 720 plain, 0x13DE10
848 -> 901). A header use needs `#include "core/conv.h"` in that header (random.h, input.h, filedevice.h, carview.h,
musicplayer*.h got it). `g_timeNow` stays MATCH_VOLATILE because ~10 harness drivers define it `volatile float` (C2373).
Tooling uses (g_linkEscape*, harness_escape, g_fp) stay plain `volatile`. Method that worked: strip every use, one
forced full progress.py run (~20 min, background), compare per function with a pre-run snapshot, restore only the losers.

## esc175: Lerp 0x340E0's convention and NormaliseLength 0x2C0D0's stand-in form

Report build/reports/esc175.txt (scripts and score snapshots in build/agent_esc175/: scores.py runs
`harness.py --score all` per TU, cmp.py diffs two runs, livexmm.py, lerpsites.py).

**Lerp (vec4.h): the sv57_02 header change is rejected.** The game's 0x340E0 takes the result slot in EAX and a, b, t
on the stack (all 19 call sites push t, b, a), and reads them as `mov esi,[ebp+8]` / `mov edi,[ebp+0xc]`. Our
header's pointer-local form (`pb = &b; pa = &a; mov esi, pa; mov edi, pb`) gives b in ECX and both locals spilled
(score 19). Naming the params in the asm (`mov esi, a`) gives 0x340E0 MATCH, measured over all 28 Lerp TUs: also
math_001 0x1B1370 211 -> 190, 0x1B1780 518 -> 459, 0x1B24A0 105 -> 94, but 6 MATCHes lost (0xCA700, 0xE8B70,
0x4F630, 0x51970, 0x520D0, 0x59BD0) and 0x5A640 6 -> 120, 0x59850 19 -> 98, 0xE8A70 30 -> 105, 0x542D0
268 -> 396. Cause: the inlined copies. lerpsites.py lists every copy of the asm body in .text (~95): almost all
store both addresses to stack slots and reload ESI/EDI from them, even for constant globals
(`mov [esp+0x14],0x54fa20; mov [esp+0x18],0x54fa50; mov esi,[esp+0x18]; mov edi,[esp+0x14]`, 0x51A29), which
only pointer locals give; params named in the asm (references or pointers, tested at 0x51970) are folded to
`mov esi, imm`. Other forms: `mov esi, pa` + `mov edi, b` (sv23_05) loses the same 6; `pa` declared before `pb`
loses 3 (slot order; the game stores b's slot first); reference locals `const CVec4 &pa = a` give exactly the
pointer-local code; 15 more out-of-line Lerp call sites in render_007's driver change nothing for 0x340E0.
What the inlined copies also show: the locals are coalesced with a caller's incoming stack parameter when the
argument is one (0x1B15EF `mov esi,[ebp+8]`), and a const global (0x3FFB40) is folded into `mov edi, imm` while
a non-const one (g_hudManager 0x54FA20) is stored to a slot. So the game's 0x340E0 is the pointer-local body with both
params left on the stack and coalesced; our LTCG gives one of them a register (ECX). Why the game's LTCG kept
them on the stack is open (not the number of call sites). The 4 out-of-line callers named by esc174 (0x542D0,
0x5C380, 0xE8A70, 0xC6720) stay blocked on that.

**NormaliseLength 0x2C0D0 is an out-of-line header-inline copy (COMDAT).** livexmm.py lists, for every call site
of a function, the XMM registers read after the call before any write. 0x2C0D0: none at any of its 54 sites,
though the body writes only XMM0-3, ECX and EDX. A plain LTCG callee for comparison, 0x194380: callers keep XMM4
or XMM4/5 across it (0x50501, 0x16A1BE, ...). So the callers assume the full clobber set (R8 "COMDAT callees hide
their clobbers"), with this in EAX (an LTCG convention). The 14 harness copies (11 real-body includes of
gamemodes_016.cpp, world_009 real body + `xorps xmm4-7`, race_001/traffic_003 `g_fp` stand-ins) are now one
shared definition, harness/common/normaliselength.h: `inline __declspec(noinline)` with the original's body
plus an extern emitter function (external linkage, so the front end emits the COMDAT in that module without a
driver call). Scores: 0x16A0A0 153 -> 147, 0x16A4E0 44 -> 30, 0x1AB820 1426 -> 1374, 0xFF270 87 -> 80, 0x12E4D0
689 -> 681, 0x1965F0 473 -> 465, 0x2C640 1488 -> 1413; 0x19DDF0 75 -> 79 (its first differences are the frame
size and an XMM2/XMM3 swap before the call); race_001/traffic_003 unchanged (their g_fp stand-ins already gave
full clobbers). No MATCH status changed (progress.py, 13 TUs).

Test for "is this out-of-line function a COMDAT?": run build/agent_esc175/livexmm.py on its VA. If no caller keeps
any XMM register (other than the result) live across the call, and the function is large enough that a plain
callee would leave registers free, give its stand-in the COMDAT form.

## esc176: the 2D text-draw cluster (offsets passed by reference to draw helpers)

Report build/reports/esc176.txt. Cluster from blockscan: a 20-insn block (`xorps mov movss x6 mulss ... cmp
movss mov mov je`: shadow colour, offset product, inlined Set2DTexture) and an 11-insn draw block shared by
render2d_005 0x1C2110/0x1C5230 (shadow text), 0x1C2210/0x1C5330 (4-way outline text), 0x1C23E0 (caption) and
hud/strikeout 0x55400.

- **Slot evidence for reference temporaries.** In the game every draw after the first passes a CVec2 that lives
  in ONE slot shared by all the draws' offsets: 0x1C2110's zero origin reuses the first offset's slot
  ([esp+0x18]); in 0x1C2210 the two ring offsets and the zero share [esp+0x28], while `origin` (modified in
  place, `origin.x = nx`) keeps its own. Ring offsets are built in a separate slot and copied in with two
  integer moves. Named CVec2 locals (src before) give the wrong sharing (a named ring offset shares the product
  temp's slot). Passing the offsets as rvalues to `inline` helpers taking `const CVec2 &` reproduces every slot:
  the CVec2 ctor `CVec2(0, 0)` builds directly in the reference temporary, and a maker that returns through a
  named local (`inline CVec2 Vec2(float x, float y) { CVec2 r; r.x = x; r.y = y; return r; }`, no NRVO in VC7.1)
  gives the build-then-copy. Helpers in include/cg1/twodtext.h (DrawStripRef/DrawTexStrip for 0x1C7710,
  DrawRectsRef/DrawTexRects for 0x1C7430; the Tex variants call Set2DTexture inside, after the offset argument is
  evaluated, so the product stays before the compare). Results: 0x1C2110 33 -> 30, 0x1C5230 33 -> 30, 0x1C5330
  129 -> 54, 0x1C2210 129 -> 56 (every slot now equal), 0x55400 1030 -> 1021. No MATCH lost (progress.py on
  render2d_005, strikeout, flow_003).
- **Ruled out: callee mod/ref.** A Draw2DTexturedStrip/Draw2DRects stand-in that only reads `*origin` (no
  `g_esc2 = origin` escape) changed no score in render2d_005 with either named-float or recomputed negations;
  VC7.1 LTCG does not CSE a local's fields across a call that received its address. The game's reuse of
  `0 - origin.x` / `0 - origin.y` after the calls is named floats (`nx`, `ny`) in the source. Reading `colour->w`
  in that stand-in even cost three MATCHes (it moved colour off ECX): keep the shift pin as the first use.
- **Open (shared by all four): the Set2DTexture compare schedule.** Game: `mov edi,[font+4]` between the product
  and the offset copy, then `cmp edi,[g_2dTexture]` folded; ours keeps the fold off (`mov eax,[g_2dTexture]`
  hoisted, `cmp edi,eax` last). Not moved by: tex param first/last in the helper, early-return Set2DTexture, a tex
  local (folds, but tex lands in EAX and is spilled: 46), `g_2dTexture != tex` (esc99, worse), a read-only callee.
  Also open in 0x1C2210/0x1C5330: the product's operand loads (game x loads scale first, y loads size first);
  source operand order and an explicit ctor don't move it.
- flow_003 0x655A0/0x65BF0/0x64BD0 are not part of this helper (their shared block is a `call 0xC9F10` text
  set-up with table loads the game hoists above the branch); not attempted.

## esc178: the Set2DTexture compare schedule is the font pointer read into a local

Report build/reports/esc178.txt (follow-up to esc176, render2d_005 draw callbacks).

- **The compare form (0x1C5230, 0x1C2110: 30 -> MATCH).** Game: `mov edx,[ctx]` early, then after the offset
  product `mov edi,[edx+4]` between the product copy's stores and `cmp edi,[0x4A1B78]` folded. Ours with
  `DrawTexRects(&shadow, spr->size * scale, n, ctx->font->texture)`: `mov eax,[g_2dTexture]` scheduled between
  the copy stores, `mov edi,[edx+4]; cmp edi,eax` last. The source form is the font pointer read into a local at
  the top of the `n > 0` block, before the shadow colour stores: `const CFont *font = ctx->font;` and
  `font->texture` as the helper's argument. Both functions then MATCH with no other change (esc176's helpers in
  include/cg1/twodtext.h unchanged). Other forms tested on 0x1C5230 in the same build: a `C2DTexture *tex` local
  just before the call (43: folds, but tex takes EAX and is spilled across Flush2D), a helper taking the texture
  first (30), a helper taking the font (`Set2DTexture(font->texture)` inside, 89), a helper taking the texture
  by `C2DTexture *const &` (199), the offset as a named CVec2 zeroed for the second draw (35). esc176's
  "font local first" test was done before the by-reference helpers, when the offset was still a named local,
  which is why it didn't show.
- **Not enough for 0x1C5330/0x1C2210 (54/56 -> 53).** Their first offset is the named `origin` (copy-initialised
  from the product, reused for the ring). The font local does not move the compare there, nor does a texture local
  before the product (68, EAX + spill) or after it (54), the assignment inside the call argument
  (`DrawTexRects(&shadow, origin = product, ...)`, 54), a texture-first helper, Set2DTexture + DrawRectsRef
  (54), `CVec2 &origin = product` (MSVC rvalue-to-non-const-ref extension, 165), or an outline helper taking
  origin by value (C2719: CVec2 is aligned, so cannot be a by-value param) or by reference (not inlined, ~300).
  The y product's operand order (game loads size.y then folds `[ctx+0x14]`) follows the schedule, not the source:
  an explicit `Vec2(scale.x * size.x, size.y * scale.y)` still loads scale.y first. A `const CVec2 *scale`
  pointer instead of `(const CVec2 *)(scale + 4)` is worth 1 in each.
- **Read-only stand-in, again (whole TU).** Replacing `g_esc2 = origin` in the Draw2DRects/Draw2DTexturedStrip
  stand-ins with reads of origin->x/y changed no score of any of the 51 render2d_005 functions (harness.py
  `--score all` before/after identical). Reverted.
- **0x1C23E0 DrawFeCaptionText 360 -> 288.** Each step is one build: the draws through `DrawStripRef` with
  `outline + shadow` / `shadow - outline` / `Vec2(nx, ny)` / `CVec2(0, 0)` rvalues (331); `col.w = col.w * a2`
  instead of `style->colour.w * a2` (302); one CVec2 first holding the scaled size and then the outline
  (`CVec2 outline = spr->size * ctx->scale; CVec2 shadow = style->shadow * outline; outline = style->outline *
  outline;`) because the game copies the outline into the size's slot [esp+0x20] (293); the y sums named
  (`float y1 = outline.y + shadow.y;` before draw 1, `y2 = shadow.y - outline.y` before draw 2, draws as
  `Vec2(outline.x + shadow.x, y1)`), because the game's draws 3 and 4 take y from spill slots [esp+0x14]/[0x18]
  written in draws 1 and 2 while re-reading outline.x/shadow.x from memory (288). VC7.1 will not CSE those y
  sums itself across the calls, as outline's address is passed to the later black draws. Left: per offset the game computes x, stores r.x, and only then
  computes y; ours computes both first (the same as 0x1C5330's nx/ny), and the x sums come out commuted. Not
  moved by a Vec2 maker with `const float &` params or a ctor body, or ny before nx (all on 0x1C5330).

## esc177: the `mov mov mov mov xor xor cmp jg` cluster is FeSetPrompt, and has no shared cause

**The block** (0x97F71, 0x98A92, 0x9C602, 0x93375, 0xB0CC1) is FeSetPrompt (include/frontend/online/onlinefe.h),
the inlined C_vt_003AB5A0::SetPrompt 0xCBDE0: `mov r,[g_textBank]; mov eax,[r+0xC]; mov esi,[g_promptButtons[n]];
mov edi,[eax+text]; xor edx,edx; xor ecx,ecx; cmp esi,9; jg`. build/agent_esc177/scan.py lists every site of it in
the original: 113, about 70 of them in MATCHing functions. The helper is already right. What differs per site is
only (a) whether the g_textBank temp takes ECX or EDX and (b) whether the text or the button index is loaded
first. Both variants occur in MATCHing functions, even inside one function (0xA1250: 0xA1355 ECX, 0xA13B3 EDX;
0xA2DC0, 0xA7D50, 0xAF9E0, 0xAC9A0: first site ECX, second EDX). They are symptoms of each function's register
state, not of the helper. **Rule:** before working on a blockscan cluster, scan the original for every site of the
block and check the status of the functions that contain it. If the block matches in many MATCHing functions, it
is a shared inline that is already right, and the cause is per function.
`python tools/blockdiff.py --scan` now does this check: every cluster in build/reports/blockscan_clusters.txt/.tsv
carries its game-wide copy count, how many sit in MATCHing functions (build/progress.json) and a verdict
(`shared-cause?` >= 60% of copies in non-MATCHing functions, `already-right`, `mixed`), shared-cause? first. Work only
on `shared-cause?` clusters. `--clusters-only` redoes the report from the last scan's blockscan_shapes.json in seconds.

**Per-site class (esc182).** The copy count alone still flagged esc181's cluster `shared-cause?`. `--scan` now also
compares each differing block with our paired block instruction by instruction and stores the class per site in
blockscan_shapes.json: `frame` (only `[esp+N]`/`[ebp-N]` displacements differ), `reg` (only register choices, plus frame
offsets), `code` (mnemonic, other operands, order or count differ, or the block has no partner). Cluster verdicts:
`frame-only` (every site frame), `regalloc` (every site frame or reg), otherwise the copies verdict; `shared-cause?`
clusters sort with the most `code` sites first, and the txt report shows `[class]` per site (the tsv has
frame_sites/reg_sites/code_sites columns and `va@block:class` sites). A frame-only or regalloc cluster is a per-function
frame-layout or register-state symptom: do not look for a shared cause. A block whose pairing is wrong is re-paired
with any block of ours with the same mnemonic sequence (best class wins). Validation (first scan with this version):
esc181's cluster is 2 frame + 2 reg + 1 code, so it stays `shared-cause?`: the code site is 0x4B4D0, where the function
is structurally off (our block at that place is a different block, no block of ours has the game's mnemonic sequence);
the 4 other sites are slot/register differences. esc177's FeSetPrompt cluster (8 insns) is 2 reg + 1 code
(0x932B0, `already-right` by copies); its 5-insn sub-shape `mov xor xor cmp jg` is `regalloc` (5 reg). Read a
`shared-cause?` cluster with 1 code site among frame/reg sites as "per-function, plus one structurally different
site". Needs a --scan made with this version (~13 min,
--jobs 6); an older shapes file gives the copies-only verdict with sites marked `[?]`.

**0x989F0 MATCH (215 -> 0)**, COnlineScreen3ABE54::Func_989F0 (keyboard text taken into name/password):
- The game re-reads the keyboard widget's text pointer (m_w0F40 + 0x30D4 = 0x553F44) at every use
  (`mov ecx,[0x553F44]` before each WStrNCpy). A `name` local kept it in EDI across the calls. With EDI taken,
  `this` (EDI in the game, R3 direct) went to the stack (ret 4): 215 -> 198. The KBD_TEXT macro re-reads it.
- The password check is written as the game's fall-through: `if ((len < 4 || len > 0x11) && len != 0)
  { FeSetPrompt(...); m_e0 = 5; } else {...}`, using FeSetPrompt instead of the hand-expanded prompt: 198 -> 77.
- The EBX zero register (`xor ebx,ebx; push ebx` at entry, `cmp word [eax],bx`, `mov [edi+0xE0],ebx`) appeared
  only with `m_e0 = 0` written on each of the three paths (case 0, copy, clear). Tail merging leaves one store in
  the binary, but before the merge that makes 5 zero stores (the esc50 ">= 4 zero stores, counted before tail
  merging" rule). The same change also fixed the frame size (0x24 -> 0x28; the buffer moved to esp+4): 77 -> 9.
- The menu item's type is read straight off the array (`mov cl,[ecx+edx*4+0xD]`). An `item` pointer local gave
  an extra `lea`: 9 -> 0.

**0x9C360 173 -> 141.** The two name copies into this+0x15C4/0x15A4 are the strcpy intrinsic, which compiles to a
pointer-difference loop: `mov ecx,this; sub ecx,src; lea esi,[ecx+0x15C4]; l: mov cl,[eax]; mov [eax+esi],cl;
inc eax`. A hand-written indexed do/while gave `mov cl,[edx+eax]; mov [eax],cl`. (0x9D490 matches with a
hand-written pointer loop, so check the shape before converting.) The SelectRoom stand-in
(harness/frontend/online/C_vt_003ABE7C.enter.cpp, which online_002/online_005 also include) did not use `this`;
it does now, without any change in score. Still open: the text-heap load comes before the title WStrLen loop
(the game loads it after; moving the load after the loop strength-reduces the loop to a pointer walk, 169), and
Func_9E160 takes `this` in ECX (the game uses EAX).

**0x97EE0 stays at 22 (head merging is post-RA).** Writing the record start as an inline member that takes the
record as `this` (`((CTagRec *)g_lobbyRecord)->StartString(size, "PERS", persona)`) gives arm 1 the game's
registers (persona EAX, record ECX). But arm 2's persona is then EAX as well, and the identical
`mov eax,[esi+0x4C]; push eax` heads of both arms are hoisted above `cmp m_mode,1` (27). In the game, persona is
EAX in arm 1 and ECX in arm 2, which is why the game does not hoist it. Identical-instruction head merging runs
after register allocation, so a hoist of a common first push is a register symptom, not a statement-order one.
Tried as well: an inline ReportPlayer wrapper (plain or __forceinline, 16-17 diff lines), both arms through
helpers (45), switch on the result (35), and pos/persona locals (no change).

## esc179: a by-value result read through EAX = a direct call, assigned (no inline wrapper)

The blockscan cluster `lea push mov lea call` (12 functions, 14 copies, none in a MATCHing function) is the call
set-up of RandPointInRange 0x17E600 / RandVec4InRange 0x17E6E0 (13 of the 14; the 0x109190 copy is a Mat3Mul
0x109040 call, a shape-only match). The set-up itself (range pushed, `mov ecx,rng`, `lea eax,[slot]`) was already
right since esc101; what differed was the block's operands (range register, slot offsets) and the next block. All
31 game call sites, after the call: 28 read the result through the returned pointer (`call; movaps xmm,[eax]`,
then a copy to the destination); 3 read the slot directly (0x181F56, 0x189FCF, 0x18AE1D). Ours read the slot at
31/31: the calls went through `__forceinline CVec4 CRandom::PointInRange(r) { return RandPointInRange(this, r); }`,
and through an inlined `return f(...)` the compiler knows the result is in the slot.

**Rule.** For a callee returning a struct by value (hidden slot), the caller's next instruction tells the source form:
- `movaps xmm,[eax]` (read through EAX, then a copy) = a direct call whose result is a temporary: used inside an
  expression, or assigned to an already-declared local (`CVec4 q; q = RandPointInRange(rng, &r);`: CVec4's
  user-defined operator= takes the temporary by reference). FxHitVelocity 0x17E550 at 0x1845CA (`vel2 = ...`) is
  the same shape, and ours already matched it.
- the slot read directly, no EAX = an initialised named local, built in place (`CVec4 q = f(...)`, ResetAnchor
  0x17F670 MATCH with PlacementDirection).
- An inline wrapper that returns the call's result (`return f(...)`), forceinline or not, gives the slot form at
  every site, whatever the caller writes. A wrapper with a named local (`CVec4 r = f(); return r;`) does not
  give the EAX form either (corona 0x182920 220 -> 246, mixed elsewhere).
The wrappers were removed from include/core/random.h; every site now calls the free functions directly, assigned
where the game reads EAX and initialised where it reads the slot. Our build now has the EAX form at 28/31 sites
(build/agent_esc179/sites.py: our and the original's sites side by side). Scores (tryfn): 0x182920 220 -> 208,
0x183140 262 -> 244, 0x1824C0 272 -> 237, 0x1820D0 283 -> 264, 0x186E70 339 -> 331, 0x18AB50 465 -> 450,
0x1834E0 467 -> 405, 0x184BE0 650 -> 649, 0x181A80 656 -> 637, 0x182CB0 371 -> 356, world_001 0x189D50 375 -> 370,
0x18A170 917 -> 875. 0x17E600/0x17E6E0 stay MATCH; no MATCH lost over the 88 TUs rebuilt.

Ordering detail (0x182920, 0x183140 `w = q*s + Rand(...)`): the game makes the call before the q*s product.
`w = Rand(...); w.v = _mm_add_ps((q*s).v, w.v);` gets the order in 0x182920 (230 -> 208) but not in 0x183140
(244 -> 247, the same as a named temporary), so 0x183140 keeps the in-expression call.

Not the cause, for 0x109190: Mat3Transpose 0x108F90 never writes EAX, yet both of its callers re-`lea` the
matrix address after the call, where ours reuses EAX. Declaring it `CMat3 *Mat3Transpose(CMat3 *)` returning m
changes nothing (31), so it is not a return value that kills EAX. Still open.

## retslot.py (return-slot reads)

`python tools/retslot.py` (esc179's lever as an audit, ~46 s cold, game side cached in build/retslot_game.json).
For every direct call whose set-up has a `lea eax,[esp+N]` (the hidden by-value slot; any `lea r,[esp+N]` /
`[ebp-N]` when none targets EAX) it classifies what the caller reads after the call: `eax` ([eax], `mov r,eax`,
`push eax` within 3 instructions), `late` (the same EAX read 4..40 instructions on: an in-expression temporary),
`slot` (a read or `lea` of the slot within 40 instructions, esp tracked through push/pop/add esp) or `none`
(scanning stops at the next call/branch). The game's sites come from every caller in build/map/calls.csv; ours from
the last built case.dll of each NONMATCHING function; sites are paired by callee (identified by symbol name) and
order within the function. Output: build/reports/retslot.tsv (disagree=YES rows first) and a stdout table of callees
by disagreements: game eax/slot/late, ours eax/slot/late over NONMATCHING callers, disagreeing functions. `--va`
prints one function's sites with the instructions after each game call; `--game-only --callee VA` lists the game's
classes. Caveats: out-parameter callees returning ints (`Normalise`, `_snprintf`) are classified too, and agree or
disagree like any other (read the callee's definition before acting); a slot read after another call shows as
`none`. Validation on RandPointInRange 0x17E600 / RandVec4InRange 0x17E6E0: the game has 28 `eax` + 3 `late`
(0x181F56 +23, 0x189FCF +6, 0x18AE1D +26: the game does read `[eax]` there, only later; the "slot" in esc179's text
means ours, which reads the slot at those sites), and after esc179 ours agree at 27 of 31 (0x186E70 0x1870D8 reads
[eax] at +5 where the game reads it at +1, and the three `late` sites, where ours has no `[eax]` read).

## esc180: the `fabs` + compare cluster, and the one-slot unit sign

The blockscan cluster `movss movss fld fabs fstp movss comiss jbe` (8 copies in 7 NONMATCHING functions: 0x303D0,
0x120F30, 0x10D490, 0x1206D0, 0x1205E0, 0x11ECF0, 0x19F560) is just `Abs(x) > k` with the core/maths.h asm Abs
(`movss xmm0,src; movss [slot],xmm0; fld; fabs; fstp; movss; comiss; jbe`). The 7-instruction variant has 12 copies in
MATCHing functions, so Abs is right. Per copy, `blockdiff.py <va> --rows 300` shows what differs: only the stack slot
(0x19F560 +0x1C vs +0x24, 0x1205E0/0x1206D0 +8 vs +0xC), the source operand's slot (0x19F560 [esp+0x54] vs +0x44),
or the surrounding control flow (0x10D490: the game tests `Abs(a) > 10` once and nests both turn arms under it), or
ours not having Abs inline at all (0x11ECF0 under `inline_depth(0)` uses `fabsf`, a CRT call in ours). No shared
cause, so nothing in core/maths.h changed.

What the 0x1205E0/0x1206D0 copies did reveal is the unit-sign rule. The game:

    movss xmm0,[d.y]; movss [esp+0xC],xmm0; fld; fabs; fstp [esp+0xC]; movss xmm1,[esp+0xC]; comiss; jbe call
    movss xmm1,[t.y]                 ; second value pre-loaded
    movss [esp+0xC],xmm0             ; first value (still in xmm0) into THE SAME slot
    mov ecx,[esp+0xC]; and ecx,0xBF800000; or ecx,0x3F800000; mov [esp+0xC],ecx; movss xmm0,[esp+0xC]
    movss [esp+0xC],xmm1; mov edx,[esp+0xC]; and; or; mov [esp+0xC],edx; movss xmm1,[esp+0xC]
    ucomiss xmm0,xmm1; lahf; test ah,0x44; jp call      ; add falls through, call last

Every plain spelling (a union reused for both values, `*(unsigned *)&f` on a by-value helper param, a pointer-pun
helper, a `float[1]`, a `const float &` helper, a two-param SameSign with a union inside) compiles the same way in
ours: VC7.1 turns the pun into float<->int moves through fresh temporaries (no `movd` under /arch:SSE), so the two
signs get two slots (+8, +0xC) and the second sign is folded into `ucomiss xmm0,[slot]`. Only a union that must stay
in memory (`MATCH_VOLATILE union { float f; unsigned int u; } s;`, reused for both values) gives the single slot,
the program-order round trips and the register-register compare. The block order is a separate cause: the game's
`jp` to the call with the plain add falling through comes from a bool flag,

    bool plain = state == 2 || state == 1 || (Abs(d.y) > 3.0f && SameSign(d.y, t.y));
    if (plain) car->m_force = Vec4Add(car->m_force, force); else car->ApplyForce(force, point);

where every `if` on the chain itself (either polarity, goto, early return, nested if/else; sv76 and esc180 tried 8
forms) puts the call first with `jnp` to the add. Both are needed: the bool flag with a plain union scores 30, the
volatile union with an `if` 34.

Results: 0x1206D0 ApplyForceCapped 58 -> MATCH (SameSign helper in the TU, MATCH_VOLATILE), 0x1205E0
ApplyImpulseCapped 72 -> MATCH (the same, hand-expanded under its inline_depth(0), which keeps ApplyImpulse out of
line and blocks even __forceinline). Validated outside the batch's TUs as tryfn variants (src not changed):
0x12F8E0 CPartDyn::Func_12F8E0 37 -> MATCH (one volatile union, d's sign first, then m_150[0]'s, compare
`sd == s.f`), 0x16A4E0 AIBehaviour_AimAtTarget 30 -> 10 (the Dot result goes straight into the volatile union;
what is left is the owner/target load order and an `xor ecx,ecx` for AIBehaviour_CanOvertake's 0 argument).
0x197F90 already matched with this form (esc173). Not every unit sign is like this: making trafficmodels'
UnitSignOf volatile left 0x1A0B70 at 184, so check the game's code for the single-slot round trip first.

Other findings:
- 0x10D490 (crashprops): its `else if (Abs(a) > 10.0f) { if (a > 0 ...) else if (a < 0 ...) else ...; } else ...`
  with `car->m_steer` re-read at every use (no `steer` local; the game reloads [esi+0x1164] each time): 462 -> 408.
  The CRandom::Float stand-in in harness/vehicle/crashprops.p301.cpp returned a float global, so LTCG gave it an
  XMM0 return and ours did the `(Float() - 0.5f) * 10 + angle` in SSE; the game's Float (0x48760) returns in ST0
  and the caller stays on x87 (`fsub; fmul; fadd; fstp`). A body that converts an unsigned (`return
  (float)(unsigned)g_s301 * 2.3283064e-10f;`) returns on x87: 408 -> 350. Calling `Int()` in the stand-in instead
  lost 0x10D1C0 (MATCH -> differs), so keep the stand-in's global store and only change the return. Other
  CRandom::Float stand-ins (harness/score/score.drv.cpp, physics_002.p357.cpp already right) are worth checking.
- 0x11ECF0: the game inlines the asm Abs twice while calling CListCursor::Next/Prev and CVec4::Dot out of line;
  ours is under `inline_depth(0)` for the latter and therefore uses `fabsf`, which is a CRT call here. Hand-expanding
  the Abs asm would fix those two blocks, but new asm in a body was out of scope for this batch.

## esc181: the `push lea push push mov lea call` cluster is the draw call itself, already right

Report build/reports/esc181.txt. Cluster from blockscan: 6 functions, 10 copies, none in a MATCHing function
(0x1C5500, 0xF29B0, 0xF7C20, 0xF6DC0, 0x55400, 0x4B4D0). The block is the full call of Draw2DRects 0x1C7430 or
Draw2DTexturedStrip 0x1C7710 with the shared arrays: `push g_2dUVs; lea r,[esp+origin]; push n; push r;
mov eax,g_2dCorners; lea ecx,[esp+colour]; call`. Our builds already emit that shape at every site: blockdiff
scores the block 1 (0x1C5500), 0 after the rewrite (0xF29B0), 6 (0xF7C20), 4 (0xF6DC0) and 2 (0x55400), and the
difference is only the `[esp+x]` offsets of the colour and the origin. In 0x4B4D0 the pairing is a mismatch (our block
lines up with an unrelated one; score 25). So the callee declarations (cg1/twod.h, esc99/esc100 order) and the
call form are right. The offsets are frame-layout symptoms, and those were fixed per function with the esc176/esc178
forms. Same verdict as esc177: **check the block's score in each function before you look for a shared cause. A
cluster whose block scores 0-6 everywhere is a slot difference, not a call-form difference.** A 10-copy cluster with
0 copies in MATCHing functions can still be "already right" when every copy sits in a large function that is far
off for other reasons. blockdiff's verdict counts copies but not block scores.

What carried over from esc176/esc178 (scores from tools/tryfn.py):
- **0x1C5500 DrawFeCaptionTextB 252 -> 111.** The draws now go through DrawRectsRef with Vec2(...) reference
  temporaries, and y1 and y2 are named before the first ring loop (the game keeps y1 in EBX across the loop and y2
  in a slot): 252 -> 136. The black ring is `float nx = 0 - outline.x; DrawRectsRef(&black, Vec2(nx, ny), n);
  outline.x = nx;`, and the game stores nx in a slot and copies it to outline.x after the call. The operand order
  `shadow.y + outline.y` / `shadow.x + outline.x` gives the game's load order: 131. `outline = shadow *
  style->outline; shadow = shadow * style->shadow` gives 111. Still open: the game computes the shadow product
  first, with its r temporary in outline's slot, and builds the outline afterwards from the old size, which it holds
  in XMM0/XMM1. That cannot happen in sequential source unless something is copy-propagated; a copy-then-multiply
  outline is worse (variants.py 65 vs 39 lines). Also open: the folded Set2DTexture compare, and the first loop
  carrying outline.x in XMM0 across its back edge (the game reloads it).
- **0xF29B0 DrawFeMenuText 602 -> 283.** Rewritten in the same form: DrawTexStrip(&shadow, s * 3.0f, n,
  font->texture), the ring `DrawStripRef(&outline, o, n); nx...; DrawStripRef(&outline, Vec2(nx, ny), n); o.x =
  nx`, and Vec2 for the m-branch offsets (372). Two layout facts gave the next 89. (1) The game reuses the
  shadow/outline colour slots ([esp+0x60], [esp+0x50]) for the m branches' colours, so the first half sits in an
  inner `{ }` block. VC7.1 shares a slot between locals of disjoint scopes, and a scope is the only way to get
  that. (2) The game re-reads `m` ([ebx+0xC]) at every use, because the stores into address-taken colour locals
  may alias it. Reading `f[3]` at each use keeps ctx live in EBX, puts the loop counter on the stack as the game
  does, and brings the frame from 0x94 to 0x64. Still open: every slot below the colours sits 8 lower than the
  game's (one fewer 8-byte temporary at the bottom).
- **0xF7C20 FeTextDrawA 1075 -> 1030, 0xF6DC0 FeTextDrawB 1359 -> 1355.** The same head: g_font read into a local
  before the strip builder (the game loads [0x4D6180] first and keeps it in a slot until the compare), scale built
  through Vec2, and the offsets as DrawStripRef/DrawRectsRef temporaries with ny hoisted. The rest of their scores
  is the gradient/glow tail.

**Rule (slot reuse = scope).** Two locals in the game that share one stack slot and are never live at the same time
are locals of disjoint block scopes in the source. Put the first group in an inner `{ }` block (0xF29B0: frame
0x94 -> 0x64, 372 -> 283). **Rule (re-read = alias).** If the game re-reads a ctx field from memory at every use
while stores to an escaped local come in between, the source reads the field each time; it does not keep a float
local. A float local keeps the value in a register, and the pointer then loses its register.

## esc182: return-slot read forms, applied from retslot.py

retslot.py disagreements went from 219 to 181 (VelocityAt 19 -> 8, PartMatrix 13 -> 6, TransformDirection 11 -> 8,
Rotation 7 -> 6, PartAnchor 4 -> fixed at 2 functions, BlendKeys 4 -> 0, Mat3Mul 6 -> 0, SnapToGround 3 -> 1).
None of the callees had a wrapper: every disagreement was a per-site source form. What we found:
- `CVec4 x = f(...)` (initialised, constructed in place) reads the slot. Where the game reads `[eax]`, write
  `CVec4 x; x.v = f(...).v;`. `x = f(...)` also works, but only while CVec4::operator= (0x116A0) is inlined. In
  big functions our build calls it out of line (`call; push eax; call operator=`: FxHitContact 0x183BD0 298 -> 311),
  and `.v` gives the EAX read without it (298 -> 292).
- Use inside an expression reads EAX: `f(...).Length()` (0x1868A0 212 -> 205), `PartAnchor(..) * 0.5f` (EdgeAnchor
  0x12D460 47 -> 42, DrawOverlay 0x131F60 923 -> 915), `_mm_sub_ps(f(...).v, p.v)` (BlendKeys sites in
  0x15F5E0 1126 -> 1105; VelocityAt pair `vA = ..; rel = sub(VelocityAt(B).v, vA.v)` in 0x113960/0x1121F0).
- A reference bound to the temporary (`const CMatrix &t = CMatrix::Rotation(..)`) reads the slot. A pointer to it
  (`const CMatrix *t = &CMatrix::Rotation(..)`, then row copies) reads `[eax]`, and needs no inlining: 0x170B30
  under inline_depth(0) 475 -> 454 (`rot = Rotation()` there calls operator= 0x11AF0 out of line, 521).
- `CVec4 pa; pa = PartMatrix(i).row[3];` (inlined operator=, a reference into the returned temporary) reproduces
  the game's dead `add eax,0x30` after `movaps xmm0,[eax+0x30]` (NearestParts 0x128A20 85 -> 81). The same dead
  add is in 0x12A8B0 (`.v` form there: 297 -> 282) and in 0x1318F0 after ModelPartMatrix (score 14). For
  0x1318F0, direct `m_050 = ModelPartMatrix(..)->row[3]` scores 51 and `.v` scores 69, so the helper stays.
- The reverse form: the game reads Mat3Mul 0x109040's slot at 0x109270, 0x109560 and 0x122270. The fix is
  `CMat3 t = Mat3Mul(a, b); dst = t;`, as in the matching 0x121D70 (0x109270 115 -> 73, 0x122270 609 -> 603).
  Where the game reads EAX (0x109190, 0x10A490, 0x121EB0), `dst = Mat3Mul(..)` was already right.
- Not every agreeing site lowers the score. 0x126D40: all four sites now agree, but 520 -> 537, because of the
  block layout elsewhere. It was kept for the form. 0xDAED0 (GetLayoutBoxPos `box = ..`): agrees, 455 -> 467;
  reverted.
- 0x12E4D0 is the game calling CVec4::operator= out of line 5 times (`push eax; call 0x116A0` after
  PartAnchor/TransformDirection). Wrapping the draft in inline_depth(0) cost 681 -> 735 (reverted). It needs a
  rewrite.

## esc184: the two large front-end functions, third session

Report build/reports/esc184.txt (variant specs build/agent_esc184/s*.json / sp*.json for build/agent_esc184/mk.py
`gen`; `mk.py tu` + vfull.sh write one variant's full aligned diff). Results: CB3EventSummaryComponent::Show 0xC4AC0
298 -> 196, CB3BuddyDisplayComponent Func_BAB00 (Prepare) 0xBAB00 254 -> 250. No MATCH; nothing lost.

- **A leaf callee's stand-in must not call through an opaque pointer.** The harness stand-in for MeasurePromptText
  0x5DFD0 (a leaf in the game: no calls) called `g_show480Clob()` through a `volatile` function pointer. LTCG then
  assumed the call may write every global, so Show's footer loaded `kCentreB` (a TU static, 0x5705AC) before the
  call and kept it in a stack slot (`movss [esp+0x48],xmm0` ... `movss xmm0,[esp+0x48]`), where the game re-reads
  the global after the call (`movss xmm0,[0x5705AC]` at +0xA83). A plain leaf stand-in (no clobber call) then let
  LTCG keep y in XMM6 across the call (364: it knew the exact clobbers); asm clobbers without a call
  (`__asm xorps xmm0..xmm7`, `xor ecx/edx`) give both the full XMM clobber and no memory effect: 298 -> 279.
  Symptom: a global's value parked in a stack slot across a call where the game reloads the global itself.
- **Inlined setter: the stores follow the source order.** FeInlinePromptText (SetPromptText 0x5AA60 expanded in
  Show) stores font, text, scale, m_0c, a (+0x10), c (+0x11), m_12, d (+0x13) in the game's Show; the out-of-line
  0x5AA60 schedules d early, which is where the old order came from (279 -> 267).
- **A float assigned whole on both arms is stored at each def.** The title loop's `y` is stored to its slot in each
  arm in the game (`addss xmm1,[140]; movss [esp+0x18],xmm1; jmp` / `addss xmm1,[220]; movss [esp+0x18],xmm1`):
  `if (m_rows > 0) y = i*36 + 140; else y = i*36 + 220;`. The `y = i*36; if (..) y += 140; else y += 220;` form
  joins first and spills once before the call (266 -> 202; the ternary forms 279/284). The same shape for a
  CVec2 member: the footer's `pos.y` set per branch (`if (big) pos.y = 360; else pos.y = 400;`) is stored into
  pos's own slot ([esp+0x4c]); a `float y` parameter or `pos(kCentreB, big ? 360 : 400)` spills y elsewhere.
- Small orders: `root` read before the `m_0B`/`m_68` flag stores (202 -> 201); the title loop's slot as
  `&m_48[i]` inside the loop (or `for (i = 0, slot = ..)`) stores `i = 0` before the slot pointer (201 -> 196).
- **Show's zero web (open).** The game has one zero register (EBX) for the entry byte stores, the free-list
  compares and stores, `m_rows = 0` in cases 3/8/9/15/17, case 12's length loop and the case 1/2 loop counters
  (no `xor` before them); ours has EBX = extra's initial 0 and a second CSE'd zero in EDI, which also takes cases
  4/5's `i = 0` (the game has `xor edi,edi` there). Without the initialiser and with `extra = 0` in every case the
  byte stores become immediates and the zero is still EDI (358). Not found: which source shape makes extra's
  initialiser and the CSE'd zero one web.
- **Prepare's frame (open, one cause).** With the list pivot/anchor in a block (254 -> 250) the only frame
  difference left is the icon white at [esp+0x10] (game 0x50), and it follows from the inner j loop's registers:
  the game spills the &m_nameB[i] walker to [esp+0x10], keeps j in ESI and a CSE'd zero in EBX that it re-zeroes
  at the inner loop head (`xor esi,esi; jmp test` skips the first `xor ebx,ebx`), testing `cmp esi,ebx` for j == 0
  and storing EBX for both `draw = 0`. Ours spills j, keeps the walker in ESI, and copy-propagates j into the
  j == 0 arm (`mov [edx],ebx` with EBX = j) with `test` for the compare, so no zero is CSE'd. `nb = m_nameB[i]`
  gives the game's slots (stack-slot rows 58 -> 18) but a function-wide EBX zero (323); r.cell[j], a cell
  pointer, `!j`, hoisting `r`: no gain.
- **Audit for the stand-in call-shape rule: `standinaudit.py --leaf`.** RULES.md item 6 (original calls -> `g_fp()`,
  original is a leaf -> a leaf of the same shape) is now checked mechanically, without builds (~10 s). The game
  side is read from the original bytes (call or tail jmp out = `calls`, else `leaf`; absolute-address stores =
  gwrite, register-pointer stores = ptrwrite); the stand-in side from its source (`opaque-call` = g_fp / function
  pointer / .nogl.cpp callee, `asm-clobber`, `plain`, `plain-calls`, `real-body`). LEAF-OPAQUE is the esc184 kind,
  CALLS-PLAIN the esc172 kind; each row lists the NONMATCHING functions of the TU that call the VA in the original
  and their best blockscan score (build/reports/standinaudit_leaf.tsv). Check: esc184's fixed MeasurePromptText
  0x5DFD0 stand-in (CB3EventSummaryComponent.show.cpp) is OK (leaf / asm-clobber), its HEAD~1 form classifies as opaque-call,
  and the same stand-in in CB3PostEventComponent.stubs.cpp and C_vt_003AB478.prompt.cpp still calls through g_fp (flagged).
  Note the game's 0x5DFD0 gwrites (it stores to 0x7547B4/B8/BC/0x75481C) yet the memory-effect-free asm-clobber
  matched better: gwrite is information, not a requirement. Rows are "look here" candidates (a stand-in may call
  because a global it must not cache is written inside the real callee), not proven faults.
  **After esc186 (classification fixes).** (1) A call through any function-pointer variable counts as `opaque-call`:
  the tool collects the names declared as `R (*name)(...)` (volatile/const/__cdecl, and variables of a typedef'd
  pointer type) in the TU's harness closure and matches `name(` in the stand-in body, not only g_fp*/g_*Clob*
  naming (g_mpFp, g_rwHook ... were 409 of the 849 CALLS-PLAIN rows). CALLS-PLAIN 849 -> 433. (2) A LEAF-OPAQUE row
  whose game leaf writes (gwrite / ptrwrite) is `LEAF-OPAQUE-WRITES`: the stand-in has to reproduce those stores (or
  keep the opaque call), LEAF_CLOBBER() alone cost callers in esc186 (0x1705F0, 0x125100/0x125380). Plain
  `LEAF-OPAQUE` is the nowrite leaves, where LEAF_CLOBBER() is the fix. `LEAF_CLOBBER()` in a body classifies as
  `asm-clobber`. Counts 2026-10-18: LEAF-OPAQUE 122 (86 with NONMATCHING callers), LEAF-OPAQUE-WRITES 342 (206),
  CALLS-PLAIN 433 (55), LIB 329, OK 3348 (the fnptr fix also reclassifies former-OK leaf rows as opaque).

## esc185: the last mile (score 1-3): three callee-side causes

Fifteen NONMATCHING functions at score 1-3, most with several earlier sessions of caller-side forms in their notes.
The three that matched were all fixed on the CALLEE side (its declaration or its harness stand-in), with the
caller's source unchanged or only its call expression rewritten:

1. **A register callee's argument set-up order is its declaration order (R9), even when the registers come from its
   body.** 0x1B7EF0 (CNetSession pump) calls DispatchMsgSlot 0x1B7100 with msg=EBX, player=ESI; the game sets EBX
   first (`mov ebx,ebp; mov esi,eax; call`), ours set ESI first. Declared `(CNetMsgHeader *msg, CNetPlayer *player)`
   the call is evaluated right to left, player first; declared `(CNetPlayer *player, CNetMsgHeader *msg)` msg is set
   first and the callee keeps msg=EBX, player=ESI (its body decides the registers). 0x1B7EF0 MATCH (2 -> 0),
   0x1B7100 still MATCH; esc171's msg-copy local and `if (CNetPlayer *p = ..)` forms could not do it. One caller,
   so R9b's "all sites agree" is trivially met. Check: `convprobe.py xbe <callee> --callers N` shows the order.
2. **Two ints read from one array element as `[base+off+4]`, `[base+off]` with the SIB base/index swapped = the
   callee takes the pair as ONE struct by value.** SetLanesFromData 0x1A2770 pushes `keyA, keyB` of
   `e[slot]` to SetLaneByKey 0x1A2860; the game has `mov ecx,[eax+ebx+4]; mov edx,[eax+ebx]` (entries pointer as
   the base), every int-pair form gives `[ebx+eax]` (sv39_09, sv63_10: ~20 forms, best 2). With
   `SetLaneByKey(SLaneKey key, int slot)` (fx/fxtypes.h's real type of g_laneKeys) and
   `SetLaneByKey(*(SLaneKey *)&e[slot].keyA, slot)` the by-value copy forms the address the game's way: 0x1A2770
   MATCH, 0x1A2860 still MATCH (the callee's code is the same: the struct is on the stack either way). Same family as
   esc46_sib's FeFree: the SIB order follows how the operands were created, here by the aggregate copy.
3. **A trick stand-in can cost a caller a scratch register even with the right convention.** V17 0x2BCB0 loaded
   the format string for FormatWithText 0x2C080 into EAX (`mov edx,[g_textBank]; mov eax,[edx+0xc]; mov eax,
   [eax+0xbb8]; push eax`), the game into ECX (three distinct registers). The stand-in pinned name=ECX with a
   shift count (`g_sink14 << (int)&name`); its convention was right (standinaudit SAME). Linking the real body
   (gamemodes_015's FormatWithText, MATCH, with the real Utf8ToUnicode/WStrFormat: harness/gamemodes/
   gamemodes_013.fmt.cpp) gives ECX: 0x2BCB0 MATCH, 62 -> 63 in the TU, nothing lost. Before more caller forms on a
   one-register tie right before a call, link the callee's real body when it MATCHes somewhere (esc157/esc174 say
   the same for leaves and COMDATs; this is a plain out-of-line function). Did not help where tried with other
   callees: FindCarIndex 0x158A60 real body for 0xB4B10 (3), and earlier sessions' real 0x167CE0 (0x168BF0/0x168D60)
   and real-shaped 0x17310 (0x13FA60).

Not matched (all register or schedule ties; forms tried are in each NONMATCHING note):
- 0x135350 ApplyOptions: the g_sfxScaleB load sits above two volume stores in the game. The game never takes the
  address of g_sfxScaleA/B (0x153B80 writes them directly; 4 plain reads), but unescaping them in the driver (a
  noinline loader writes them) hoists the load AND the mulss (7); 8 source forms are 3 escaped, 7 unescaped.
- 0x119C00 / 0x12BEB0: the same `ps->state[i]` array at +0x4B2, the game has the index as the SIB base in both (a
  loop counter in one, an inlined search result in the other); esc46_sib's branch-context finding stands; the
  address form does not move it (5 more forms on 0x12BEB0).
- 0x168BF0 / 0x168D60 (`m_b70 = m_racer` before Func_167CE0: game EAX, ours EDX), 0x6AE80 (vcall vtable EDX vs
  EAX after a loop), 0x8B180 (ECB60 arg `lea edx` vs `lea ecx`; the real callees 0xCCC90/0xECB60/0xED6C0 are all
  NONMATCHING, so the real-body lever is not available yet), 0x1C4750 / 0x1C4850 (pivot `lea` ECX vs EAX before
  SetupCaptionTextB, whose real body already MATCHes in the harness), 0x13FA60, 0xB4B10, 0x732E0: no new lever.

## esc186: fixing the standinaudit --leaf rows (how reliable the flag is)

Report build/reports/esc186.txt (score snapshots build/agent_esc186/{base,base2,base3,r1..r11}.json, written by
build/agent_esc175/scores.py; build/agent_esc186/cmp.py compares them; fpcheck.py = the false-positive count below).
Result: 0xD6250 MATCH (6 -> 0), 0xECE60 119 -> 83, 0xECB60 263 -> 250, 0x5A010 200 -> 197, 0x9CB60 780 -> 777;
no MATCH lost (full progress.py before/after).

- **The game's callers keep nothing in XMM0-7 (or ECX/EDX) across a leaf call, even a leaf that uses no XMM.**
  The real Utf8ToUnicode 0x1B2C60 body (integer only) as the hud stand-in cost 0x5A010 200 -> 294 and 0x5A640
  6 -> 40 (the callers kept float values in XMM across the call); the same body followed by `xorps xmm0..7` asm
  gave 0x5A640 6 and 0x5A010 197. IntToWStr 0x1B2EF0's opaque stand-in with only `xor ecx/edx` asm cost 0x4FA10
  20 -> 80; with XMM0-7 too it is score-neutral. NormaliseLook's real body (asm, XMM0-2 only) cost 0x166790
  375 -> 399, + XMM3-7 neutral. So the esc184 form (full XMM + ECX/EDX asm clobber, no call) is the leaf stand-in;
  now `LEAF_CLOBBER()` in harness/common/leafclob.h. (Why the game's LTCG does not use a leaf's real register
  usage is open; the evidence says callers assume the full caller-saved set.)
- **The memory side still matters: keep the opaque call when the leaf writes what the caller reads.** AIResetShared
  0x16A9F0 (writes 0x3F7290/0x3F72D8/0x3F72C0 and g_aiRandom) and ResetModelState 0x18D020 (writes the model) with
  LEAF_CLOBBER instead of g_fp: 0x1705F0 8 -> 55. CCarEntity::ApplyForce 0x106500 (writes this->m_force/m_torque):
  0x125100 13 -> 118 and 0x125380 MATCH lost. Mat3Transpose 0x108F90: LEAF_CLOBBER and the real body +
  LEAF_CLOBBER both 0x121EB0 16 -> 20 (kept g_clob). The tsv's game_writes column (gwrite/ptrwrite) is the warning.
- **A real-body copy can get a different convention in another harness.** IntToWStr's matched body in the hud
  harness took dst on the stack (game: EAX; `harness.py --dump IntToWStr`), also with CONV_STACK on its two stack
  params: 0x4F630 MATCH lost. Utf8ToUnicode kept the game's (dst=EAX, src=EDX). Check `--dump` before keeping one.
- **Kept, neutral** (no caller score moved): real NormaliseLook in surfaces/C_vt_003AC6E8, real FeTextCharPos in
  widgets_010, real Utf8ToUnicode (+XMM) in eatos/C_vt_003AC0F0/C_vt_003AB560, real UnicodeToUtf8 in
  C_vt_003ABE7C, real CRandom::Float in traffic_001, LEAF_CLOBBER in EntityMgr_StartRace / ResetMenuSelection
  (gameobj), CNetMsgVoiceState::Post (C_vt_003ABF34), CB3AICar::Func_1711B0 (vehiclemodel), ScrollDown
  (C_vt_003AC0C0), MeasurePromptText's esc184 asm in CB3PostEventComponent/C_vt_003AB478, full asm IntToWStr in hud and
  C_vt_003ABF84 (its real body there: 0x97520 15 -> 24).
- **Flag reliability.** Of 21 LEAF-OPAQUE stand-ins changed, 3 improved callers (Utf8ToUnicode x2 incl. the MATCH,
  FeTextCharPos), 14 were neutral, 4 had to stay opaque (writes: AIResetShared/ResetModelState, ApplyForce;
  Mat3Transpose). CALLS-PLAIN: 409 of 849 rows (198 of the 253 with NONMATCHING callers) are stand-ins that DO
  call out, through a function pointer whose name the audit's regex (`g_fp*`, `g_*clob*`, `*FnPtr*`) misses:
  g_mpFp (audio_020: CAudioStream::Play/Resume), g_rwHook (rw.standins.cpp: RwXbSetVertexShader/PixelShader,
  which already have the game's shape: compare, store, call). Those rows are not faults; standinaudit's
  standin_class should treat any call through a `(*name)(...)` pointer declared in the file as opaque-call.

## esc187: the last mile (score 4-6): one alignment pad, one load order

Twelve NONMATCHING functions at score 4-6; report build/reports/esc187.txt (docs/research/batches/esc187.md).

1. **A bigger local area by exactly one slot is the stack-alignment pad.** Func_86D90 (C_vt_003ABEEC) had
   `sub esp,0xc` in the game and `sub esp,8` in ours, every stack slot 4 higher (HasHeadset's bool at +0x17 vs
   +0x13, the uninitialised `text` at +0x18 vs +0x14). esc150 read it as a missing 4-byte local and tried ~10
   forms (inline helpers, bool locals, struct copies). `alignscan.py 0x86D90 --callers`: mode=ALIGNED, both
   callers (0x85F70 realign16, 0x863F0 realign8) align for it, and `alignscan.py 0xF0EA0 --callers` shows
   CB3VSelectComponent::Setup's callers padding (pad=yes): Setup is NEED. With esc160's two halves in the driver (a
   local Setup stand-in with ALIGN_NEED() instead of screen_standins.h's SS_F0EA0, and the target called from a
   noinline ALIGN_PROVIDER() helper) 0x86D90 MATCH; 0x86E70 (also Setup's caller) 47 -> 36. Before chasing an extra
   local, check whether the frame parity (entry esp + pushes + locals) is what an aligned function would have.
2. **A reference to the sub-struct reorders the member loads.** ReceiveSnapshot 0x2AEA0 reloads `base` and
   `hdr.size` after Prepare; ours loaded size first. Writing the header through `CSnapHeader &h = g_snapshot.hdr`
   (the copy, the memcpy size and the sum all through h) puts base first: 5 -> 1. The remaining `lea [edx+ecx]`
   vs `[ecx+edx]` did not move with size+base, `+=`, char*/int casts, member/reference stores or a helper (16
   forms). The real Prepare body (score.cpp 0x190220, MATCH) in the driver cost 2 (memcpy src/dst homes).
3. **LTCG removes a dead parameter before assigning registers.** 0x1293D0 takes part in EDX with ECX unread.
   Unpinned and not `__fastcall`, the dead first parameter disappears and part moves to ECX (v to EDX): so the
   game's callee was not a plain LTCG function with an unused first parameter; the pinned `__fastcall` dummy
   (score 4, the `xor ecx,ecx`) stays.

Not matched (ties; the forms are in each NONMATCHING note): 0x12E3A0, 0x169490, 0x11B10 (shared header inline),
0x17450 (loop-1 IV order), 0x179D0 (constant hoist order), 0x18440, 0x3A3C0 (a second driver site made it worse,
6 -> 46), 0x40660, 0x9EE60, 0xA7FF0.

## esc189: standinaudit --leaf, second round (what the flag misses)

Batch report: docs/research/batches/esc189.md. 20 rows worked; no MATCH gained or lost, every kept change neutral,
three reverted. Per-function scores: build/agent_esc189/base1.json, base2.json, r*.json, final.json.

1. **LEAF_CLOBBER's XMM part is per callee, not universal.** FormatTitleText 0x5A920 (matched in hud_016) calls only
   the leaf WStrNCpy 0x1B2E20 and touches no XMM register; the game's 0xC4170 keeps a zero in XMM1 across it (the
   `xorps xmm1,xmm1` comes only after the later SetPromptText 0x5AA60 call). LEAF_CLOBBER in the
   C_vt_003AB4B0.prompt.cpp stand-in: 0xC4170 24 -> 68 (an extra `xorps xmm0,xmm0` per SetPromptText site). The
   integer-only clobber (`xor ecx,ecx; xor edx,edx`) is neutral there and in the CB3HeadingComponent / CB3PostEventComponent
   copies. So esc186's "callers keep nothing in XMM across a leaf" (IntToWStr, Utf8ToUnicode) does not hold for every
   leaf: try LEAF_CLOBBER and the ECX/EDX-only form, and look at the caller's diff for a zero/constant kept in XMM
   across the call.
2. **An `__asm` clobber can cost a stand-in its LTCG convention.** CKeyHandle::Score 0x173790 (game: idx=EAX,
   this=ECX, ctx on the stack, ret 4, float in XMM0): with LEAF_CLOBBER, or with XMM1-7 + EDX only, our stand-in in
   the cameratuning harness became a plain `__thiscall` (`movzx eax, word [esp+4]` ... `fild` ... `ret 8`) and
   KeyUpdate 0x1633F0 lost its MATCH (0 -> 24 / 15). The same body without asm keeps the custom convention (ret 4,
   cvtsi2ss xmm0) but also loses the MATCH (0 -> 50): the opaque g_fp form stays. A small experiment
   (build/agent_esc189/asmconv.cpp: free and member functions, int and float returns, one call site each) keeps the
   custom conventions with LEAF_CLOBBER, so the trigger is not just "has asm" (Score has four call sites and
   ALIGN_NEED; not isolated). Rule: after adding LEAF_CLOBBER, `--dump` the stand-in and compare with
   `convprobe.py xbe`. Also: LEAF_CLOBBER in a float-returning stand-in spills the result around the `xorps xmm0`
   (asmconv FreeFlt): use XMM1-7 there.
3. **Real-body copies can change the register homes.** CFeLobby::SlotIndex 0xBEB10 (game this=ECX, slot=EAX): the
   matched body from C_vt_003AB578.cpp + LEAF_CLOBBER took this=ESI, slot=EDX in the C_vt_003AC044 harness
   (0x717B0 459 -> 469, 0x71AF0 90 -> 111); reverted to the shift-pinned opaque form.
4. **False positives of the CALLS-PLAIN flag** (no fix needed): a real body whose 64-bit shift calls the CRT
   `__allshl` (CPlayerFlow::TestFlag 0x36220, ai/C_vt_003A94F4.statemachine.cpp and ai_018: `--dump` equals the game's
   bytes); a body that makes virtual calls (CB3Game::IsShowingReplay in score/replay.standins.h); a helper that
   follows a comment naming another function's VA (FmSink170 under "0x63F50 FormatMoney", vehicle_012.p170.cpp; the
   FormatMoney stand-in itself calls out).
5. **False positive of the LEAF-OPAQUE flag:** RwStreamGetState 0x1F9400 is RenderWare, outside LTCG: the game's
   caller cannot know it is a leaf, so an opaque cdecl stand-in is the right model (cg1/audio/audioengine.drv.cpp).
   Treat every callee outside the LTCG ranges (RW, CRT, XDK) as opaque.
6. Neutral but kept (faithful to the game): Func_1204C0 0x1204C0 and C_vt_003B1188::Reset 0x125BF0 now end in an
   opaque call (they call out in the game); CMusicPlayer::Func_153230's `!m_useStream` arm and RaceCheck (0x17310)
   call out in flow_013.music.cpp; FindListener 0x1CA270, CountKind1 0x1CC110 (real body), FeLobbyPageTextId
   0xBCEF0 (real body), FindCarIndex 0x158A60 and FindVehicleIndex 0x157720 (carstats, statkeys, screen_standins.h
   SS_FINDVEHICLE) are LEAF_CLOBBER leaves. The callers' remaining diffs are scheduling/regalloc ties unrelated to
   these callees (0x104A90: g_worldTime load order; 0x11FC60: regalloc after IsShowingReplay; 0x18EF10: prologue
   load order; 0xC4170: struct init store order).

## esc188: the SetCurrentScreen head `mov; call; xor; mov; jmp` (split EBX zero web)

Cluster (blockscan, 7 functions, every site class `code`): the game's screen-activation head is

    cmp [g_feCurrentScreen], &g_screenMgr.m_s0BFC ; jne L1
    mov eax, &g_feFade ; call Reset ; xor ebx, ebx ; mov [g_feFlag_55927D], bl ; jmp L2
    L1: xor ebx, ebx
    L2: ...

The source is the same in every function (the `SetCurrentScreen` inline of frontend/screenmgr.h or the
same four lines written out; both forms match elsewhere: 0xA4900, 0xB3020, 0xADFE0, 0x7E0D0, 0x7F040, 0x9EA20,
0xA6EE0). The zero in EBX (esc50: >= 4 zero stores) is materialised once per arm, after the Reset call, because
its web is split: somewhere later the function loads EBX with a callee's register argument (`mov ebx, X; call`)
and zeroes it again afterwards. Every one of the 14 functions with this head (7 MATCH, 7 cluster) has such a call:
SetHelp 0xCA090 (help=EBX), Setup 0xD0150 (pos=EBX), Func_CA3A0 / Func_EE710 / Func_C5B20 / Func_D8530 (this=EBX).
Ours either has no zero register at all (the function's own `this`/param took EBX) or one `xor ebx,ebx` hoisted
above the branch (a single unsplit web). So the head diff is never in the head: it says that one EBX-argument
callee below the function does not take EBX in our build. Check it with `harness.py ... --dump <callee>`
(`push ebx; mov ebx,[esp+N]` = re-homed on the stack; another register = wrong stand-in body).

Causes found and fixed:
1. An 8-aligned object up the chain (esc57): ONL_ALIGNED_FRAME's CVec2 in the driver caller (0xA9590:
   AlignedActivate; 0xA52F0: HarnessEntry) re-homed SetHelp's help. Replace it with CONV_ALIGN_NEED (a dead
   double keeps the caller aligned without taking EBX); when other targets need the CVec2 frame, split the driver
   (0xA52F0: AlignedEntry keeps ONL_ALIGNED_FRAME for 0xA5EE0/0xA5500, TermsShowCaller holds the double).
   0xA9590 193 -> 99 (+ `this` on the stack, CONV_STACK_THIS: 187), 0xA52F0 124 -> 89.
2. The target's own CVec2 temporary (0xB4770 `*(CVec2 *)&caption->textScale = CVec2(..)`): move it into a
   `static __forceinline` helper (esc73: aligned objects in inlined helpers keep EBX). 76 -> 70. A 4-aligned
   struct temporary instead loses the game's EBP frame (133).
3. A stand-in with the wrong register for the EBX argument: Setup 0xD0150 came out this=ESI/pos=EDI (game
   this=EDI, pos=EBX): one more-used local makes it take ESI (R3), 0xA66A0 115 -> 91; Func_CA3A0 came out this=ECX:
   two locals live across its clobbers take ESI/EDI and `this` arrives in EBX (match_m7 form), 0x72A30 276 -> 161.
Not fixed: 0x8D790 (Func_EE710 this=EDI; the two-locals form re-homes it on the stack under 0x8D790's own
aligned frame: 199 -> 201, reverted) and 0x74940 (Func_C5B20/Func_D8530 this=EBX; not attempted).

## esc190: two callsiteaudit --padshape rows

Report build/reports/esc190.txt (docs/research/batches/esc190.md).

1. **KeyAcquire 0x174960 95 -> MATCH.** padshape said `caller`: frame 8/4, all 13 slots 4 higher; the W callee
   CKeyHandle::Score was there, the aligned caller was not (both game callers 0x18D0E0/0x18D790 are realign16).
   Calling it from a noinline `ALIGN_PROVIDER()` helper in harness/ai/ai_016.drv.cpp fixed the whole frame
   (95 -> 69). Two body differences were left:
   - The game's `xor al,al; pop...; ret` block sits right after the KeyFind call (`test edx,edx; jne` past it),
     and the zero-ctx/empty-table guard jumps there too. Ours had it at the end, from
     `if (ok) { ... return true; } return false;`. Writing the guard as an early return at the top
     (`if ((c0 == 0 && c1 == 0 && c2 == 0) || n <= 0) return false;`) puts the merged block where the game has it
     (69 -> 4).
   - `fstp [edi]` vs `movss [edi],xmm0` after `call Score`: the callee returned on x87 because its body used
     `sqrtf`. The game's Score has `sqrtss xmm0,[ebp+8]`, which is core/maths.h's asm `Sqrt`; with it Score returns
     in XMM0 (KeyAcquire 4 -> MATCH; Score 0x173790 itself 431 -> 342). **A caller's diff can come from how its
     src callee returns a float:** check the callee's tail before you blame the caller.
2. **UpdateUiList 0x1C0790 stays at 12 (the missing `push ecx` pad).** padshape said the halves were `present`.
   Probes in the driver (a callback whose address is taken with ALIGN_TAKE, calling one function with global
   arguments; such a callback pads when its callee is NEED):
   - a CVec2 leaf, or UiItemIsLeaf 0x1C0890 (W): pads;
   - DrawUiItem 0x1C07F0 (holds two SUiItem = CVec2 structs, recursive, calls UiItemIsLeaf): **no pad**, so ours
     does not class DrawUiItem as NEED, and UpdateUiList has no reason to pad;
   - a driver copy of DrawUiItem: no pad; with the UiItemIsLeaf call replaced by a global test it pads; a
     non-recursive src DrawUiItem (two leaf draws instead of the self-calls) also makes the probe pad. It takes
     both the recursion and the UiItemIsLeaf call. Toys with a recursive SItem holder that calls a W leaf with a
     register convention and asm Sqrt (build/agent_esc190/toy3-5.cpp) all padded, so the trigger is still
     unidentified (UiItemIsLeaf's asm Abs/MaxF, its EAX convention, or the realign16 co-callees are left to try).
   - Driver-side forms that changed nothing: no data pin, reaching it only through `m_update` (Init's realign16
     address-take, the game's only reference), ALIGN_TAKE of its address. CONV_ALIGN_NEED in the body gives
     `and esp,-8` (45), so in ours it isn't AE either, even with the ALIGN_TAKE.
   - Even with UpdateUiList AE, ProbeT2 (a driver copy of its body, loop and clock update included) did not pad
     after the non-recursive DrawUiItem change made the simple probe pad. That variant also moved two of
     DrawUiItem's arguments into registers, so it does not settle whether a second factor is in UpdateUiList's
     own body.

## esc192: labs for the zero registers of Show 0xC4AC0 and Prepare 0xBAB00

Report build/reports/esc192.txt (docs/research/batches/esc192.md). Labs: build/agent_esc192/lab1.cpp (Show's
shape: switch, `extra = 0`, inlined free-list pop with null compares, call loops), lab2.cpp (Prepare's inner j
loop); `lab.sh <lab>` builds one with harness.py --dump and zsum.py counts `xor r,r` per function. Variant specs
show*.py / prep*.py for gen.py (tryfn --variants files; note that Git Bash turns a `//`-leading argument into `/`:
set MSYS_NO_PATHCONV=1 when you pass `// FUNCTION:` markers). Result: Show 196 (unchanged), Prepare 250 -> 178.
No MATCH gained or lost (progress.py --force on both TUs before and after).

1. **Show's callees take no EBX argument.** convprobe of all 11 callees (IntToWStr 0x1B2EF0 EAX/ECX, AddTime
   0x64180 EDI, FormatMoney 0x63F50 EAX/EDX, FormatInt 0x589E0 EAX, GetStats 0x18C280 EAX, FeSplitTitleText
   0xC5A20 ECX, FeFormatByteText 0xC5AC0 EAX, Alloc 0x1C6850 EAX/ECX, SetPromptText 0x5AA60 EAX/ECX/EDI,
   MeasurePromptText 0x5DFD0 EAX, BuildRow 0xC4690 EAX) and `standinaudit.py --conv --tu CB3EventSummaryComponent` (SAME,
   the DIFFs are stack-subset rows) rule esc188's cause out. In the game EBX holds `extra` the whole function:
   the case 1/2 row-loop counters start from it (no `xor`), the `xor ebx,ebx` after FeSplitTitleText (0xC51EA)
   is the per-case `extra = 0`, and the zero is not used after the switch (the title loop's `i = 0` and all its
   `push 0` are immediates). Ours: EBX = extra, EDI = a separate CSE'd zero (cases 4/5 then take EDI's 0 for i,
   where the game has `xor edi,edi`).
2. **Lab 1: the local's 0 and the CSE'd zero merge only if the local is not live across a loop after the
   switch.** ShowA (Show's shape) gives two webs (EDI zero, EBP extra). One web (a single `xor` at the head, the
   per-case `extra = 0` as a re-`xor` of the same register, exactly the game's pattern) with: the tail in a
   noinline call (E), the footer before the title loop (G), the title loop unrolled into two blocks (H, M), a
   Show-like high-pressure title loop that spills extra (R). Two webs with every title-loop form: `for (int j)`,
   function-scope i (I), do-while (J), slot pointer with a derived index (K), counter started from a global (L,
   so it is not the loop's own constant 0). On Show itself: footer first gives one web, but in EDI (905: layout
   changes); unrolled stays two (952). So the game's EBX web is not reproduced: whatever the game's allocator
   did to merge them across its title loop, no source form here found it.
3. **Lab 2: `cmp j, zeroreg` needs the zero register to exist already.** In an if-chain `j == 3 / 2 / 0 / 1`
   whose 0 and 1 arms store `draw = 0`, c2 emits `test j,j` and stores j itself in the `j == 0` arm (it knows
   j == 0 there) and an immediate in the `j == 1` arm, unless a zero register exists for other reasons: with two
   more dword zero stores in the row body (InG/InH) it emits `xor esi,esi`, `cmp edx,esi` and `mov [eax],esi` in
   both arms, the game's shape. `const int zero = 0`, a `void *none = 0` local and `unsigned j` are folded to
   the same code as the literal (InB/InC/InE); `j <= 0` gives `jg` and an immediate store (InD). In Prepare the
   game has the same zero stores as our source (nm/st m_2C are immediates there too), so the remaining
   difference is the allocator's, not the zero-store count.
4. **Prepare: the walker spilled across the j loop.** The game loads m_nameB[i] once (`mov esi,[esi]`: the
   &m_nameB[i] walker's last use), keeps j in ESI and restores the walker from [esp+0x10] after the j loop; ours
   reloaded m_nameB[i] twice through the walker, so the walker stayed live and j was spilled. Writing the
   terminator as `*m_nameB[i] = (unsigned short)st.m_2C;` (the 0 just stored) makes the second load the walker's
   last use: walker spilled, j = ESI, frame and slots right (stack-slot rows 54 -> 1; 250 -> 178). It is a scoring
   device, not the original's form; the original-looking single load (an nb local, `*(unsigned short *)st.text
   = 0`) gives 308, `m_nameB[i][0] = 0` 250, chained `*m_nameB[i] = st.m_2C = 0` 250, `= nm.m_2C` 185.

## esc193: two blockscan clusters: TransformPoint out of line, and the expanded CInput::Jolt

Report build/reports/esc193.txt (scratch build/agent_esc193/: sweep.sh runs tryfn per `-inlT/-inlfcsw` pair and
lists the MATCHes a pair loses against a progress.json snapshot). No MATCH gained or lost (C_vt_003B1188 17/28,
playercarrumble 29/58, corona 17/54 before and after).

**Cluster A, `movaps add lea push lea mov movaps call` (5 sites) = the copy-out of an out-of-line TransformPoint
0x13CA0** (`call 0x13CA0; movaps xmm0,[eax]; add esp,8; ...` then the next call's set-up). All 5 game sites call
0x13CA0; the harness expanded the asm inline. Cause: the drivers of C_vt_003B1188 and playercarrumble had no
inliner thresholds (RULES "Game calls an `inline` helper out of line", esc27). Fix in the drivers only:
- harness/traffic/C_vt_003B1188.drv.cpp `/d2:"-inlT56 -inlfcsw20"`: 0x125E20 596 -> 400, 0x126520 1542 -> 1316,
  0x107950 1615 -> 863, 0x126D40 520 -> 537 (far from the game anyway: this=ESI in the game, EBX in ours).
- harness/vehicle/playercarrumble.drv.cpp `/d2:"-inlT57 -inlfcsw20"`: 0x11AEF0 2038 -> 1798, 0x11D460 2738 ->
  2576. **-inlT56 loses 0x11A330** (CVec4::Length goes out of line; the game expands it there); T57-T60 keep it,
  T57 is the lowest that keeps it and gives 0x11AEF0 its best (T58-T65: 1898). So the esc27 pair is a per-TU
  approximation: sweep T upward from 56 when a TU loses a match with it.
- 0x120F30 (traffic_001) is not this cause: its site is inside the undrafted tow-link block (ours 64 insns vs
  274).
Follow-ups in the same functions: 0x125E20 400 -> 334 (the wheel radius read from the wheel at each use: a
`radius` local made VC CSE `1/r` into a reciprocal multiply and give it a slot; the wheel pointers computed per
iteration (`c + 0x87C + i*0xC0`) put their set-up after the count guard, as in the game); 0x126520 1316 -> 1057
(the MVP draft's per-lane scalar mid point, gravity and three `tq += r x f` written as CVec4 operators:
`Vec4Add(ha, hb) * 0.5f`, `*(const CVec4 *)kPartGravity * mass` with the table 16-aligned,
`tq = Vec4Add(tq, Vec4Cross(Vec4Sub(P, pos), f))`, `lv.Length()`; the game's code there is all packed).

**Cluster B, `movss movss movss movss movss comiss movss jbe` (7 sites) = CInput::JoltLarge (0x17F60) expanded
inside an expanded CInput::Jolt (0x17EC0).** The game's corona sites show Jolt's shape: the player is a dword load
(`mov ecx,[racer+0x27D0]`) that becomes a char only inside (`movsx eax,cl`), the amount is scaled before the
`sub eax,0; je; dec eax; jne` mode switch, and 0x185360 has two whole expansions (one per tuning set,
0x185E13/0x185F1A). Ours had `char player` at the call (a byte load) and 0x185360 a hand-merged mode/strength/fade
tail. corona.cpp now has `FxJolt(type, int player, amount, time, delay, fade, mask)` over FxJoltSmall/FxJoltLarge:
0x183EF0 264 -> 258, 0x184590 350 -> 288, 0x185360 2175 -> 2030. **Still different in the block itself:** ours
loads the fade global before the mode switch (the game: each tuning global right before its store) and has no
`lea ecx,[eax*4+level]`. Neutral (all identical code): a level pointer before or inside the if, `*level` compare,
const-ref time/fade, the mask/delay parameters. The playercarrumble copies (0x117870, 0x11FC60 score 14) store in
yet another order (amount first), so the order follows each caller's schedule, not the source.
Rule: a rumble tail with `mov ecx,[racer+0x27D0]` (dword) + `sub eax,0; je; dec eax; jne` + `movsx eax,cl` is
CInput::Jolt expanded: call an inline Jolt with the int player, one call per tuning set, never a merged tail.

## esc194: the `push ebp; mov; and esp; sub; mov; test; push; push; jne` entry cluster (four causes, not one)

Report build/reports/esc194.txt (docs/research/batches/esc194.md); scratch build/agent_esc194/. Blockscan flagged the
same 9-instruction entry block in 0x176150, 0x96520, 0x76110 and 0x17CBB0. Each has a different cause; no MATCH was
gained or lost (scores in the table).

| va | entry difference | cause | score |
|---|---|---|---|
| 0x176150 CAIPlanner::UpdateBrakeDistance | `sub esp,0x28` vs 0x18 | `#pragma inline_depth(0)` placed for the next function (ApplyLaneChoice 0x1769E0) started above this one, so MinF (core/maths.h asm block: a, b, r stack slots) was called out of line | 75 -> 43 (pragma moved) -> 28 (`d = span - LateralOffset(..)` local) |
| 0x17CBB0 CModelFx1::Update | `mov ecx,[ebp+8]` in the entry block | `CONV_STACK(player)`: the pin forces an early load of a parameter that is on the stack anyway (game: ret 4, read at its use) | 254 -> 163 (no CONV_STACK, `.v` copies, `right * 1.4f`) -> 135 (UV pairs as 8-byte structs) -> 35 (named CMatrix, stores in index order) |
| 0x96520 COnlineScreen3ABE44::PollAuth | none of it (ours 25 instructions) | the body is `#if defined(B3_FINAL_DRAFTS)`; the harness built the driver's stand-in | draft 244 -> 85 under `/DXBL_POLLAUTH_DRAFT` |
| 0x76110 C_vt_003ABE6C::Func_76110 | `push ecx` pad vs `and esp,-16; sub esp,8` | open: the game function realigns 16 although both callers align for it | 36 (unchanged) |

1. **A pragma region that starts too early.** The `inline_depth(0)` comment named a tail jump to Normalise that
   0x176150 does not have; the pragma was one function too high. Under inline_depth(0) every header inline is a
   call, so the asm MinF went out of line (cdecl, two pushes) and the frame lost its three 4-byte slots. Rule: when
   the game expands an asm-block helper (`movss [esp+a]; movss [esp+b]; movss xmm0,[a]; minss xmm0,[b]; movss [r];
   movss xmm0,[r]`) and ours calls it, look for an `inline_depth(0)` around the function first.
2. **CONV_STACK on a stack parameter is not free.** It takes the parameter's address; VC7.1 then loads the value
   right after the frame set-up (inside the entry block, before the first `push`), where the game reads `[ebp+8]` at
   its first use. Use CONV_STACK only to stop a register convention, never on a parameter that is already on the
   stack (`convprobe.py xbe` shows `stack[+4]` and the function still uses it). Two more body facts from 0x17CBB0:
   `right * 1.4f` (CVec4::operator*: `float t = s` stored, `lea; movss; shufps`) is the game's form, not
   `_mm_mul_ps(v, _mm_set1_ps(..))`; floats that the game copies with integer moves (`mov eax,[uv]; mov [v+0x10],eax`)
   are struct copies (an 8-byte `{u, v}` pair), not float members.
3. **A disabled draft looks like a total entry mismatch.** The xblserver driver defines a PollAuth stand-in because
   the real body breaks Slot0 0x964F0 (this=EBX). The block is now also enabled by `XBL_POLLAUTH_DRAFT`, and the
   driver drops its stand-in under the same macro, so the body can be scored without touching the normal build
   (`harness.py ... --flags "... /DXBL_POLLAUTH_DRAFT"`; B3_FINAL_DRAFTS itself cannot be used in a harness: other
   included src files have their own drafts, net_004.cpp's DrawFePanelEx clashes). Body fixes: an inline
   `PollLinkState()` (unsigned short clock, returns g_fe_57BC3C) gives both the `dec eax; je` switch of phase 0 and
   the dead g_fe_57BC3C read in phase 1 (0x966BF); `CONV_ALIGN_OBJ()` gives the `and esp,-8; sub esp,8` frame; the
   0x1B9480 stand-in needed CONV_STACK on all six parameters (game pushes them all, this=ECX). Left: `this` in EAX
   (body EDI, `started` in BL) where the game has EBX and spills `started` to [esp+0xf]: the game's 0x1B7A40 takes
   `link` in EDI (`regs[eax ecx ebx edi]`), which keeps `this` out of EDI; our stand-in takes link on the stack. A
   stand-in with link live across its clobber call still put link on the stack (g_onlClob is an indirect call).
4. **0x76110 stays open.** alignscan: realign16, mode=ALIGNED (callers 0x76010 plain and 0x76270 realign8 align for
   it), no stack use in the body at all (`sub esp,8` + two pushes = 16). The match_m22 FeFaderBegin form (fader block
   in a `static __forceinline` helper with CONV_ALIGN16_OBJ) removes our pad and does not realign (45, reverted).
   PollAuth has the same shape at 8 (`and esp,-8` while Slot0 aligns for it). Both are "aligned-entry functions that
   still realign", which R7b says does not happen; the callees of both (0xC9240/0xC8F10/0xBA100/0xD3AF0 ebp8,
   0xB9C30/0xC4170 realign16, all mode=ALIGNED themselves) show it is common in the game. Worth a lab: which object
   (live CVec4 in an inlined helper? 16-byte by-value argument?) makes an AE function keep `and esp,-16`.

## esc195: the CB3PostEventComponent row set-up clusters are one EBX re-home (FeRowSetLabel 0xE4340)

Report build/reports/esc195.txt. The two blockscan clusters (`mov movss push push mov mov call`, 10 sites, and
`mov mov mov xorps push push push mov mov call`, 11 sites, all in 0xE6C40/0xE6200/0xE6F60/0xE7640) are the call
set-ups of FeRowSetLabel 0xE4340 (spr=EBX, index=ECX, w=EDX, scale=XMM2, slot/offset pushed, ret 8) and
FeRowSetText 0xE41A0. FeRowSetText already matched; FeRowSetLabel took spr on the stack (`push ebx; mov
ebx,[ebp+8]`, ret 0xC), so every caller pushed it.

- **Bisect first.** Removing callers in a scratch copy (a `#define FeRowSetLabel FeRowSetLabelX` over a line range,
  harness.py on the copy): with only the driver calling it, FeRowSetLabel MATCHed. Any one of three caller groups
  brought the re-home back: E6C40 (no aligned object of its own) when it was reached from E6CB0 (CVec4 copies,
  `and esp,-16`) or from the driver's CVec2 AlignedHelper chain; and the aligned bodies E5570/E68F0/E7640/E6F60
  (CVec2/CVec4 locals) and E5270 (an align(8) pair). E6C40 called only from an ALIGN_PROVIDER helper under the
  unaligned HarnessEntry: FeRowSetLabel and E6C40 both MATCH. Removing E6CB0's CVec4 copies, its other calls, or
  moving its driver call did not help by itself; only all of E6CB0's aligned content gone did.
- **Fix (esc44 form, at every call site).** `static __forceinline` wrappers that hold no aligned object:
  FeRowLabel for all 16 FeRowSetLabel calls, FeRowSetup for E6CB0 -> E6C40, and the two direct Func_E6C40 calls
  removed from the driver's aligned CallerA/AlignedHelper (the game's only caller is E6CB0). The pre-inlining direct
  caller decides the callee's register params, so a wrapper is enough even though the post-inline code is the same.
  The same wrapper on FeRowSetNames 0xE79A0 (index=EBX in the game) and FeAddPromptSprite 0xE4410 (this=EBX)
  helped their callers too.
- **Then R9 on the declaration.** Every game site sets EBX after the two stack pushes and before ECX/EDX (0xE49E1,
  0xE4A10, 0xE5337, 0xE5B10's two sites); ours set ECX, EDX, EBX. `FeRowSetLabel(w, index, spr, slot, scale,
  offset)` (spr third) gives the game's order: 0xE53E0 24 -> 9, 0xE5B10 6 -> 3, 0xE7640 233 -> 213.
- **Then a stand-in clobber.** The callers hold 1.0f in XMM4 across FeRowSetLabel; ours XMM3. The game's
  SetupFontText 0x1C1B20 computes `1/w` in XMM3; the harness's real-body copy didn't touch XMM3. `XmmBusy4()` at
  its end (FE_FONTTEXT_XMM3, only the CB3PostEventComponent stubs define it): 0xE5B10 MATCH, 0xE53E0 9 -> 6.

Results (harness --score all, before -> after): 0xE4340 27 -> MATCH, 0xE6C40 22 -> MATCH, 0xE5B10 35 -> MATCH,
0xE4990 46 -> 15, 0xE53E0 41 -> 6, 0xE6CB0 31 -> 12, 0xE6200 124 -> 88, 0xE5270 183 -> 141, 0xE7640 263 -> 213,
0xE6B70 46 -> 37, 0xE79A0 82 -> 75, 0xE68F0 179 -> 171, 0xE5570 416 -> 413, 0xE84E0 209 -> 206, 0xE4410
103 -> 102, 0xE6F60 1362 -> 1360; 0xE9C50 110 -> 113 (the FeRowNames wrapper). TU 28 -> 31 MATCH, none lost.

**Rule.** An EBX (callee-saved) param re-homed on the stack is decided by the callee's callers, not its body:
bisect the callers (scratch copy, rename the call over a line range) before touching the callee. When the
re-homing callers are aligned bodies, or functions reached from aligned bodies, route every call through a
`static __forceinline` wrapper with no aligned object, at the call sites in those callers. Then fix the
register set-up order by the declaration (R9) and the stand-ins' XMM clobbers.

## esc196: CB3PostEventComponent row helpers: the field read order picks the scratch register params

Report build/reports/esc196.txt. TU 31 -> 36 MATCH (progress.py --force CB3PostEventComponent before/after, none lost):
0xE48E0, 0xE53E0, 0xE6CB0, 0xE4410, 0xE4990.

- **The esc195 wrapper again, plus the driver.** Func_E48E0 (icon on the stack) and Func_E6CB0 (index on the
  stack, ret 0xc) were called directly from the aligned E5570/E7640 bodies and from driver helpers in the
  CVec2 AlignedHelper chain. A wrapper at the src call sites alone did not fix E6CB0 (12 -> 12); moving its driver
  call to a provider called from HarnessEntry did (12 -> 5). For E48E0 both were needed (48 -> 39). Func_E46D0
  (this copied to EBX) needed the wrapper at both aligned callers (E6CB0 and E68F0) plus the driver move.
- **Which scratch register each param takes follows the body's first instructions, not only R3 order.** With the
  params in the game's registers except for a swap, the cause was the order of the first two field reads. Game
  0xE48E0: `lea ecx,[ecx+ecx*8]; mov edi,eax; movsx eax,word [edx+8]; lea esi,[edx+ecx*4+0xc]`. That is, it reads
  the layer (`m_layer + 2`, the Alloc argument in EAX) BEFORE it computes the item address, so `this` stays live
  until the `lea` and its register is reused for `item->m_08`. With the item computed first (ours), `this`
  died in EAX at the movsx: this=ECX, index=EAX, icon=EDX in every declaration order tried (member and three
  free orders). Writing `int layer = m_layer + 2;` first gives this=EDX, index=ECX, icon=EAX: MATCH. The same
  edit on FeAddPromptSprite 0xE4410 (`w->m_layer + 3` first) moved flag from CL to AL and index from EAX to ECX:
  48 -> MATCH. On Func_E46D0 it took 64 -> 27, and 27 -> 8 once the wrapper was in place.
- **Then R9 on the declaration.** Every 0xE4990 site sets ECX (index) before EBX (w):
  `FeAddPromptSprite(flag, w, index, dst, src)` (w before index) gives 0xE4990 MATCH and 0xE5270 141 -> 133.
- **A stand-in that does not read its pointer params loses them.** The CB3PostEventComponent.prompt.cpp SetPromptText
  stand-in declared pos/pivot/colour `const CVec2 *volatile` and never read them. LTCG dropped all three
  (standinaudit: build stack 6 dwords/ret 0x18 vs orig 9/ret 0x24) and with them the callers' pos/pivot stores
  and the v (XMM2) math. Func_E46D0 was 45 insns vs 66 and E6CB0 lacked its `xorps xmm2`. Reading the values
  (`g_sink = pos->x + pos->y + pivot->x + pivot->y + colour->x`, after the clobber call) fixed both: E46D0
  107 -> 64, E6CB0 5 -> MATCH.
- **An escaped global that the game hoists.** 0xE48E0 loads g_fe_571A24 above the item store; ours loaded it
  after the store because `&g_fe_571A24` was in the driver's escape array. Nothing in src writes it. Dropping it
  from the array: 8 -> MATCH (R6c).
- FeSummaryRow `__forceinline` (the game expands those rows inline): 0xE6F60 1360 -> 893.

**Rule.** If a register-param callee has the game's register set but two params swapped, compare the first 4-6
instructions: a field of `this` that the game reads before the address arithmetic on another param (often the
`m_layer + k` Alloc argument) is read first in the source. Write that read as the first statement. The register
that dies first is the one the allocator reuses, and that decides which param arrives where.

## esc197: the table column loop cluster (`movss; movss; mov; add; dec; jne`)

Report build/reports/esc197.txt (docs/research/batches/esc197.md). The blockscan cluster is the column-geometry
fill of the front-end tables (10-column / 5-row grids of {float x, float w, bool flag} records):
`lea ecx,[this+first.w]; mov edx,N; L: movss [ecx-4],x; movss [ecx],w; mov [ecx+4],zeroreg; add ecx,0xc; dec edx;
jne L`, N = columns left after the ones set one by one (8 in 0xAAD00/0x9E160/0xA86D0, 4 in 0x7C210, 9 in
0xC1BD0, 3 in 0x837F0, where N shares the register of the stored column count). The loop itself was already
right in five of the six functions (`for (k = first; k < 10; k++) cols[k].x = ..;` rolls, counts down and walks
the `.w` field); the cluster was "shared" because all six are written in the same table set-up style, and the
cause sits in the code around the loop.

1. **A pointer local in a small constant-trip loop makes c2 unroll it fully.** 0xAAD00 had
   `SOnlineColumn *c = (SOnlineColumn *)(p + 0x15B0) + n; c->a = ..; c->b = ..; c->flag = false;` and came out as
   24 stores; `((SOnlineColumn *)(p + 0x1598))[n].a = ..` (same trip count, start 0 or 2 both) stays rolled
   like the game (452 -> 388). The same function also stored 5.0f where the game stores 1.0f (the harness masks
   constants: check `xbedata.py --as float` on the loop's XMM source).
2. **No index local in front of arms on the inner counter.** `int r = j * 5 + k; if (k == 0) .. else if (k == 1)
   Label(r) ..` computes r once (`lea eax,[edx+edi]`) and spills j*5; the game folds the arm's k into each
   address (`lea esi,[ecx+ecx*4+5]` = Label(j*5+1)) and keeps j*5 in ECX and k in EDX. Writing `Label(j * 5 + k)`
   at every use: 0xAAD00 388 -> 134, 0x9E160 442 -> 228. The same applies to `CListCell *c = &cells[row*3+col]`
   and `SStatsCall *k = &l->rowTab[row].col[col]` in 0x7C210 (657 -> 535 with the case-0 loops too).
3. **No pointer/reference local for a sub-object of `this`.** `SOnlineBar &bar = Bar(i - 1);` held the bar in a
   register (`lea esi,[edi+eax+0xfa0]`, stores `[esi+0x10]`); the game keeps `i*64 + this` and every store has
   the full displacement (`[esi+0xfb0]`): `Bar(i - 1).x` per statement (0x9E160 156 -> 112). In 0xAAD00 a
   `char *row = p + j * 64` local did the same for the 4-word copy; a `static inline TableBar(s, i)` accessor used
   per statement fixed it. `SStatsList *l = &v->list` in 0x7C210's InitStatsList inline made `this+0x6C0` a base
   register (`lea ecx,[edi+0x6c0]`, stores `[ecx+0x18]`) where the game stores `[esi+0x6d8]`: 886 -> 818.
4. **A 16-byte integer copy whose first two words use a folded address is two 8-byte struct copies.** The game
   copies g_fe_557740 into each bar as `add edi,0x3f; shl edi,6; mov [edi+eax],ebx; mov [edi+eax+4],ebx; ..
   mov [esi+0xfc8],edi; mov [esi+0xfcc],edi`: c2 folds `this + 0xFC0 + i*64` into `(i + 0x3F) << 6` only for the
   8-byte copy whose offset divides by 64 (0xFC8 does not). Four int stores: the second word went through ESI
   (100); one 16-byte struct: all four through a `lea edi,[esi+0x20]` (112); two `struct { int w[2]; }` copies:
   the game's block (0x9E160 -> 78, 0xAAD00 -> 76). esc194's "integer moves are struct copies" with a size.
5. A swapped pair of field names shows only as schedule: 0x9E160 stored 10.0f as rowData[2].w and 105.0f as .x
   (the game: 10 at +0x1328 = .x); score unchanged, values now right.

Left in 0xAAD00/0x9E160 (76/78, same cause): the entry schedule. The game loads 238/-1/24/11 into XMM1/0/3/2
before the first store, rotates the single-use widths through XMM1 and -1/7/5/1 through XMM0, and materialises
the 0.0f in XMM1 only after the last width (70.0f); ours hoists `xorps xmm1,xmm1` to the top (0.0 has the loop's
CVec2(0,0) uses too) and rotates every single-use constant through XMM0, which serialises the stores. Not
tried: the order of the 0.0f store against the width stores, a CVec2 constant for the loop's (0,0).
0xC1BD0 (304 -> 284): `int tex = g_feTexDict.m_textureId` read once (ESI across both Allocs, as the game);
its EBX zero vs our BL=1 is open (an explicit `block->next = 0` in the expanded AddChild: no change).
0x837F0 (955) is the same style with `cols`/`cells`/`t`/`style` pointer and reference locals; applying item 3
there is the next step (its NONMATCHING note already says the game addresses every field from `[esi+off]`).
0xA86D0 (407): the loop is right except the zero register (game DL, ours BL) that follows the unrolled 9-record
second loop's frame (0x14 vs 8); not changed.

## esc198: CB3SatNavComponent (World Tour map): a CVec2 temporary as the EBX thief, and the dt-first float param

Report build/reports/esc198.txt. TU 17 -> 19 MATCH (progress.py --no-map --force CB3SatNavComponent, none lost):
0xD8400 RefreshStatus, 0xD7E00 FeSetPulseRect. Scores (harness --score all, before -> after): 0xDD850 72 -> 12,
0xE0CA0 111 -> 68, 0xE0080 178 -> 156, 0xE1F10 134 -> 123, 0xE0250 104 -> 101, 0xDB4E0 1475 -> 1428.

- **Caller bisection by knobs.** Instead of a scratch copy, wrap each call in `#ifndef KXn ... #endif` (src or
  driver) and run `harness.py <cases> --flags "/O2 ... /GL /DKXn" --score all`. RefreshStatus 0xD8400 (69):
  callers D8530 (src), E0E80 (src), HarnessEntry. With E0E80's call removed it MATCHed, whatever the others.
- **A CVec2 temporary is W (R11/esc57) even when it is only stored.** E0E80 holds no CVec2 local, but
  `*act = CVec2(x, 0.0f)` builds a temporary in its own body. That moved GetCourseStatus 0x157B40's EBX
  profile param (two levels down: E0E80 -> RefreshStatus -> GetCourseStatus) to the stack and with it
  RefreshStatus's homes (game this=EBP, profile=EBX). Moving the store into a call-free `__forceinline`
  helper (PickStoreActive) fixed that path; the aligned D8530's direct call also had to go through a wrapper
  (PickRefreshStatus, esc195 form): with either one alone it stays 69. The GetCourseStatus stand-in was also
  made recipe 5 (EBX: used after a call and twice after a loop, never inside it); it built all-stack before
  (standinaudit --conv DIFF). Whether that change was needed was not isolated.
- **R11 wrapper for a three-register free function.** FeSetPulseRect 0xD7E00 takes spr/anchor/size in
  EAX/ECX/EDX and t in XMM1; its only src caller DB4E0 is aligned (`and esp,-16`), so spr went to the stack.
  A `static __forceinline` FePulseRect forwarder at the four DB4E0 sites, plus the colour copy (`CVec4 c =
  *(CVec4 *)g_feCameraTarget`) as the first statement (the game copies it through ESI before the size math),
  gives MATCH (31 -> 29 from the wrapper alone, 0 with both).
- **The float param that stays on the stack because it is the memory operand.** E0080 and E0250 take dt in
  XMM0 in the game (`addss xmm0,[esi+0x708]` as their first float op). With `timer = dt + timer` or
  `timer += dt` ours emits `movss xmm0,[timer]; addss xmm0,[esp+dt]`: dt's first use is a memory operand, so
  by R2 it stays on the stack and the whole convention follows (ret 4, this copied). `float t = dt; t +=
  Raw<float>(0x708); Raw<float>(0x708) = t;` loads dt first: E0080 now has the game's convention (this=ESI
  direct, dt=XMM0, caller-pop), 178 -> 156; E0250 gets dt=XMM0 too, but `this` goes to ESI where the game
  has it on the stack (copied to EBX), 104 -> 101. DD850 shows the same operand order (`movss xmm0,[ebp+8];
  addss xmm0,[timer]`) with dt on the stack in the game, and none of `dt + timer`, `timer += dt`,
  `v = dt; v += timer` reproduces it there (12 left), so the order there is set by something else.
- **A `CVec2 *` view makes the stores alias the members.** E0CA0 stores the scale pair at +0x18/+0x1C and the
  game then re-reads m_region/m_pos for the box lookups. With `Raw<float>(0x18) = s` ours forwarded the
  earlier loads. `CVec2 *sc = &Raw<CVec2>(0x18); sc->x = s; sc->y = s;` gives the game's reloads: 111 -> 68.
  The same view on the +0x20 offset pair is worse (131), so only the stores the game reloads after use it.
- **Semantic fix found by the diff:** DD850's colour reset loop walks the entries' +8 sprite (game `lea
  eax,[esi+0xac]`), not the +0 one. With that, the ternary ramp and `*entry` uses: 72 -> 12.

Not solved: E0740 0xE0740 (300) takes this on the stack and copies it to EBX; the game has this=EBX direct.
These changed no score at all: dropping the driver's aligned CallE0080/CallE0250/CallE0740 helpers, a
`__forceinline` helper for E1F10's `CVec2 p`, one for Slot0's `CVec4 c`, and the CVec2 locals of E0250
moved into helpers (E0250 107, worse). So its R11 ancestor is not in that chain, or the cause is in its own
body (it starts with `CVec2 zero(0, 0)` and calls FeSlotSlideTo with `slot` in EDI).

## esc200: physics_002 (part effects): member reloads, source-before-destination copies, GetBox expansions

Report build/reports/esc200.txt (docs/research/batches/esc200.md); variant files build/agent_esc200/*.txt.
TU 23/58 -> 24/58 (progress.py --force before/after, no other status change). Shared causes, in order of
effect:

1. **A member pointer the game reloads per arm = no pointer local.** PartAnchor 0x128C30 loads `m_model`
   (`[edx+0x18]`) separately in each arm of `if (fromModel)` (EDI in one, EAX in the other) and again after the
   join; this stays live in EDX. Ours cached `SPartModelFx *m = m_model` / `CMatrix *mat = &m_pose->mats[..]`, so
   c2 CSE'd one load, hoisted the scale load above the branch and let EDX die. Writing every access as
   `m_model->ent[idx].a * m_model->scale[idx]` (no locals) gave 85 -> 11; the same edit in EdgeAnchor 0x12D460
   (`pose = m_pose` dropped) moved `this` from EDI to the game's ESI entry register (42 -> 37). It is esc197's
   rule for vector code: a pointer local is a base register for its whole live range.
2. **Ternary for a scaled adjust.** The last 11 of 0x128C30 were the tail: `if (wide) d *= 0.4f; else d *= 0.5f;
   v.y += d;` loaded v.y into a register before the result copy; `v.y += wide ? d * 0.4f : d * 0.5f;` (or
   `d = d * k + v.y` per arm) gives the game's `addss xmm0,[v.y]` and the copy order: MATCH.
3. **Source before destination in a row copy.** PF_ROWS (0x129D00, 0x12A210) took `CVec4 *d_ = dst` before
   `const CVec4 *s_ = src`, where src is a call (Func_129640 returning a CMatrix): the dst pointer (m_pose + off)
   was computed and kept across the call, the game reloads m_pose after it (`call 0x129640; mov ecx,[esi+0x14]`).
   Declaring s_ first: 0x129D00 116 -> 37, 0x12A210 461 -> 385. 0x129D00's rest: three clamp/spill slots in a
   different order (declaration order inside the clamp block changes nothing) and the game's row-store address
   form (`[ecx+edi]`, `[ecx+edi+0x10]`, then `add ecx,edi` for rows 2-3).
4. **GetBox expanded into a local box.** 0x129770 (95) open-coded GetBox's maths for part 6; the game's
   "by-value copies of ext/pos at esp+0x20/0x30" before the min/max asm are the `out->min = pos; out->max = ext;`
   stores of GetBoxFrom into a local CDebugBox, and the final compare reads the sorted `box.max.y` (esp+0x34),
   not the unsorted ext.y. `CVec4 r = slot.pos; CDebugBox box; GetBoxFrom(this, 6, r, &box); ... if (p3.y >
   box.max.y) return false; return true;` 95 -> 29 (passing the slot expression directly: 70). The same block-local
   `CVec4 r` copy before each of 0x12EBA0's five GetBoxFrom calls gives the game's integer-move anchor copy
   (1137 -> 957). In GetBox 0x128D40 itself `CVec4 p; p = PartPos(part);` (assigned, then passed by reference)
   fixed the frame 0x54 -> 0x44 (`CVec4 p = PartPos(part)` 58), 67 -> 33 with item 1 in its ModelAnchor.
5. **A wrong field caught by the diff.** PartAnchor's pose arm read rows 0/1 of mats[0x1C+idx]; the game reads
   +0x720/+0x730 = rows 2/3. The harness masks displacements only when they are relocations, so `!i` rows on
   plain offsets are worth reading as semantics first.

Not moved: 0x12BEB0 (1, SIB order of `state[idx]`), 0x12E3A0 (4, the dead fastcall ECX of 0x1293D0),
0x12C530 (17, block layout: no-local and both-defaults forms 17-43), 0x1318F0 (direct `m_050 =
ModelPartMatrix(..)->row[3]`, a row pointer, `.v` copies: 51-69 vs 14), GetBox 0x128D40's part/this ESI/EDI and
pos/scale XMM swaps (GetBoxFrom parameter order, part/self copies: no change), the min/max asm pointer slots in
0x129770 (a separate `pb = &out->min` local in GetBoxFrom: 0x128D40 33 -> 90, reverted).

## fieldcheck.py (wrong fields and constants)

esc197/198/200 each found a semantic bug by reading `!i` rows: PartAnchor read matrix rows 0/1 (`[eax+ecx+0x720]` in
the game, `[eax+edx+0x90]` ours), Func_DD850 read the entry's +0 sprite where the game reads +8
(`lea eax,[esi+0xac]` vs `[esi+0xa4]`), 0xAAD00 stored 5.0f for 1.0f. The harness masks only relocated addresses, so
plain displacements and immediates are compared as text and a wrong member shows as one more `!i`. `python
tools/fieldcheck.py [--va VA ..] [--tu SUBSTR ..] [-v] [--swaps] [--maxdelta N]` lists them for every NONMATCHING
function from the last harness builds (about 35 s tree-wide, no compile; build/reports/fieldcheck.tsv, one row per
finding). It aligns the two listings like `harness.diff_rows` (difflib over mnemonics), pairs same-mnemonic,
same-operand-shape instructions and reports `FIELD` (same base register, displacement differs by at most 0x1000),
`FIELDR` (base register differs as well: weaker), `IMM` (mov/push/cmp/add/sub/and/or/xor/test/imul immediates, masked
to the operand size, not an esp adjustment or an image address) and `FLOAT` (game's pool literal vs ours, both
values printed: rounded literals such as 0.416666657 vs 0.416667014 show up here). Stack slots and absolute data
addresses are skipped (frame layout; tools/datacheck.py). Functions are sorted by `other` (rows that differ in any
other way) so those whose only non-register differences are findings come first.

False positives it already filters (hidden unless `--swaps`, counted into `other`): `swap`, where the game's operand
value also occurs elsewhere in our function and ours in the game's (the scheduler exchanged two loads: 0x127CC0 had
eight such rows, 0x128C30's row 0x720 is one); `rebase`, two or more FIELDR rows with the same delta (the game
addresses a sub-object through `lea esi,[edi+0x30]`, we through edi: 0xA7FF0). `conf` is `hi` when a neighbouring pair
agrees, `lo` when it does not (read with the diff open: a heavily different function mis-pairs), `near` for a pair
difflib did not align because an extra instruction shifted it (a second pass looks within 8 rows). Validated on the
pre-fix sources (built with harness.py into build/harness/build__fcval__*): 0x128C30 (esc200~1) flags `[edi+0x730]`
vs `[esi+0xa0]` (hi; the +0x720 row is `swap`), 0xDD850 (esc198~1) flags `lea eax,[esi+0xac]` vs `[esi+0xa4]`
(near). Run `--swaps` (or `--all`) when a function with a plausible wrong field shows nothing.

**Effective-address filter (esc205).** esc204 checked the top 15 and found 1 bug in them: 14 rows were the same field
reached another way (same base register value + displacement on both sides, one shared delta, a `lea`/`add` on that
base). `track()` follows each register linearly as (root, offset) through `lea r,[s+k]`, `mov r,s`, `add|sub r,imm`,
`inc|dec r` (sum roots for `lea r,[b+i*s+k]` / `add r,s2`) and a finding whose two sides have corresponding roots and
equal totals, or whose addresses both occur on the other side with the same operation (exchanged stores), is class
`ea-same`: hidden like `swap`/`rebase`, counted into `other`, shown by `--swaps`/`--all`, `--no-ea` restores the old
output. A `lea` row is explained when a memory row proved ea-same with the same base shift (FE520's `lea
[edi+0x30816]` vs `[edi+0x30814]`). Roots correspond when both are entry values of one register, or both defined by
instructions that read alike (registers/addresses masked) within 12 rows. Re-checked against esc204's table: of the 12
artefact functions still NONMATCHING (53AA0, CD560, 159D60, 15B100, EEFD0, 4BFC0, C9F50, 1C17F0, 72600, 10EFB0,
100F00, CA090) nine now show no finding (all rows `ea-same`); 72600 (a one-byte `lea` difference compensated by a
different register), 10EFB0 (the game's base is a popped register, ours a load) and 100F00 (a `lea` shift whose
compensating rows are not paired) stay listed. 0xFE520, 0xC4620 and 0x18C3D0 are MATCH now. Side fix: `rebase` used to
count `swap` rows towards its two-rows-with-one-delta rule, which hid 0x128C30's real `[edi+0x730]` row (the +0x720
partner is a swap); only non-swap rows count now, and the pre-fix 0x128C30 and 0xDD850 are flagged again. Limits: the
scan ignores control flow (a branchy function accumulates both arms' `add`s), and unmatched roots keep a finding
visible, so it errs on the side of showing.

## esc202: CB3PostEventComponent third round: an `__m128` copy as the entry pad, the bar set-up form, arm order

Report build/reports/esc202.txt. TU 36 -> 37 MATCH (progress.py --no-map --force CB3PostEventComponent before/after, none
lost): FeRowSetNames 0xE79A0. Scores (harness --score all): 0xE79A0 75 -> 0, 0xE6200 88 -> 14, SetRowType 0xE3F20
119 -> 24, 0xE68F0 166 -> 130, 0xE6320 251 -> 182, 0xE5570 410 -> 380, FeFindRowSprite 0xE5B90 1064 -> 1047,
0xE6F60 893 -> 883.

- **A semantic error first.** FeRowSetNames read the second text-bank string only `if (first)`; the game reads
  `strings[id + 0x2F5]` whenever g_fe_463D4D is set and tests `first` only before the first FeRowSetText call
  (`mov eax,esi; test eax,eax; mov esi,[edx+ecx*4+0xbd4]; je`). 75 -> 16.
- **An `__m128` copy in a body is an aligned object.** The rest of 0xE79A0 was a `push ecx` entry pad (and `pop ecx`)
  the game does not have. Knobs on both callers (0xE6200, 0xE6B70) did not change it: the cause was in the body.
  `colour.v = g_fe_4A3490.v` (esc30's fix for the `and esp,-16` that `CVec4::operator=` gave) still writes an
  `__m128` temporary in the function's own body. The same copy in a call-free `static __forceinline` helper
  (`FeCopyColour(d, s) { *d = *s; }`) leaves the plain entry: 16 -> MATCH (R11: an aligned object inside an inline
  helper that calls nothing does not count).
- **R9 on a real body.** Both game sites of 0xE79A0 set EBX (index), then EAX (a), then ECX (w).
  `FeRowSetNames(w, a, index)` (w first) gives that order; the body kept a=EAX, w=ECX, index=EBX (0xE6200 86 -> 80).
- **A pointer-arithmetic form decides a register param.** FeFindRowSprite 0xE5B90 (index=EAX, the rest on the
  stack) built `(unsigned short *)w + 0xEC + index * 2` and LTCG gave index EDX (`lea edx,[ecx+edx*4+0x1d8]`).
  The game keeps the short index as an integer (`lea eax,[eax+eax+0xec]`, stored to [esp+0x14] for a later
  `tags[0]` store): `int t = index * 2 + 0xEC; tag = (unsigned short *)w + (t + mode);` makes index EAX
  (0xE6200 88 -> 86, the call set-up `mov eax,[edi+0x138]` now as in the game).
- **Arm order of a two-condition else.** Game 0xE6200: `test al,al; je normal; call FeFindRowSprite; test eax,eax;
  jne two-sprite-arm`, with the E5B10 arm placed after the normal arm. `if (!D4D || !(spr2 = Find(..)))`, `if (D4D
  && (spr2 = ..))`, a nested if with `goto`, per-arm `m_138++` and a do-while all compiled to the E5B10 arm inline
  (80). A null-initialised variable and one test: `spr2 = 0; if (D4D) spr2 = Find(..); if (!spr2) {normal} else
  E5B10(..);` gives the game's layout: 80 -> 14.
- **The front-end bar set-up form (4 copies in this TU).** SetRowType 0xE3F20 and its open-coded copies in
  0xE68F0, 0xE6320 (twice) and 0xE5570 lay out a HudDrawBar sprite. The game: (1) folds `pivot.y * 30` into
  15.0f (0x3B16B4), so the height is a literal, not the `extern const float g_k3A7964`; (2) computes k*19 and
  k*38 first, then `1/width`, then `k? * inv * h` (left-to-right, the 30.0 kept in an XMM register); (3) builds
  pos through stack temporaries, i.e. the CVec2 operators: `spr->pos = anchor - pivot * sz;`.
  The form: `CVec2 sz(width, 30.0f); float k = 1/(..); float ky = k*19; float kx = k*38; float inv = 1/sz.x;
  invSize.x = kx*inv*sz.y; invSize.y = ky*inv*sz.y; .. pos = anchor - pivot * sz;`. A literal alone did nothing
  (119): VC folds `k * 19.0f * inv * 30.0f` into k*inv*570 when both constants sit in one expression. ky/kx
  locals: 91. The operator form: 32. Re-reading `item->m_04` after FeCopySprite (the game reloads `[esi+4]`): 24.
  SetRowType 119 -> 24, 0xE68F0 166 -> 130, 0xE6320 251 -> 182, 0xE5570 410 -> 380. hud/ and widgets_007/009
  have the same texScale maths (`k * 19.0f * inv * sz.y`); widgets_007 0xECE60/0xECB60 already use sz.y but
  build pos from `off` fields, so check them for the operator form.

Left: 0xE3F20 24 (invSize.x's multiply and store are placed before the pos store; the game puts them after pos.x);
0xE6200 14 (after SetRowType/FeRowSetText the game takes EAX first for the bank chain and g_fe_571A54, ours ECX);
0xE6B70 37 (the game stores `a` to the outgoing slot before re-reading ref size+pos for `b`; six source forms tried);
0xE4270 6 and 0xE46D0 8 (schedule only, see their notes); 0xE66B0 29 (int sum reassociation); 0xE8A70 30 (the
out-of-line Lerp 0x340E0 vs vec4.h's COMDAT, a shared-header question).

## esc201: cg1/audio/audioengine: loop shape (rolled loops, index in the body), a stand-in register, R9 order

Report build/reports/esc201.txt (docs/research/batches/esc201.md); variant files build/agent_esc201/*.txt.
TU 64/80 -> 67/80 (progress.py --force before/after; no other status change). Causes:

1. **A rolled loop that VC unrolls itself; the counter type picks the trip counter.** Func_1CDBC0 0x1CDBC0 was
   written as a hand 2x8 unroll (`for (n < 2; fade += 8, out += 8) { Step(fade+0..7) }`, 441): two induction
   pointers, from[] reloaded. The game's `mov esi,2` trip counter with 8 copies is VC 7.1's own unroll of
   `for (unsigned i = 0; i < 16; i++) Step((SGroupFade *)(m_pad + 0x2644) + i, &g_streamGroupLevels[i], d);`.
   `int i`: unrolled 8x with a pointer-compare exit and no counter (73); `unsigned char i`: not unrolled (985);
   `unsigned i`: MATCH. Together with caching the target pointer and each `from` in locals in the step (the game
   keeps EDX = target across the out stores; 441 -> 110 -> 73 -> MATCH). Look for this whenever the game shows N
   copies of a body plus a small constant counter (N * counter = a round trip count).
2. **Index the element inside the loop body, not in the for-increment** (CSoundPlayer::Update 0x1CD620, 54 ->
   MATCH). With `for (..; i++, channel++)` our induction pointer anchored on the element base; the game's anchors
   on a field (+0x20 handleB: `lea esi,[edi+0x2324]`, Update gets `lea eax,[esi-0x20]`). `for (unsigned char i ..)
   { CPlayerChannel *channel = base + i; .. }` gives the game's anchor (54 -> 32); the second loop's
   `voice = self + 4 + i * 0x40` in the body put `lea esi` after `xor bl,bl` (6 -> MATCH). The switch: a `bool
   active = false` assigned `RwSoundHandleBusy(h) != 0` in case 0/1/3 (`setne al; test al,al`), case 2
   `continue`s directly (`test [flags],8; jmp` to the shared jne), and the keep bits as `(flags & 1) > 0`
   (`test; ja`). The plain switch/continue form and an inline twin of CSoundHandle::IsActive scored 27-43.
3. **standinaudit --conv DIFF on a stand-in with a register param** (CAudioStreamPool::Init 0x1CE050: game
   size=EAX, count=ECX; our stand-in put count on the stack): `g_sink = totalSize / count; g_cs1 <<= count;` (the
   shift pins ECX; using the shift *first* moved size to the stack instead). InitEngine 0x1CA350 42 -> 13.
4. **R9 on a matched real-body callee**: the game sets up CSoundBankList::Init's registers EDX, EAX, ECX (table,
   count, effects); declaring it `(effects, count, table)` made the call site right-to-left = the game's, and the
   callee 0x1C9B30 kept count=EAX/effects=ECX (by first use) and its MATCH. With (2) the player-init words
   written as config fields before the call (`cfg->m_20 = ..; cfg->m_24 = ..; m_player.Init(&cfg->m_20)`, the game
   stores `[eax]` and `[ebp+0x24]`): InitEngine 13 -> 6 -> MATCH.
5. **Inline return copies**: StartChannel 0x1CAE30's `mov eax,[g_serial]; mov ecx,eax; mov [ch+4],ecx; inc eax`
   is `ch->serial = NextChannelSerial();` with `static inline int NextChannelSerial() { return g_channelSerial++; }`
   (131 -> 114, entry now equal). The same call in StartVoice 0x1CC910 gives the copy too but sinks the global's
   store (131 -> 164), so StartVoice keeps `g_channelSerial++` for now.

Tried and not kept: CONV_ALIGN_NEED in PoolVoiceUpdate 0x1CCED0 (callsiteaudit --padshape `both`: the game
frame is `sub esp,8` with a dead byte store at [esp+7]); it made the callers align and cost 0x1CDB70's MATCH
(13) and 0x1CC3E0 (100 -> 118) while 0x1CCED0 stayed 76. A `MATCH_VOLATILE bool spill` gives the game's frame
and the dead store but rearranges the state-3 block (100). The game's 8-byte frame holds the spilled bool at +3
and the float at +4; the dead store looks like it belongs to a value read on a path the compiler removed later.

## esc204: fieldcheck.py's top findings checked (15 functions): one wrong literal, the rest addressing forms

Report build/reports/esc204.txt (docs/research/batches/esc204.md). progress.py --force on the 10 rebuilt TUs, per
function against the start snapshot: +3 MATCH, none lost: 0xFE520 ResetSlots (26), 0x18C3D0 C_vt_003B11C8::Slot7 (95),
0xC4620 CB3EventSummaryComponent::Init (24). 0x18C6F0 CB3PlayerCar::Slot7 100 -> 8.

**Hit rate.** Of the 15 functions' findings, one is a real semantic error in the source: the FLOAT row of 0x116A10
(`0.416667f` = 0x3ED5556B, the game's 0x3B1E88 holds 5/12 = 0x3ED55555; fixed, score unchanged because the harness
masks constants). The other 14 are addressing forms of the right fields (the same effective addresses on both
sides). Three of those still were the lead that solved the function (FE520, C4620 from FIELD; 18C3D0 from IMM), so
1/15 bugs, 4/15 useful. Two signature bugs turned up while reading the diffs, not from fieldcheck rows: SetHelp
0xCA090 ends `mov al,1` (returns bool true like its sibling Func_CA200; declared void: merge item, 14 stand-ins) and
CB3PlayerCar::Slot7 0x18C6F0 returns its Init result (the hoisted `mov al,1` is the `return true` and the value of
both flag stores; was declared void in include/vehicle/vehiclemodel.h, fixed).

How to tell an anchor artefact from a wrong field without reading the source: add each side's displacement to its
base register's value (lea/add before it). FE520 game `lea eax,[edi+0x30816]` + `[eax-0x16]` = ours `lea
eax,[edi+0x30814]` + `[eax-0x14]` = edi+0x30800, and every row of the run has the same delta: a strength-reduced loop
pointer anchored on another member. 53AA0/C9F50/CA090/1C17F0 are one `add eax,8`/`add eax,0x20` scheduled earlier
(the inlined AddChild's block-relative stores); 4BFC0, 159D60, 15B100, 10EFB0, 100F00 a pointer local formed earlier
or later (`lea edi,[ebx+0x6a0]`). A finding whose whole run shares one delta and which has a `lea`/`add` on that base
is an anchor; a single row with a different field (esc198/esc200) is the bug case.

Fixes for the anchor cases (the induction pointer sits on whichever address the IL forms first):
1. **ResetSlots 0xFE520**: the four bytes at +0x14..+0x17 cleared through one byte pointer (`unsigned char *b =
   &slot->m_14; b[0] = b[1] = b[2] = b[3] = 0` as four statements) moves the anchor to +0x16 as in the game: 26 ->
   MATCH (array-loop form 22, store reorders 22, indexing 22). Probably an array in the original struct.
2. **CB3EventSummaryComponent::Init 0xC4620**: `CFeItem480 *it = &m_items[i]; it->sprite = 0; it->m_0C = 0; memset(&it->pair..);
   it->m_10 = 0;` anchors on &pair (`lea eax,[ecx+0x10]; mov ebx,eax`) like the game: 24 -> 14; sprite before m_0C
   (the game's store order) 12; the first two m_48 words cleared by CFePair480::Clear (the game stores them before
   the pops, the other four after): MATCH. A per-store `m_items[i].` index anchored on item+0.
3. **Slot7 0x18C3D0 (IMM `cmp edx,0x708` vs `cmp edx,5`)**: 0x708 = 5 * 0x168: the exit test is on the byte offset
   of an *unsigned* index (`jb`); `int i` keeps `jl` on the pointer. With the claim inside the loop arm and `goto`
   to the `m_voice = found` store (the game places the arm after the return and jumps back), and a `CVehicleAudioSet
   *set = &g_vehicleAudioMgr.m_set` pointer (the found arm's `lea eax,[i*0x168+set]; [eax+0x615]=1; add eax,0x550`
   CSE base), and `CgsID id = ...` before the Init call (the game loads both id words before the vtable): 95 ->
   57 (int) -> 25 (unsigned) -> MATCH. 0x18C6F0 (two such loops) took the same form: 100 -> 58, plus its slot/id
   locals 8 (only the Init argument registers are left).

Not fixed (same addresses, the forms tried are in the annotations): 0xCD560/0xEEFD0 (the inlined FeFree: the game
hoists layer*16 and keeps +4 in the in-loop `lea`; an open-coded Free through a CFeHeapLayer pointer gives the
game's `mov edi,eax` but 13 still), 0x72600 (the SetupFull 0xC7F10 stand-in's ESI/EDI convention, known).

## esc208: fieldcheck IMM/FLOAT rows: constants are the high-yield class; rounded literals tree-wide

Report build/reports/esc208.txt (docs/research/batches/esc208.md). 31 functions with IMM/FLOAT rows read (lowest
score first plus the FLOAT rows); 11 had a real wrong value in the source (hit rate about 1 in 3, against esc204's
1/15 for FIELD rows): 0xA9590 four-char code byte-swapped (`'fles'` for `'self'`); 0x1EBD0 SResultEntry 0x34 bytes
for 0x30 (stride `add edi,0xc0` vs `0xd0`, `rep movsd` 12 vs 13 dwords); 0x57FA0 a 32.0f argument written 128.0f
(`push 0x42000000`, two sites); 0x7F1E0 Func_D4700(0x105, 0xF) written with 3 (`mov edx,0xf`); 0x1AE340 CLocalSlot
declared 0x219 bytes where the slots are 0x4AD0 apart (`imul eax,eax,0x4ad0`; include/gamemodes/modec.h);
0x1A10E0 memset of 254 road nodes where the game clears 255 (`mov ecx,0x45ba` = 255*0x118/4); FLOAT rows: 0xF59B0
(13/12, 169/240, -43/60 rounded), 0x1797F0 (1/65), 0x184590 (2 sites), 0xD77A0 and 0xB6F90 (folded constants:
the game's -0.29999995 = 0xBE999998 is `1.0f - 1.3f`, -0.99999994 = 0xBF7FFFFF is `0.3f - 1.3f`; write the
subtraction, not -0.3f/-1.0f). Artefacts: a constant held in a register (0x778D0, 0x3D690: EBX=0 in the game, 1 in
ours), merged bit tests (`test cl,5` for `&1 || &4`, 0xA9A90), a loop VC unrolls (0x157680 `add eax,0x28` = 5x8),
anchors the ea filter cannot see because the base was shifted before the paired row (0x160080, 0x1B6E10 `mov
ebp,0xa0`), sign folding (`x * -0.05f + c` compiled as a subtract, 0x1A7910) and mis-pairs (0x179C90, 0x1A9C50).
Most fixes move the harness score by 0-5 (it masks pool addresses); they matter for the final link's .rdata pool.

**Rounded float literals, tree-wide** (build/agent_esc208/roundlit.py): a literal whose exact f32 occurs nowhere
in .rdata/.data while a float-pool value (0x3B1684-0x3B2354) lies within its printed precision is a rounded
literal. 43 hits in 21 files; fixed 37 of them (ai_016 1/150, audioengine pi/4, CB3CarouselComponent 231.902344,
game_010 2.77777791, gameobj 1/60, strikeout 17pi/19pi/32pi/23.3333359, corona 0.000810810830, physics_002 1/4800,
C_vt_003AB368 20/3, 1/255, 8/7, render_016 1/65535 (0x37800080, not 2^-16), traffic_003 200pi, environment 1/480,
world_001 pi, pi/10, 2pi/5, 2pi, FLT_MAX). Print 9 significant digits for any constant that is not short in
decimal (`xbedata.py ADDR 1 --as float` and paste the value). Left: 29.97f/1.425f/2.225f/0.496f/124.0f/0.0013f (no
close pool value: probably right or an immediate), net/C_vt_003AC6E8.cpp:2317 (3.14159f, merge item for esc207).

**The degree-to-radian factor is the .rdata object 0x3A1248** (`g_k3A1248`, rdataconst.h). The float pool holds
only -pi/180 (0x3B1E7C); every positive deg->rad multiply in the game reads 0x3A1248 (build/agent_esc208/degscan.py:
26 source sites in 10 TUs, all of them, e.g. 0xB9317, 0xEA507, 0xC6AF8, 0x15F311, 0x3C4B1). A literal
`* 360.0f * 0.017453292f` lets VC fold 360*k into 6.2831879 (fieldcheck FLOAT 360 vs 6.28); the object keeps the
two multiplies. Use `g_k3A1248` with a non-/GL definition (`harness/<tu>.rdata.nogl.cpp`, esc203). Applied to
C_vt_003AB478, CB3GlobeComponent, widgets_007 (FLOAT rows gone; 0xB9180 210 -> 210, 0xEA220 143 -> 145, 0xC6720 large
either way); the other seven TUs (cameratuning:1320, CB3SatNavComponent, CB3PostEventComponent, corona:1206/1209, vehiclephysics,
render_014, playercarrumble) are left for a batch agent. cameratuning:985 (`0.5f * 0.017453292f`) is folded in the
game too: leave it.

**Tool: `python tools/floatlits.py [--degrad]`** (promoted from the esc208 scratch roundlit.py/degscan.py). It scans
`src/` and `include/` (code only, comments stripped; `// floatlits-ok` skips a line) for float literals whose exact
f32 bits (either sign) occur nowhere in .rdata/.data while a float-pool value lies within `--ulps` (default 4) or
within the literal's printed precision (4+ digits). `ROUNDED` rows name the pool value, its address and, when it
recognises one, the rational or k*pi/q that produces it exactly, plus the 9-digit literal to paste. `FOLDED` rows
(1-2 ULPs off a literal of 3 digits or fewer) search for a short-decimal difference/sum whose f32 arithmetic gives
the pool value (`1.0f - 1.3f`). Output: build/reports/floatlits.tsv. A positive pi hit shows up as "-pi" (the pool
only holds -pi at 0x3B1874; positive pi is the object 0x39BF24, g_k39BF24). `--degrad` also lists every positive
deg->rad site with its enclosing `// FUNCTION:` and the `[0x3a1248]` operand the original function really reads
(or "no operand": folded in the game, leave the literal), and which TUs already use `g_k3A1248`.
State after esc208 (2026-10-18): 6 ROUNDED rows (widgets_002:988 `0.496f` is 1 ulp off 0x3B22A0 = 0.496000022;
net/C_vt_003AC6E8.cpp:2325 3.14159f x3 vs 0x3B1874 -pi; include/core/hconst/h2.h:6-7 `98.4985f`, `123.7237f` vs
0x3B2108/0x3B210C) and no FOLDED rows. `--degrad`: 18 literal sites in 7 TUs still unconverted (cameratuning:1320,
CB3SatNavComponent x4, CB3PostEventComponent x6, corona x2, vehiclephysics:257, render_014:63, playercarrumble x2); cameratuning:985
is the folded one; already on g_k3A1248: C_vt_003AB478, CB3GlobeComponent, widgets_007, race_001.

## esc203: race/race_001 (flow camera): stand-ins first, then .rdata const objects

Report build/reports/esc203.txt (docs/research/batches/esc203.md); variant files build/agent_esc203/*.txt. TU
22/41 -> 23/41 (progress.py --no-map --force race_001 before/after; no other status change): 0x164FB0. Scores
(harness --score all): 0x164200 213 -> 14, 0x166DA0 110 -> 37, 0x166790 375 -> 327, 0x1664E0 84 -> 74, 0x164830
44 -> 40, 0x164FB0 95 -> MATCH.

1. **Two stand-ins with the wrong convention (standinaudit --conv DIFF).** RacerAhead 0x1942F0 (game b=EDI,
   a=ESI) built as `regs[-] stack[-]`: the old body called a noinline IntTouch before reading its params, so they
   arrived nowhere useful. The game's leaf body (split compare, splitFrac compare, slot byte at +0xC8 -> +0x19BC,
   two globals; harness/race/race_001.standins.cpp) gives the callers the game's EDI/ESI set-up: 0x164200 213 ->
   104, 0x164FB0 95 -> 53. BuildFrustumPlanes 0x1AF280 (game cam=ECX, window=EDX, out/off/near/far on the stack)
   took out in EAX: `CONV_STACK(out)` and reading window first: 0x166DA0 110 -> 45, 0x166790 375 -> 327, 0x1664E0
   84 -> 76. It still builds window=EAX, cam=ECX; leaving out unpinned gives out=ESI (107, worse). The game's EAX
   is unused at entry, as if `out` held the first R3 slot and was then demoted to the stack.
2. **A stand-in's XMM clobber set.** The game's LapDistance 0x194380 calls RaceLength and uses XMM0-3, so
   FlowEntryScore keeps its score in XMM4 and the first GetLapProgress result in XMM5. The driver's LapDistance
   stand-in touched only XMM0; `XmmBusy4()` there: 68 -> 55.
3. **.rdata const objects, opaque.** The game reads 2.2369363 (m/s to mph) from 0x38994C, an object in a table of
   unit factors (0.447, 3.28, 0.000621, 0.01745 follow), loaded once into XMM0 at entry and used twice. Literals
   and a /GL-defined `extern const` (folded like a literal, esc150) are used as two memory operands. The
   definitions in harness/race/race_001.rdata.nogl.cpp (compiled without /GL) plus g_k38994C/3A2928/3A2808/3A340C
   in the source: 55 -> 19. build/agent_esc203/rdrefs.py lists, for every function of a src file, the `[0x3xxxxx]`
   .rdata operands outside the float pool 0x3B1684-0x3B2354: 15 of this TU's functions read such objects. Used
   TU-wide they are neutral (0x163E70, 0x164AD0, 0x164DB0, 0x1655A0, 0x166790, 0x166C90, 0x1662A0, and the MATCH
   0x1666A0, whose datacheck LIT finding is now gone), help 0x164830 (44 -> 40), and cost 0x166DA0 (37 -> 42):
   there the game folds its single use into `mulss xmm0,[0x3A55F8]`, while our opaque load is scheduled on its
   own (`movss xmm1,[g]; mulss xmm1,xmm0`). `score += g_k3A2928` in 0x164200 shows the same thing (ours `movss
   xmm0,[g]; addss xmm0,xmm4`, the game's `addss xmm4,[g]`). So the nogl model is right for loads used more than
   once and wrong for a single use folded into arithmetic. The literal is kept where the object costs (an
   annotation says so).
4. **Source forms.** 0x164200: no `car` local, since the game reloads `e->m_car` for every test (esc200 item 1;
   104 -> 68); `pa` before `pb` (19 -> 17); one exit: `if (car == cur) score += 100; else switch {..}; return
   score;`, with the replay arm `score = 100` (the game computes every result in XMM4 and copies it to XMM0 on a
   tail-duplicated epilogue: 17 -> 14). 0x164FB0: the game loads the car (`mov ebx,[ebp+0x28]`) above the
   `m_keep` test's `jne`, so the source reads `car = e->m_car` before `if (e->m_keep) continue;` (53 -> 8); the
   `+0x54 = -1` store after `m_keep = true` (8 -> MATCH). 0x166DA0/FlowSnapWeight: the game stores offset.x in
   each arm and multiplies y by 0.75 at the join (`offset.x = Tan(rad); y = offset.x / k;`): 45 -> 37.

Not moved: 0x165750/0x165840 (8, the m_28 load the game schedules first after the Func_166C90 call; four forms in
the annotation), 0x164830 (for loops unroll 4x: 572; the reload of the kind for the ==4 test not reproduced),
0x1643B0 (30, IV anchor e[0] vs e[1]), 0x163E70 (15).

## esc207: net/C_vt_003AC6E8 (net player): constant-register votes by value, a COMDAT clobber, ushort params

Report build/reports/esc207.txt (docs/research/batches/esc207.md); variant files build/agent_esc207/*.txt. TU
37/58 -> 38/58 (progress.py --no-map --force C_vt_003AC6E8 before/after, harness --score all per function: no other
score changed): 0x100BB0 MATCH. Scores: 0x100440 207 -> 6, 0x102810 109 -> 26, 0x102730 76 -> 54, 0x100BB0 37 -> 0,
0x100F00 76 -> 71.

1. **A cast constant joins the register of its converted value.** Func_100440 (player reset) stores -1 to ints,
   to a char, and to the ushort at +0x6EA, and 0xFFFF to two other ushorts. The game keeps -1 in EBX (char -1 from
   BL, `mov word [+0x6ea],bx`), 0 in EBP, 0xFFFF in EDI; ours had 0 in EBX and -1 in EBP, which turns every zero
   byte into a BL store and every char -1 into an immediate (207). `NET_FIELD(unsigned short, 0x6EA) =
   (unsigned short)-1` is the constant 0xFFFF and went to EDI with the other 0xFFFF stores; `NET_FIELD(short,
   0x6EA) = -1` is -1 and gives -1 the use that wins it EBX: 207 -> 74. VC picks the callee-saved homes of CSE'd
   constants by use count, so the declared type of one store can flip which constant gets the byte register.
2. **A one-caller out-of-line member that its caller treats as clobbering everything = `inline` (COMDAT).** The
   same function's loop of 24 SMatPair::Init 0xFFD50 calls keeps the count in a stack slot (`mov [esp+0xc],0x18 ..
   mov eax,[esp+0xc]; dec eax; mov [esp+0xc],eax`) and reloads `this` from EBX each time, although Init (this=EAX)
   writes only XMM0 and memory; ours kept both in EAX/ECX across the call. `inline void SMatPair::Init()` on the
   src definition (still emitted, not inlined, MATCH kept, symbol unchanged) gives the game's loop: 74 -> 25. R6b
   and R8 already say a COMDAT callee clobbers all scratch registers; the sign here is a spilled loop counter with
   free scratch registers in the original.
3. **Statement order then fixes the rest**: the game's head order (hello byte, 0x5D8, 0x5DC) 25 -> 13, and the
   first SSeqBlock's store order a,c,e,f,b,g,d (the other six blocks keep e,f,d,a,b,g,c, because the first block's a
   and c take AL from the memset's zero EAX) 13 -> 6.
4. **A callee's 16-bit param shows as a 16-bit load at the call site.** 0x100BB0 passes `*(unsigned short
   *)(b+0x95E)` to SSampleRing::Add 0x100B00 as `mov dx,[esi+0x95e]` (no movzx): the parameter is `unsigned
   short`. Changing it made Add itself zero-extend before `now - last` (`movzx edx,dx`, 19); a `unsigned short diff`
   local restores Add's MATCH. 37 -> 34.
5. **A 16-bit register copy (`mov cx,ax`) before a compare chain = an inlined function's ushort parameter.**
   0x100BB0's two wrapped-stamp checks were open-coded; the game copies the old stamp to CX and loads the new one into
   AX. One `static inline bool StampNewer(unsigned short s, unsigned short o)` written as three early-return ifs
   (`if (s < 0x5555 && o > 0xaaaa) return true; if (o < 0x5555 && s > 0xaaaa) return false; if (s <= o) return
   false; return true;`) used for both checks, with the -1 test and the call in one `if (old == -1 ||
   StampNewer(..)) {..}`: MATCH. A single-expression helper folds the first test away (43), `return s > o` gives
   `seta` (37), keeping the old `goto done` structure with the helper 34.
6. **Stand-in register pinning via a fastcall sink** (standinaudit --conv DIFF): RegisterNetworkSlam 0x197680 and
   RegisterNetworkTradingPaint 0x1976D0 take flag=AL, racer=EDX, two stack args, ret 8; the stand-ins built racer=ECX.
   `g_fsinkS(0, racer)` through an address-taken `void (__fastcall *volatile)(int, const void *)` (recipe 3) gives
   EDX: 0x102810 109 -> 26.
7. AllPeersReady 0x102730: the two "find (id, 3) in the 8-entry table" loops as one inline PeerAcked helper give
   the game's block layout (no re-test of the index after the first loop, tail-duplicated `xor al,al` returns):
   76 -> 54. The registers are still different (game count=EAX across both loops, id=ESI).

Not solved: 0x101790 (7, scratch tie-break, four forms), 0xFFF00 (8), 0xFFDD0 (9, `add esp,0x14` placement),
0x101C90 (18, the `movzx eax,ax` before Func_100BB0: the game passes NetClockSinceBase's raw AX to an `int id`
whose callee matches as int; `unsigned short id` flips 100BB0's this/id to EAX/ECX, 46), 0x100F00 (71, the game's
p - m_e is a byte-offset IV divided by imul 0x38E38E39).

## esc205: render2d_006 (2D library): CSE copies are re-read expressions, two-temporary divides, a d3d stand-in local

Whole-TU session on src/cg1/render2d/render2d_006.cpp: 17 -> 21 of 35 (+0x1C63A0 Step2DPool, +0x1C67D0
CSpriteView::Render, +0x1C61A0 DrawFeTwoToneRectB, +0x1C72F0 HudBeginBatch); no match lost (progress.py per function).

1. **A register-to-register copy of a pointer (`mov eax,ecx`) that the source has no variable for is a re-read
   expression the compiler CSE'd.** Step2DPool 0x1C63A0 loads `rec->m_0C` into ECX, compares it with acc (EAX), then
   copies it to EAX for the end sum (0x1C63B9) and later reloads `[esi+0xC]` + `add eax,0x20` for the hi corner.
   With one `clip` local our clip took EAX and pushed the acc parameter to ECX, which also cost the caller Render
   0x1C67D0 (its only diff). Writing `rec->m_0C` at every use (`if (rec->m_0C != acc) { if (rec->m_0C) { end =
   ((SClipNode *)rec->m_0C)->pos + ...`) gives the copy, acc=EAX and both MATCHes (70 -> 1 -> MATCH; the last point
   was `rec->m_0C != acc` for `cmp ecx,eax`). A `clip` local copied from it, an `acc = clip` reuse, a `cur` int
   local or an end helper taking the pointer all stayed at 14. Same family as R3b (named copy locals) and esc200
   item 1 (member reloads), seen from the other side: the copy instruction itself is the evidence.
2. **A component-wise CVec2 helper whose game code stores both results to float slots before building the
   CVec2 is `float x = ..; float y = ..; return CVec2(x, y);`, assigned to a pre-declared local.** Step2DPool's
   ClipMin/ClipMax over MinF/MaxF (asm): `return CVec2(MinF(..), MinF(..))` evaluates y first (constructor arguments
   go right to left, 73), member stores `r.x = ..; r.y = ..` interleave (49), the scalar-locals form with
   `CVec2 lo = ClipMin(..)` initialisation keeps no temporary (62), and `CVec2 lo, hi; lo = ClipMin(..);` gives the
   game's `x; y; temp; copy` (14).
3. **`x / x` with the divisor in a copied register (`movaps xmm2,xmm0; divss xmm0,xmm2`) is two separately built
   temporaries**: `out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width,
   (float)vp->height);` (the second pair of cvtsi2ss is CSE'd into the copy). One `dim / dim` local, scalar `w / w`,
   `CVec2(w / w, h / h)`, a copied `ref` local: all the copy the other way round or none. CFeCamera::Setup 0x1C57C0
   21 -> 4, SetupScaled 0x1C58A0 26 -> 21.
4. **Commutative operand load order follows the parameter declaration order (esc156's 0x1C7710 finding,
   confirmed).** Setup 0x1C57C0 loads pivot before size in `*size * *pivot` whatever the source order; with the
   declaration `(out, anchor, colour, pivot, size)` (tested through a renamed copy, this harness) it MATCHes and
   pivot keeps EDI. The game's call sites set ECX (size) before EDI (pivot), R9 order for (pivot, size).
   SetupScaled 0x1C58A0 with `(out, anchor, colour, pivot, size, scale)`: 21 -> 16 and scale=EDI/pivot=EBX as in
   the game. Not applied: both need include/frontend/fecommon.h, the callers in C_vt_003ABEFC, C_vt_003AC06C,
   CB3BackgroundComponent and CB3SatNavComponent, and the stand-ins in harness/frontend/screens/C_vt_003ABEFC.drv.cpp,
   harness/frontend/widgets/C_vt_003AB4F0.drv.cpp and CB3SatNavComponent.daed0.cpp changed together (merge item).
   Locals do not follow the rule: Draw2DPool 0x1C6500's node/parent operand order did not move under any source
   order (20-27).
5. **A forceinline d3d8 stand-in reads the device global into a local first**, as the library's API bodies do
   (`D3DDeviceState *dev = DEV; *pViewport = dev->viewport`): HudBeginBatch 0x1C72F0 11 -> MATCH (the device
   pointer went to ECX with the global read inline; a field-wise copy gave 50, memcpy 11).
   harness/cg1/render2d/render2d_006.d3d.cpp.
6. **A semantic bug in a corner order.** DrawFeTwoToneRectB 0x1C61A0 had q[1]/q[2] swapped against DrawFeTwoToneRect
   0x1C6020; with sv34_03's colour copies (`cols[2] = cols[0]; cols[3] = cols[1];`) and 0x1C6020's corners it
   MATCHes (98 -> 19 -> MATCH).
7. **An annotation `// FUNCTION: 0x<va> NONMATCHING` without parentheses** makes the tools read NONMATCHING as the
   map-symbol hint: 0x1C6660 InitSpriteView was "symbol not found" for its whole life (now scored: 94).

Draw2DTriangles 0x1C81C0: the inner loop written as `for (C2DVertex *v = .., *end = v + n; v < end; v++, pts++,
uvs++)` gives every register the game's (21 -> 12) but adds the entry test; every do-while form keeps the rotated
homes. Not moved: 0x1C7710/0x1C7C90 (6, the join copy's last load scheduled one slot early), 0x1C8510 (108, y0/y1
and a literal 0 in memory: `cmovl ebx,[esp+0x18]`), 0x1C6660 (94, totalSize - poolBytes spilled into the dead
`view` argument slot and never read).

## esc206: SetHelp 0xCA090 returns bool (esc204's merge item)

The game ends SetHelp with `mov al,1` (like its sibling Func_CA200), so it is `bool SetHelp(..., bool b)` with
`return true;` (include/frontend/C_vt_003AB4C0.h, src/frontend/widgets/C_vt_003AB4C0.cpp). Every harness
stand-in (shared SS_CA090 in screen_standins.h, 13 per-driver copies) became `bool ... { ...; return true; }`
with the register/clobber body unchanged. Result: SetHelp itself 24 -> 20 (still NONMATCHING), no MATCH lost in
any TU (the callers ignore the result). Rule: a function whose original sets AL at the end and whose siblings
return bool is declared bool, with the stand-ins returning true. Report build/reports/esc206.txt.

## esc209: CFeCamera::Setup / SetupScaled re-declared tree-wide (esc205 merge items); sink stand-ins had the wrong convention

esc205 found in render2d_006's harness that the commutative pos multiply's load order follows the parameter
declaration order. Applied tree-wide (fecommon.h, the definitions, every caller with arguments swapped to keep the
same values, every stand-in): Setup 0x1C57C0 `(out, anchor, colour, pivot, size)` 4 -> MATCH, SetupScaled 0x1C58A0
`(out, anchor, colour, pivot, size, scale)` 21 -> 16. progress.py over every TU fecommon.h reaches: no MATCH lost.

Second finding: tools/argorder.py reported every caller site as CONV, and standinaudit --conv showed why: the
sink stand-ins of both in the caller harnesses (C_vt_003AB4F0.drv, C_vt_003ABEFC.drv, CB3SatNavComponent.daed0) built
as regs[eax ecx] + 3 or 5 stack args, not this=ESI/size=ECX/pivot=EDI(/scale=EDI, pivot=EBX); C_vt_003AC06C had
no stand-in at all (unresolved under /FORCE:UNRESOLVED, so all-stack). A sink body that only sums the pointers
gives LTCG no reason to keep `this` in ESI. Fix (R6h "leaf original: copy the matched body"): the real body in the
stand-in, plus a `DrawFeCameraSprite` sink where the driver lacks it. Callers: CB3BackgroundComponent::Slot0 0xBA6A0
254 -> 140, C_vt_003ABEFC::Slot0 0x787C0 167 -> 151, C_vt_003AC06C::Slot0 0x871D0 311 -> 305,
CB3SatNavComponent::Func_DAED0 0xDAED0 493 -> 454; Open 0xB9620 880 -> 881 and Func_DB4E0 0xDB4E0 1438 -> 1448 (its
call sites now set up ESI/EDI/ECX like the game; the rest is scheduling). Rule: when argorder says CONV for a
callee, fix the stand-in before reading the set-up order. Report build/reports/esc209.txt.

## esc212: floatlits findings applied (deg->rad object, rounded literals)

`g_k3A1248` replaces the positive `0.017453292f` multiply in the seven remaining TUs (cameratuning:1320,
CB3SatNavComponent x5 incl. the `(0.0f - m_10) * k` at :171 for 0xD77A0, CB3PostEventComponent x6, corona:1206/1209,
vehiclephysics:257, render_014:63, playercarrumble:3120/3163), each with a `harness/<tu>.rdata.nogl.cpp`
definition. Zero status changes and zero weighted-score changes in all nine touched TUs (build/scoreall.py --only,
before/after): the harness masks pool addresses, so the gain is the final link's .rdata (no folded 360*pi/180, the
object is read from memory like the game). cameratuning:985 stays a literal (the game folds it). Rounded rows:
widgets_002 `0.496000022f`, h2.h `98.4985046f`/`123.723732f`. net/C_vt_003AC6E8 AngleByte (0x102CA0) reads +pi from
the object 0x39BF24 twice (min operand and the add) and -pi from the pool 0x3B1874 (max operand): `MinF(g_k39BF24,
MaxF(-3.14159274f, ang)) + g_k39BF24`; the old `3.14159f` x3 was a rounded literal. floatlits now reports 0 suspect
literals and `--degrad` only the folded cameratuning:985 (the AB4D0:171 row was converted too). Trap:
harness/vehicle/unregister_standin.inc includes src/physics/vehiclephysics.cpp, so vehicle_001 (and
playercarrumble) link that TU's code: vehicle_001 went 0/0 (LNK2001 g_k3A1248) until it got its own
`vehicle_001.rdata.nogl.cpp`; after adding a g_k* use to a src file, grep harness for includers of it. Report
build/reports/esc212.txt.

## esc211: audio_014 (vehicle/ambient sound): missing pads, real callee bodies, and an EBX param lost to two CVec4 callers

Whole-TU session, 34 -> 35/53 (report build/reports/esc211.txt, docs/research/batches/esc211.md).

- **A struct without its pad.** CVehicleSoundSlot::Set 0x14A0D0 and CVehicleSoundBank::Set 0x149730 declared
  `CSound3D *voiceA[4]; // +0x68` directly followed by `voiceB // +0x98`: the field sat at +0x78 and the later
  `voiceBOn` at +0xA8. The harness masks displacements in `!i` rows, so the scores barely moved (57 -> 58), but
  the loop's walker base (`lea edi,[ebp+0x98]`) cannot come out right with the wrong offset. Check every
  `// +0xNN` comment against the running offset when a local `struct Raw` has no pad between two fields.
- **The index form again (esc201).** 0x14A0D0's `float *gain = out[0]; ... gain += 20` walker took EDI from
  the voiceB walker; `Update3D(out[i], ...)` with no gain pointer MATCHes (the game keeps i*0x50 on the stack and
  `&voiceB[i]` in EDI). 0x149730 the same form: 79 -> 62.
- **Real callee bodies (R6h).** The opaque Update3D 0x159330 stand-in received `voice` in EDI (game EBX);
  including the matched src/camera/camera_009.cpp (and camera_006.cpp for EvaluateCurves 0x158E30) in
  harness/audio/audio_014.engparams.cpp: 0x149730 117 -> 84. The matched real bodies of GetEngineParamsOf 0x1594E0
  and LimitParamChange 0x1595A0 (standinaudit --leaf LEAF-OPAQUE-WRITES) cost 0x14A0D0 7 points and stayed
  stand-ins; CVoiceSlotPool::Alloc 0x1CD880 and FindSound 0x1C9E50 real bodies: neutral.
- **UpdateEngineDsp stand-in (standinaudit --conv DIFF).** `player + settings->m_mix` as the first statement
  sent settings to the stack (R2); `player + (int)settings` put settings in EAX; `player << (int)settings` pins
  ECX: 0x149730 123 -> 117.
- **fieldcheck FIELD row:** AssignAmbientSlot 0x147800 case 7 stores the squeak gap to +0x129 (src had m_128).
- **Open, the big one: FindSound 0x1C9E50 `id` re-homed to the stack** (`push ebx; mov ebx,[esp+8]`, ret 8;
  game id=EBX direct). Not the stand-in (the matched real body does the same). Bisected with knobs: removing the
  three FindSound calls of AmbientSlotUpdate 0x146530 AND the AmbientSlotStartHorn call of UpdateSlot 0x146FA0
  gives EBX back (either alone: no). Both callers are realign16 bodies with CVec4 locals compiled under
  `#pragma inline_depth(0)` (every CVec4 helper an out-of-line COMDAT taking aligned objects by address).
  Routing those two calls through `static __forceinline` wrappers (esc44) gave 0x147800 127 -> 57, 0x149B30
  161 -> 60, 0x148080 88 -> 59, 0x146360 111 -> 76, BUT under inline_depth(0) the wrappers stay out of line
  (extra functions, not game code), and dropping the pragma costs 0x146530 368 -> 504 / 0x146FA0 145 -> 384. Not
  kept. The game's own 0x146530/0x146FA0 are realign16 with vector locals and still leave FindSound EBX, so the
  fix is in those two bodies (which CVec4 temporaries are passed by address to out-of-line helpers), and it is
  worth ~260 score points over four functions. 0x146FA0's note already says Dot is inlined in the game and
  Length/IsNearZero are not: the inline_depth(0) region is broader than the game's out-of-line set.
- Tried for 0x149730 with no change (62-63): typed `groups[i]` kind read, `gain*(b*d)`, `d*b*gain` (emits
  b,d,gain: VC reorders the commutative SSE multiplies of stack args), split `vol *= d`, float locals for b/d.

## esc210: ai/ai_016 (AI road/lane code): re-read the table pointer at every use; a stack-arg order with register params last

Whole-TU session, 53 -> 56 MATCH (harness), no MATCH lost.

1. **Pointer locals for global tables are the dominant near-miss cause in this TU.** The game re-reads
   `m_track->m_04` / `m_track->m_points` / `g_pickupState[4]` at every use; a `dist`/`pp`/`pts`/`T`/`P` local
   (written once, read several times) hoists a common load above a branch or changes which scratch register a
   loaded value takes. Signs in the diff: a then-arm with a dead `lea ecx,[edx+esi*8]` and an else-arm with its
   own load of the same element (ours: one load hoisted above `jbe`); a 16-bit field the game loads into AX
   (`mov ax,[eax]` reusing the address register) where ours uses DX because EAX already holds the table base;
   a stack temp stored in each if/else arm where ours stores once before the branch.
   - DistanceTo 0x175860 14 -> MATCH, LateralOffset 0x174AF0 47 -> MATCH (the span-length helper:
     `len = node > 0 ? d[node] - d[node-1] : d[node]` written with `((const CRoadDist *)m_track->m_04)[...]` in
     each term; a pointer-phi form scored 10, ternary on a pointer 20).
   - UpdateBrakeDistance 0x176150 28 -> MATCH: `f` = the speed field re-read in each arm
     (`if (flag) f = m298 * 1.02f; else f = m298;`), not `f = m298; if (flag) f *= 1.02f;`.
   - Distance 0x175930 15 -> 7, AILaneLerp 0x178AD0 (part of 59 -> 11), Point 0x174740 150 -> 138, AILaneLength
     0x1742F0 189 -> 178, CalculateNearEdgePosition 0x1778C0 351 -> 313. Not everywhere: re-reading the link
     pointer `l` too (`v->m_links->m_links[node]` per use) is worse (31 vs 7), as is re-reading the pair pointer
     `p` in Point (170). Re-read the *global/table base*, keep the element pointer.
2. **A stdcall with register params mixed between stack params: put the register params after the stack ones
   they follow.** AILaneLerp 0x178AD0 (game: node=EDI, out=ESI, stack unk/view/t, ret 0xC) was declared
   `(node, out, unk, v, t)`; ours took `v` into EDI and pushed `node` (two callee-saved register params: the R11
   limit, see 3). `(unk, v, t, node, out)` gave the right registers (34 -> 11) but made the caller set up `node`
   before `t`, so AISplineEval 0x1792F0 walked the wrong array as its induction base (55 -> 106);
   `(unk, v, node, out, t)` keeps both: 11 and 0x1792F0 146 -> 9. So among equal candidates the later-declared
   params win the registers, and the argument evaluation order (R9, right to left) still has to match the
   caller: check both functions together. AISplineEval also needed `CONV_STACK(seg)`: the game reloads it from
   `[ebp+0x10]` for every call, and once AILaneLerp's CONV_STACKs were gone LTCG had moved seg into a register
   (ret 0x1C), which in turn re-homed CalculateSplineVectors 0x178E10's EBX `this` (126 -> 197); the esc58
   wrapper on UpdateTarget's call to it plus CONV_STACK(seg) brought 0x178E10 to 119.
3. **The R11 two-register limit seen through a knob.** CAILaneView::After 0x178B80 (game node=EAX, view=ECX,
   at=EDX) has only two register params in ours; with AILaneLerp's two calls removed (`#ifdef KX5`) it gets three
   (at=EAX, node=ECX, this=EDX). Removing AILaneLerp's own CVec4 code (KX1) changed nothing, and a forceinline
   wrapper on AISplineEval's call to AILaneLerp (KX6) made 0x178AD0/0x1792F0/0x178E10 worse, so the limiting
   aligned body is further up (AISplineEval/CalculateSplineVectors) and not fixable by a wrapper there. Even with
   three registers ours assigns them by first use (the KeyNodeFlags fastcall wants node=ECX, seg=EDX) where the
   game has plain declaration order: open item. LaneState 0x178520 (this=ECX/pl=EDX/node stack in the game,
   ours node=ECX/this stack) is the same pattern one level down.

## esc213: frontend/online C_vt_003ABF34 (lobby screen): block-scoped scratch structs, stores after a clamp

Whole-TU session, 29 -> 30 MATCH (harness, progress.py --force), no function lost.

1. **Disjoint block locals, not a union** (UpdateNormalPageMode 0xA07F0, 49 -> 5 -> MATCH). The game's frame
   is 0x40 with the head's GetGameInfo buffer and case 5's GetGameParams buffer both at `lea [esp+0xc]` (the
   frame bottom, after three pushes) and 4 unused bytes above. A `union { SLobbyGameInfo info;
   SLobbyGameParams params; } scratch` gave the same frame size but the union one slot higher (spare bytes
   below it); making `raw[0x40]` the union's size gave frame 0x48, so ours also had a 4-byte dead slot of its
   own. `{ SLobbyGameInfo info; lobby->GetGameInfo(&info); }` at the top plus a `{ SLobbyGameParams params;
   ... }` block in case 5 matches. Tried in UpdateHints 0xA30D0 (block-scoped info): no change; its spare
   bytes come from somewhere else.
2. **Kick prompt = one inline FeSetPrompt per IsGameOwner arm** (0xA07F0 49 -> 5), the form the
   UpdateSelectPlayerPageMode note already recorded. The open-coded SetPromptTexts blocks (strings local,
   button1/button2) and `FeSetPrompt(0, strings[0x39E], 0xF, false)` score the same here.
3. **A store written after a clamp** (UpdateSelectPlayerPageMode 0xA0BF0 7 -> 2). Game:
   `mov word [edi+0x1282],ax` before `jl`, then `lea edx,[eax-1]` in the clamp arm; ours (store first in the
   source) `dec eax`. Writing `At<ushort>(0x1282) = count` after the if/else keeps count live across the
   clamp, so the arm uses `lea` into a free register, and c2 hoists the identical store above the branch
   again (it also comes out when the store is duplicated into both arms). Left: the else arm's 16-bit sum
   is `add ecx,edx` (sel's register) in the game, ours `add edx,ecx`; 12 operand/declaration forms tried.
4. **One `case 10: case 12:` arm** (UpdateBuddyDetailsPageMode 0xA0EA0 42 -> 22): the game keeps the first
   copy of the shared FeSetPrompt(7) tail in case 10 and case 12 jumps back to it. Swapping the cases in the
   source changed nothing (42), a goto into case 10 is 51, and an `if (m_ids[pos] == 10)` inside one
   two-label arm gives the game's layout plus one extra `cmp ecx,0xa; jne` (22, kept as best).
5. **Stand-ins** (standinaudit --conv DIFF rows): AllPeersReady 0x102730 was unpinned (LTCG: p=EAX,
   caller-pop; game __stdcall ret 4): PIN_FUNC + LEAF_CLOBBER (a leaf in the game). SendPlayerList 0x102610
   (`__fastcall (int unused, CNetPlayer *p)`, game p=EDX, nothing in ECX): pinning keeps the caller's
   `xor ecx,ecx` for the dummy; unpinned with p routed into the pinned OnlFast sink LTCG drops the dummy and
   p arrives in EDX. SetItemDisabled 0xF1F90: the matched body with raw offsets (the sink built index on the
   stack, ret 4). Func_D4700 0xD4700: c through a pinned `__fastcall` sink (EDX; was EAX). UpdateNATData
   0xA05B0 330 -> 302, UpdateHints 0xA30D0 203 -> 191.
6. Open: Slot0 0x9EE60 (6: cmp/load schedule; `g + x` form, timer pointer and int state local tried), Func_9FA60
   0x9FA60 (10: the posted test after the loop; do-while in `if (count > 0)` 62, posted test inside the
   guard 78, `i > 0` 63, `count >= 1` 39), ShowRows 0x9FC20 (18, slots), Func_A01F0 0xA01F0 (43: the id-8
   `sete cl` from the test's flags, unfolded in the game), UpdateNATData (the `!= 3` constant hoisted into
   EDX in ours and the host-check block order).

## esc215: audio/audio_015 (track audio): source-level call duplicates, the esc147 seed pointer, a dead annotation

Whole-TU session, 31 -> 34 MATCH (0x14D2C0, 0x14C880, 0x150D40); 0x14E510 145 -> 122, 0x14E960 15 -> 9,
0x150E80 322 -> 317.

1. **Two calls where the source has one** (and the reverse). The game's CTrackAudio::Update 0x14C880 calls
   Func_150E80(active) twice: once inside `if (!active && m_8E0)` (then returns) and once at the end. A
   source with that second call pushes `0` there (the branch proves `active == 0`, and the front end
   constant-propagates); the game pushes `active` reloaded from its slot (`mov edx,[esp+0xc]; push edx`).
   The game's copy is the compiler's tail duplication of ONE call after the if/else (`if (!active) { if
   (m_8E0) m_8E0 = 0; } else if (m_8DD) active = false; Func_150E80(active);`): 10 -> 0. Tell-tale: a
   duplicated call whose argument is reloaded from memory where the branch already fixes its value.
   The reverse in 0x14D2C0: the game has `push 1; cmp edx,5; jae L; mov edx,[esi+0x880]; push edx; mov
   eax,&A; jmp C; L: mov eax,[esi+0x880]; push eax; mov eax,&B; C: call` (the bank pushed in each arm,
   one shared call) = two calls in an if/else that the compiler cross-jumped, not one call with a `?:` id
   argument (which selects the id first and pushes the bank once): 62 -> 2.
2. **The esc147 `int *seed` step applies to every in-line generator step** that reloads m_randA after
   storing m_randB, not only Jitter: 0x14D2C0's two steps 122 -> 62; in 0x14E510 it was part of the change
   that moved pos from EDX to EAX (with pos read first and the record read as `c->recs[idx].field`, no rec
   pointer local: 145 -> 122, and the caller 0x14E960 15 -> 9). 0x14D580 keeps the member form (MATCH).
3. **CMatrix from a call**: `CMatrix t; t = q.ToMatrix(); m.row[0..2] = t.row[0..2]; m.row[3] = pos;`
   loads all three rows before storing; the game's load/store pairs come from `CMatrix m; m = q.ToMatrix();
   m.row[3] = pos;` (0x14C880 31 -> 10). A `const CMatrix &t = q.ToMatrix()` is worse (46).
4. **64-bit id compare with both halves in registers** (`mov ecx,[eax+8]; cmp ecx,lo; mov eax,[eax+0xc];
   jne; cmp eax,hi`, ours `cmp dword [eax+8],imm`): a local defaulting to 0, `CgsID id = 0; if (event) id =
   event->id; if (id == K) return;` (0x150D40 MATCH). `(id ^ K) == 0` 23, 32-bit halves 21.
5. **Annotation format**: `// FUNCTION: 0x00150d40 NONMATCHING` (no parenthesis) makes progress.py/tryfn
   take `NONMATCHING` as the map-symbol substring, so the function is reported "symbol not found" and never
   scored. Write `// FUNCTION: 0x<va> (NONMATCHING ...)`. Same form found in src/camera/C_vt_003A93BC.cpp
   (0x159750) and src/traffic/traffic_001.cpp (0x121B50, 0x121560).
6. Stand-in: CChannelLevels::SetLevel 0x1CB9E0 (this=ECX, channel=EAX, ret 4) was PIN_METHOD'd, which kept
   the all-stack thiscall (ret 8; R6f). Unpinned with `__declspec(noinline)` on the definition it keeps the
   game's custom convention out of line (0x150E80 322 -> 317).
7. Open: 0x14E780/0x14E960 flag/type in EDX/ECX vs the game's ECX/EDX (9 each); 0x151B70 (8) / 0x151D30
   (20) stop tail `mov eax,[slot]; test; je; mov edi,eax`; 0x14D0F0 (40) m_speed copied via EDX not XMM0;
   0x14B3D0 (35) and 0x14CEC0 (44) store schedules; 0x150E80 (317) EBX=1 vs EBX=0 zero register;
   0x14A710 (196), 0x150670 (227), 0x14DDF0 (455), 0x14B600 (2146), 0x14F690 (139) not attempted.
   In 0x14E510 the source order of `g_breakerRandScale * At<float>(0x7B0)` does not change the emitted fmul
   order (VC7.1 without /Op reassociates).

## esc214: audio_014: FindSound's EBX id is three R11 edges, and inline_depth(2) helpers replace inline_depth(0)

Follow-up to esc211 (report build/reports/esc214.txt, docs/research/batches/esc214.md). TU 35/53 -> 35/53 (no
MATCH lost, no new one); harness --score all before/after (build/agent_esc214/score0.txt, final.txt): 0x146530
368 -> 163, 0x146FA0 145 -> 121, 0x147800 127 -> 57, 0x148080 88 -> 59, 0x146360 111 -> 76, 0x149B30 161 -> 54
(-560 points over six functions, all others unchanged).

- **Three edges, each needed.** FindSound 0x1C9E50 (this=EAX, id=EBX, flag pushed, ret 4 in the game) took id on
  the stack. Knob bisection with the bodies restructured: (KX1) 0x146530's own CVec4s moved into a helper, (KX2)
  0x146FA0's own CVec4s moved into helpers, (KX4) the call UpdateVoice 0x147DF0 -> AmbientSlotUpdate 0x146530
  through an esc44 wrapper. Any two of the three leave FindSound on the stack; all three give EBX. UpdateVoice
  is a MATCH whose `CVec4 a, b` are passed by address to 0x146530: an aligned *grand*-caller of FindSound, so
  R11 is transitive in our build through a plain intermediate exactly as esc19 wrote, and a caller that
  passes vector addresses can still be fixed by a wrapper (the wrapper makes the call, holds no object).
  esc211 had seen only the first two because removing 0x146530's FindSound calls also cut the UpdateVoice path.
- **inline_depth(2) + depth-3 wrappers instead of inline_depth(0).** The game's 0x146530 expands CVec4
  operator*(float) (`movss [t]; lea eax,[t]; movss xmm0,[eax]; shufps`), Vec4Add/Vec4Sub, Abs, ClampF and
  CRandom::Int, but calls Dot 0x13C60 and NormaliseFast 0xFF030. Under inline_depth(0) none of the expansions
  can be written as calls and every helper stays out of line. Under `#pragma inline_depth(2)`: the body calls
  a `static __forceinline AmbSlotMeasure(..)` (depth 1) holding every vector object; inside it the header
  inlines sit at depth 2 and are expanded; `AmbDot(a, b) { return a.Dot(b); }` (forceinline) puts Dot at depth 3,
  so it stays `call 0x13C60`. With inline_depth(1) and the old HAND-ASM spellings 0x146530 was 210; the
  depth-2 form with the real header helpers is 185, and `CVec4 d2; d2.v = d.v;` instead of `CVec4 d2 = d`
  (a memberwise integer copy of the union) 163. `v->pos = Vec4Add(..)` then `Vec4Sub(*pos, v->pos)` gives the
  game's store-then-reload of [esi+0x10] (the `.v = _mm_add_ps` form forwards the register).
- **A missed else arm found by the restructure (0x146FA0).** The game sets the horn level to 0 when the car's
  speed is <= 15 (0x147223 `jbe 0x1472AE`: `xorps xmm1,xmm1; movss [esp+0x18],xmm1`); the source left the dot
  product in `along`. `else along = 0.0f;` plus the header ClampF at depth 1: 188 -> 121.
- **0x149B30:** with FindSound fixed, `m_looped = true` before `m_priority = 4` gives the game's byte-store
  order (60 -> 54). The dead counter still needs MATCH_VOLATILE (plain or CONV_STACK-pinned: 110).
- Not solved: 0x146FA0 hoists the car-velocity copy for its speed test to the entry (one load CSE'd with vel's
  copy, own slot at 0x70; the game re-copies [car+0xB0] into the geometry p's slot), neither `CVec4 p =`,
  `CVec4(..).Length()` nor an inline_depth(2) operator= form changes it; 0x147800 keeps a 0x1C frame (game 0x18)
  with the zero in EBX (game EDI) whatever the id type; 0x148080 keeps FindSound's result in EDX across the
  CgsSoundParams ctor where the game stores and reloads it.

## esc217: world/trafficmodels (whole TU): unrolled inits, walking pointers, materialised table pointers

TU 39/66 before and after (no MATCH gained or lost; 0x1A3A80's stale drift note removed, it already scores
MATCH). Report build/reports/esc217.txt; variant files build/agent_esc217/*.cpp.

- **A fully unrolled constant loop in the game is written out in the source.** ResetAll 0x1A10E0's node loop
  stores the four ring `data`/`capacity` pairs from one base pointer (`lea eax,[esi+0x64]`, stores at
  -0x1C..+0x28) with no inner counter; `for (k = 0; k < 4; k++)` stayed a loop (`mov edi,4`). Four explicit
  ring statements: 153 -> 130.
- **Parallel arrays walked with their own pointer registers = walking pointers.** The game clears the
  12 key pairs and values with `lea eax,[esi+0x34390] / lea ecx,[esi+0x343F0] / mov edx,12` and
  `add eax,8 / add ecx,4 / dec edx`; indexed `keys[i][0] / values[i]` gave `[esi+eax*8+0x34390]`.
  `int *keys, *values; ... keys += 2; values++;`: 0x1A10E0 130 -> 111, TrafficReset 0x1A1E10 167 -> 164
  (there the CLock array is walked too; a `CLock *l` loop 167).
- **`add ecx,<table>` then `mov [ecx+off],dl` (no folded displacement) after `cmp idx,0xFF` = the
  GetTrafficCar inline called inside an explicit 0xFF test.** Clear 0x1A0600: `if (self->ahead != 0xFF)
  GetTrafficCar(self->ahead)->behind = ...` plus a `laneCars = g_laneCars` local at entry (the game's EBP,
  loaded before any branch): 135 -> 105. `CTrafficCar *a = GetTrafficCar(..); if (a)` kept the null test
  (124); the plain index form folds the base into the store (106 with the local). The rest of Clear is one tie:
  ours takes `this` in ECX and the first byte (`m_path`) in AL, the game `this`=EAX and the byte in CL.
  StepLaneSpan 0x1A3470 has the same tie (span ECX vs EAX, its first use two word loads into CX/DX). Not moved
  by removing the driver's direct Clear call (KX1 knob, same score); open.
- **Loads the game issues before a pointer lookup are declared before it.** SettleOnLane 0x19F3B0 loads
  g_laneCars (spilled at once) and `cvttss2si` of pathParam before the GetTrafficPath branch; declaring `lane`
  and `i` first: 90 -> 64. The `(laneBase + lane) + i` add order did not respond to any index form
  (`(lane+laneBase)[i]`, `(laneBase+lane)[i]`, `lane[i+laneBase]`, all 64). The remaining rows are the Clear
  call (game EAX) and the Place push order.
- Tried without gain: TestEdgeBit 0x1A4150 byte-typed shift forms (42-58 vs 33); Streak 0x1A55D0
  CVec4::operator*(-1.0f) and no-`pt` forms (25-45 vs 25).
- standinaudit --conv lists 7 DIFF stand-ins (Func_111750, ForEachB, FxSub187C70, CB3TrafficVehicle::Setup,
  AddCrashedCar, UpdateTrailerPosition, CTrafficJunction::Update), all called only from the 600+-score bodies
  (SpawnOnLink, UpdateSpeed, RenderTraffic, TrafficUpdate); not fixed this session.

## esc216: render2d_005 (2D text/icon layout): walking pointers, temp-then-copy CVec2 locals, early reads

Whole-TU session on src/cg1/render2d/render2d_005.cpp: 25/51 before and after (no new MATCH, none lost; harness
`--score all` per function before/after, and progress.py). Nine scores went down; report build/reports/esc216.txt.

1. **Walking corner/uv pointers.** FeTextRectsB 0x1C4FA0 and FeTextBoxRectsA 0x1C28E0 store a glyph's two corners and
   two UVs through EDX/ESI (or ESI/EBX) that the game steps by 8 between the stores (`mov [edx+8],..; add edx,8;
   mov [edx+4],..`, later `add edx,8` again). `corner[0] = ..; corner[1] = ..; corner += 2;` gives one `add 0x10`
   (fieldcheck IMM `add edx,8 | add edx,0x10`); `*corner++ = tl; *uv++ = g->uv; *corner++ = ext + tl; *uv++ = ..`
   gives the game's steps: 0x1C4FA0 215 -> 182, 0x1C28E0 367 -> 337. Splitting the increments (`corner++` after each
   store, separately) was worse (215).
2. **`font->texSize` through a temporary.** Both copy texSize to a stack CVec2 with two integer moves before the
   product (`mov eax,[edi+8]; mov [ebp-0x10],eax; ... mulss xmm0,[ebp-0x10]`). `CVec2 ts = font->texSize; CVec2 sc
   = base * ts;` reproduces it (0x1C4FA0 -> 152 with `int n = 0` declared first; 0x1C28E0 337 -> 314). FeTextRectsA
   0x1C1CB0 re-reads ctx->font for each component; the same `ts` local there gave 409-418 (no gain).
3. **Early reads before a call.** FeTextBoxRectsA loads spr->pos.x into XMM5 in its first instructions (before the
   FeWrapLine call) and computes x before the `if (*p == 0) return 0`: `float x = spr->pos.x;` at the top and
   `x = (spr->size.x - base.x * lineW) * align + x;` before the return, with `CVec2 base = *scale2 * size` (operator
   temp then copy, as the game) and the corner/uv pointers and n before the call: 314 -> 210. Its callers 0x1C2BC0
   (170 -> 163) and 0x1C3020 (216 -> 206) improved with it.
4. **Declared-then-assigned CVec2 locals.** The xf transform tail shared by DrawFeCellFitB/A 0x1C3750/0x1C3A80 and
   DrawFeCellTextXformA 0x1C3DB0: `CVec2 scaled; scaled = xf->scale * out.pos;` instead of copy-initialisation:
   114 -> 78, 114 -> 78, 147 -> 126. DrawFeCellTextFit 0x1C4030 got worse with it (228 -> 234) and keeps the
   copy-initialised form. DrawFeIconAnchored 0x1C4510: `CVec2 off, at;` declared up front, then `at = ..; off = ..;`:
   40 -> 34 (off before at: 118). In 0x1C3750 the same up-front `off, at` gave 94 alone and cancelled the `scaled`
   gain when combined (94): measure each form per function.
5. **Commutative load order follows the declaration of the locals.** SetupTextBox 0x1C2790's loop sum loads
   `p->scale` then adds `p->size` in the game. The source `(p->size + p->scale) + boxH` or its swap give the same
   (wrong) order; declaring `float scale = height / p->size;` before `float boxH = 0.0f - p->scale;` gives the
   game's (81 -> 79; the prologue stays the game's schedule). Same family as esc205 item 4 (parameter order). Not
   enough elsewhere: SetupAnchoredRect 0x1C32C0 (pivot/size products) did not move with any statement order or
   with the CVec2 helper forms (Vec2/ctor/component stores: 24-62); swapping the two register parameters' names in
   the definition (same mangled name, so only a test) gave pivot=ECX as in the game but size=EDX (22).
6. **Ruled out.** InitPoolView2D 0x1C17F0: the real CPool::Init body (online_010) as the driver stand-in changes
   no score in the TU; computing `layers * 0x60 + 0x10` into a local before the call is forwarded past it (42 in
   every form). FeWrapLine 0x1C1060: chained `*cursor = *next = text` (15), cursor-first (22), result locals at the
   returns (18-40). DrawFeIcon 0x1C4320: one-expression, `at` reuse and Vec2 forms of both products (36-64).

## esc218: vehicle/playercarrumble: stand-in conventions, then UpdatePlayerControls 803 -> 447

Report build/reports/esc218.txt. TU 29/58 before and after (no MATCH gained or lost); TU score sum 18423 -> 17922.

1. **standinaudit --conv DIFF rows fixed** (scores from `harness.py --score all`):
   - Func_106720 0x106720 (car=EAX, n=ECX in the game; the opaque stand-in used n after a call, so ESI): the
     matched leaf body of src/vehicle/C_vt_003B1108.cpp copied into harness/vehicle/playercarrumble.standins.cpp
     (R6h). 0x109EA0 949 -> 889, 0x122D00 927 -> 869. **Side effect:** the draft 0x123FD0 (its caller) then took
     `this` in EAX (the game: on the stack, ret 8), so Refresh 0x11FC10 called it with `mov eax,esi` instead of
     `push esi` and lost its MATCH. `CONV_STACK_THIS()` in 0x123FD0 restores Refresh. A large draft's convention
     drifts with its callees' bodies: pin the game's convention in the draft when its callers are MATCHes.
   - CGearbox::Step 0x121560 (this=ESI, boost=EDI direct): the stand-in used `this` once, so it went to the stack
     (ret 0x10). `this` used three times and boost twice after the calls gives ESI/EDI, **but only with `this`
     first in each group**; boost-first in each group gave `push edi; mov edi,eax` (boost arriving in EAX). Use
     order inside the group, not only the count, decides between direct and copied (0x11BE50 503 -> 495).
   - QueryB 0x19D360 this EAX -> ECX (shift count; 0x11F890 425 -> 417); Func_10ED30 0x10ED30 EAX/ECX -> ECX/EDX
     (forwarded to a pinned `__fastcall` sink).
   - Benign rows: IntersectSegmentTriangle (+8 offsets = the stand-in's own `push ecx`), BreakerAddCar (+4 = a
     push), SetCarMatrix (car passes through EDX to the fastcall sink unread; the tail `jmp` reads as noreturn).
2. **UpdatePlayerControls 0x118410, 803 -> 447**, one cause at a time:
   - retslot rows: `uq.v = UnpackQuat(..).v` (EAX read), `const CMatrix *m = &q.ToMatrix()` then row copies (both
     ToMatrix sites), `const CVec4 *turned = &TransformDirection(rot, vel)` then `m_B0.x = turned->x` (the game's
     `mov ecx,[eax]` dword copies), `vel.v = m_B0.v` (803 -> 758 -> 671, then 541 -> 502).
   - **Clamp threading.** The game's `if (Button17() > 0.1f)` keeps `comiss v,one; jbe; movaps v,one; comiss
     v,k`; ours with `v = Value(17); if (v > 1) v = 1; if (v > 0.1f)` jumps from the clamp straight to the `or`
     (the optimiser knows 1 > 0.1). A ternary clamp and the .rdata const object g_k3A69C4 for 0.1 (folded by LTCG
     in the harness: the driver defines it with an initialiser) changed nothing. Calling the clamp through an
     inline helper's return blocks the threading: Button16 (header inline) and copies of CPad::Button17/18
     (0x21080/0x210E0, LTCG-expanded here but called out of line by 0x117F90, so the TU has `PadButton17/18`
     forceinline copies). 671 -> 650.
   - `maxss` then `minss` through three stack slots = core/maths.h `ClampF(x, lo, hi)`, both clamps (541, 447).
   - Smaller: twoPlayerCrash as one bool expression with `hold = false` declared first (the game stores hold's
     0 before the session test), the replay arm first with the shared clearMark tail last, `char hold` (the
     game's `hold = m_4AC3` is a plain byte copy, no setne), `car->m_racer` re-read after the pad reads (no spill
     of a racer local), AddAward's argument is `(signed char)racer[0x19BC]` (a wrong field: the pseudo-C hid it;
     the old source passed m_27D0), memset of all 0x20 bytes of CCarControls (8 stores), `>= 8`,
     `boost < 5.0f` (was `<= 5 && != 5`), Abs(steer) + Abs(aux) load order, the packed `want = Vec4Add(fwd * st,
     want * ax)` and `t = Vec4Add(m_B0, want * (two ? 0.25f : 0.15f))` (the game's load1 in each ternary arm).
   - Left: frame 0x124 vs ours smaller (the game keeps separate slots for the matrix/quaternion temporaries), the
     st/ax stores before the products (a named product temporary: same), the row[3] save before `*m_matrix *= rot`
     (the game's `add eax,0x20`), scratch regalloc.
3. Not attempted this session: the score-1..54 near-misses (0x119C00 1, 0x1177B0 6, 0x11A8F0 6, 0x11FE90 10,
   0x11FC60 14, 0x117520 17); their NONMATCHING notes already list 8-40 tried forms each.

## esc219: physics/corona (crash effects): stand-in `this` homes, register params after stack ones, an x87 fold

Whole-TU session, 17 -> 19/54 MATCH (progress.py --no-map --force corona before/after, no MATCH lost); summed score
of the changed functions -258 (build/agent_esc219/scores_before.txt / scores_after.txt). Report build/reports/esc219.txt.

1. **Stand-ins that keep `this` in a callee-saved register starve the caller's register params.** FxUpdatePoints
   0x181900 (game car=EAX, pts=EDI direct, fx on the stack) took pts on the stack in every earlier attempt
   (declaration orders, cast locals: no change). Its two callees' stand-ins were the cause (standinaudit --conv
   DIFF rows): SFxCarRows::Func18A170 (game this=ECX, ours ESI) and CTrackAudio::Func_14D580 (game this=ECX/car=ESI,
   ours ESI/EDI). With `this` read only before the stand-in's first call, as a shift count
   (`g_s4 = g_s4 << (int)this;`, R6h recipe 3), and car used twice after calls, both arrive as in the game and
   0x181900 130 -> MATCH; its callers FxCrashUpdate 0x180520 53 -> 13 and UpdateEffects 0x1803C0 35 -> 15. The same
   shift-count form fixed Func_14D2C0 (this was on the stack) and Func_14E960 (cue EDX -> ECX): -3 / -1.
2. **CONV_STACK on a reference parameter pins nothing.** `CONV_STACK(pos)` with `const CVec4 &pos` takes the
   referent's address, so CTrail::AddPoint 0x365D0's stand-in moved pos into EDX and dropped the unused `this`
   (ret 0xC, game ret 0x10; standinaudit DIFF:ret). CONV_STACK_ASM(pos/vel) plus one use of `this`: ret 0x10,
   0x17FFF0 134 -> 118, 0x182CB0 356 -> 345 (0x182920 +3). Grep stand-ins for CONV_STACK of `&` params.
3. **Register params declared after the stack params (esc210 rule) solved a scratch-register tie.** FxSub188600
   0x188600 (arg=ESI, vel2=ECX, tbl=EAX, p/vel1/h/f/flag on the stack): with `(arg, vel2, tbl, p, vel1, ...)` the
   stack pointer vel1 loaded at entry took ECX and vel2 EDX; nine declaration orders scored in one batch
   (`#define FXSUB_PARAMS` knob over the 4 call sites + header): `(arg, p, vel1, vel2, tbl, h, f, flag)` = MATCH,
   (arg, tbl, p, vel1, vel2, ...) and two others also 0 for 0x188600 but cost FxImpact 0x184AD0 +5. esc152 put
   TriProject 0x130700 down to the same unsolved tie: try moving its register param after the stack pointer param.
4. **Argument set-up order (R9) for FxUpdatePoints.** Both callers set up pts (EDI) before car (EAX): declaring
   `(fx, car, pts)` (first-declared register param set up last) gave 0x180520 8 -> 2 and 0x1803C0 15 -> 9, after
   plain `dmg`/`pts` locals replaced the `struct { dmg; pts; }` frame trick (13 -> 8).
5. **x87 `x * c + c` is factored.** FxSpawnImpact 0x182920's `(float)Int() * scale * 0.25f + 0.25f` compiled to
   `fadd 1.0; fmul 0.25` ((x + 1) * c); the game has `fmul 0.25; fadd 0.25`. Two statements
   (`s = x * 0.25f; s = s + 0.25f;`) keep the game's form (211 -> 206); LerpF(0.25f, 0.5f, r) 214. fieldcheck's FLOAT
   row (0.25 vs 1) is the sign.
6. **A .rdata object, not a literal:** UpdateEffects reads 0.1f from 0x3A69C4 (g_k3A69C4, defined in
   harness/physics/corona.rdata.nogl.cpp); the remaining compare shape (both operands in registers) did not move.
7. Not moved: FxImpact 0x184AD0 (3: the game's VelocityAt return slot is vel2's slot; dropping CONV_STACK of vel2 /
   up in FxSpawnImpact, CONV_STACK_ASM in FxGlassSpray183140, the matched VelocityAt body as stand-in: no change),
   FxCrashUpdate (2: frame 0x10 vs 0xC, a spare 4 bytes; a non-aligned driver helper, local orders: no change),
   CStreak::AddSegment's pos (game EDX; ours ECX whatever the stand-in body: shift-count this, fastcall sink first),
   Func_14D0F0 this=ESI (stand-in with two uses after calls: 0x185360 +7, reverted).

## esc220: the last unannotated starts; FeDrawListBar 0xF9850 (a select of two globals becomes cmov)

Of the 17 game starts without a `// FUNCTION:` (build/unattempted.py, Ghidra's build/map/functions.csv minus the
annotations), 15 are not functions (now in config/not_functions.txt): 12 aligned addresses inside a vetted
function, each right after an instruction whose last byte is 0xCC (`mulss/subss/addss xmm1,xmm4`, `mov [ebp-0x34],r`,
`mov cl,ah`) or mid-instruction (0x109D50 inside `imul ecx,ecx,0x1CC`), and 3 unaligned case labels after a `ret 0x10`
inside an OnMessage switch, reached only from its jump table (0x6B9C9/0x6BA19 in 0x6B920's table at 0x6BBFC,
0x6D41E in 0x6D360's at 0x6D488). Six of the containing functions already MATCH over the whole range
(0x48430, 0x6D360, 0xBF5F0, 0xD44D0, 0x109D20, 0x1C0680), which is the proof. 0x11000 is the compiler-generated
`` `vector constructor iterator' `` (no source); it must stay out of not_functions.txt because tools/finallink.py
uses that list to drop starts. ctxpack's "EXTENT: ... lies inside" line flags all of these.

The one real function, FeDrawListBar 0xF9850 (render_008.cpp, a CFeSpriteDef draw callback), went 370 -> 40:
1. **A `?:` choosing between two globals becomes `cmov`.** `Set2DTexture((flags & 4) ? g_A : g_B)` built as
   `mov esi,[A]; test ecx,ecx; cmove esi,[B]`; the game has `mov esi,[A]; jne; mov esi,[B]`. Calling
   `Set2DTexture(g_A)` in one arm of an if/else and `Set2DTexture(g_B)` in the other gives the game's branch: the
   two inlined bodies are merged after the select (69 -> 40). So VC 7.1 does emit `cmovcc` from C (a
   pointer-valued select of two plain loads); esc18's "never emits cmov" holds for int min/max, and a `cmov` is
   not on its own a hand-asm fingerprint.
2. **The same inside a forceinline helper:** `const CVec2 &b = endCap ? endB : midB;` compiled to address
   selection (`mov eax, offset`, then loads through EAX); the game repeats the loads of the globals in each arm.
   An if/else around the stores (one per-column helper called in each arm) matches the shape (185 -> 108).
3. Writing each x into its `pts[i].x` and reading the next from there (`pts[4].x = mid + pts[2].x`) beat
   x1..x4 locals (108 -> 69). The rest is register choice in the x-column block (left XMM2 vs the game's XMM3).

## esc221: TriProject's entry tie (register param after the stack param), an SSE intrinsic compare

Follow-ups to esc219; +2 MATCH (MeshClosest 0x1309F0, SFxCrashCarEx::UpdateEffects 0x1803C0). Report build/reports/esc221.txt.

1. **The esc152 tie is the esc219 one: declare the register param after the stack pointer it ties with.** TriProject
   0x130700 (game n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq on the stack; the stack v0 is loaded into ECX at entry)
   was declared (v1, v2, n, out, p, v0, maxSq) and took v0 -> EAX, n -> ECX. Eleven orders scored in one batch (a
   `TRIP_P(...)` macro over the declaration, definition and the one call, `/DTRIP_ORDER=k` through
   `harness.py --flags ... --score all`; build/agent_esc221/o0..o11.txt): every order with n (or all the register
   params) after v0 gives the game's entry (82 -> 78). The orders differ only in the caller: MeshClosest 0x1309F0 is 3
   for (p, v0, v1, v2, n, out, maxSq), (p, v0, maxSq, v1, v2, n, out) and (v1, v2, p, v0, n, out, maxSq) (kept: the
   smallest change), 5-9 for the others. The relative order of the stack params (p, v0, maxSq) is kept in all.
   Method: knob macros + `--flags "<project flags> /DKNOB=k"` score any number of signature orders without
   touching the variants tool, which only swaps one definition.
2. **Loop-step order picks the scratch register of a spilled pointer.** MeshClosest's last 3 (the spilled `normal`
   reloaded and stepped in EDX, game ECX) went with `tri += 3; normal++;` instead of `normal++; tri += 3;`: MATCH.
3. **A `comiss` with both operands in registers is an SSE intrinsic compare.** UpdateEffects' final
   `racer->m_16c4 < 0.1f` (game `movss xmm0,[m_16c4]; movss xmm1,[k]; comiss xmm1,xmm0; jbe`) stayed at
   `movss xmm0,[k]; comiss xmm0,[m_16c4]` under every C form (float locals, `k > x`, `!(x >= k)`, Less helpers: 9-10).
   `_mm_comigt_ss(_mm_set_ss(k), _mm_set_ss(x))` is the game's code (9 -> MATCH): `_mm_set_ss` loads each value
   into a register (x first, right to left), comigt(a, b) = `comiss a, b`. `_mm_load_ss(&x)` operands kept the
   addresses in registers (`add eax,0x16c4; mov ecx,k; movss xmm1,[ecx]`, 12); `_mm_set_ps1` 9. Candidate elsewhere:
   net_013 0xFDE90 (its note: entry compare `comiss xmm1,xmm0` with both loaded).
4. Not moved: TriProject's remaining 78 (the 0.333 constant is loaded before the vertex sum, whose second add sinks to
   the mulps; b gets XMM2 where the game reuses a's XMM3, so the two `out->v = a/b; return true` tails are not
   merged; goto/nested shared-pt tails 82, `a = b` reuse 78, sum in a CVec4 object 82 (puts the constant after the
   adds but shifts registers)); FxImpact 0x184AD0 (3: the return temp of both VelocityAt calls sits at 0x50, the game's
   at vel2's 0x40; `.v` copies, an `__m128` local, a static inline `*out = c->VelocityAt(q)` helper: 3; per-call
   blocks with a named temp 12); FxCrashUpdate 0x180520 (2: our frame has 4 spare bytes; callsiteaudit --padshape
   only covers the reverse case; `int i` hoisted, dmg assigned after pts, no wheel local: 2-3).

## esc222: carstats, C_vt_003AC150 (online flow step), gameobj: a byte-array clear loop

Whole-TU sessions on three TUs. MATCH counts before/after (progress.py --no-map --force, per function compared):
carstats 11/18 -> 11/18, C_vt_003AC150 8/16 -> 11/16, gameobj 46/53 -> 46/53; no MATCH lost. Report
build/reports/esc222.txt; variant files build/agent_esc222/*.txt.

1. **A constant byte loop is the source of two dword zero stores.** OnMessage 0x6A7C0, Enter1 0x6AC10 and
   Func_6AE80 0x6AE80 clear +0x20..+0x27 with `xor eax,eax; mov [edi+0x20],eax; mov [edi+0x24],eax` and reuse the
   same EAX zero as the next loop's counter. Every earlier form missed: `m_20 = m_24 = 0` / `int i = 0; m_20 = i;`
   (6AE80: the vtable load then lands in EAX, score 2), memset(&m_20, 0, 8) (stores through `lea ecx,[edi+0x20]`,
   which also shifts the loop's alignment padding so the game's `jmp` over it disappears: 12 / 27), u64 and
   struct-copy zeros (17-34). The field is the per-player "sent" byte array the TU already indexed through a
   `SENT(n)` macro (`this + 0x20 + n`): declared `unsigned char m_sent[8]` and cleared by
   `for (int k = 0; k < 8; k++) m_sent[k] = 0;`, all three MATCH. VC 7.1 turns the 8-step byte loop into two dword
   stores of a zero it shares with the following code; the memset intrinsic computes the base address first.
   Sign: a pair of dword zero stores whose zero is reused by a loop counter, plus an indexed byte use of the same
   range elsewhere.
2. **The same clear in Enter0 0x6AAC0 does not carry over.** There the game zeroes the pair with ECX and keeps a
   second zero in EBX for the m_4D byte stores, m_mode stores, pushes and compares that follow; with the byte loop
   ours gives the ECX pair but no EBX zero at all (every later 0 an immediate, the `push ecx` pad gone: 17 -> 92).
   The two int stores stay (17). Open: some later zero use the game has that we lack.
3. **A one-float struct by value is a pin-free stack float param, but did not fix the operand order.**
   UpdateFlash 0xC12A0 (game `movss xmm2,[eax+0xF4]; addss xmm2,[ebp+8]`, ours loads dt first): `struct
   FeFrameTime { float t; }` by value keeps dt in its stack slot without CONV_STACK, yet the order is the same (6),
   so the earlier "the pin causes it" suspicion is wrong. Reverted.
4. **A ctor's `this` cannot be moved off EAX by its stand-in body.** CLoadQueue::CLoadQueue 0x11030 (game this=EDX,
   standinaudit DIFF): a pinned `__fastcall` sink called first with `this` as its 2nd argument still built
   `mov edx,eax` at entry. The ctor's implicit `return this` is the suspect (core/loadqueue.cpp's own note says the
   same); Init 0x15A60's `lea edx` row stays.
5. Not moved: CB3Game::Init 0x15A60's id store order (idHi/idLo members 18, member hi + aliased lo 17, the
   aliased u64 13 kept); Func_C07E0 0xC07E0 (row0 product local, camera pointer first: 20); the CFeLobby::SlotIndex
   stand-in (game this=ECX, slot=EAX, leaf) corrected with a shift-count `this`, no score change in the TU.

## esc223: environment, strikeout, score (no new MATCH; 0x197040 31 -> 27, a real stack-role bug in 0x197680)

Three whole-TU sessions (world/environment 10/17, hud/strikeout 13/23, score/score 54/73, all unchanged).

1. **A re-test after a failed inner condition = one `&&` condition per arm, not nested ifs.** CalculateScoreForTakedowns
   0x197040: when the game's `me->kind == 2` test fails it jumps to `cmp ecx,2` (the victim's kind compared again), so
   the source is `if (victim->kind == 0 && me->kind == 2) A; else if (victim->kind == 2 && me->kind == 0) B;`; the
   nested `if (v == 0) { if (me == 2) A; } else if (v == 2) {...}` form skips the re-test and keeps the kind in EAX
   (game ECX). Together with dropping a `float stamp = *fp` copy (with it the window add flips to
   `movss [g]; addss [eax]`), 31 -> 27. Left: the entry schedule (numRacers into EAX before the pushes; the racer
   table offset formed against p, `sub ecx,ebp`, ours against the times pointer). A member-array overlay or a raw
   index of the times array is 67 (everything indexed off EBX, as esc114 found).
2. **Read the pushes before trusting the declared stack roles.** RegisterNetworkSlam 0x197680 dereferences its FIRST
   stack argument at +0xC8 (`mov edx,[esp+8]` after one push) and pushes the second; our body dereferenced the
   declared 4th parameter (the second stack slot) and passed the 3rd through. The net callers (0x102A86..) push the
   progress pointer last, as `(int)&progress, 0` in C_vt_003AC6E8.cpp says. Fixed in score.cpp with the old types
   kept for that caller (`int other, CRaceProgress *value`); the stack slots now equal the game, score 18 (register
   roles only). Reordering SlamImpl to (other, arg, mine, flag) gives the game's push order and flag=EAX but puts
   racer in ECX, not EDX (22); the real types, locals, a float value, and a member function with an unused `this` all
   keep ECX. The game loads the value slot into ECX at entry (as TradingPaint 0x1976D0 does), which our build never
   schedules that early.
3. **Sensitive to the stand-in: the SpawnFlare callers.** SpawnSunFlare 0x189150, SpawnFlareA 0x188EE0, SpawnFlareB
   0x188F80 and DrawEffectsAndFlare 0x189040 all differ only in where the entry address (`shl; add this; ... add 0xB0`)
   and the pos.w store are scheduled. The scheduling follows how the SpawnFlare (0x32DC0) stand-in reads its
   blocks. When it also read pos's four dwords, the scores went 33/50/8/42 (from 33/33/31/26). Reading both blocks
   as `__m128`, like the real SetupFlareA, gave 63/61/23/71. Both are reverted. Per render_006.cpp, the real
   function's EAX block (our `pos`) is the colour times 128 and its EDI block (our `colour`) is the direction, so
   the two names in environment.cpp are swapped. A faithful stand-in (or the real SetupFlareA once it matches) is
   the next step for all four.
4. **SinCosVec2's stand-in needs its XMM clobber helper.** StrikeIconSpinIn 0x56300 (6, the 0.5/t reload order
   after the call): without `XmmBusy8()` it scores 69, with `g_fp()` 45, and with an inline-asm subset clobber 108.
   The game's caller reloads XMM5-7 after a callee that only writes XMM0, so the real 0x486E0 must look clobber-all
   to LTCG for some other reason. Not resolved.
5. Not moved: ScoreTakedownEvent 0x197A20 (6; the [0x590]/[0xC] load order: an SCount struct pointer, `++c[2]` in
   the compare and a time store after the counters were 6/6/20, a streak local 28); StrikeIconHold 0x56570 (23,
   stack-slot permutation: a CVec2 scale vector 59, size declared before c 23); CB3HUDPrimaryMessage::Init 0x54630 (49:
   an icon-set helper as a local class static 86, tail stores through an icon pointer 67).

## esc225: vehicle C_vt_003B1108 and traffic C_vt_003B1188 (Mat3Mul is a COMDAT; 0x1084E0's register params)

vehicle 19 -> 20/31 (+0x108EF0), TU score 3238 -> 3052; traffic 17/28 unchanged (3952 -> 3972, all in the
0x126520 draft). Harness: `harness.py ... --score all` before/after each change, compared per function.

1. **Mat3Mul 0x109040 is an out-of-line inline (COMDAT).** Its body uses XMM0-6 only, but the game's callers keep
   nothing in XMM across it: Func_109270 0x109270 materialises 0.0/1.0 at entry and reloads them after the calls
   (`xorps xmm0,xmm0`, `movss xmm2,[1.0]`), where ours kept them in XMM7/XMM1 across the plain function. Marking
   the src definition `inline __declspec(noinline)` (esc172/esc174/esc207) keeps 0x109040 MATCH and gives
   0x109270 73 -> 19 (-> 14 with m_20c/m_208 written before the m_150 vector store) and 0x10A490 365 -> 339. In
   the traffic harness a COMDAT stand-in with the real body cost 0x121D70 MATCH (48) and 0x121EB0 16 -> 42, so the
   old plain stand-in with `__asm xorps xmm7,xmm7` stays there (the stand-in shape is per harness; R6f esc41).
2. **0x1084E0's three register params (0x108EF0 28 -> MATCH).** The box test is called from 0x108EF0's aligned
   body (the CMatrix product copied into `prod` as four `__m128` rows), so by R11 it got only two register params
   (`a` on the stack). Calling it through a `static __forceinline` wrapper with no aligned object (esc44) needs
   inlining depth: the region was `#pragma inline_depth(0)` (to keep the transforms and the matrix product out of
   line), where a forceinline wrapper is not expanded; `inline_depth(1)` expands the wrapper and still leaves
   TransformPoint/TransformDirection/operator* out of line. Then the last two stack-slot rows were R9: the game sets
   up ECX=c (`[ebp+0x10]`) before EDX=b (`[ebp+8]`), so the declaration is `(a, b, c, s1, pt, dir)`, not
   `(a, c, b, ...)` (include/vehicle/vehiclesim.h; surfaces.cpp's one call and stand-in swapped with it, surfaces
   scores unchanged).
3. **standinaudit --conv rows fixed.** CVehicle::SetVelocity 0xFFC80: the clobber stand-in built plain with a stack
   slot; the game's is an aligned leaf calling the NormaliseLength COMDAT: the matched body from
   src/net/C_vt_003AC6E8.cpp plus harness/common/normaliselength.h (0x1084E0 1766 -> 1753, no other change).
   TriangleBoxTest 0x1B1050 (b=ECX, a=EDX, box=EDI, aligned): ECX by a shift count, EDX by the pinned `__fastcall`
   sink's second argument, box=EDI by giving a later local (the first call's result, used three times) ESI, and a
   CVec4 copy for the `and esp`: Func_1073E0 0x1073E0 287 -> 235 (car in EBX, list in ESI like the game), 229 with a
   `const CVec4 &mp = m_matrix->row[3]` reference for the position copy (the game's `add eax,0x30`).
   Orthonormalise 0xFF270 (traffic): matrix=ESI in an aligned frame now (was stack); 0x122270 603 -> 597, 0x126520
   1057 -> 1083 (a far draft; kept for the right convention).
4. Not moved: the Mat3Mul result-slot sharing in 0x109190/0x121EB0 (the game's two products share one result slot,
   frame 0x98; a forceinline `Mat3MulTo(d, a, b)` helper 39, block scopes 31, `const CMat3 *t = &Mat3Mul(..)` 31,
   a `.row[0].v =` partial read 50); the MaxF result slots of 0x121F80 (the inlined MaxF params share 0xC/0x10 in
   both builds, only the three results ascend in ours and descend in the game); 0x1073E0 do-while under a count
   guard (333).

## esc226: esc223's merge items (+5 MATCH: RegisterNetworkSlam 0x197680 and the four SpawnFlare callers)

1. **RegisterNetworkSlam retyped.** include/score/scoreprogress.h, score.cpp, the net calls in 0x102810
   (src/net/C_vt_003AC6E8.cpp) and harness/net/C_vt_003AC6E8.shunt.cpp now all use the real declaration
   `(bool flag, CRacer *racer, CRaceProgress *other, int value)` (the same as RegisterNetworkTradingPaint). No
   function changed (score, C_vt_003AC6E8, gamemodes_007/013, net_013 rebuilt and compared per function).
2. **A forwarder's register roles can belong to its callee's declaration.** 0x197680 kept racer=EAX/flag=EDX
   (game flag=EAX/racer=EDX, score 18) under all 12 orders of its own declaration that keep the stack order
   (knob macro, `--score all`; the mangled names changed, the code did not). Knobbing the callee SlamImpl
   0x1989A0 instead (its register param `mine` at each of the 4 positions, the stack params other/arg/flag in
   order): (other, arg, flag, mine) 18, (mine, other, arg, flag) 29, (other, arg, mine, flag) 22,
   **(other, mine, arg, flag) 5**: the game's roles and schedule, but `value` became an ECX register param
   (ret 4). `CONV_STACK(value)`, the pin RegisterNetworkTradingPaint 0x1976D0 already has, then MATCHes.
   The callee's declaration order decides the order its arguments are evaluated in the forwarder, which decides
   which forwarder param is consumed first and so which register it is given. Func_197BE0 (the other SlamImpl
   caller) kept its MATCH. Note on parallel knob sweeps: harness.py's build dir is named after the first case
   file, so parallel runs need distinct copies (build/agent_esc226/knob.sh copies score.cpp per job); a manual
   run into the same dir raced a sweep and printed a false MATCH.
3. **A stand-in whose reads drive the caller's schedule: copy the real body.** SpawnSunFlare 0x189150,
   SpawnFlareA 0x188EE0, SpawnFlareB 0x188F80, DrawEffectsAndFlare 0x189040 (33/33/31/26) differed only in
   where the entry address (`shl ecx,6; add ecx,eax` early, `add ecx,0xb0` late) and pos.w (held in XMM0 past
   the pushes) were scheduled. With the environment driver's SpawnFlare a copy of SetupFlareA 0x32DC0
   (render_006.cpp) with driver-local globals and TransformDirection called out of line through a noinline
   wrapper (the game calls 0x31330; inlined, the copy took `dir` on the stack and `colour` in EDX, 56/54/35/58),
   the stand-in's convention became the game's (colour EAX -> ESI, dir EDI pushed to the transform) and the
   scores 31/29/0/26; then indexing `m_entries[m_130]` directly (SpawnFlareB's form, no `const CEnvEntry *e`
   local) MATCHed the other three. Controls: the old dword-reading stand-in 41/39/31/35 with the direct form; a
   minimal faithful-read stand-in (out-of-line transform of dir, `*colour * height` stored when r.z > 0.01)
   17/17/17/34. So the whole body (its frame, aligned locals, clobbers) mattered, not only the reads.
4. **Names.** SpawnFlare's parameters are now SetupFlareA's (`dir` in EDI, `colour` in EAX, then height and
   size). The callers pass the entry's `m_color` as `dir` (transformed by the view matrix) and the
   `m_sunDir` block (w = the entry's m_30) as `colour` (scaled by 128 into g_flareSunA), so one of
   CEnvEntry::m_color / CEnvironment::m_sunDir is probably misnamed. The B3_MVP wrapper `SpawnFlare` in
   render_006.cpp maps its first parameter to SetupFlareA's `a`, the reverse of the game (merge item).

## esc224: register params after the stack params, tree-wide (the order among them: EAX last)

Sweep of the esc210/esc219/esc221 rule. +1 MATCH (C_vt_003AB5D8::Init 0xE2880), three functions down, no MATCH
lost (progress.py before/after). Report build/reports/esc224.txt.

**Finding candidates mechanically** (build/agent_esc224/mixconv.py, ~4 min tree-wide, a tool candidate): for every
`// FUNCTION:` target of every src TU with a progress.py harness build (build/harness/src__<tu>/case.dll + map),
run `convprobe.analyse` on the original and on our build; keep the targets whose ORIGINAL convention has both
register inputs (`reg_in`) and stack argument slots (`arg_slots`), and print those whose register set, ret or slots
differ from ours (152 rows, 115 NONMATCHING, 2026-10-18). The useful class is "same number of scratch register
params, different registers" (game EAX/ECX, ours ECX/EDX or EAX/EDX), and "one register short, one stack slot
extra". Then score each candidate's signature orders with a knob macro over the declaration, the definition,
every call and every stand-in definition (`#define X_ARGS(a, b, c) ...` per `X_K` value), building with
`harness.py first.cpp <tu files> --flags "<flags> -DX_K=k" --score all` (a per-k empty first file gives each build
its own directory, so the values run in parallel: build/agent_esc224/knob.py). Use `-D`, not `/D`, in an
environment variable: MSYS rewrote `/DX_K=1` and every value silently built the default. Give the FUNCTION line an
explicit symbol while the knob is in the definition (the symbol hint reads up to the last `(`, i.e. `X_ARGS`).

**The order rule, sharpened.** With the register params declared after all the stack params, the *later*-declared
scratch param takes the *lower* register (last = EAX, the one before = ECX); every case so far agrees:
- C_vt_003AB5D8::Init 0xE2880 (game this/anchor stack, list=EAX, pivot=ECX, height=XMM0, ret 8): (pivot, list,
  anchor, height) 57 (list=ECX, pivot on the stack); (anchor, pivot, list, height) 12; (anchor, list, pivot, height)
  23. The last 12 was `m_step -= perEntry * 10.0f; thumb = 10.0f;` where the game re-reads m_step after the store:
  `thumb = 10.0f; m_step -= perEntry * thumb;` = MATCH. Its 12 call sites (9 TUs) and 9 stand-ins re-ordered,
  every caller TU's per-function scores unchanged.
- CFeSpriteDef::SetupAnchoredRect 0x1C32C0 (this/data/anchor/colour stack, size=EAX, pivot=ECX): (pivot, size,
  data, anchor, colour) 24 (size=EDX); (data, anchor, colour, pivot, size) and (data, anchor, pivot, size, colour)
  2; with size before pivot 17. Left: the y product's operands (game pivot.y*size.y, ours size.y*pivot.y while x
  agrees; `*size * *pivot`, component forms, copies: 2-55).
- FeDrawScaledText 0xCF640 (text=EAX, scale=ECX, pos/style stack): (text, scale, pos, style) 121 (text=EDX);
  (pos, style, text, scale) 99 (text=ECX, scale=EAX: exactly swapped); (pos, style, scale, text) 78 = the game's
  entry, callers 0xCF510 110->106, 0xCF820 196->186.
- esc219 FxSub188600 (..., vel2=ECX, tbl=EAX, ...) and esc221 TriProject (..., v2=EDX, n=EAX, ...) also have the
  EAX param after the ECX/EDX one.
Callee-saved register params follow R3's reverse order already (esc210 AILaneLerp node/out).

**When it does nothing.** All orders scoring the same means the register comes from the body, not the
declaration; stop there: CB3PostEventComponent::Func_E47B0 0xE47B0 (6 orders, 42), LayoutSlantedText 0x4E960 (ECX/EDX in
every order: EAX is busy in the body), BuildUiStrip 0x1C0430 (5 orders, 135: the `and esp,-8` frame first),
FxGlassSpray183140 0x183140 (4 orders, 244), BuildRouteFrame 0x19F030 (6 orders, 126-130), ClipSegmentsByPlane
0x10C220 (5 orders, 160: its `n = 0` result holds EAX at entry). For the last one the order still helped the
caller: (dst, src, plane, count) took ClipSegmentsToPlanes 0x10C0D0 113 -> 59 (kept).

**SSE compare (esc221 rule) at net_013 HandlePeerList 0xFDE90: not the source.** `_mm_comige_ss(_mm_set_ss(D98),
_mm_set_ss(DE4))` gives the game's two loads and `comiss xmm1,xmm0`, but the `__m128` temporaries make the frame
16-aligned (`push ebp; and esp,-16`: 24 -> 126; inside a `static __forceinline` helper 144). UpdateEffects 0x1803C0
was already an aligned frame, so the rule holds only where the game function realigns. Reverted.

Other candidates from the scan, not tried (a ready list for batch agents): KeyLookupSeg 0x1756E0 (fastcall, game
EDX, ours EAX), BuildLangDir 0x1CC130 (ESI vs EBX), CNetClockSync::Update 0x1B8960 (EDI vs EBX), CVehicle 0x126D40 /
0x18BF70 (ESI vs EBX), StepLaneSpan 0x1A3470 (EAX vs ECX), PickOffset 0x1A6680 (EDI vs EAX), and the
one-register-short class: 0xC3E90, 0x3C0D0, 0x53ED0, 0x1BF130, 0x103660, 0x1824C0, 0x12FA40, 0x3AAD0, 0x1084E0,
0xB7A30, 0xECB60 (game one more register param than ours; try the register params last, EAX last).

**tools/mixconv.py (the scan, promoted from the esc224 scratch script; ~30 s tree-wide).** `python tools/mixconv.py
[--tu S] [--va 0x..] [--untried] [--all]` reads progress.py's harness builds (run progress.py first; it never
builds), keeps every src target whose original convention has register inputs and stack slots and differs from
ours, and writes build/reports/mixconv.tsv: VA, name, TU, status, harness score, class (`scratch` same register
count in other registers, `short` game one register param more than ours, `saved` callee-saved swap, `other`),
`tried` (the NONMATCHING note mentions esc224 or a parameter/declaration-order attempt: batches skip these), the
game's and our register sets and stack-slot counts, the current declaration (CONV_STACK params listed), the
esc224 shape (N stack params first, then the register params declared EDX, ECX, EAX: the later-declared scratch
param takes the lower register) and a template labelling the current order that way. The template only guesses
which parameter is which register (not recoverable from the code); score the real permutations with the knob
method above. 2026-10-18: 143 differing, 110 NONMATCHING, 80 untried (scratch 18, short 20, saved 7, other 35).

## esc228: the mixconv untried rows: most are not declaration-order cases

Ten untried mixconv rows worked (scratch 3, short 5, saved 2), lowest score first. No new MATCH; scores down:
SetupBoostFx 0x179FD0 79 -> 31, CSkeleton::DrawDebug 0x156D50 139 -> 53, CShapeParticlePool::AddParticle 0x3C0D0
116 -> 114, CNetClockSync::Update 0x1B8960 80 -> 78. Report build/reports/esc228.txt.

**Triage before knobbing.** The esc224 lever needs two or more *scratch* register params whose roles can swap.
mixconv's class does not check that, and 8 of the 10 rows had nothing to permute:
- the differing register is `this` (short/saved: Func_C3E90 0xC3E90 EBX, CB3HUDPos::Init 0x53ED0 EBX,
  DodgeBehind 0x1A9600 ESI, CSkeleton::DrawDebug 0x156D50 ESI) or the function's only register param
  (KeyLookupSeg 0x1756E0 EDX, ReactToRacers 0x1A9170 EAX vs ESI, CNetClockSync::Update 0x1B8960 EDI, Func_D0860
  0xD0860 EDX). Knobbing them confirms it: KeyLookupSeg fastcall/(idx, ctx, seg)/(seg, idx, ctx) 118/121/121,
  CB3HUDPos::Init 4 orders (stack first, anchor/flags in both orders, register params first) all 206.
- In these rows the register comes from three places, check them in order:
  1. **a value live across a call needs a callee-saved home.** ComputeBoostFx 0x179C90 (game racer=EDI) looked
     the car up once at the top, `g_playerSlots[racer->progress.slot].car`; the game does it after each
     `q.ToMatrix()` call (`call 0x13D10; movsx eax,[edi+0x19BC]`), so racer is used after a call and takes
     EDI. Moving the lookup into both arms took its caller SetupBoostFx 73 -> 31 (racer=EAX copied to EDI, view
     forwarded in EBX, as the game).
  2. **the caller's convention** (R3f/R7d): Func_C3E90's this=EBX is the stdcall stack param of its only caller
     0xC3D00 (the game pushes w at 0xC3781; ours gets w in EDI). `PIN_FUNC(Func_C3D00)` in the driver gives the
     stack param (0xC36F0 450 -> 415, 0xC3D00 125 -> 115) but 0xC3E90 then realigns (`and esp,-8`) and still
     takes this on the stack (107 -> 151): reverted. Func_D0860's this=EBX/textId=EDX is Func_D0890's EBX
     `this` passed through; ours pushes it because D0890 (925) takes this on the stack.
  3. **the body** (copies, re-reads): KeyLookupSeg's seg is forwarded to KeyNodeFlags' EDX and idx is loaded
     into EAX first; DodgeBehind keeps m_route in ESI (re-reading it is neutral) and has an early return.
- Where the game's register param set is one register *longer* (short) because `this` is direct, look at the
  caller's alignment context (R7d) before anything in the declaration.

**When the order does move it**, it is small but in the esc224 direction: ComputeBoostFx (bar, view, racer, fx,
flow) with the stack param first and the scratch flow last = 73 for the caller against 79 for flow first (8
orders; the function itself 344 in all); AddParticle (colour, size, time, height, spin, vel, pos) 114 in every
stack-first order against 116 (pos stays on the stack in all: the game copies pos.x through EBX and y/z through
XMM, interleaved with the bounce maths). Both kept; callers (corona.cpp 0x1834E0, render_013 driver, corona
stand-in) re-ordered; no MATCH lost.

**Body fixes found on the way** (not convention):
- `CMatrix view; view = x.ToMatrix();` when the game builds the result in a temporary and copies four
  `movaps` rows into the local; `CMatrix view = x.ToMatrix();` constructs in place (DrawDebug 95 -> 53).
- Two colour locals stored in the other order = declare them in the game's store order (DrawDebug).
- A `_mm_sub_ps/_mm_mul_ps` + `d.x + d.y + d.z` range test where the game has the `shufps 0x39` horizontal add
  through `lea edx,[esp+N]; movss [edx]` = `Vec4Sub(a, b)` + `d.Dot(d)` (DrawDebug 139 -> 95).
- A count loop with `test bl,bl; jbe` = `for (unsigned n = count; n > 0; n--)` over a pointer (an indexed
  `for (unsigned i = 0; i < count; i++)` unrolls by four: CNetClockSync::Update 80 -> 78, 189).
- `t * -0.55f + 1.0f` against the game's `mulss [-0.55]; addss xmm2(1.0)` = LerpF(1.0f, 0.45f, t) (score-neutral
  in ComputeBoostFx, but the game's -0.55/-0.00999999 constants are a lerp's).

## esc231: physics_002 round 2 and ai_014: a store through a second base pointer orders the stores around it

Report build/reports/esc231.txt (docs/research/batches/esc231.md). +1 MATCH (ResetAIDriver 0x1705F0); physics_002
25/58 unchanged, ai_014 10/20 -> 11/20.

1. **A store through a sub-object pointer is a scheduling barrier for the stores of its parent.** ResetAIDriver
   0x1705F0 makes nine pointer stores into the driver (`[esi+0x21a0]`, `[esi+0x2160]`, ..., and planner+0 as `[edi]`
   after `lea edi,[esi+0x1a00]`) and then calls ResetModelState(self=EAX). The game sets up `mov eax,esi` before
   all nine stores; ours put it after the fourth, `*(void **)planner = planner`. With that store written self-based
   (`raw[0x1A00 / 4] = planner`, same base as the other eight, distinct displacements) the scheduler sees nine
   disjoint stores and hoists the copy above them: MATCH. c2 still emits the zero-displacement store as `[edi]`
   (the planner register it already has), so the instruction text does not show which base the source used.
   Signature: a register copy (call argument, return value) that rises past only the stores AFTER one particular
   store = that store's base pointer may alias the others; write it through the same base. sv81_04's all-planner
   form (24) had the same effect but moved the homes.
2. **Wrong fields found by fieldcheck.** SpawnDebrisPiece 0x12FA40 read `anchorA.y - anchorB.y`; the game reads
   +0xE88/+0xE98 (`.z`), 307 -> 305. AIAddSweptBox 0x16D420's span clamps (fieldcheck IMM rows `cmp esi,0x100` vs
   `cmp eax,0xff`, `add edi,0x80` vs `add esi,0x7f`) are `x = (int)(..) + 0x80; if (x >= 0)`, `lo < 0x100`,
   `lo--; hi++;`, `if (hi >= 0x100) hi = 0xFF;` (the draft folded the +0x80 into +0x7F/+0x81): 1789 -> 1745.
3. **ModelPartMatrix by value reproduces 0x1318F0's dead `add eax,0x30` but loses the EBX slot.** Declaring 0x128680
   `CMatrix ModelPartMatrix(int part)` (it does return through a hidden slot in EBX) and writing the caller
   `m_050 = ModelPartMatrix(2).row[3];` gives the game's `movaps xmm0,[eax+0x30]; add eax,0x30` (esc182's
   reference-into-the-returned-temporary rule), but the hidden slot is then pushed (`push edx`), PartProbeExtents and
   ModelPartMatrix lose their MATCH (25 -> 23/58) and 0x1318F0 goes 14 -> 54. This is the same open problem as
   LookBasis 0xBFB50 and MakeBasis 0x121C00 (a hidden CMatrix return slot that the game passes in EBX, ours always
   on the stack); reverted. Solving the hidden-slot-in-EBX convention would fix 0x1318F0, the LookBasis stand-in
   (standinaudit DIFF, 2 NONMATCHING callers 0x1293D0/0x12B390) and carstats' 0xBFB50.
4. **GetChannelRisk 0x16FCD0 confirms esc133.** Separate `*a = 0; *b = 0; *c = 0;` stores (or `*c = *b = *a = 0`)
   give the game's store order (a, b, c) and registers, but swap the two MaxF spill homes (9); the chain `*a = *b =
   *c = 0` (c stored first) keeps the homes and swaps the store registers (6). Kept 6.
5. Not moved: CalcRiskOfPosition 0x16FB50 (43): frac written inline after the dot (`(d / len - (m_444 - m_44c) /
   m_444)`) is still hoisted above the dot's store to `d`; the game keeps the store first, so its d was not a
   provably-local float (open). SpawnDebrisPiece's c (game ECX) with esc224's order (ten stack params, then c,
   damage) sent damage to the stack as well (no gain). A shift-count KeyNodeFlags stand-in (to get the game's
   node=ECX) put node on the stack (1789 -> 1753 relative to the clamp fix's 1745).

## esc232: a hidden CMatrix return slot in EBX = every caller goes through a `return f(..)` forceinline forwarder

Report build/reports/esc232.txt (docs/research/batches/esc232.md); labs build/agent_esc232/lab1..lab16.cpp (each a
self-contained harness case on LookBasis 0xBFB50's body; `python tools/harness.py <lab> --show`).

**Symptom.** A function returning a CMatrix (16-aligned) by value takes its two vectors in EAX/ECX and the hidden
return slot directly in EBX, never saving EBX (LookBasis 0xBFB50, MakeBasis 0x121C00, ModelPartMatrix 0x128680:
convprobe `regs[eax ecx ebx]`, caller `lea ebx,[esp+N]; call`). Ours: `push ebx; mov ebx,[ebp+8]` and a pushed slot.

**What decides it (labs, same LookBasis body each time, only the callers vary):**
| lab | call form | slot |
|---|---|---|
| lab1 | `g = LookBasis(a, b)` in a noinline helper | pushed (23 = src) |
| lab8 | `new (&g) CMatrix(LookBasis(a, b))` (no temporary: the caller just `push <global>`) | pushed |
| lab15 | `CMatrix m = LookBasis(a, b); g = m;` (slot read, not EAX) | pushed |
| lab14 | `__declspec(noinline) CMatrix Fwd(a, b) { return LookBasis(a, b); }` | pushed |
| lab12 | `static __forceinline CMatrix Fwd(a, b) { return LookBasis(a, b); }`, callers `g = Fwd(a, b)` | **EBX, MATCH** |
| lab13 | lab12 + CamLookAt (CVec4 locals, `and esp`) calling `CMatrix m = Fwd(dir, *up)`, not under inline_depth(0), game thresholds | **LookBasis and CamLookAt MATCH** |
| lab16 V1 | `static __forceinline CVec4 Row3(a, b) { return LookBasis(a, b).row[3]; }` | EBX, the caller reads EAX |
| lab2 | explicit `CMatrix *f(CMatrix *out, ..)` + memcpy, callers pass `&global` | EBX (any parameter position) |
| lab10/11 | the same explicit form called from the aligned CamLookAt | pushed |
| lab9 | 64-byte `struct { float f[16]; }` by value, same body shape: EBX; `__declspec(align(16))` copy of it: pushed; explicit `SA16 *out`: EBX |

So the slot of a by-value 16-aligned result goes to EBX only when the call is written inside an inlined
(`__forceinline`) function that itself returns by value: a plain `return f(..)` forwarder is the clean form. Any
one direct call in the module (harness or final link) pushes the slot for every caller, so the forwarder has to be
used everywhere, and it must really inline (no `#pragma inline_depth(0)` at the call site; the game thresholds
`/d2:"-inlT56 -inlfcsw20"` keep CVec4::Normalise out of line without it, lab13). A 4-aligned struct of the same size
does not need this (lab9), nor does the slot in EAX (CVec4 returns, R3). The forwarder reads the result from the
slot after the call, never through EAX (esc179): all 8 game LookBasis call sites read the slot (`mov esi,ebx`,
`movaps xmm0,[esp+N]`), none EAX, which fits.

**Applied.** include/core/basis.h declares LookBasis/MakeBasis and the forwarders LookBasisCall/MakeBasisCall
(MakeBasis already matched through C_vt_003B1188.cpp's local forwarder, esc44; it moved to the header so that
physics_002's 0x12B390 uses it too). Every call site now uses them: LookBasis 0xBFB50 and CamLookAt 0xBFBE0
MATCH (carstats 11 -> 13); 0x1293D0 98 -> 18, 0x12B390 1348 -> 1311, 0x15F0A0 154 -> 143, 0x15F270 255 -> 217,
0x18E3E0 234 -> 211, 0x159750 229 -> 215 (tryfn variants, old vs new call form); no MATCH lost.

**Open: EBX slot AND an EAX read (0x1318F0).** The game reads ModelPartMatrix's result through EAX with a dead
`add eax,0x30` (esc182: a reference into the returned temporary) and still passes the slot in EBX, from an aligned
frame with two separate 0x40 temporaries. By-value ModelPartMatrix: through the forwarder it keeps EBX and MATCH
but the caller reads the slot (24 vs 14 for the explicit-out form); `CVec4 f() { return ModelPartMatrix(p).row[3]; }`
(lab16 V1's shape) gives EAX + EBX but its temporaries cost PartProbeExtents 0x131780 its EBX `out` (94; `__m128`
return: 33); a void forceinline helper `*dst = ModelPartMatrix(p).row[3]` pushes the slot (44). All reverted; the
explicit `CMatrix *ModelPartMatrix(CMatrix *out, int)` form (14) stays.

## esc234: render2d_005: an earlier int copy of `p->y` flips the y half of a later `*p * *q`

SetupAnchoredRect 0x1C32C0 was at score 2 (esc224) with every instruction in place except the y product: the game
loads pivot.y and multiplies by size.y (`movss xmm0,[ecx+4]; mulss xmm0,[eax+4]`), ours the other way round, while
the x half matched. Source operand order had no effect (`*pivot * *size`, `*size * *pivot`, an asymmetric
`r.y = b.y * a.y` helper, a pointer-taking helper: all 2): VC orders the two memory operands of a commutative
float op by its own value numbering, not by the source. What flipped it was the statement before: the pivot copy
into m_28/m_2C was written as two int copies, `*(int *)&m_28 = *(const int *)pivot; *((int *)&m_28 + 1) =
*((const int *)pivot + 1);`. The second one creates the `pivot+4` leaf early, and a leaf seen before goes to the
memory-operand side of the later `mulss`. Writing the copy as one struct copy, `*(CVec2 *)&m_28 = *pivot;` (the
same two `mov edi,[ecx]` / `mov edi,[ecx+4]` pairs in the output), creates no float leaf and the function MATCHes.

Lab (build/agent_esc234/lab1.cpp, plain /O2 compile, `o->pos = *a * *b`): with nothing before, both halves load
`a` first, also when the source says `*b * *a` (f1, f8); an int copy of `a[1]` (f2) or a float read of `a->y` (f5)
before it makes only the y half load `b` first; an int copy of `a[0]` (f3) or of `b[1]` (f4) changes nothing.

Rule: when one component of a CVec2 product/sum loads its operands in the other order than the game and no
source operand order moves it, look for an earlier read of that component's address (an int/raw copy of the same
pointer's `+4`, a float read of `p->y`) and make it a struct copy (or drop it) — or, in reverse, add one where the
game flips. Not the cause in DrawFeIconAnchored 0x1C4510 / DrawFeIcon 0x1C4320 / DrawFeCellFitB 0x1C3750 (their
flipped component follows an earlier operator* over the same struct member, which the source needs; a forceinline
SetupRect-like placement helper with pointer or reference params did not change it: 34-45).

Also found: FeDrawAnchoredRect 0x1C35B0 keeps no separate `x` (pos.x is stored before the cell callback and
reloaded after it) and advances the row's cell base by `cols` after the inner loop (`add [ebp+0xc], esi` with
esi = cols*12, executed even when the inner loop is skipped: `cells[base + c]` with `base += cols`); the game's
block shape, the rest is register roles (ctx EDI vs ours ESI).

## esc235: C_vt_003AB500 (row widget): a dead CVec2 for top-of-frame bools, R11 through the driver

Whole-TU session on src/frontend/widgets/C_vt_003AB500.cpp (37/61 at start).

1. **Plain locals at the top of a W-class EBP frame = CONV_ALIGN_OBJ().** Func_E5270 0xE5270: the game has
   `push ebp; mov ebp,esp; sub esp,0x14` (no `and esp`) with the two bools passed by address at [ebp-4] / [ebp-8]
   and the spilled flag/spr/textId below them, and pushes the bools to 0xE4990 as dwords. An
   `__declspec(align(8))` {b,a} pair struct reproduced the EBP frame but placed the pair under the spills (frame
   0x1c, 16 stack-slot rows); align(4), an int pair, a union with a double, plain bools, and plain bools +
   CONV_ALIGN_NEED (a double) all compiled an ESP frame (93). Plain bools + CONV_ALIGN_OBJ() (a dead CVec2: the
   function's own aligned object, but no slot) gives the EBP frame with the bools on top: MATCH (with the
   `spr2 = 0; if (D4D) spr2 = ..; if (!spr2) {..} else E4990(..)` arm order of esc202's 0xE6200). The old note's
   blame (callee conventions of 0xE4340/0xE4410) was stale: both had matched since esc196.
2. **R11 is transitive through the harness driver.** Func_E47B0 0xE47B0 (game uv=EAX, index=ECX, this=EDX,
   slot on the stack, ret 4, frame 0x1c) built with uv on the stack (ret 8, frame 0x18), and esc224 found every
   declaration order equal (42): a body/context cause. The driver's ProviderE47B0 (ALIGN_PROVIDER) was called
   from AlignedHelper (FE_ALIGNED_FRAME), so the aligned object two levels up limited it to two register params.
   Moving the provider call into HarnessEntry: 42 -> 38; also calling it from E6F60 (the game's only caller, an
   `and esp,-16` body) through a `static __forceinline` wrapper (esc44) with no aligned object: 15, ret 4 and the
   game's 0x1c frame (the extra unused [ebp-4] slot follows the third register param). Either half alone is not
   enough. Left: the three scratch registers are rotated (ours this=ECX, index=EAX, uv=EDX); a free __stdcall
   form in two declaration orders kept uv in EDX.
3. **A materialised null arm (`xor eax,eax; jmp`) = an inline helper with `if (!p) return 0;`.** Func_E4A30's
   inlined CGt2dFrame::AddChild: the free-list take written as its own `__forceinline` helper returning 0 early
   (FeBlockTake) gives the game's null arm (85 -> 71); an if/else null arm inside one function folds it away.
4. CONV_ALIGN16_OBJ() at the top of Func_E7640 0xE7640 gives the game's `and esp,-16` (205 -> 184); in a static
   inline helper the dead CVec4 vanished (205). The game's mode test is a switch lowering with case 0 explicit
   (`sub ecx,0; je C0; dec ecx; je C1; dec ecx; jne C0`, C0 = default, placed last); every switch source order
   compiled the same (184, MSVC reorders cases), an if/else-if chain scored 161.

## esc237: render2d_006 (2D library) round 3: two store-order (alias) causes

Whole-TU session on src/cg1/render2d/render2d_006.cpp: 22 -> 25 of 35 (+0x1C58A0 CFeCamera::SetupScaled,
+0x1C7C90 Draw2DStrip, +0x1C7710 Draw2DTexturedStrip); no match lost (progress.py render2d_006). Both causes are
about what VC's optimizer believes a store may alias; the scheduler then keeps or moves the stores and loads
around it. The esc234 rule (an earlier component read flips one half of a later CVec2 product) was checked on
the TU's flipped-operand functions (Draw2DPool 0x1C6500, DrawFeColouredQuad 0x1C7EC0): no such earlier read there.

1. **`CONV_STACK(p)` takes `&p`, so every store through a pointer may write `p` itself.** SetupScaled 0x1C58A0
   (score 16, the game's Setup twin 0x1C57C0 MATCHes from the same statements) stored the owner/flag fields
   (+0x30/+0x34) after the invSize.y copy; the game interleaves them between the .x and .y copies, as Setup does.
   The only difference from Setup was `CONV_STACK(out)` (Setup's `out` is a register param). With `&out` escaped
   into the pin pointer, a store through `out` may overwrite `out`, and VC keeps the stores that use `out` as
   their base ahead of such a store; `CONV_STACK_ASM(out)` (the dead `__asm mov eax, out` pin, include/core/conv.h)
   keeps `out` on the stack without taking its address: 16 -> MATCH. An `int`-typed owner store with
   CONV_STACK(out) stays at 16 (the alias is not type-based); dropping the pin entirely moves `out` into a register
   (54). Not the cause in Draw2DFlatRects 0x1C75C0 / Draw2DStrip 0x1C7C90 (origin/count pins: unchanged).
   Rule: when a pinned pointer param is the base of several stores and the game orders those stores differently,
   pin it with CONV_STACK_ASM instead of CONV_STACK. src/ has 506 CONV_STACK uses in 106 files: a cheap sweep
   for NONMATCHING functions whose diff is a store order.
2. **A struct copy between two elements of the same global array, `a[i] = a[i - 1]`, lets VC disambiguate every
   load from every store (same symbol, constant distance) and hoist the last load above the previous store; the
   game kept every load after the store before it, which is what a copy through a named pointer gives:**
   `const C2DVertex *prev = &g_2dVerts[used - 1]; g_2dVerts[used] = *prev;`. Draw2DStrip 0x1C7C90 6 -> MATCH,
   Draw2DTexturedStrip 0x1C7710 6 -> MATCH (the last `mov edx,[edx+0x14]` now follows the `[+0x10]` store),
   DrawFeColouredQuad 0x1C7EC0 72 -> 60. memcpy and `C2DVertex *d = &g_2dVerts[used]; *d = d[-1];` stayed at 6
   (and esc156's `j[0] = j[-1]` was worse): the source side must be a separate pointer variable. Look for it
   wherever a game copy loop of load/store pairs has one load scheduled a slot early in ours.

Also measured (not applied, merge items): DrawFeColouredQuad 0x1C7EC0 declared `(origin, corners, count,
colours)` (corners stays the EAX register param, the stack order is unchanged) gives the game's origin-first
`addss` in the join and loop x (60 -> 54, both in-TU callers 0x1C6020/0x1C61A0 kept), the same declaration-order
effect as Draw2DStrip/Draw2DTexturedStrip (esc205/esc209); the callers in six other TUs must swap with it.
CFeTexDict::Alloc 0x1C6850 MATCHes in this harness as `Alloc(int layer, int parent)` (attempt log 15/16, a
definition-only swap, so it needs the declaration and every call site).

## esc236: C_vt_003AB4D0 (picker): driver escapes alias, R11 forwarders down a chain

Whole-TU session on src/frontend/widgets/C_vt_003AB4D0.cpp (19 -> 20/45; report build/reports/esc236.txt).

1. **A driver escape of a write-only global is unfaithful.** 0xDD850 stores 0 to g_fe4A1D68 (0x4A1D68; the only
   game reference). The driver listed `&g_fe4A1D68` in g_drvEscapeDD850, so c2 had to assume `this+0x252` might
   be that float and kept the store above the loop guard `cmp word [esi+0x252],dx`; the game stores between the
   compare and the `jbe`. Without the escape: 12 -> 6. Escape only globals whose reads would otherwise fold.
2. **M5 holds for a stack parameter.** The last 6: game `movss xmm0,[ebp+8]; addss xmm0,[esi+0x70c]` (dt
   first). `dt + timer`, `timer + dt`, `timer += dt`, `v = dt; v += timer`, `dt += timer; timer = dt`, a copy
   local, a second lvalue form (23), an early return: all load the timer first. `*(MATCH_VOLATILE float *)&dt
   + timer`: MATCH.
3. **R11 forwarders reach down a chain.** E1F10 -> E0250 -> E0740. The game: E0250 `push ebx; mov ebx,[ebp+8]`
   (this on the stack, dt XMM0, ret 4), E0740 this=EBX direct. Ours: E0740's this on the stack, E0250 this=ESI.
   Moving the CVec2 locals of E0250, E1F10 or Slot0's CVec4 into `__forceinline` helpers changed nothing, and
   neither did a const g_layoutBoxes storage. Calling E0740 from E0250 through `static __forceinline void
   PickE0740(w) { w->Func_E0740(); }` gave E0740 EBX direct (300 -> 281) and E0250 the game's EBX home; the same
   forwarder for E1F10's call of E0250 plus CONV_STACK_THIS() and a new local for `timer - start` (reassigning
   dt kept dt on the stack: ret 8) gave the game's split (101 -> 54). The driver's extra CallE0250/CallE0740
   sites (the game has one caller each) were dropped first (E1F10 134 -> 123).
4. **`q = CVec2(q.x + w, q.y)`**: the game builds the temporary at [ebp-0x14]/[ebp-0x10] and copies it as two
   dwords into q's own slot before passing &q; a second named CVec2 v skipped the copy (54 -> 41).
5. FeSlotSlideFrom 0xD6980 is callee-pop (`ret 4`) in the game; a free function built caller-pop (`add esp,0x14`
   merged at the call sites). `__stdcall`: E0250 41 -> 36, E0080, DF960, D6980 each -3/-4.
6. Left in E0250 (36): `u * kPickScale` and `q.x + w` load in the other order (game: the spilled u / q.x
   first). `*(MATCH_VOLATILE float *)&q.x + w` gives 17 but not a MATCH, so it is not kept; for u, `k * u`,
   `u *= k`, `ClampF() * k`, a reference and a volatile read (43) all fail.

## The source file split and link order decide a caller's call order (demo_ltcg main, ground truth)

Found on `build/xdk_test_titles/demo_ltcg` (our own LTCG test title, so the real sources and link order are known;
2026-10-22). decompdecomp's agents spent ~200 attempts on its `main()` (0x117F0) with the whole unit in one .cpp.
Their C was right; the file layout was what they could not reproduce.

- `total += RunFrame(1.0f / 60.0f) + ScoreA(i) + ScoreB(total);` The original calls RunFrame, ScoreA, ScoreB (in
  source order) and keeps RunFrame's result in EDX across ScoreA (0x11830-0x11858). The mismatching builds call
  ScoreA, ScoreB, RunFrame, or ScoreA, RunFrame, ScoreB, and hold the partial sum in EDI. That is 104-105 of 112
  instructions.
- The real sources (math, logic, ltcgx, main.cpp; logic.cpp defines ScoreA/ScoreB at its top) were linked
  harness-style (DLL, /NODEFAULTLIB, /FORCE:UNRESOLVED, a HarnessEntry calling main):
  - In the original order, main.cpp last: 112/112.
  - main.cpp first: 104.
  - All four files #included into one .cpp, in any of three orders: 104-105.
  - ScoreA/ScoreB moved into their own file:
    - linked before the rest (in one file with main): 112;
    - linked after it: 104.
- The project's own unit gives 112 as three files: ScoreA/ScoreB, then everything up to 0x11640, then SpawnParticles,
  RunFrame and main. It also gives 112 as two files: ScoreA/ScoreB at the top of the first, and the main file last.
  - Linking the main file first, or keeping it in one file with the rest: 104-105.
  - Every other function still matches in that layout.
  - Two more changes were needed:
    - main lost its three unused `int` parameters, which went from 104 to 105 once the files were split;
    - SpawnParticles and RunFrame became `static`.
- Not causes (each tested with no change):
  - the names (the real sources renamed to `func_<va>`: 112 / 104, the same as before);
  - the harness driver's extra unused function;
  - the non-/GL XDK stand-ins and support.lib;
  - where the data is defined (g_particles and g_timeScale in their own file, before or after);
  - main's statement shapes;
  - literal versus global float constants in RunFrame;
  - Clampf's parameter order.
- Lesson: when a caller's call order or result homes won't match and every callee matches, the original's split
  into source files and its link order are candidates. One unit per .cpp can't express them. In this harness, a
  function's file and the object order of its callers' and callees' files are part of the context.
- The fork's xbox branch now has this (2026-10-22):
  - A unit's code can also live in `src/auto/<unit>.<part>.cpp`.
  - Each file is its own /GL object in the harness link, in the order of a `// LINK-ORDER:` line in the unit's source.
  - Through that build, the scratch copy of the project matches 33/33.
- A header can matter too, in the same experiment:
  - The hand-written main part matched only once it had `#include "math.h"`, as the unit's file did.
  - `<stdio.h>` in its place: 105.
  - The XDK's math.h has no pragma beyond `pack`, only declarations and inline overloads.
  - So when moving code into a part, keep the includes it had.

## esc321: SIB base/index order follows CSE, not the address form (2026-11-02)

The esc316 "skip class" (five rows whose only difference is `[a+b+d]` vs `[b+a+d]`) was probed with one-factor labs
(research/esc321_sib/cse_order.cpp; scratch labs build/agent_esc321/lab1..lab5.cpp). Pointer operand = a field of
`this` (`m_pose`), index = an int found by a search loop. What decides the order:

- A **named pointer local** (`P *pose = m_pose; pose->st[i]`) is the *index*: `[i + pose]` (lab1 L1-L8: declaration
  order of pose/i/model, member array vs byte-pointer form, break vs no-break loop, i from a global: all the same).
- The **same field read again** (`m_pose->st[i]`) that the optimiser CSEs into the earlier load's register is the
  *base*: `[pose + i]`, with the same instructions otherwise (lab1 L9/LA/LB, cse_order `Cse`).
- MSVC only CSEs it if the first load sits in an IR block with **no store before it in that block**: a store through
  the pointer earlier in the same block makes every later read a fresh reload (`Kill`). An `if`, a `goto L; L:` or a
  **static inline helper holding the stores** starts a new block and the CSE (and the base order) comes back (`Br`,
  `Lbl`, `Inl`). Dead loads (`(void)m_pose;`, unused locals) count for nothing. A store in the *same* block as the
  read also blocks it; put the store in an inline helper and pass the read as its argument (0x1298B0 `SetPartH`).
- A **fresh reload** (not CSE'd) is the base when the function has no earlier load of the field (R1), the index when an
  earlier load before the enclosing `if` was killed by a call (R2, R9), and the base again when that earlier load is
  inside the arm (R8). This is the same family as esc46_sib's branch-context finding (0x119C00); no code-neutral
  rewrite of the two-level condition flips it (lab5: body pointer locals, `k = i` copies, indexed store, x local,
  early return: all `[ps + i]`).

Applied: **0x1298B0 5 -> 2**: the two `mats[35/34].y` stores in `SetFlapY(this, y)` (block boundary), the first
block's state/height reads through `m_pose`/`m_model` (CSE'd into EDI/EAX as in the game) and the height store in
`SetPartH(m_pose, off, model-read * ratio)`. Left: the 0x7B0 lea of both blocks (m_model reloaded after the store;
game `[m_model + off]`, ours `[off + m_model]`; reference locals, MulM/MulM2 helpers, `0x7B0 + off`, an mm local
tried). Not moved, with the factors ruled out: 0x12BEB0 (fresh reload wanted index-first: explicit loop, inline
state accessor, pose local after idx, `j = idx`, `idx;` then assign, CPartFx-typed field, result-local search
helper, dead earlier loads; all 1 or worse), 0x119C00 (label before the loop, x local, ps call in place; all 1),
0xE6F60 (v60/v64 named locals with the other operand a load, both orders; all 1: v60 is the CSE generator there).

## foldaudit.py: folded and split harness callees (esc330, 2026-11-02)

esc326 (0x74C60: three virtual Release stand-ins with no definition) and esc328 (0x71000: two stand-ins with the body
`{ g_ssClob(); }`) found the same hidden cost: two DIFFERENT game callees or globals map to ONE address in our
harness DLL. Undefined symbols all land at the image base under `/FORCE:UNRESOLVED`; identical stand-in bodies are
merged by the linker's identical-COMDAT folding (the map then lists several symbols at one address). The harness masks
image addresses and only checks the mapping is 1:1 (`mapping_conflicts`), and only *prints* the conflict when every
instruction already agrees, so in a near-miss it is invisible; `harness.score` still charges SCORE_MAPPING (2) per
conflict string.

`python tools/foldaudit.py [--tu S ..] [--va 0x.. ..] [--kind FOLD|SPLIT] [--min-conf hi] [-v]` reads the last
harness builds progress.py left (no compile; ~80 s tree-wide), aligns each NONMATCHING function exactly as
`harness.score` does (its Levenshtein traceback; difflib above 600k cells) and collects the (game, ours) address pairs
of the aligned zero-cost rows, split into CALL (call/jmp targets) and DATA. It writes build/reports/foldaudit.tsv:
`FOLD` = several game addresses -> one of ours, flagged `unres` (ours is in the /FORCE:UNRESOLVED range: define the
symbol), `icf` (our map has several symbols at that address: give the stand-ins distinct bodies) or `-` (one of our
symbols really stands for two game objects: a wrong callee/global, or alignment noise); `SPLIT` = one game address ->
several of ours (a pool literal the game shares that we emit twice, `g_k3B168C` next to `__real@3f800000`, is the
common one; original vtables reused by several classes are skipped as in mapping_conflicts). `conf hi` = each folded
member maps only to that address (lo rows are mostly two different `call`s aligned against each other in a heavily
different function). Both sides are named (symbols.csv, nearest symbol + offset for data; every map symbol at ours).
The score column is harness.score's (mapping penalty included); `other` counts the rows differing beyond registers.

First run: 964 NONMATCHING functions, 186 hi findings in 124 functions (FOLD/CALL icf 34, unres 23, `-` 8;
FOLD/DATA unres 25, icf 1, `-` 33; SPLIT/CALL 26, SPLIT/DATA 36). Fixed (harness only, no MATCH lost in the TU):
0x17F7E0 (9 unresolved effect-pass callees), 0x21790 13 -> 11, 0xFC710 (DirtySock Voip* in a new .voip.nogl.cpp),
0x141D0 18 -> 12 (g_vecX/Y/Z/Origin), 0xBEC10 49 -> 45, 0xBCBA0 56 -> 52, 0x149B30 54 -> 52, 0xA86D0 77 -> 75,
0x4AE40 108 -> 106, 0x27DE0 271 -> 257, 0x284E0 190 -> 176, 0x2B690 90 -> 88 (shared modec.v02.standins.h),
0x1B58E0 256 -> 254, 0x1A9C50 221 -> 215, 0x1AE340 278 -> 249, 0x1AE6F0 409 -> 401, 0xE4E10 198 -> 194,
0x1891F0 289 -> 279, 0xD9860 136 -> 134. tools/harness.py's CRT helper stubs (`_allmul`, `_alldiv`, ... all
`ret 16`) now differ too.

**How to unfold: change the sink ADDRESS, not the arithmetic.** In entitymgr.world.cpp, `g_wdB = (int)this + 1` in
the ResetAll stand-in (to separate it from ResetAIDriver/Construct) changed the *caller* 0x1A9C50's code (221 -> 299,
frame `sub esp,0x24` -> `0x14`; `+ 2` in ResetAIDriver 325; `__declspec(noinline)` did not restore it, so it is not
inlining). The same separation through a different sink global (`g_wdD = (int)this`) gave 221 -> 219 with nothing else
moving. A stand-in's body (its register use) feeds the caller's LTCG code generation; its sink address does not.
For a `{ g_fp(); }` body add a constant store to a distinct sink (`g_envFold[k] = 0; g_fp();`). For an unresolved
callee write a definition with the game's shape (a leaf stays a leaf: 0xE4E10's FindTrackIndex/FindVehicleIndex are
table scans; DirtySock/RenderWare/XDK go in a `.nogl.cpp`); for unresolved data, a dynamic-init const
(`const CVec4 g_vecX = CVec4(_mm_set_ps(..))`) keeps LTCG from folding the value. Leave unresolved data alone where
the driver records that defining it cost (netsession.drv.cpp g_net478928/468924/g_timeStep).

**esc335 follow-up (2026-11-02).**
- *Stale caseN.obj hide unresolved symbols from a relink.* esc333 saw flow_004's 0x66C40 call 0x10000000 while
  "a relink without /FORCE:UNRESOLVED succeeds". The calls are real unresolved symbols (19: SetState, FindState,
  FindEvent, CgsIDFromString, Func_74940, g_widgetMgr, g_eventRequest, ...; flow_004.drv.cpp has
  `// HARNESS-LINK: /FORCE:UNRESOLVED`, which resolves every one to the image base). The relink globbed `case*.obj` in
  build/harness/src__frontend__flow__flow_004/, which still holds a case2.obj from 2026-10-31 (an older, larger file
  set: harness.py never deletes surplus objects) that defines them. harness.py links only the objects of the current
  file set, so its build is right; only scratch relinks are fooled. build/agent_esc335/unres.py links exactly
  `progress.tu_files` many caseN.obj (ai/C_vt_003A9398: 2 "unresolved" by the glob, 20 really). foldaudit reads the
  dll/map and is not affected.
- *SPLIT/DATA pool rows: one form per constant per function.* The game's float reads come from exactly one address
  per value in a function, so either every use is the literal (pool, `__real@`) or every use is the g_k object:
  0x109560 `1.0f / Sqrt` next to two `g_k3B168C[0]` reads (8 -> 6), 0x17FFF0 0.8 = the named .rdata object 0x3A5600
  (outside the pool 0x3B1684-0x3B2354, so g_k3A5600 in both uses) and 0.5 = pool 0x3B1684 (literal in both uses;
  g_k everywhere and literals everywhere scored the same 36, from 40). Where the SPLIT row's two values differ
  (0xEFC60 `1.0 | 12.0`, 0x82350 `1.0 | 32.0`, 0x585B0 `0.5 | 7.0`) it is alignment noise of a scheduling/slot
  difference, not a constant problem: 0xEFC60 was slot sharing (two SetImage calls, each needing its own block-scoped
  size/pivot/pos: 78 -> MATCH).
- Unresolved 2D-library callees/globals defined (render_004 0xF7C20 1030 -> 1001, 0xF6DC0 1355 -> 1324; render_005
  0xF8B90 746 -> 706; frontend/render_010 0xF9CE0 1245 -> 1186; race_003 0x1674B0 502 -> 494; flow_018 0x6BC40
  678 -> 651; C_vt_003A9398 0x168380 1088 -> 1080, data only). Defining C_vt_003AB4C8's 8 unresolved symbols changed
  no score (reverted).

## esc334: global counter reads, inline-call evaluation order, early field stores (2026-11-02)

- **Read the global, not a local copy, where the game reloads it.** 0x1C7EC0 DrawFeColouredQuad: the game loads
  g_2dBatchCount at the loop top (`mov ecx,[0x4a1b9c]; cmp ecx,0x100`) and again right after the flush arm's
  `mov [0x4a1b9c],2`, and loads it after the join's colour store. The source had `unsigned used = g_2dBatchCount;`
  refreshed after every update; MSVC forwards the local and the reloads disappear (45). Reading the global in the
  loop test, in `&g_2dVerts[g_2dBatchCount]` and in the first `n = MinU(count, 256 - g_2dBatchCount)` gives every
  reload: 45 -> 2. Keeping `used` for any one of them (end of the loop, or n) gives 114: one surviving local
  re-homes the whole loop. Compare the game first: 0x1C81C0 in the same TU keeps the count in ESI and does need the
  local. The 2 left: the game advances colours (`add esi,0x10`) before v; every source order that emits that
  order moves colours to EBX (10-11).
- **An inline helper call is evaluated before the rest of its expression.** 0xE6B70: the game computes
  `ref = m_00->size.x + m_00->pos.x` before the centre `m_10[0]->size.x * 0.5f + pos.x` of `a = centre - ref`,
  but the plain expression (and a `ref` local, which is sunk) evaluates the deeper left operand first.
  `centre - FeRightEdge(m_00)` with a static inline helper gives the game's order (37 -> 33). Use the helper in the
  one operand the game evaluates out of order; the second argument, whose order already matched, stays plain.
- **An early field store the game repeats as a re-read is real.** 0x27250 OnRacerResult: the game clears
  bar->m_full (`mov [eax+0x50],dl`) right after SetRaceResult and then tests m_full (re-read from memory, because
  the store went through a different pointer). The old source cleared m_full at the end with m_55: a behaviour bug.
  With the store moved, an `opp` local for both arms (no reload inside an arm) and `fill <= 0.0f` for the
  game's `comiss 0,fill; jb`: 46 -> 20.
- Regressions noted, not fixed: 0x4BFC0 CB3HUDBoostBar::Init scores 42 where the same function source scored 25
  on 2026-10-18 (byte store of the message level now emitted after spr/next); something in the TU context changed
  in between (include/hud/hudwidget.h 11-01, the drv/flames stand-ins 11-02 are candidates). Solved in esc336
  (below): esc230's forceinline CreateNode view.

## esc336: score regressions bisected (esc305 un-escapes, esc230 forceinline view) (2026-11-02)

A tree-wide scoreall in the evening vs the morning's (build/reports/scores_1102am.tsv) showed 14 NONMATCHING
functions worse. `python tools/scorebisect.py <good> tu:va ...` bisects first-parent commits per TU with the
CURRENT tools/harness.py on each commit's src/include/harness/config (`git archive` into a scratch tree,
`B3_SRC_ROOT`), on the same file set as build/scoreall.py, so tool changes drop out and only source changes are
bisected (~7 steps x 35-90 s per TU, four TUs in parallel; no worktrees, no checkout).

- 12 of the 13 bisected regressions are esc305 (60336c74), which removed driver escapes of DIRECT-RW globals
  (loaded and stored directly by the game, address never taken) and was checked only against MATCH losses.
  Re-escaping restored the morning score in every one: 0x2EF90 142 -> 56 (g_blurTune, g_blurEffectsOn),
  0x7C210 571 -> 535, 0x116520 123 -> 88, 0x18EF10 54 -> 20 (g_hudTagHeight), 0xB7E60 278 -> 245,
  0x137F50 21 -> 6 and 0x13B480 954 -> 931 (g_valueDB), 0xECB60 93 -> 80, 0xC9460 76 -> 63, 0x13EA20 241 -> 232,
  0x33740 639 -> 630, 0x1888F0 228 -> 225. The escape stands for the reads and writes in the TUs the harness
  doesn't build, not for address-taking: an un-escaped global that only this TU's functions touch lets LTCG
  schedule (and keep in registers) loads and stores the real program can't. DIRECT-RW is therefore a hint, not a
  rule: un-escape only where the TU's NONMATCHING scores do not get worse (scoreall/harness --score all before
  and after), not just where no MATCH is lost.
- Escapes trade between functions of one TU. 0xC9460 wanted 12 g_fe_5707xx escaped, but g_fe_570798 alone costs
  0xC8F10 17 -> 25: escape the other 6 it reads (63 and 17). In C_vt_003AB4D0, g_fe4A1D50 escaped gives 0xDAED0
  456 -> 449 but 0xDB4E0 1409 -> 1437 (esc305 had made 0xDB4E0 better by 33), so it stays un-escaped.
- 0x4BFC0 CB3HUDBoostBar::Init 42 -> 25 (bisected over 373 commits to esc230, 2f3b56ba): esc230 turned
  CSpriteLayer::CreateNode(const CVec2 &, const CVec2 &, const CVec4 &) into a `__forceinline` view that calls
  CGt2dFrame::AddChildAt(&pos, &scale, &colour) (final-link trap fix). The extra inline level moved the byte store
  of the message level after the spr/next stores in five inlined InitBoostMsg blocks. Calling
  `((CGt2dFrame *)layer)->AddChildAt(&m_slidePos, &m_root->size, &white2)` directly restores 25 (the scratch tree
  with the out-of-line reference CreateNode also gives 25). Same family as esc230's own SetImage/SetText note:
  a forceinline reference-to-pointer forwarder view is not neutral for its caller; call the real member.
- 0x4DA90 HudResetSigns 154 -> 200 is esc309's behaviour fix (six zero stores the draft missed): kept.

## esc346: xmmclobber.py (callee clobber sets, game vs our stand-ins)

`python tools/xmmclobber.py [--tu S ..] [--va 0x.. ..] [--callee 0x..] [--gp] [--lib] [--top N] [--all]` (~8 s
tree-wide, no compile; reads build/progress.json and the last harness builds build/harness/src__*/case.dll +
case.map, as fieldcheck.py). For every NONMATCHING target it pairs the game caller's direct callees with our
build's (by name, then the leftovers by order of first appearance), computes each callee's transitive write set
over XMM0-7 + EAX/ECX/EDX (capstone regs_access over the body, plus its direct callees; an indirect call, a callee
outside the LTCG regions or a cycle = ALL), and the XMM1-7 registers the caller keeps live across each call
(read after the call before written, straight-line to the next branch). Output build/reports/xmmclobber.tsv:
verdict FEWER (our stand-in writes fewer XMM than the game's callee), MORE (writes more: usually an opaque g_fp()
stand-in for an LTCG-known leaf), `!` when the caller's live-across count differs in the predicted direction.
Callees outside the LTCG regions are dropped (verdict LIB, `--lib` keeps them).

**Evidence that LTCG tracks exact XMM write sets.** Over all 22,357 direct call sites in the game's LTCG regions,
82 callees have an XMM1-7 value live across one of their calls; for 80 the register is outside the callee's
computed write set (e.g. 0x13C60 dot product writes XMM0-2, callers keep XMM3+; 0x1A4540 with fsin/fcos keeps
XMM6 live in its caller), and the 2 exceptions (0x53AA0, 0x1E94C0) are ALL only by the tool's conservative rule
(an indirect call inside). So the game's register allocation around a call follows the callee's real set, and
x87 transcendentals in the callee do not make it opaque. Scratch: build/agent_esc346/live.py.

**What fixing the rows gives (esc346, 11 stand-ins tried).** Making a stand-in's set equal to the game's is
neutral most of the time (vehiclemodel Func_10A960 +XMM1, corona CTrail::AddPoint +XMM5, surfaces Clear, traffic_003
Clear: 0 change; surfaces VelocityAt +XMM3/4: 0x113960 -19 / 0x1121f0 +20). Kept wins: trafficmodels ParamAt
0x19E160 g_fp2() -> CLOB_XMM1/2/ECX/EDX: 0x1A6070 287 -> 256; C_vt_003AB500 CSfxPlayer cues plain -> opaque call
(the game's call 0x141010 = ALL): 0xE8BC0 1293 -> 1272; playercarrumble VelocityAt +XMM3/4: 0x11AEF0 400 -> 392;
ai_014 CRoadSeg::Point and C_vt_003AB4D0 GetTrackValue -3 each. Losses: replacing an opaque call by register-only
clobbers drops its "any global may change" effect, which callers of a game callee that WRITES memory need:
SUiPanel::Init 0x1C0520 (TU +62) and SetupTextBox 0x1C2790 (0xC2FC0 187 -> 204), both reverted. So a MORE row is
only fixable when the game callee is a non-writing leaf (standinaudit --leaf `nowrite`); a FEWER row whose game set
is ALL wants an opaque call (CALLS-PLAIN, esc172). A `!` live-across difference often comes from a hoisted
constant (0x1A6B40 keeps a zero in XMM2 from before the call; ours rematerialises it) rather than the clobber set.

**esc344's BlendEnvSun is not a clobber-set case.** The game's SinCosVec2 0x486E0 writes only XMM0 (x87 fsin/fcos,
movss through a stack slot); the game spills `extra` at 0x189CDE because it reuses XMM2 for the deg->rad constant
0x3A1248 before the call, not because the callee clobbers XMM2. The tool lists the LEAF_CLOBBER stand-in as MORE
(ALL vs XMM0). esc344's 67 -> 13 came from something else LEAF_CLOBBER changes (it makes the stand-in non-trivial
to schedule around); do not generalise it as "LEAF_CLOBBER every leaf".

Single-register clobber macros CLOB_XMM0()..CLOB_XMM7(), CLOB_ECX(), CLOB_EDX() are in harness/common/leafclob.h
(compose exactly the game_set column).

## unresaudit.py: unresolved symbols in harness links (esc350, 2026-11-03)

`python tools/unresaudit.py [tu-substr ...] [--jobs 6] [--live] [--va 0x..]` -> build/reports/unresaudit.tsv
(~1 min tree-wide at 8 jobs; a filtered run replaces only its TUs' rows). Under `// HARNESS-LINK: /FORCE:UNRESOLVED`
(108 harness files) an unresolved symbol links to the image base 0x10000000 and LTCG compiles the call as an opaque
cdecl external call: register params of the real callee go on the stack, a leaf's preserved registers are not known,
and all such symbols share one address (mapping penalties in the score). The tool relinks only the TU's current
caseN.obj (stale objects from older, larger file sets stay in build/harness/ and hid symbols from esc333's scratch
relinks, esc335), with no recompiling: link A (/OPT:NOREF) gives the unresolved list and every definition in the file
set; link B (the harness's own flags) gives each unresolved symbol its own stub (`/ALTERNATENAME:sym=_unres_N` to a
non-/GL stub object) so every reference left after LTCG inlining is attributed to the function containing it.
Columns: class MANGLE (the file set defines the same qualified name with another decoration; detail = class/struct,
const, callconv, linkage, types), MANGLE-X (only another src TU defines that name, decorated differently), MISSING
(hint = TUs whose file sets define it, `(src)` = that TU's own source); kind CODE/DATA; live (referenced in the built
code after LTCG); nonmatching/matching (the TU's targets that reference it), other (stand-ins, drivers); game_conv
(the game callee's convention from convprobe, and LEAF).

First tree-wide run (2026-11-03, 522 TUs): 437 rows in 52 TUs; MANGLE 2 (both DATA), MANGLE-X 0, MISSING CODE live
118 / dead 90, MISSING DATA live 127 / dead 100. Declarations agree tree-wide apart from the two MANGLE rows
(render_006's g_playerCar: include/physics/corona.h says `class CCarEntity;`, every other header `struct`; shadow's
harness `unsigned long` vs src RwUInt32 = unsigned int). After esc350: 391 rows, CODE live 98, DATA live 103.

**What a fix gives (esc350, 13 TUs).** An unresolved callee whose game convention is all-stack and non-leaf
(RwCameraEndUpdate 0x1D9280, the CRT _stricmp, CSfxPlayer::Func_141700) is already what /FORCE gives: defining it
was neutral every time (radialblur, C_vt_003AB578, surfaces). Defining unresolved DATA was neutral or -2 (render_001
0xF2570 495 -> 493, render2d_005, loadscreen, render_006 g_frameTime, C_vt_003AB538). The wins are callees with a
register convention or a leaf body: C_vt_003ABF1C 0x8C920 607 -> 585 (five callees: CFeFade::Reset this=EAX,
SetText EAX/ECX + stack, Open, Func_D4700 EDX + stack, Refresh EDI; all five call sites now as the game's),
ai/C_vt_003A9398 0x168380 1080 -> 1045 (TestFlag ESI/ECX, LeaveSubState ESI/EDI, SetState EDI + stack, Setup,
Start, StartTakeLoop EDI, ArmTimer leaf, PlayMenuLoop), C_vt_003AB538 0xD0890 906 -> 882 (SetupPanelEx real body,
ESI/ECX/EDX + 3 stack), hud/C_vt_003AB32C 0x4E450 751 -> 740 (NextEntry and MeasureFontAdvance real leaf bodies:
font=EDI, text=EDX as the game). A leaf stand-in can also cost: audio_015 CFeVoicePool::Acquire (leaf, this=ECX +
stack) as a call-free stand-in took 0x14B600 151 -> 153 (register pressure elsewhere; reverted). So: sort the tsv by
game_conv, take rows with `regs[...]` or LEAF first, and copy an existing stand-in from the TU named in `hint`.
The MANGLE fixes (render_006, shadow) were neutral: both are DATA.

## esc352: standinaudit --conv attribution fixes; float params kept on the stack by `(int)f`

Report build/reports/esc352.txt. esc351 found online_003's SetupFontText stand-in taking `text` in EBX (game
0x1C1B20: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14) with no `--conv` row. The convention
comparison was right; the stand-in -> VA attribution was wrong in three ways:
1. `// 0x1C1B20 CFeSpriteDef::SetupFontText: ...` sat above the static MeasureFontText helper, so the VA went to
   the helper (a false DIFF with no callers) and the real stand-in, whose own line has no address, was NOVA.
2. Only the one line directly above a definition was read: widget_standins.h's `// 0x1C1B20 ...` /
   `// The real body.` block lost the address.
3. decl_vas read only one-line declarations with a trailing `// 0x...`: the class-member form in
   include/frontend/feicons.h (a `// 0x1C1B20 ...` comment block above a two-line declaration inside
   `struct CFeSpriteDef`) was never seen, and members were never keyed `Class::name`.
Fix (tools/standinaudit.py `standin_va`, shared by `--conv` and `--leaf`; tests tools/test_standinaudit.py):
the definition line, the line directly above (any address, as before), then higher lines of the contiguous
`//` block that start with `// 0x`; an address followed by this function's own name wins; an address followed
by the name of ANOTHER function defined in the same file is skipped and given to that function (a `Utf8Sink`
under `// 0x1B2C60 Utf8ToUnicode:` now yields to the Utf8ToUnicode wrapper defined below it, which is the real
stand-in); decl_vas reads comment blocks above (multi-line) declarations, `// 0xA / 0xB` above two adjacent
declarations gives one address each, and members are keyed `Class::name`. NOVA rows now carry nm_callers too
(63 NOVA stand-ins called by a NONMATCHING target, mostly XDK/CRT/RW stubs). Totals before -> after
(same builds): DIFF 1526 -> 1581, SAME 5069 -> 5451, NOVA 7665 -> 6013, INLINED 3675 -> 4761; DIFF with a
NONMATCHING caller 261 -> 281 (57 old DIFF rows were mis-attributed sinks/helpers, 33 new ones were hidden).
Still not covered: a stand-in inside an inactive `#ifdef` block of a shared header shows as INLINED.

Measured stand-in fixes (harness --score all per TU, MATCH counts unchanged):
- A float parameter the stand-in only uses as `(int)f` stays on the STACK: VC compiles the conversion as
  `cvttss2si r, [esp+k]`, a single memory-operand use (R2), so LTCG never gives it an XMM register. Write a
  register use, `(int)(f * f)`, and keep it before the stand-in's opaque call: C_vt_003AB5D8::Init 0xE2880
  height=XMM0 in eatos.dob.cpp 0x8F580 838 -> 654, C_vt_003ABE74 0xA9D10 384 -> 379, C_vt_003ABE7C 0x9CB60
  777 -> 770; FormatTime 0x63FD0 seconds=XMM0 in screens_026 0x88CF0 530 -> 513 (screens_030: 741 -> 747,
  reverted); CVehicle::Func_1204C0 t=XMM0 in score.fold.cpp 6162 -> 6148 (TU).
- A stand-in whose game function calls only a leaf must not call g_fp(): the opaque call clobbers every XMM,
  so callers lose the values the game keeps across it. widgets_007's SetupFontText (height on the stack,
  ret 0x18; esc127 kept it as best) replaced by render2d_005's body over a leaf 0x1C0F50: convention SAME,
  TU 3954 -> 3811 (0xE9DA0 601 -> 557, 0xEB5E0 238 -> 142). An XmmBusy2 form (height XMM2) that still called
  g_suClob() scored 4120. C_vt_003AB530: text on the stack (widget_standins.h opt-in FE_FONTTEXT_TEXTSTACK)
  0xC5B20 1224 -> 1129, SetupStyledTextB as render2d_005's body 0xC6720 2253 -> 2213.
- Not every convention fix pays: the same game bodies in vehicle_012 (SetupStyledText/B, conv SAME) cost
  2184 -> 2198, and textpanel_stubs.h's SetupFontText game body cost C_vt_003ABE74's 0xAA2F0 MATCH. Measure
  per TU; keep the comment in the stand-in.
- Scoring pitfall: in Git Bash an environment variable holding an MSVC flag (`XFLAGS=/DFOO`) is path-converted
  when Python starts, so `--flags "$XFLAGS"` silently drops the define; set MSYS_NO_PATHCONV=1 for the whole
  command or toggle the variant in the source.

## esc358: stand-in sink forms that decide register params (2026-11-03)

- The esc333/esc335 `*.fold.cpp` stand-ins outside gameobj/score/playercarrumble (C_vt_003AB5D0, render_004,
  render_005, render_010, race_003, flow_018) were all already SAME in `standinaudit --conv`: esc335 wrote them
  from the game shapes. Nothing to fix there.
- A volatile read-modify-write sink (`g_tagSink += (int)this + (int)other;`) takes EAX as its scratch at entry,
  so LTCG moves the register params up to ECX/EDX. A plain store to a distinct sink, or reads through the
  pointers (`g_x = (int)(rects->x + colour->x + origin->x) + count;`, render_010.fold.cpp's form), gives the
  game's EAX/ECX: vehicle_012 CRaceProgress::EitherMet 0x1941C0, CScoreCombo::CurrentEvent 0x19A030,
  Draw2DFlatRects 0x1C75C0 all SAME, 0x18EA50 282 -> 276 (harness/vehicle/vehicle_012.tag.cpp).
- A game callee that never writes a register param does not save it (CVehicleModelSet::UpdateLights 0x18BF70:
  this=ESI, no `push esi`). A stand-in doing `(int)this + 4` writes the register and pushes it; write member
  reads after the calls instead. With the player param loaded at entry this gave EDI (0x1AE340 242 -> 233);
  storing player after the calls gave the game's ESI but 249: keep the better one.
- A `__stdcall` stand-in without PIN_FUNC is still re-conventioned by LTCG: Func_110280 came out bank=EAX until
  CONV_STACK(bank) (0x1A9C50 215 -> 209, 0x1AE340 -> 233 with UpdateLights and DrawResultTags).
- Non-monotone again (esc356): CEnvironment::Update 0x188D70 as a copy of its src body gave the game's this=EBX
  but CB3World::Update 0x1AA720 181 -> 205; UpdateViewBlock unpinned was inlined into a far-off draft (neutral).
- CFlowTimer::Start 0x15D090 (race_003.drv.cpp): copying the game opening (five stores, switch on mode, this read
  after a call) moved mode ECX -> EAX and `this` to ESI (0x167150 125 -> 120); i170 stays EDX (game ECX) with
  `__asm mov edx` dead asm and an edx:eax-returning call both neutral.
- standinaudit attribution: a placeholder name with an address suffix (`Func_2A140`) now maps to that address
  before prose addresses in the comment line above it (modec.v02.standins.h cited callers 0x27DE0, ...);
  tools/test_standinaudit.py test_hex_suffix_name_beats_prose_caller.

## constset.py, constdiff.py, deadscan.py, driftnotes.py: constant, dead-copy and drift leads (esc349/esc345, tools in esc360)

esc349 audited the decompdecomp-imported bodies with three scratch scripts; esc360 made them committed, read-only
tools (paths through tools/repo_paths.py, tests in tools/test_constscan.py) and rewrote esc345's drift script.

- `tools/constset.py [VA ..] [--tu S] [--vas-from F.json]`: per NONMATCHING function, the float values its float
  instructions read from absolute addresses, game (.rdata 0x380000-0x3B2360 only) vs our last harness build
  (read-only DLL sections), as value multisets regardless of alignment -> build/reports/constset.tsv
  (game_only / ours_only / count_diff). It is a lead list, not a bug list: of esc349's 31 rows on the imported
  set none was a bug (inlined helpers carry their own constants, `c/128` compiles to `*0.0078125` where the game
  divides by a 128 splat (0x367C0), a `.data` g_k global holds the same value (0x154800)). Rows go stale as
  sources change (esc351: the vehicle/surfaces rows were from old builds): re-run it on current builds first.
  2026-11-03 tree-wide: 125 functions (~1 s, no compile).
- `tools/constdiff.py <rev> [..] | --revs-file F [--va ..] [--changed-only]`: for each FUNCTION body a commit
  changed, float literals / g_k<addr> pool values / integer literals before vs after (git history only). Use it
  after an import or a large rewrite to see whether a constant was dropped (esc349's 35 import commits: 165 bodies
  with a changed constant set, e.g. 0x169D70's dropped AbsInt, restored in esc345; 0xFF270/0x103660 moved 65536 and
  1/65536 between each other).
- `tools/deadscan.py [tu-substr ..] [--va ..] [--kinds all]`: text heuristics for DEAD-COPY (a struct local only
  ever stored into: the 0x2F380 / 0x35A80 behaviour bugs), TAIL-STORE (last use is a member store), BOOLIDX
  (`[(bool)3]`, 0x10EFB0) and, with `--kinds all`, UNUSED. Most rows are fine: 0x135350 (the game copies too,
  rep movsd 0x135462), 0x3D690 (the address escapes), 0x313E0 (a deliberate named store), 0x163630 (Hermite: the
  dead copy is what MATCHes, see its PORT note). 2026-11-03: 8 DEAD-COPY, 9 TAIL-STORE, 0 BOOLIDX.
- `tools/driftnotes.py [--min 5] [--scores F] [--all] [-v]`: NONMATCHING functions whose scores.tsv score is
  worse than the LATEST score their own annotation records. The esc345 script took the minimum of every number
  after `best` or `->` in the annotation and the description below it, so 49 rows were mostly false: a state
  sequence in the description (`0 -> 1 -> 2 -> 4`, 0x175B10), diff-line counts (`diff lines 317 -> 309`, 0xD0890;
  `3401 -> 3372 diff lines`, 0x1434E0), another function's score (`0x15F10 559 -> 557`, `Func_166DA0 costs it
  31 -> 54`), never-landed variants (`measured with /DXBL_POLLAUTH_DRAFT ...: 244 -> 85`, 0x96520; `best score 0
  with header change`, 0x340E0), an older best superseded by a later note (0x509B0 `best score 7` then `(score
  15)`), and above all a scores.tsv older than the note (the escalation that wrote `74 -> 28` ran after the
  scoring run). Now: only the NONMATCHING parenthetical is read; the latest event wins (highest escNNN tag before
  it, then position: notes are sometimes prepended, `(NONMATCHING esc344 68 -> 10: ... best score 68)` 0x53A10);
  unit words, other addresses and unlanded-variant words (would, if, /D, reverted, worse, lost, instead, costs) in
  the same `;` clause drop an event; functions whose TU (src + harness files) is newer than the scores file are
  skipped (`--all` shows them as STALE) and MATCHes too. On 2026-11-03 against the 2026-11-02 18:43 scores.tsv all
  31 remaining rows were STALE (0 live); against the ai/ part of the running scoreall (`--scores
  build/scoreall_partial.json`) 0 rows. Cannot tell: a best measured against a stand-in later made faithful
  (esc345: such a best doesn't count) or a never-landed variant described without one of the marker words.

## esc367: drift list triage; the opaque 1.0 pool read g_k3B168C[0] (2026-11-03)

Of the 11 functions driftnotes/scores.tsv listed as worse than their note, re-measuring and `scorebisect.py` found:
- 5 stale scores.tsv rows (copied from the 11-02 run): 0x80290, 0x7C210, 0xA16E0, 0xE7A70, 0xE8A70 were at their notes.
- 2 old-metric notes: scorebisect's good commit scored the same as HEAD (0x1645A0 104 at b2727769, whose note's
  "154 -> 44" were diff-line counts; 0x4F220 113 at eeaa4bb3, the wave-4 "103 -> 80").
- 2 bests measured against stand-ins later made faithful: 0x182920 206 -> 213 at 2c80462e (esc248's leaf
  CTrail::AddPoint 0x365D0, opaque call removed; xmmclobber shows no clobber-set difference), 0xE68F0 130 -> 145 at
  e92ec5c5 (esc242's dst=EAX IntToWStr).
- 1 documented trade: 0x113890 68 -> 74 at 2d6a0f27 (esc348; 0x114730 192 -> 159).
- 1 real drift: 0xE6320 182 -> 262 at e92ec5c5. esc240/esc242's decompdecomp bodies read 1.0 through the incomplete
  array `g_k3B168C[0]` (include/core/rdataconst.h; needed by SetupVehicleIcon 0xF9320). In C_vt_003AB500 the literal
  is better everywhere: `const float one = 1.0f` in 0xE6320 (221 -> 182), 0xE5570 (404 -> 378), 0xE7A70 (43 -> 41),
  FeAddChildRow's six stores (0xE68F0 145 -> 120), TU 3118 -> 3026, 44 MATCH kept. In other TUs the swap was neutral
  (players 0x15BD10, corona 0x17FFF0) or worse (C_vt_003B1108 0x109BB0 42 -> 43), so it is per function: the opaque
  read keeps the load where the source puts it (useful when the game reloads it late, 0xF9320), the literal lets
  LTCG hoist and share it. Every other g_k3B168C use is in a MATCHing function.

## esc368: shared result slot = out-pointer callee (2026-11-03)

- **Symptom.** A function making two calls to a struct-returning callee (hidden slot in EAX) has a frame one struct
  smaller in the game, and both calls pass the same `lea eax,[esp+k]` slot; ours gives the second call a new slot
  (CInertiaView::Init 0x121EB0: frame 0x9c vs 0xcc; CVehicle::Func_109190: 0x98 vs 0xc8). VC7.1 never shares the
  temporaries of two by-value returns, and a named `t = F(..)` adds a temp + copy (31-54 in earlier tries).
- **Cause.** The callee is an out-pointer API like RwMatrixMultiply: `CMat3 *Mat3Mul(CMat3 *out, const CMat3 &a,
  const CMat3 &b)` (out=EAX, a=EDX, b on the stack, returns out). The caller passes one named `t` to both calls and
  reads the result through the returned pointer (`m_world = *Mat3Mul(&t, m_local, rt)`: the game's `movaps xmm0,[eax]`
  copies after the call). Sites that read the result from the stack keep `CMat3 t; Mat3Mul(&t, ..); x = t;`
  (the old `CMat3 t = Mat3Mul(..)` code, same bytes: ResetPartRecord 0x121D70 and 0x109D20-style sites kept MATCH).
- **Callee body.** The game's 0x109040 builds a local and copies it out with `rep movsd` (implicit struct copy).
  `*out = result` through CMat3's member operator= let the compiler promote `result` to registers (MATCH -> 89);
  `memcpy(out, &result, sizeof(CMat3))` keeps the MATCH.
- **Results.** 0x121EB0 6 -> MATCH (plus routing the row[2].x zero store through the second pointer copy `row2`,
  which puts the b store before it), 0x109190 10 -> 6, 0x10A490 135 -> 133 (`t = *Mat3Mul(&tmp, d, rt); w =
  *Mat3Mul(&tmp, r, t);` with one shared tmp; writing straight into t/w 199). 0x109560 keeps its t/t2 form (a shared
  t there 6 -> 251). traffic/C_vt_003B1188 17 -> 18 MATCH, vehicle/C_vt_003B1108 24 kept.
- **Look for it elsewhere.** Any NONMATCHING caller whose game frame is exactly one returned struct smaller and
  whose calls share one hidden slot (`retslot.py` "eax" reads after the call fit the out-pointer form too).

## esc370: read-only callees keep the caller's loads across the call (2026-11-03)

- **Symptom.** CPlayerCar::FUN_10EFB0 0x10EFB0 (score 15): the game loads `m_matrix` into EDI, passes
  `lea eax,[edi+0x30]` to WorldSectionAt 0x1AD4A0 and later reads `[edi+0x30]`; ours CSE'd the address
  `&mat->row[3]` into EDI. More than 30 source forms (notes of four agents, plus `_mm_sub_ps`, by-value row,
  char-pointer argument casts in esc370) all stayed at 15 or got worse; re-reading `m_matrix` after the call: 61.
- **Cause.** The game's WorldSectionAt (src/debug/entitymgr.cpp) only reads memory (it calls BlockContains, which
  only reads too). LTCG sees that, so a `m_matrix` load after the call is CSE'd with the one before it. The CSE
  comes too late to merge the two `+0x30` address computations, so the argument keeps its own `lea` and the
  second use folds `[edi+0x30]`. The harness stand-in wrote memory (`g_clob(...)`), so the re-read had to reload.
- **Fix.** A read-only stand-in (`if (!stream[0x44]) return -1; ... if (pos->x < b[0] && b[2] < pos->z) return slot;`,
  no stores, no opaque calls), and the source reads `m_matrix` again after the call:
  `if (0 > WorldSectionAt(&g_worldStreams[0], &m_matrix->row[3])) return false; ... CMatrix *mat = m_matrix;`.
  MATCH; vehicle_005 12/13 -> 13/13, no other score changed.
- **Elsewhere.** WorldSectionAt stand-ins that wrote memory also sat in audio_022 (caller 0x155FD0 170) and
  race_001 (0x1659A0 1206): read-only there is neutral (kept as the faithful form). playercarrumble and vehicle_001
  already had read-only stand-ins. Other candidates: any stand-in whose game function has no stores and only
  read-only callees (hash/lookup/test functions: ValueDBMakeKey, BlockContains, Find-style searches) while its
  NONMATCHING caller reloads, or fails to keep, a member or global across the call. standinaudit `--leaf` does not
  check this yet (a "READ-ONLY game callee, writing stand-in" class would be the tool version).

## esc372: rocallee.py (read-only callee audit) and what read-only stand-ins are worth (2026-11-03)

- **Tool.** `python tools/rocallee.py [--tu S ..] [--va 0x.. ..] [--callee 0x.. ..] [--all]` (static, ~10 s
  tree-wide; tests `tools/test_rocallee.py`, 20). For every NONMATCHING function with a harness build it pairs the
  game's direct callees with ours (xmmclobber's pairing: name, then order) and decides per side whether the callee
  writes memory, transitively: a store not based on esp / a frame ebp / a register loaded by `lea r,[esp+k]` is a
  write; so is an indirect call, a callee outside the LTCG regions, a *.nogl.cpp / support.lib / crt_ function on
  our side, or a cycle. Compiler-emitted CRT helpers (`_ftol2`, `_CI*`, `_all*`/`_aull*`) count as pure. Statuses:
  READONLY-WRITES (game read-only, ours writes: the esc370 kind), WRITES-READONLY (the reverse). Column
  `reloads_game/ours` counts kept-address loads (absolute or callee-saved base, no index) read in the 24
  instructions before a call to the callee and read again after it; `!` marks rows where ours reloads more across a
  READONLY-WRITES callee (or fewer across a WRITES-READONLY one). Function ends come from the vetted start list, not
  Ghidra's sizes (functions.csv gives 0x1C0680 UiListExtent 80 bytes of 0x110 and hid its out-pointer stores;
  xmmclobber.py uses those sizes as end hints and may have the same blind spot).
- **First run** (953 NONMATCHING functions): READONLY-WRITES 87, WRITES-READONLY 24, SAME-RO 232, SAME-W 3292.
  Only 2 READONLY-WRITES rows carry `!`, both bad pairings (0x125CF0 against an unresolved 0x10000000 call,
  HudFontTextWidth paired with Func_D1830). Almost every row has equal reload counts: the caller has nothing to
  keep across the call, so the stand-in's write is invisible to it.
- **Measured** (harness `--score all` on the TU, A/B with a `/D` knob):
  - neutral: flow_003 (all nine read-only callees as copies of their matched bodies: NextList0-6, FindGoalSlot,
    FindCarOfClass, GetCarId; 0x64BD0/0x655A0/0x65BF0 stay 15, a register choice), statkeys FindTrackIndex
    (0xB4B10 3), playercarrumble TimeSinceMarkC (0x117F90 14), C_vt_003A93D0 FindVehicleIndex (0x15A790 12),
    race_003 CFlowTimer::Elapsed with a store-free ECX pin (0x167BF0 19), hud_001 CTexDict::Find with a sink
    store (0x4F020 115);
  - worse: physics_002 SignedAngleAbout read-only (0x129D00 37 -> 95, and four MATCHes lost: 0x129FF0, 0x12B280,
    0x12BEB0 1 -> 9, 0x12D310), worldstream RacerSection read-only (0x19CF20 62 -> 79). Both made-up read-only
    bodies changed the stand-in's register convention: that, not the read-only property, is what moved the callers;
  - mixed: physics_002 CRandom::Float as the matched writing body (0x12C860 1021 -> 1017, 0x12E4D0 654 -> 657);
  - better: race_003 AcquireSlot 0x160690 (game writes the slot and calls 0x160840; our leaf was read-only): one
    sink store, 0x1674B0 494 -> 493.
- **Rule.** Fix a stand-in's read/write property only when the caller shows the signature (a load the game keeps
  across the call that ours reloads, or the reverse: rocallee's `!`, or esc370's CSE'd address), and only with a
  body that keeps the stand-in's current convention (check with `standinaudit --conv` afterwards). As a blanket
  change it is neutral at best: 11 measured, 1 marginal gain.

## esc374: a "void" function's constant in EAX is its return value; float params of stand-ins (2026-11-03)

- **Return value.** CEventRequest::Reset 0x5E6C0 stores one zero constant and one constant 1 everywhere. The game
  keeps 0 in EDX and 1 in EAX (`mov eax,1; mov [ecx+0x20],eax; ... mov byte [ecx+0x171],al`); every void
  source form gave 0=EAX, 1=EDX (89 after a dozen forms: one/zero locals, bool field stores). The 1 is in EAX
  because it is the return value: `bool Reset()` ending `return true;` gives 0=EDX/1=EAX (89 -> 20), and the
  rest was store order in one loop (20 -> MATCH). The only caller (0x14760 CB3FrontEnd::Reset) ignores the
  result, so nothing at the call site shows it. Signature: a function whose callers never read EAX, where a
  constant the body also stores sits in EAX up to the `ret`. Declaration, src and the feloadtask stand-in
  changed together (the caller still MATCHes).
- **Float param of a stand-in via a float sink.** The OnlineTermsShow 0xA52F0 driver's SetHelp stand-in wrote
  `g_onlSink[22] = (int)width` after its CVec2: width stayed a stack push (`push 0x42a00000`; game `movss
  xmm0,[0x3b17e4]`). Storing it to a float global as the FIRST statement, before the CVec2 (the form
  C_vt_003ABE74.activate.cpp already had), gives XMM0: 89 -> 80. The rest was source: a text-heap pointer read
  into a local, its member store after the screen globals (`text = g_feTextHeap; g_feTextHeap += 0x12; ...;
  m_04 = text`, 80 -> 14), and the tail stores in the game's order (14 -> MATCH).
- **Dead spill residue (not confirmed).** InitSpriteView 0x1C6660 spills `totalSize - poolBytes` into a dead
  argument slot and never reads it. Passing it as an extra argument the callee ignores (a dead-argument
  residue) does not reproduce it: LTCG drops the argument, the computation and totalSize itself, and changes
  the convention (90 -> 107).

## esc376: a guarded int-returning accessor widens the compare and re-weights registers (2026-11-03)

- **GetRegionCourseStatus 0x158400 (94 -> MATCH).** The game reads the profile's per-event result with
  `movsx eax, byte [esi+ebp+0x386]; test eax,eax; jg`, keeps `profile` in EBP and spills `best` to a stack
  slot. Ours (a `signed char &` accessor, or an `int` one without a guard) compared the byte (`test al,al`),
  put `best` in EBX and reloaded `profile` from the stack at each use. The matching form is the MATCHing
  sibling's accessor, C_vt_003AB4D0's ProfileEntryState (0xD80E0): `static __forceinline int
  EventResult(profile, e) { if (e == -1) return 3; return ((signed char *)profile)[0x386 + e]; }`, used for
  both tests (`!(r > 0)` and `r != 3`), replacing the separate `HasWonEvent` (with its own -1 test) and the
  explicit `e != -1 &&`. The guard's -1 test threads into IsEventLocked's (the game's `cmp esi,-1; je won`
  ahead of the lock test), the int return keeps the compare at 32 bits, and the changed use weights move
  `profile` into EBP: 94 -> 23. The last 23 were the compare spelling: `r < 1` gives `cmp eax,1; jge`,
  `!(r > 0)` gives `test eax,eax; jg`; swapping the arms instead (won arm first) reorders the blocks (110).
- **Negative results, recorded so they are not repeated:**
  - 0x111750 as a `CEntityTable` member (`this` = mgr, declared last by R9) builds exactly as the
    `__stdcall (racer, mgr, other, zero)` free function: racer still on the stack, table in EDI (93). The
    game's tail store order (the g_slotPairs store before the g_flowCars load) is worse (100).
  - 0xCE080: `Func_CF0D0(yes, m_page.type, m_page.index = 8)` (an assignment expression as the argument)
    builds the same as a store plus a read (96); MSVC forwards the constant either way. The game's third arm
    forwards the shared constant 1 from EAX (`mov edx,eax`) while arms 1/2 store the immediate and reload it,
    so the forwarded value has to be in a register already.
  - 0xE3980 (93 -> 90): `int rowLayer = layer + 1;` declared before the count guard gives the game's early
    `lea eax,[edi+1]`, but ours still hoists `rowLayer*16 + 4` where the game hoists only `rowLayer*16` (its
    `lea esi,[esi+edx+4]` in the loop). A local FreeInline copy computing the layer through a pointer helper,
    or with an unsigned layer, does not change it. The same unfolded `+k` shows in 0xF0910 (C_vt_003AB4C8).

## esc375: an aligned grand-caller behind a "wrong" stand-in register, duplicated tails, kept dead stores (2026-11-03)

Report build/reports/esc375.txt. 2 MATCH (0x7B7C0, 0xA2640), 0x14E510 88 -> 6, 0x14B600 150 -> 8,
0x14DDF0 427 -> 329, 0x81140 cause found (harness-only).

- **A stand-in register that no body fixes = an aligned ancestor (esc57).** FindSound 0x1C9E50 (game: this=EAX,
  id=EBX, flags pushed, ret 4) came out id=EDI with audio_015's own stand-in body and id on the stack with the
  shared real-shaped body; esc374 and earlier sessions tried body shapes (after-loop uses, the esc328 recipe:
  id went to the stack). The shared body's allocation already put id in EBX (`push ebx; mov ebx,[esp+8]`):
  only the register-PARAM decision was missing, the esc57 signature. The ancestor was 0x14E960 (its own
  `CVec4 pos` copy) calling 0x14E510, which calls FindSound. Removing the driver's call to 0x14E960 does NOT
  test this (the target is still compiled and still an ancestor in the call graph): use the esc44 wrapper.
  `static __forceinline void CueStart(ta, idx, pos, t) { ta->Func_14E510(idx, pos, 0, t); }` in 0x14E960 gave
  FindSound its exact game convention; the wrapper also freed 0x14E510's `this` from the R11 limit (it went to
  EDX and cost 0x14E960 its MATCH: 167), so `CONV_STACK_THIS()` in 0x14E510 keeps the game's this-on-the-stack
  (esc66's pin). Result: 0x14E960 still MATCH, 0x14E510 88 -> 8, 0x14DDF0 427 -> 329.
- **Constant registers are counted before tails merge (0x7B7C0 MATCH).** The game keeps 0 in EBX and 4 in EDI
  through a screen poll (`sub eax,edi` switch, `mov [phase],edi`, `cmp byte [x],bl`); the source's single
  fall-through tail had too few uses. Writing the back-out tail twice (default arm `if (MenuBack) BackOut();`
  and `case 5: BackOut();`, BackOut a forceinline helper) doubles the counted uses and LTCG still merges the two
  identical tails into one. Three copies (also in case 4) did not merge (87).
- **A dead store the game keeps = two expression trees for one address (0x14B600 162 -> 8).** The game stores
  the 0x520/0x524 seed pair twice (`0x02B9D6F8:FD462907`, then `0x24B04:FFFDB4FB`), high word first. Plain
  Fld stores (or a u64 store) lose the first pair to dead-store elimination; the first pair through
  `int *seed = &Fld<int>(this, 0x520); seed[1] = hi; seed[0] = lo;` and the second through Fld keeps both
  (both pairs through `seed`: dropped again, 71). Same family as esc314/esc332: MSVC only folds what it sees
  as the same expression. The 0x514/0x518 zero with its own `xor edx,edx` was esc222's 8-byte loop clear.
- **Float multiply chains: a local fixes the operand order (0x14E510 8 -> 6).** The game multiplies
  `(float)u * g_breakerRandScale * m[0x7B0] * level` in that order; ours multiplied [0x7B0] first whatever the
  source order. `float r = (float)(unsigned)m_randA * g_breakerRandScale;` then `r * m7B0 * level` gives the
  game's order. Not general: the same split in BoostFlameSide0 0x496E0 (`span = (g*2+1)*inv9; step = span*sx`)
  went 90 -> 110 (reverted).
- **Out-of-line operator= per site (0xA2640 MATCH).** The game's SetRowLabel calls CVec4::operator= 0x116A0
  for four colour copies and expands two, while its inlined copy in RebuildList 0xA3460 expands all of them.
  The four go through the existing inline_depth(0) wrapper OnlineCopyColour, now `__forceinline` (a plain
  `static inline` left one site as an out-of-line OnlineCopyColour call: 17); RebuildList's constant-false call
  is written out with plain copies (LobbySetRowLabelOff), else 0xA3460 399 -> 467.
- **0x81140 (harness-only).** Without the Play stand-in's ALIGN_NEED, Slot0 MATCHes but Func_81320 realigns
  itself; in our link 0x81320 is aligned only when Slot0 aligns too, although Show 0x81090 (aligned, pads)
  is its other caller. The game's Slot0 (vtable-only) neither aligns nor realigns while 0x81320 keeps its pad.
  A vtable-free driver (storage alias + `g_screen.C_vt_003AC03C::Slot0()`) gives the game's frame but
  this=ESI direct (28). Open: a way to give a vtable-only target the game's ECX without the vtable.

## esc377: index a global array at each use; re-derive a pointer after an opaque copy (2026-11-03)

- **Global array element: index, don't take a pointer.** ApplyCarPose 0x1014F0 read two fields of one
  traffic driver: the game addresses each access as `[id*0x180 + abs+off]` (`test byte [edx+0x626124],2`,
  `mov ebx,[edx+0x62611C]`), ours materialised the element once (`add eax,0x...; test [eax+0x174]`) from
  `CB3TrafficVehicle *d = &g_trafficDrivers[id]; d->m_174 ... d->m_16c`. Writing
  `g_trafficDrivers[id].m_174` / `.m_16c` at each use: 66 -> 39 (the register allocation of the whole body
  followed). Signature: the game's displacement is the array's absolute address plus the field offset; ours
  has an `add reg, imm32` and small displacements.
- **A pointer the game recomputes after a copy call.** Same function: the ring slot is written with an
  out-of-line operator= (0x101700), then used again for Func_FFDD0. The game computes `&rings[count]` for the
  copy (into EAX), reloads count after the call and recomputes the pointer into EBX; ours kept one `ring`
  pointer in EBX across the call. Source: `rings[count] = pair;` then `SMatPair *ring = &rings[count];
  count += 1;` (96 -> 66).
- **Repeated guards are separate if-chains.** Func_E0740 0xE0740 tests `entry == -1` twice (status, then
  locked, each with its own isVehicle branch); one merged if/else chain assigning both is 272, two chains 255.
- **Stores through the argument pointer.** Func_77DC0 0x77DC0 stores the list's pos and count through EDI,
  the register it pushes as Setup's list argument: a `CFeListPos *list = &v->list;` local used for the stores
  and the call (96 -> 83).
- **Negative results.** The (layer<<4)+4 hoist family (0xEEFD0, 0xE3980, 0xF0910, 0xEE490): grouping the list
  pointer as `(char *)&m_layers->blocks + layer * 16` still hoists the +4 (0xEEFD0 14 -> 16). CMatrix::Rotation
  0x11900: the scalar of `(...) * t` through a by-value helper param (so its slot outlives the 1.0f copy): identical.
  Open 0xB9620 and DrawFeButtonSprite 0xF2220 share a layout signature: same frame (sub esp,0x44, and esp,-16),
  but the game's lowest local slot is 8 higher (0x18 vs 0x10) as if an untouched 8-byte slot sat at the bottom.
  In 0xB9620, declaring the aligned colour at function scope fixes the spills but grows the frame to 0x54 (61,
  not kept); per-case V2 locals 76 (not kept); a dead `V2 pad` is removed entirely. 0x77DC0 also has a dead
  `mov al,[0x57BD1E]` (the only read of that byte in the XBE) before Func_D4700's pushes: an argument LTCG
  dropped, not reproduced.

## esc378: "the game never uses its bottom 8 stack bytes" = we have 8 bytes of locals too many (2026-11-03)

esc377's signature (same `sub esp,0x44` + `and esp,-16`, but every game local 8 higher than ours and the game's
lowest slot 0x18 where ours is 0x10) is NOT an untouched game slot. MSVC rounds the local area so ESP is
16-aligned after the register pushes; a function whose live locals need 8 bytes fewer gets the same frame with 8
more bytes of padding at the bottom (with three pushes: locals start at [esp+0xC]; game 0x18..0x50 = 0x38 bytes
used, ours 0x10..0x50 = 0x40). So find the 8 bytes OUR function keeps live that the game shares:

- an address-taken array/struct at function scope that the game overlaps with earlier operator temps: declare it
  in an inner block after the math that feeds it. DrawFeButtonSprite 0xF2220: `CVec2 corners[2]` in a block
  after the inset math lets the game's operator return temps at 0x18/0x1C share corners' slot (97 -> 34); then
  `(diff * scaled) * 0.5f` (the first-loaded operand takes the lower slot, 0x28) 34 -> 17.
- a duplicate local the game reuses: Open 0xB9620's marker sprite stores (0,0) into pos's slot again, so a
  separate `mpos` was the 8 extra bytes (98 -> 64). Making every V2 case-local instead (104) shifts everything 8
  LOWER again: the function-scope trio is real.
- SUiPanel::Init 0x1C0520 (ext at the game's lowest slot [esp+8], ours [esp+0x10]): the game's `off` lives in
  memory because it goes through the CVec2 operators (`CVec2 off = *scale * ext; m_origin = *origin - off;`, not
  component constructors); with m_count/m_list before the inv divides and the clock's tickTime after m_newRate,
  92 -> 8.

Check: count the bytes between the frame's local base ([esp + 4*pushes]) and the lowest slot on each side; the
side with the larger gap uses fewer bytes. Negative results: MSVC does not lay out a scope's V2 locals in
declaration order (0xB9620 case 3/6 orders: identical); an aligned local at function scope grows the frame
(0x44 -> 0x54); renaming the args of one call (pos/pivot) changes nothing. 0x14E510's last 6 points (m_randA
store one instruction later) did not move with: level after the rand step, a one-expression rand step,
ClampF inlined into level.

## esc379: which asm Lerp form, GPR CVec4 copies, an if/else of two constants that hoists calls (2026-11-03)

**The asm Lerp form follows the call site.** core/vec4.h's Lerp goes through `pa`/`pb` pointer locals (the HUD
form: both addresses spilled to stack slots and reloaded). game/game_010.cpp's LerpDirect names the reference
parameters directly in the asm. When `a` is `seg->from` at offset 0 of a stack parameter, the direct form makes
`mov esi, a` read the parameter's own slot (`mov esi,[ebp+8]`) and spills only b's computed address (`seg+0x10`,
stored to a slot shared with a dead local). The pointer-local form adds one dword slot, which in an aligned frame
costs 16 bytes and moves every CVec4 slot. Sign in the game: `mov reg,[ebp+8]` twice around the Lerp, once for
`add reg,0x10` (b) and once straight into ESI. math_001 (one static LerpDirect, four call sites):
- CastSegmentMesh 0x1B26F0: frame 0xf4 -> 0xe4, as in the game; 101 -> 108 on its own (slots reshuffled), 55 with the copy fix below;
- CastSegmentFloatMeshNearest 0x1B1370 211 -> 190, CastSegmentFloatMesh 0x1B1780 518 -> 459, 0x1B24A0 105 -> 94
  (all three had the "unsolved slot layout" note).
Other TUs that call Lerp with a stack-parameter operand and have a slot-layout note are worth the same swap.

**A CVec4 copied with four GPR dword moves.** 0x1B26F0 copies the Lerp result into the hit block with
`mov ecx,[t+4]; mov eax,[t]; mov edx,[t+8]; ... mov [d+4],ecx; mov [d],eax; mov eax,[t+0xc]; ...`. Results:
`memcpy(&h.point, &point, sizeof(CVec4))` 108 -> 55; a `struct { int d[4]; }` copy: also 55 (same code);
memberwise `h.point.x = point.x; ...` 125; CVec4::operator= (movaps) 101. Copying the result straight from
the Lerp (`h.point = LerpDirect(...)` after the normal) 177. The out->point copies in 0x1B1370/0x1B24A0 did not
change with memcpy (those games use movaps there), so decide per site from the game's copy instructions.

**An if/else of two constants into one member is if-converted, and that changes the enclosing if.**
COnlineScreen3ABE04::Activate 0x977D0: `if (m_mode == 0) m_list.count = 7; else m_list.count = 8;` became
`xor ebx,ebx; cmp; setne bl; add ebx,7`. With the else arm now one basic block, the identical `SetHelp(&help,
80.0f, &help.list, 0)` calls of both arms of the outer `if (m_mode == 1)` had their argument pushes (and the
XMM0 load) hoisted above the outer test, which in turn put a zero in EDX. The game keeps a branch diamond for the
7/8 store and the pushes per arm. `short count = 8; if (m_mode == 0) count = 7; m_list.count = count;` brings
both back (102 -> 93). Did not help: storing one arm through a `CFeListPos *` local (102).

Negative results: 0x1ADA40's DrawCubeBlocks inner loop (the game reloads the block pointer and counts after the
`counts[type] != 0` test, in all four inner loops of 0x1ADD60 too; ours CSEs counts into EBX and spills an
induction variable): unsigned test, `bool all` local, `m` local (115), a forceinline helper taking blk/type/all
(101 each). 0x100950: NetStampOf(now) wrap helper 99 (no change), stamp-before-type 100. 0x102610: a hoisted
m_numPlayers local (the game's `mov edi,[count]`) 105, since sp still lands in EAX instead of EBP.

## esc380: asm that names a parameter pins it to the stack; the out-of-line Lerp's convention (2026-11-03)

**Site census.** build/agent_esc380/allsites.py finds every inlined asm Lerp in the game (`movaps xmm0,[edi];
subps xmm0,[esi]`, 109 sites) and classifies the two loads before it: 94 SLOT/SLOT, 7 a=PARAM b=SLOT
(`mov esi,[ebp+N]`), 5 a=SLOT b=IMM, 2 a=PARAM b=IMM, 1 PARAM/PARAM (the out-of-line copy 0x340E0). A PARAM or
IMM operand rules out vec4.h's pointer-local Lerp (it always spills, even constant globals: the HUD MATCHes);
it is the direct form (LerpDirect: math_001, game_010, now C_vt_003AB368 0x4A740 588 -> 583), except 0xE8A70,
whose `a` is a constant global yet spilled while `b` is an immediate: a third form, LerpSpillA (`const CVec4
*pa = &a; mov esi, pa; mov edi, b`, file-local in C_vt_003AB500). SLOT/SLOT sites (two computed addresses)
look the same in both forms. All other NONMATCHING Lerp users in src/ are SLOT/SLOT in the game; game_010
0x5B670/0x5C380 (lines 160/162), hud_012 0x57FA0, C_vt_003AB530 0xC6720, render_007 0x34130, hud_010 0x542D0
call the out-of-line 0x340E0 instead. DrawScrapes 0x453F0 (not in src/ yet) has an a=PARAM site at 0x4567C.

**Why 0x340E0 takes a and b on the stack.** Our COMDAT copy of vec4.h's Lerp took `a` in ECX (or `b`, when
only `a` was pinned), so every caller's push sequence differed. Two ways to force the stack:
- escaping `&Lerp` in a driver: true cdecl, the caller also pushes the result slot (0xE8A70 20 -> 19, wrong shape);
- inline asm naming the parameters: `if (0) { __asm mov eax, a }` and the same for `b` (CONV_STACK_ASM's form)
  in vec4.h's Lerp: stack a/b and the result slot still in EAX, which is the game's shape. 0xE8A70 20 -> MATCH.
So the game's stack parameters come from asm that reads them, which agrees with the direct form matching the
copy's body (render_007 note, sv57_02). The copy itself goes 19 -> 22: pinned parameters are no longer
coalesced with pa/pb (`mov ecx,[ebp+0xc]; mov edx,[ebp+8]` + two stores before the asm); the game reads the
slots straight into ESI/EDI. A pointer-parameter LerpP behind the reference Lerp (asm names its own pointer
params) lost hud_007 0x51970's MATCH (164) and made 0xE8A70 97: not the game's form either.

A/B of the pin (harness --score all, same tree, only vec4.h toggled): 0xE8A70 20 -> 0, 0x542D0 261 -> 231,
0x34130 1776 -> 1754, 0x5B670 1866 -> 1842, 0x57FA0 344 -> 339, 0xC6720 2213 -> 2205; worse: 0xC24E0 47 -> 97
(every local one slot lower), 0x170260 211 -> 233, 0x5C380 611 -> 621, 0x58F80 1282 -> 1287, 0x340E0 19 -> 22;
net -19 and one MATCH. progress.py over all 25 TUs that expand Lerp: no MATCH lost. Open: a form that both pins
and coalesces (the game's 0x340E0) without folding the inlined HUD constants.

## esc381: a lerp written out vs LerpF, a second seed pointer, per-arm format calls (2026-11-03)

**A store that sits one slot late behind an x87 multiply: the lerp is maths.h's LerpF.** CTrackAudio::Func_14E510
(0x14E510) stores the stepped generator `m_randA` after the level's `fmul [frac]`. Ours stored it before the fmul (2
"moved" rows, score 6). Three esc375/378 attempts on the generator step changed nothing. The fix is on the float
side: `float level = LerpF(a, b, frac);` (core/maths.h: `float d = (b - a) * t; return d + a;`, two statements)
in place of the written-out `(b - a) * frac + a`. It gives the same instructions, but the two-statement body moves the
integer store below the fmul: MATCH. The hand split `level = (b - a) * frac; level += a;` also MATCHes;
`a + (b - a) * frac` and a ClampF result local do not. So where a game function interleaves an integer store with
an x87/SSE lerp one slot differently from ours, and the source has an open-coded `(b - a) * t + a`, try LerpF
first. In the other direction, 0x150480 keeps its one-expression lerp and MATCHes, so this is not a blanket rewrite.

**Two dead-then-live store pairs to one member pair: one pointer per pair.** CAudioGame1150::Func_14B600 (0x14B600)
seeds the generator twice in a row (the first pair is dead, but the game keeps it; esc375 got it back by storing
the first pair through `int *seed`). The second pair through `Fld`, through the named members or as `unsigned`
always scheduled the bool-store `xor eax,eax` one pair early (8). A second pointer `int *seed2 = &t->m_randA;
seed2[1] = ..; seed2[0] = ..;` gives the game's order: 8 -> 1. The first pair through the members instead: 87.
This looks like an inlined two-statement seeding helper called twice. Left (1): CFeStreamVoice::Open's (0x1CB6C0) last
argument is EDI in the game and ESI in our stand-in. Two stand-in bodies (the real body's shape with `this` used
before and after the calls: c on the stack, 30; path kept live to the end: 2) were worse. The real body passes c on in EAX to 0x1CBD50,
so a real-body copy with stand-ins for its callees is the next step.

**A shared format call that drifted back in.** Func_615D0 (0x615D0, loadscreen.cpp): esc170 had measured per-arm
WStrFormat calls at 104. The source later went back to one shared call after `if (flagB) fmt = ..; else fmt = ..;`,
which hoists the common `fmt = block->m_04` above the branch (`mov ebx,[esi+4]` before the test). With
the later fixes in place, per-arm calls with a fmt local in each arm give 91 -> 60. The game pushes each arm's
arguments and cross-jumps into the shared `lea edi; xor ebx,ebx; push edi; call` tail. Left: fmt in EBX where
the game has EBP. No change from fmt at block or function scope, the WStrFormat1 wrapper, or a dst local (105).

**Commutative operand order is not the written order (0xF2220).** In DrawFeButtonSprite the second corner pair's
sums came out the same (17) with every written operand order (`size + pos`, `inset + pos`, a `const CVec2 &`
alias). Component constructors `CVec2(pos.x + inset.x, inset.y + pos.y)` fixed that pair's x order but flipped the
first pair's sum and the earlier `size * scale` product (28). So the emitted order of commutative SSE operands follows
something that covers the whole function (expression/value numbering), not the operands of one expression. Don't
spend variants on swapping `a + b` to `b + a`. Change which expressions exist instead.

**0x1C0520 (SUiPanel::Init).** The `m_list` store sinks below the two divides whenever it follows the `m_count`
store in the source (run/count/list 8, run/list/count 8, count/run/list 11). Stored before `m_running = true` it
stays in the store run, one slot early (7; same with count/list/run and list/count/run).

## esc382: real callee body plus stand-ins for its callees; a wrong pushed argument (2026-11-03)

**0x14B600 MATCH (audio_015).** The last difference was CFeStreamVoice::Open (0x1CB6C0): the game passes its
last argument `c` in EDI, our shaped stand-in took it in ESI (two more shaped bodies in esc381 scored 30 and 2).
The real body, reconstructed from the game's disassembly, went into harness/audio/audio_015.p314.cpp in two steps:
- The real body alone, its callees left undefined (unresolved member calls get the plain thiscall, this=ECX):
  c came in EDI, but `this` came in ESI where the game has EAX (0x14B600 22). The body keeps `this` in ESI
  across its calls, and nothing told LTCG that the callees want ESI.
- Adding stand-ins for the body's own callees with the game's conventions: 0x1CB5B0 and 0x1CBB50 (this=ESI,
  stack params, ret 8), 0x1CBBC0 (this=ESI, remaining=EAX, value on the stack, ret 4), 0x1CBD50 (this=ECX,
  a=EAX). Each this=ESI stand-in uses `this` before and after its opaque call (esc359). Open then took
  this=EAX, path=ECX, c=EDI: 0x14B600 MATCH, and 0x150E80 (another Open caller) 110 -> 22. audio_015
  `--score all` went from 39 to 40 matched, with no function worse.

So esc373's "copy the real body" works only when the body's own callees have their conventions too. Without
them, LTCG fits the body's registers around plain-thiscall calls, and the body's convention moves.

**0xCA3A0 (C_vt_003AB4C0) 102 -> 61: a behaviour bug.** The second `Func_CA700` call was `(1, false)`; the game
pushes `1` then `0`, so the call is `(0, true)`: pos 0, last = true (the right-hand money box). Both arguments
were wrong, and the diff showed only two `!i` push rows among 100 points of scheduling noise. The fix was worth
39 points by itself (shifted jump offsets, plus the `(two != 0) + 1` byte: test/setne/inc). Read the pushed
immediates of every call in a big diff before chasing scheduling.

Also measured, no gain: the text-heap bump `mov ecx,eax; add eax,0x20` (ours `lea`) is not decided by the
source form. `member = heap; heap += 16` reloads the global after the member store (66), a post-increment
through a 32-byte element pointer gives the same 66, and an in-place `h += 16` local gives the t0 code (61).
An AddChild that stores the size through n before the block advance moves the pos zeros after the size stores (104).

**0x164AD0 (race_001) stays 105.** The game reads the car-kind byte separately in each of the two guards (a
re-test of `live` between them, so the second read is not dominated by the first). Writing the kind test
inline in both guards, with an unsigned char second read, or as `if (live) {...}` then `live || !racer`, gives
129: our compiler hoists the load above the branch and CSEs it. A noinline LengthOf wrapper for the
out-of-line CVec4::Length gave the same 105.

**0x7CF30 (screens_017), analysis only.** The game merges (cross-jumps) state 10's prompt-bar tail into state
5's because `mov edx, imm` (D4700's `c`) comes before `push this` at both sites. Ours always pushes `this`
first, so the two tails differ at the `mov edx` and are not merged. The game itself orders these either way
(0x646A0: `push this` then `mov edx, esi`).

## esc383: the out-of-line Lerp is its own noinline function (2026-11-03)

**One header inline, two shapes.** The game's ~95 inlined asm Lerps spill both addresses to stack slots even for
constant globals. Only vec4.h's pointer-local form (`pa = &a; mov esi, pa`) does that; the direct form folds a
constant into `mov esi, imm` and loses 6 inlined MATCHes (esc175). The out-of-line copy 0x340E0 needs the
direct form instead: stack a/b, the result slot in EAX, and `mov esi,[ebp+8]; mov edi,[ebp+0xc]`.
- Plain pointer-local Lerp: LTCG passes `a` in ECX (19).
- esc380's dead `__asm mov eax, a/b` pin: stack a/b, but `a`/`b` are now asm-referenced, so pa/pb are separate
  memory locals copied from the slots (`mov ecx,[ebp+0xc]; mov edx,[ebp+8]` + two stores: 22). The pin also
  moved two inlined users one slot (0xC24E0 47 -> 97, 0x170260 211 -> 233).
- Fix: the 19 game call sites of 0x340E0 call `LerpCall`, an `inline __declspec(noinline)` copy of the direct
  form in vec4.h, and Lerp loses the pin. 0x340E0 MATCH (render_007's TARGET is now ?LerpCall@@...), 0xE8A70
  still MATCH, 0xC24E0 back to 47, 0x170260 211, 0x5C380 621 -> 615, 0x58F80 1287 -> 1282. 0x542D0, 0x34130,
  0x5B670, 0x57FA0 and 0xC6720 keep esc380's gains, because their call pushes depend only on the copy's
  convention. Harness --score all over the 27 TUs that expand Lerp, plus progress.py on 24 of them: no MATCH lost.
- Without noinline, VC inlines the smaller direct form at the call sites (0xE8A70 0 -> 97: sv23_05 saw the
  same when it changed the header). The game's out-of-line sites probably come from the inliner's budget in
  big callers; a separate noinline function is the source form we can reproduce.
- The driver stand-ins `Vec4LerpPlain` (carstats 0xC0960, C_vt_003AA0C4 0x15D340) had the same body and are
  now LerpCall calls (carstats score unchanged; 0x15D340 121).

**LTCG does not inline asm functions across modules.** Experiment: Lerp declared non-inline in a scratch
vec4.h (`/I` ahead of include/) and defined with the direct-form body in a separate /GL object. hud_007's
0x51970 then calls it out of line (255, 41 instructions missing). So the game's inlined copies did not come from
a non-inline definition that link-time code generation inlined.

**Leftovers measured (no change).** 0xC24E0: the first lerp loop's `st == 1` fold (ours folds COL(1)/COL(2)
into `lea esi,[ebx+0x80/0x90]`, the game computes `(st+7)<<4` from ESI) stays with `*sp == 1` in the test and
the indices (47), from/to references computed before the test (47), and `switch (st) { case 1: }` (45, `dec esi`
instead of `cmp esi,1`, still folded). 0x1014F0: Unpack's parameter order (tag, out2, msg, out1), which mirrors
the game's set-up order out1/msg/out2, emits the same code (39), and so does dropping the driver's second
Unpack call site. 0x615D0: swapping the flagB arms is 99 (was 60).

## esc384: unread aggregate params survive LTCG; float expressions get reassociated; a re-read member pointer (2026-11-03)

- **A pushed argument the callee never reads = an aggregate by-value parameter.** Both game callers of
  Func_197F90 (0x1987CE, 0x198B23) push a third argument (`push eax` ... `add esp,4`, caller-pop) that the body
  (regs EAX/ECX) never touches. With `int arg` LTCG drops the parameter and the push. With a one-int POD
  `struct SMeetArg { int v; }` passed by value it stays: the push and `add esp,4` come back and 0x197F90 still
  MATCHes (TradingPaintImpl 0x1987A0 105 -> 103; then a `char *combo = pa + 0x124` local whose +0x148 read
  is the game's 0x26C test, plus an rb local: 81). A converting constructor `SMeetArg(int)` is wrong: the
  argument is built in place in the slot (`mov eax,esp; mov [eax],ecx`, 175). Callers write `SMeetArg m = { arg };`.
  Contrast with the esc dead-spill note above (InitSpriteView 0x1C6660): a scalar extra argument is dropped.
- **Our compiler reassociates float chains written as one expression.** `alpha * 0.5f + 0.5f` came out as
  (alpha + 1.0) * 0.5 (addss with a 1.0 constant, then mulss 0.5); the game multiplies and adds with one 0.5
  register. Two statements (`k = alpha * 0.5f; k = k + 0.5f;`) keep a*c + c (DrawBoostSprite 0x49E40 104 -> 94).
  `sideA * 2.0f * u * spr->size.x + pos.x` came out as size.x * sideA * u * 2; the game keeps left to right.
  Three statements `xa = sideA * 2.0f; xa = xa * u; x = xa * size.x + pos.x` give the game's order
  (StrikePipDrawFar 0x54D90 103 -> 85; two or four statements are worse, 112-130). When a diff shows the same
  float operands in another order, or a constant the game never loads, split the chain at the point where the game
  starts a new register.
- **A `mov ecx,eax` copy of a state value tested against several constants = re-reads through the member pointer.**
  0x150E80: `int state = s->state; if (state == 1 || s->state == 4 || s->state == 0)` CSEs everything into EAX.
  The game tests 1 on EAX and 4/0 on a copy in ECX: the 4/0 tests read `At<CStreamVoice *>(0x884)->state`
  again (through the member, not the local `s`): 22 -> MATCH. Not it: an inline helper taking the state (22),
  `state` for all three (22), a switch (195).
- **Negative: a store that sinks.** SUiPanel::Init 0x1C0520: a member store of a register param (`m_list = list`,
  EDI) placed after a char store (g_uiClock.m_running) sinks below every later non-aliasing store, down to the next
  load through a param pointer; placed before the char store it stays put. The game has it after the char store and
  not sunk; no source order reproduces that (7 tries, 8-26).

## esc385: per-arm copies that tail-merge pick the constant register; header-row tables (2026-11-03)

- **A merged tail written once costs its constant uses.** C_vt_003AB5C0::Slot0 0xCBA80: the game keeps 0 in EDX for
  the whole function (`xor edx,edx; cmp al,dl` on the first bool, `cmp byte [m_31],dl`, `mov [m_30],dl`, palette
  store), ours hoisted 3 (`mov edx,3; cmp eax,edx` on the switch bound, m_30/m_31 = 3 through dl). The game's
  step-image swap (texture, palette 0, size) sits in one block after two arms (`if (m_31 == 0) {..} else if (m_31 < 0)
  {..}`); we wrote it once after the arms. Written out in BOTH arms (each with its own `CVec2 sz(w, h)`, a
  `CFeImageCtx *` over +0x20 for texture/palette, `m_10->size = sz`), the copies tail-merge into the game's single
  block but count their zero twice, which tips the register to 0: 105 -> 76 (the CVec2 local alone, written once:
  the size moves through int stack round trips as in the game) -> MATCH. Same lever as esc375 (counted before tails
  merge), here on a goto-shaped join: a `goto place` / shared-tail in our source is a hint that the original
  duplicated it.
- **Rows of a table with header rows: loop over the table index.** Func_B1EA0 0xB1EA0: the game's row loop tests
  `lea eax,[shown+2]; cmp eax,2` and keeps `shown+2-2` as the trip count. The screen's row tables (cells +0x40
  stride 0x190, texts +0xB10 stride 0x14, callbacks +0xD38 stride 0x3C, icons +0xBA0 stride 0x20) have two header
  rows, and the leaderboard fills rows 2..shown+1: `for (row = 2; row < shown + 2; row++, first++)` with each
  base written from the table start (`self + 0x90 + row * 0x190` etc.), not a 0-based row with the third row's
  address folded in: 105 -> 79. `first++` in the for header rather than the body end: 75 -> 23 (it moves the
  first-store to after the pointer increments, as the game). An if-chain the game ends with `cmp edi,4; jne` is
  `else if (col == 4)`, not `else` (79 -> 75). Declaration order of the pointer locals sets the setup order
  (texts first = cells set up first: 23 -> 19). Left: the order of the strength-reduced pointer increments.
- **Behaviour fix: a truncating local.** SyncSnapshotToSession 0x2AF10 read the snapshot's f18 into an
  `unsigned short` local (movzx word) where the game compares and stores the dword at 0x64B2A0: now `int`
  (106 -> 108; correct code first). A session array walked by pointer locals while the global is indexed by i
  gives the game's `[eax*8 + abs]` indexing (ours otherwise strength-reduces the global to a pointer difference
  from the session pointer), but added an EBX zero register: 150, reverted.
- **Negative.** AILanePoint 0x175390: the game re-reads lane->m_track and g_roadSegs[id].m_track after each store to
  pt/link/next (they behave as address-taken); `next` written through a forceinline out-pointer helper: 125 and it
  broke the MATCHing caller AILaneOffset 0x1754B0 (a convention change in the callee), reverted. Set2DScissor
  0x1C8510: rect stores in the game's x1, x2, y1, y2 order 115, `volatile int zero` (the game's cmovl from a memory
  zero) 123; kept 108.

## esc386: a loop's separate down-counter, re-read tests that block constant propagation, first-use XMM params

- **Separate down-counter (`dec eax; jne` on a stack slot) next to an index the body uses as a value** (CInput::Poll
  0x21A50: the port is pushed for Open and indexes active[]): write the loop with its own counter,
  `int port = 0; for (int n = kNumPads; n != 0; n--, port++)`; a plain `for (port < 4)` compares the index
  (`cmp ebx,4; jl`) and keeps it in a register. 81 -> 25.
- **A redundant test the game keeps** (`cmp eax,2; jne; test eax,eax; je; cmp [esi+4],eax`) where ours folds it and
  compares against the constant (`cmp [esi+4],2`): the later tests re-read the member (`state == 2 &&
  ports[port].state != 0 && dev->m_type == ports[port].state`). The load is CSE'd into the same register, but the
  constant known from `state == 2` is not propagated into the other expression. 25 -> 6 (same family as esc384's
  re-read through the member).
- **A member read once into a callee-saved register before a virtual call** and used after it (`[edi+ebx*4+0x80]`
  after Close()): a local (`int dp = devices[port].port;`), not a re-read after the call. 102 -> 81.
- **Real-body stand-in for a stack-`this` callee.** PollDevices 0x1B57E0 takes `this` on the stack and returns
  `ret 4`; Poll's `push edi` before the call is that argument, not a callee-save (Poll's epilogue pops only
  ESI/EBP/EBX). The old stand-in (g_fp3() + member reads) took this=ESI, and LTCG moved Poll's own `this` to EAX.
  Copying the matched body (src/cg1/input/pad.cpp) into the stand-ins, with the XInput library functions as native
  stdcall stand-ins in `harness/profile/profile_003.xinput.nogl.cpp`, gives Poll this=EDI: 111 -> 102.
- **A float param the game passes in XMMn that ours pushes: use it in the callee's first statement.**
  BoostFlameEdge 0x48C00 (x in XMM2 per convprobe; ours pushed it as a 4th stack dword): `float x6 = x * 6.0f;`
  as the first statement, its later use reads x6. The caller DrawBoostFlames 0x4AE40 went 106 -> 71 (three pushes
  + `movss xmm2,[ebp+0xc]` as the game); the callee itself 956 -> 971 (net -20; both NONMATCHING). Same idea as
  esc374's first-statement store, for a real body.
- **Statement order for FindListener 0x1CA270:** reading `pos` after the set pointers gives the game's loaded count
  (ECX) and other (ESI): 109 -> 90; the distances summed in statements: 88.
- **Negative.** 0x3FA20: two locals for gm+0x580 (the game's two slots) 138-148, worse than 103. 0x1632E0: pointer
  or byte-offset index forms for the inlined BlendKeys 113, base pointer read first 108 (not kept). 0x1B24A0,
  0x1C35B0, 0x4AE40 slot roles: declaration orders change nothing or get worse.

## esc387: masked global addresses hide wrong fields; loads before aliasing stores; `ready || m` stores (2026-11-03)

- **The harness masks absolute data addresses, so a read of the wrong field of a global scores 0.** C_vt_003ABE3C::Slot0
  0x87DE0 switched on `g_frontEndRequest.m_1c` (+0x1C, 0x463C94); the game reads `[0x463D40]` (+0xC8). The diff showed
  the switch rows as equal (`mov eax,[0x463d40]` | `mov eax,[0x10033f34]`). Check each absolute operand of a
  NONMATCHING function against the game by its offset from the symbol base (`xbedis.py`), not with the diff; datacheck
  only runs on MATCHes. A neighbour in the same TU (line 228, `+0xC4`) already read the field by offset, which was the hint.
  Behaviour fix, no score change.
- **A narrow param the caller pushes as a full dword load is an `int` param.** The game's only call of SetArrow 0xC8BF0
  loads `mov edx,[0x463c90]; push edx`; with `short value` ours zero-extends a word (`xor edx,edx; mov dx,[..]`). With
  `int value` (body `Raw<short>(0x24) = (short)value`) the callee still matches (C_vt_003AB490 7/13 MATCH unchanged).
- **One store fed by `mov al,1` / `xor al,al` arms joined by jumps** (the true arm falls into the `mov al,1` of the
  `||` test) = `bool ready = a && !b; dst = ready || m;`, not an if/else that stores in each arm (118) nor `m != 0`
  through a char read (setne, 121): 0x87DE0 115 -> 100.
- **Loads the game issues before stores through a possibly aliasing pointer come first in the source.** C_vt_003AB580::Setup
  0xCD350 reads left/top (and adds 1.0) before it zeroes `bar->u/v` (bar is a pointer loaded from memory, so the
  stores could alias the rect), and divides for texScale after: declaring `CVec2 barTop(v->left, v->top + 1.0f)` and the
  two zero stores before `texScale` gives 111 -> 80 (barTop then texScale before the stores 99; texScale first 119).
- **A small constant-trip loop the game unrolls:** call a `__forceinline` per-iteration helper four times, and pass it the
  one temporary the game reuses (CLightRig::GetShaderLighting 0x1C8F70: the ambient/sun CVec4 reused for each light keeps
  the game's two slots, frame 0x2c; a fresh CVec4 per light shares its slot with the lane copy, frame 0x1c, 132): 114 -> 111.
- **Negative.** 0xB1EA0: explicit row pointers advanced in the for header 213, cells at row scope 23 (19 kept).
  0x19AAC0: the cross product's two mulps as separate intrinsic statements is identical (statement order of intrinsics
  does not steer the scheduler); lift after the cross 135. 0x3C0D0: moving `p` below the disc maths (124) or the
  pos/vel copies above it (128) does not bring pos into EAX. 0x1C8F70: a by-value MakeColour(r, g, b, a) helper 287;
  memcpy for the CVec4 -> SColour4 copies identical.

## esc388: explicit pointer walks fix increment order; stdcall stack params kept; jump-threaded flag tests (2026-11-03)

- **Increment order of a loop's pointers = the source's.** CInput::Poll 0x21A50 (6 -> MATCH): the loop over ports
  (0x20 each), active (4) and devices (0x120) written with an index (`ports[port]`, `devices[port]`, `active[port]`)
  leaves the strength-reduced pointers to the compiler, which increments them in the reverse of first use; eight
  declaration orders and loop forms all stayed at 6 (esc386). Writing the walks as pointers advanced in the for
  header (`CPadPort *p = ports; CPadDevice **a = active; CPadDevice *d = devices; for (...; n--, port++, a++, d++, p++)`)
  gives exactly that increment order (`inc [port]; add ebx,4; add esi,0x120; add ebp,0x20`), and the declaration order
  sets the initialisation order (p, a, d -> `mov ebp,edi; mov [esp+10],ebx; lea esi,[edi+0x98]`). With only d/p as
  pointers (active still indexed) the increments came out right but `active`'s init moved: 8.
  Contrast esc385's 0xB1EA0 (explicit row pointers 213): use pointers when the game's increments are all `add reg,size`
  in a block at the loop bottom, an index when it scales `[idx*size+base]` at each use.
- **A stdcall function the game keeps on the stack while all its callers are visible.** PlaceVoice 0x1CA9A0
  (ret 8, both params loaded from the stack; two game callers 0x13F525/0x15921E, no pointer to it in the XBE): our
  harness's one call gave `place` EBX (standinaudit DIFF regs+ret) and shifted every slot. Two driver call sites with a
  stack CSoundParams still gave EBX; taking `&PlaceVoice` in the driver (R1) keeps the declared stdcall: 111 -> 75.
  The game's reason is unknown (an address taken somewhere outside our view, or a caller outside LTCG); the harness
  context only has to reproduce the convention.
- **A flag tested twice, the other compare first = `if (x >= 0 && !flag) ...; if (!flag) {...}`.** PlaceVoice's tail:
  the game does `comiss m_volume; mov al,[gainSet]; jb L; test al,al; jne end; store; jmp past; L: test al,al; jne end`.
  That is jump threading of two consecutive `if`s on the same flag; `if (!flag) { if (x >= 0) store; ... }` tests the
  flag once, first: 75 -> 49. Declaring the bool first (`bool gainSet = false;` above the group-level loads) gave the
  float temp the game's dead-arg slot (voice's [esp+0x38]): 49 -> 44.
- **Negative.** 0x1C0520: `g_k3B168C[0] / ext.x` with running/count/list gets the game's store order, but the
  aliasing read then lands after the stores (18); a `one = g_k3B168C[0]` local read early: 8 (the register-valued
  m_list store sinks to the first possibly-aliasing read, *scale). 0x393C0: hoisting `g_currentView->m_target` to
  the top of case 2 changes nothing (the root is the shared `push ecx` of case 2 + default). 0x1C5500:
  `style->shadow * shadow` 115. 0xFF830: rel in an inner block 119; `&(m * b)` through a pointer 127.

## esc389: fieldcheck.py ABSFIELD / ABSSYM: wrong globals behind masked addresses (2026-11-03)

harness.py masks every image address, so a NONMATCHING function that reads the wrong field of a global, the wrong
element of a global array or another global entirely scores exactly like the right one (esc387: 0x87DE0). The check
already existed as `datacheck.py --nonmatching` (esc308, WRONG kind; esc387's "datacheck only runs on MATCHes" is
not right), but nobody ran it: build/reports/datacheck_nm.tsv was header-only. It is now part of fieldcheck.py, which
the workflow does run.

- **How it resolves both sides.** Ours: the harness map's nearest data symbol at or below the operand
  (datacheck.Image.resolve), and that symbol's game address from datacheck.expected_addresses (symbols.csv +
  `// 0x...` comments in src/ and include/). The TU's own src file overrides the tree-wide map; its drivers only
  fill names the map lacks (a driver's `CRaceState g_raceState; // 0x0073A1D0-ish` moved the real 0x73A184 and
  produced 8 false rows in 0x118410/0x1AB820). The game's: the nearest known object at or below its operand. Same
  object, other offset = ABSFIELD; another object = ABSSYM. Memory operands with no base (an index is allowed) and
  immediate addresses (`push abs`, `mov ecx, abs`, `cmp edi, abs`) are both compared.
- **Five behaviour bugs in one pass, all score-neutral** (as expected: the addresses are masked):
  0x87600 (screens_026) switched on `g_frontEndRequest.m_1c` (0x463C94); the game reads 0x463C9C (+0x24), and is
  that address's only reader. 0x136610 (vehicleaudio) added the +0.24 pitch to voices `m_name[0]`/`m_name[2]`; the
  game compares `cmp edi,0x479DB0` / `cmp edi,0x479E70` = m_name[0]/[3] (the pointer walks +0x40 to 0x479EB0 =
  m_name[4]). 0x72600 (screens_004) and 0x72810 (C_vt_003ABEDC) read `g_promptButtons[0]`, 0x932B0 (C_vt_003ABF94)
  `[4]`; the game reads 0x3EBCD0/0x3EBCD4 = [7] (the call is `SetPromptTexts(7, ...)`, which was the hint).
  0x50A70 (C_vt_003AB374) read `g_hudBarTexture`, which hudbar.h declares at 0x46093C ("hud_element01") and
  letterboxwidget.h re-declared for 0x464658; the game reads 0x464658. letterboxwidget.h now names it
  g_feTexture464658 (the front end's name for it).
- **A wrong array index moves every field of the element by the same delta.** The first version of the tool hid
  findings sharing a delta as `shift` (a mis-annotated object); that hid all three g_promptButtons bugs (two rows of
  +0x38 each). `shift` is a visible label now.
- **False-positive classes the tool now suppresses** (counts over 939 NONMATCHING functions, --all):
  1. Multi-declarator lines `extern float a, b, c; // 0xA / 0xB / 0xC` parsed as one name with the first address
     (g_fe_56EBB8 = 0x56EB58): one address per declarator or none.
  2. Function-local and file statics: LTCG maps list no statics, so ours resolves to the previous symbol + offset
     (g_hudFontTextDraw+0x84 for a static near 0x54F7B0). Class `static` (hidden): a large offset into an object of
     unknown size far from the game's operand, or a game object the TU defines that our map does not name. 167 rows.
  3. A const object vs the LTCG pool with the same value (8 bytes compared for an immediate address: the
     function-local `static const CgsID kLoopSoundId` of 0x151B70 vs 0x39CB38), and rows that already carry a FLOAT
     finding (g_k3A1248 vs 360.0): dropped.
  4. Exchanged accesses (the existing multiset `swap` test, keyed on the game address each side stands for). On rows
     with identical registers a source swap is a 2-cycle (the row where the game uses our object is aligned with one
     where ours uses the game's); anything else is alignment drift over a run of similar accesses (0x13B480's table of
     `mov [esi], &field` stores: 40 rows one field apart). Two exchanged rows with the same register operand within 6
     instructions are one commutative order (0x6BC40's sum of eight globals into ebx; 0x115130's x87 `fmul [A]` /
     `fmul [B]`), and so is a game access of our object within 3 instructions (0xA0BF0's `add` of two globals whose
     partner our map names g_netSession.m_numPlayers). ~1190 rows.
  5. Induction-variable anchors: an immediate pointer into the same object whose base-relative accesses reach the
     same addresses (0x1643B0 anchors the contact walk on e[1], the game on e[0]): `ea-same` (anchor_same: the
     effective addresses through the loaded register over the next 60 instructions overlap by half). 17 rows. Unproven
     anchors remain visible (0x1839E0 g_fxHitSlots+0xC, 0x13DE10 g_engineLayerCfg+0x28, 0x8BFF0/0x8B440's -4 anchors).
- **What is left visible** (36 rows before the fixes): each row's detail ends with `[new]` (neither side's object
  occurs on the other side: every real bug above had it, or `shift`), `[both]`, or which side has the other's. The
  remaining rows are mispairings in functions scoring 150-1200 and the unproven anchors/loop bounds above.
- Tests: tools/test_fieldcheck.py (23 cases: declaration parsing, verdicts, operands, anchors, post-pass).

## esc391: alignment-free set views find what the paired checks mispair (2026-11-03)

The paired checks (datacheck --nonmatching STR/FLOAT/WRONG, fieldcheck ABS*) compare operands on rows the diff aligns.
In long or badly aligned functions they mispair (datacheck's 60 `hi` STR rows were registration lists shifted by one
row), and a real difference on a row the diff doesn't pair is never seen. Comparing per function as SETS, regardless of
alignment, cut both: two new modes, each a few seconds and no compile.

- `python tools/constset.py --str`: string literals any instruction addresses (`push`/`mov reg,imm`/`[abs]`), game
  vs ours, as multisets -> build/reports/constset_str.tsv. 17 functions; 3 behaviour bugs (wide literals):
  0xAEE30 and 0x81BB0 copied `L"--"` where the game copies `L"---"` (0x394570 / 0x3913F8); 0xEAC60 copied `L"$ "` and
  `L"--"` where the game copies `L"$ -"` (0x3985FC) and `L"--:--:--"` (0x3985E8). The rest: named externs standing for
  a literal (`g_name3B1268` = "Ghost car", writable in the harness so not compared), static tables vs immediates
  (0xCE2B0), loop end pointers that happen to point at a string (0x17EE00), immediates that are arithmetic (0x22F60).
- `python tools/fieldcheck.py --absset [--loose]`: per function and per OUR object, the `[abs]` offsets only one side
  touches (game addresses attributed to every object of ours whose span contains them, so a nested name in the game
  map does not split the comparison) -> build/reports/absset.tsv. Strict (both sides have an offset the other lacks):
  10 rows over 939 functions; 0xE12D0 tested/set g_sfx.m_busy (+0x69) where the game uses +0x6A (0x4115CA). The rest
  are `movaps` vector reads (ours per component +4/+8/+C) and harness storage aliases (g_menuFlowStorage). `--loose`
  (one-sided, 637 rows) is a lead list: 0x636D0 stored `g_game.feLocalPlayer` (0x4D537C, which the game only tests)
  where the game stores 0x4D5380 (`fe2E1E0`, mov [0x4D5380],eax at 0x63A18): fixed.
- constset (floats) re-run: 0x42BC0 compared against the literal 1.52590219e-05f (bits 0x37800080) where the game
  reads the named const 2^-16 at 0x384208 (g_k384208): fixed. Other float rows were folds the source already writes
  out (`1.0f + 0.8f`, `10.0f * 10.0f`, `kPi - quarter`), reciprocal forms (x/2 vs x*0.5) and inlined callees.
- The fieldcheck `static` class (169 rows): sampled ~45 rows in 20 functions, all file/function-local statics placed
  after a global in our DLL (0xD0150 s_textWindow, 0xC4AC0 s_barBoxParams, 0xF2570 s_chevronScale, the 0x50A70/0x50F60
  letterbox statics), strength-reduced pointer differences (0x197040: `0x739CD0 - p` = racers - 0x4D8) or exchanged
  pairs. No bug: the class stays hidden.
- The visible ABS rows esc389 left: 0x1839E0 (g_fxHitSlots: ours biases the walk pointer +0xC, game +0; same table),
  0x13DE10 (cfg->m_cfg: ours +0x20 bias), 0x8B440 / 0x8BFF0 (-4 bias on two pointers), 0x189D50 (the loop bound
  0x41A7AC = g_fxFireSpawnKinds end + 0x14 bias; ours end + 8 lands on the next harness object) - all induction
  biases, not bugs. 0xF9CE0 / 0xFB900 g_feBoxPts / g_2dCorners: the same address set on both sides (absset is quiet),
  mispairs.
- Limits: absmap drops our operands more than 0x400 into an object of unknown size (g_game is 0x2E000+), so a g_game
  field store shows as game-only in `--loose` only; 0x636D0 was found that way.

## esc390: CVec4 member stores pin float evaluation order; re-read fields through element pointers (2026-11-03)

Four MATCHes (0x121F80, 0x109BB0, 0x1D4C0 and, via twins, the pair rule), three NONMATCHING improved.

- **A CVec4 local's member stores keep float statements in source order.** SetPartInertia 0x121F80 and its twin
  CVehicle::Func_109BB0 compute three inverse inertias `1/((yy+zz)*m*0.5)`, `1/((xx+zz)*..)`, `1/((xx+yy)*..)` and pass
  them as (xmm0, xmm1, stack). With three plain float locals LTCG canonicalises the statements (esc332: any order,
  inline or not, gives the same code) and computes the stack argument first; the game computes the first argument
  first. The original stores the first two into a CVec4 (`inv.x = ..; inv.y = ..;`, the third stays a float) and calls
  `Init(inv.x, inv.y, c)`: the member stores fix the a, b, c order, and the CVec4 is the `and esp,-16` frame the old
  source faked with a dead `CVec4`. All three in the CVec4 (inv.z too) spills inv.z through memory (score 40); a
  plain-struct or float[3] `inv` gives the wrong slots (68). The MaxF (inline-asm) result slots follow the order of
  the square statements: `z2, y2`, then `x2` declared after `inv.x` gives the game's x/y/z = +0x1C/+0x18/+0x14 and its
  late `x2` load (scores 45 -> 21 -> MATCH; 0x109BB0 42 -> MATCH with the same form). 0x10A490 has the same MaxF slot
  symptom and is the next candidate.
- **A dead `add reg, idx` next to a folded `[base+idx+disp]` load = an element pointer whose field the source re-reads.**
  Profile_1D4C0 0x1D4C0 (119 -> MATCH): the game loads `mov esi,[eax+ebp+0x34]` then `add eax,ebp` (dead: eax is
  overwritten two instructions later) in the event loop, and `add eax,ebx; mov eax,[eax+0x34]` (unfolded) in the
  vehicle loop. Source: `SUnlockEntry *e = &vehicles[i];` with `e->info->id` and `e->info->track` written at each use;
  the second read is CSE'd away (FindEvent is read-only under LTCG; VehicleSlot is inline) but the materialised `e`
  stays. A single `info` local, or `e` with an `info` local, folds the address (119).
- **A `this` expression read before the other arguments is a local.** 0x178E10 reads `seg->m_track` before the node
  argument of `track->GetSplineIndices(node, idx)`; arguments evaluate right to left and `this` last, so the game's
  order needs `CRoadTrack *track = racer->m_seg->m_track;` above the call (119 -> 65, AILaneOffset 0x1754B0 kept).
- **Behaviour fix, 0x1B8390 CNetSession duplicate filter:** the game initialises the candidate slot to -1 (`or ebx,-1;
  mov [esp+4],ebx` - the slot later reloaded as `found`), our draft to 0, so a sequence match of another type reused
  slot 0. With `cand = -1` and the type test written twice (`if (type match) {stamp checks}` then `if (type match)
  cand = i; found = cand;`) the game's re-test `cmp ebp,ebx` and spilled cand/i appear: 119 -> 55.
- **Stand-in that drops a register `this`:** the C_vt_003ABFD4 driver's CB3Game::IsShowingReplay never read `this`,
  so LTCG dropped it and the caller lost `mov eax,0x4A71A0` (harness conv verdict DIFF). A read of the game's first
  field (+0x2E1D0) gives the EAX `this` back: 0x828F0 115 -> 106.
- Negative: render2d_005 twins 0x1C4750/0x1C4850 (score 2, one scratch register in the case-3 pushes): case order,
  `case 2: case 1:`, `default:` fall-through and an if-chain do not move it (2 or 42). MergeScores 0x1E8D0 (88): `r`
  at function scope (identical), `j < 5 && r != 2` loop condition (125), equality-first with CompareValue (118),
  do-while with a pointer (115). 0x178E10: c0/e0 declaration order and member expressions in place of pointer locals
  are identical (65). Note that `variants.py` prints differing-line counts, not scores: read the score from its
  saved `build/variants/<tu>/*.out` (`diff: score` above the target's line).

## esc393: fieldcheck.py --args (constant call arguments); the esc391 leads closed (2026-11-04)

A correctness round over the leads esc391 left, plus a new check for wrong constant arguments.

- **`python tools/fieldcheck.py --args`** (tests: `tools/test_fieldcheck.py` class Args). For each NONMATCHING function
  with a harness DLL: the direct E8 calls of both sides, our targets mapped to game VAs by name (symbols.csv and the
  TU's annotations, through `retslot.resolve`), paired per callee in order, only for callees with the same number of
  sites on both sides. Per site the constants set up in the 16 straight-line instructions before the call: `push imm`
  (up to the callee's ret-N argument count) and the closest register immediates (`mov r,imm`, `mov r8,imm`,
  `xor r,r`, `or r,-1`), with image addresses masked. The windows of every `jmp` that lands inside the call's window
  are pooled in (tail-merged arms `push a; jmp L; ... push b; L: call`), and pushes and register immediates are
  pooled together, so a stand-in whose convention differs (stack vs registers: D3DDevice_CreateSurface2 in
  0x1A9C50/0x40B90) still compares. Sites whose constant set also occurs on the other side are dropped (block order:
  0x1839E0 switch arms). Reported: both sides have a constant the other lacks, or, with equal constants and an equal
  push count, a position holds two different constants (the `order` row: esc382's `(1,false)` for `(0,true)`).
  Output build/reports/argcheck.tsv, about a minute tree-wide.
- Result at HEAD: 929 functions, 12 rows in 5 functions, no bug. False-positive classes: callee-saved registers the
  game reuses across consecutive calls (render_006 0x33740 BlurSlotSet: ESI/EDI not reloaded when the value repeats),
  a register constant that is not an argument (0xC1BD0 `xor ebx,ebx` kept for byte stores), callee sites inlined or
  merged differently (0xB7A30 SetPromptText), `_chkstk` sizes (frame size), and a value ours computes where the game
  pushes the folded constant (0xEFF90 `labelBits` = 68.0f bits; 0xE1CA0 `-g_k3A69B4` = -0.2f, now written `-0.2f`,
  score unchanged 164). A one-sided mode (either side has an extra constant) gave 185 rows in 109 functions, all
  sampled rows window artefacts (constants pushed more than 16 instructions before the call, or our harness address
  range swallowing a sound-id dword 0x12F79E00: our image range is now base + 16 MB); not exposed as an option.
- **Dead temporaries look like missing constants.** constset's game-only floats in 0x186E70 (2500.0: `if (lensq <=
  2500) s = sqrtss(lensq)` stored to [esp+0x1C] and overwritten by the loop counter at 0x18703E) and 0x185360 (-1.0:
  `Clamp(0 - dot(car+0x170, row0), -1, 1)` stored to [esp+0xC] and never read, 0x185DC1) are dead computations the
  game keeps because they go through address-taken temporaries (the `lea r,[esp+k]; movss [r],x` pattern): matching
  leads (add the dead helper call), not behaviour bugs.
- **Writable statics vs literals.** 0x171E30 CalculateSteerAngle: the game's 2.4/8.1 slew limits are function statics
  with a guard word (0x754B2C bits 1/2) initialised at first call from .rdata (0x3895AC, 0x3A2AB0), and its gains
  are .data globals (0x41A508/0x41A50C/0x41A510, never written elsewhere); ours has constant-initialised statics and
  `static const` gains. Same values, so not a bug; a matching lead (dynamic initialiser, non-const globals).
- constset --str at HEAD (14 functions): no bug. Classes: a writable global standing for a literal (profile_002
  0x1EFE0/0x1F450 g_defaultRecordName L"#@|^" at .data 0x3C83D4; 0x1AA100), float-valued .data variables whose bytes
  read as text when the game stores their address (vehicleaudio 0x137F50 'ff&?' = &g_vehicleSoundTwoPlayerSelf
  0.65f, 0x13B480, 0xBCBA0, 0x7C210 [0x4036A4], 0x5FD30), the documented ellipsis literal of 0x1C4030, immediates
  vs a static table (0xCE2B0).

## esc392: `#pragma inline_depth` switches per statement; asm AbsInt; explicit `return 0` pops (2026-11-04)

1. **`#pragma inline_depth` takes effect at the statement it precedes, inside a function body.** BuildRouteFrame
   0x19F030 calls CVec4::Normalise 0x11640 out of line three times but expands operator*(float), Vec4Add and
   Vec4Cross. The old source ran the whole function at inline_depth(0) and hand-wrote the header inlines (120: the
   hand copies use one float local per term, the game's inlined `float t = s` copies share one slot). Writing
   `#pragma inline_depth()` before the vector statements and `#pragma inline_depth(0)` before each
   `row.Normalise();` gives both at once: 120 -> 9. The same trick under GetFrame's inline_depth(0) region
   (`#pragma inline_depth(1)` / call / `#pragma inline_depth(0)`) expands a `static __forceinline` wrapper there,
   which esc44 said needed depth 1 for the whole caller.
2. **R11 through the wrapper.** BuildRouteFrame's five params came out as ecx/edx/esi + two stack slots (w on the
   stack; with w declared last, a went to the stack: always exactly two scratch registers = R11). GetFrame
   0x19FFA0 has CVec4 locals. Calling through `static __forceinline BuildRouteFrameAt(...)` (no aligned object)
   gave the game's w=EAX, b=ECX, a=EDX, out=ESI, ref pushed (conv SAME), 9 -> 12 (then the cross product); GetFrame
   611 -> 602. A `CVec4 *up = &out->row[1]; *up = Vec4Cross(..); up->Normalise();` put the `lea ebx,[esi+0x10]`
   where the game has it: MATCH (variants b2first / inlineexpr with open-coded shuffles also matched).
3. **asm AbsInt signature.** `mov [esp+a],eax; mov eax,[esp+a]; cdq; xor eax,edx; sub eax,edx; mov [esp+b],eax;
   mov eax,[esp+b]` with members re-read from memory after the switch on the result = core/maths.h's inline-asm
   AbsInt, not `abs()` (the asm block also stops the compiler caching +0x5A/+0xC across it, and gives the smaller
   frame). CB3ScrollVSelectComponent::Func_E3140 0xE3140: `switch (AbsInt(delta))` 120 -> 51, then
   `float y = (float)row * ..` declared before `delta` -> MATCH (its note had tried volatile reads for the same
   effect).
4. **An explicit `return 0` for an empty free list.** The game's inlined CGt2dFrame::AddChild copies in
   0xEF170 read `cmp eax,ebx; jne pop; xor eax,eax; jmp stores`: the list head was compared with a zero REGISTER,
   so the compiler does not know EAX is 0 on the empty path and materialises the helper's `return 0`. A pop
   helper `if (!block) return 0; ...; return block;` reproduces it (121 -> 89); the out-of-line 0x1C1530 (compared
   with `test eax,eax`) keeps the one-path form. Also measured: declaring Func_EF170 `bool` (`mov al,1` at its end,
   esc374) 89 -> 85, not applied (header + 10 harness stand-ins).
5. **CKey::Tangent's form for open-coded copies.** BuildTangents 0x163870's two end keys are the same one-sided
   Hermite tangent as CKey::Tangent 0x163D60 (MATCH since esc337); writing both in that function's exact form
   (`d *= 3.0f; CVec4 q = d; CVec4 r; r = DivSplat(q, dt); float h = 0.5f; __m128 hv = _mm_load1_ps(&h); ...`)
   took 121 -> 33 (esc371: a function that expands a known callee takes the callee's source form).
6. Not reproduced: 0xB4930's two g_sfx.Play calls stay separate in the game (ours cross-jumps the common push
   suffix); a real-body Func_141440 is not inlined under /Ob1 and a `static inline` helper changed nothing.
   0x1C8870's twice-loaded `-0.5f` memory operand: CVec2 operator*, `-0.5f * x`, `-half`, late sy all equal or worse.

## esc394: byte-offset indexing, sums rebuilt from spilled sums, bool parameter widening, provider realign (2026-11-04)

Seven 121-124 near-misses; five moved a lot, none matched (harness evidence only).

1. **`shl reg,k` then `[reg + abs]` is a byte-offset form.** When the game computes an element's address as
   `lea ecx,[eax+eax*2]; shl ecx,2; mov al,[ecx+0x4191b8]` (or `shl eax,2; movsx edx,[eax+0x39f860]`), the source
   computed a byte offset once and added each field to it; a plain `arr[i].f` gives a scaled `[eax*4+abs]`
   or a `lea edx,[edx*4+abs]` entry pointer. Write `int off = i * sizeof(T); *(T2 *)((char *)arr + off + f)`
   (math_001-style helpers: C_vt_003AB4D0's LayoutPointOff). 0xDF6E0 28 -> 16 (LayoutPointOff for the
   layout point), 0x13F840 124 -> 102 (the scanned SStreamGroupDef; the compares against `best`/`worst` keep
   the indexed form, so it is per access, not per array). Not kept in 0x13F840: the new body took `set` in
   EDX instead of EAX, and its caller UpdateStreamGroupMask 0x13F610 lost its MATCH (`mov edx,ebx` before the
   call). Re-score the whole TU after a body change in a callee with register params.
2. **A sum the game rebuilds from another spilled sum is written that way.** 0xDF6E0 frees blocks of layers
   layer, +1, +2, +3, +10; the game spills +2 and +10 and gets +3 as `mov edx,[ebp-4]; shl edx,4;
   [edx+eax+0x10]`, i.e. `layer2 + 1`. Writing `layer2 + 1` instead of `layer + 3` frees `layer` after the
   second block (the game reuses ESI) and also fixed the order the two spills are computed in (121 -> 28).
3. **Bool parameters declared int widen at the call site; an alternatename cannot undo it.** OpenCarShow
   0x717B0 was declared with `int isTeam, int flag, int one`; the game's callers push IsTeamEvent's AL
   unextended (0x66B4C) and the flag from a byte slot read back as a dword, and the body reads `one` as a byte
   (0x717E5). Our call sites emitted `movzx` for both, and the driver's bool-typed body bound through
   `/alternatename` did not help (the caller's IR is built from the declaration). Header now `bool`:
   0x66AC0 124 -> 38. Signature: `movzx ecx, al; push ecx` where the game has `push eax` after a bool call.
4. **`and esp,-8` with no local in a virtual = R7b provider realign.** 0x72810 Slot0 had a dead
   CONV_ALIGN_OBJ (it gave a `push ecx` local, not the realign) and only SetHelp was NEED. alignscan names
   only callees with a visible aligned frame (SetHelp ebp8); the game's other callees may hold a deleted
   double. ALIGN_NEED in four stand-ins (SetHelp, Func_CCC90, Release, MenuBack) gave the game's
   `push ebp; mov ebp,esp; and esp,-8` with EBP as a general register, and SetHelp got help=EBX back (the
   convention verdict turned SAME): 122 -> 34, then 32 with g_textBank escaped.
5. **A loop's trailing peeled step reads the loop's own index.** 0x1B0C80 falls into the last edge with
   `xor edx,edx` when the loop is skipped and reloads n-1 from a slot otherwise: the tail reads `src[i]` with
   `i` declared outside the for, not `src[n - 1]`; `(d > w) ? 0 : 1` gives the game's arm order (fallthrough =
   0), and an explicit `s++` src walk took 76 -> 51 (123 -> 51 total).
6. Not reproduced: 0x778D0 keeps `true` in EBX live to `mov al,bl`, so Func_CB5F0 takes this=ESI (the game:
   EBX is the zero, dead after `push ebx`); 0x13F840's src walk folded into `out + (src0 - out0)` (both
   strides 8; for-header increments in the game's order helped 95 -> 90 but kept the fold); 0x72810's
   g_textBank load hoisted above the `held` test (the game loads it per arm in ECX/EAX); 0xDF6E0's
   LayoutBase result coalesced into the EBX zero register.

## esc395: guarded accessors keep element pointers unfolded; asm on a local copy; re-read call arguments (2026-11-04)

Seven targets; 0x1A03F0 MATCH, five improved (EF170 89 -> 30, 0x19A7C0 124 -> 64, 0x19D100 125 -> 82,
0x13B270 126 -> 45), 0x1C3DB0 and 0x76FD0 unchanged. No MATCH lost (per-function compare of
build/progress.json before/after over the 18 TUs re-scored).

1. **An element pointer the game builds with `add reg, imm32` and then stores through `[reg+off]`, where
   ours folds `[reg+abs+off]`, comes from a header accessor with its own sentinel check.** CTrafficRoute::Place
   0x1A03F0 writes `g_trafficCars[next].behind` three times; the game computes `lea; shl 4; add ecx,0x63DCB0;
   mov [ecx+0x44],dl` each time. trafficlight.h's `GetTrafficCar(i)` (`if (i == 0xFF) return 0; return
   &g_trafficCars[i];`) called after the explicit `if (next != 0xFF)` test gives exactly that: the
   redundant check is threaded away but the pointer stays a value (106 -> 61). A plain pointer local still
   folds (112 -> 106); `CTrafficCar *n = GetTrafficCar(x); if (n)` keeps an extra pointer `je` (76). Where the
   game computes the pointer before an intervening store (`movzx; lea; mov [esi+0x45],dl; ...; shl; add`),
   take it into a local above that store (61 -> 28). The same function: a dead `lea eax,[eax+edi*8]` after
   `entries[idx] - entries[idx-1]` = an element pointer (`e->distance - e[-1].distance`, 112 -> 106); a
   `mov edx,edi` copy of the loop start placed before an earlier branch = the loop variable declared above
   that branch (`int j = idx;` then `for (; j >= 0; j--)`, 28 -> 14); `lea eax,[ecx+ebx]; cmp byte [eax],0xff`
   = the indexed form `arr[base + j]` at both uses, not a `slot` pointer local (14 -> MATCH).
2. **Inline asm on a helper's parameter makes the caller's variable stack-homed from its definition; asm on a
   local copy inside the helper does not.** Link 0x19D100 keeps `offset` in EDI through the inner loop and
   stores it to the asm slot only in the found branch; maths.h's AbsInt (asm names `x`) merged `x` with
   `offset` and stored it at the load. A worldstream-local `AbsIntCopy` (`int t = x; __asm mov eax, t`) gave
   the game's shape (104 -> 86). Before that, a `short` flag spilled to the stack where the game keeps BL =
   `bool`, false set in the else arm after the call (125 -> 104). maths.h's AbsInt is unchanged (0xE3140 needs
   the merged form).
3. **A call argument the game reloads from a global array at the push is written as that expression.**
   UpdateRacerSounds 0x13B270 pushes `mov edx,[esi*4+0x73A1A8]` (g_raceState.racers[i]) for Set's first
   argument; passing the `racer` local kept it live in a callee-saved register, which pushed EBX and hoisted
   the constant 1 into it for three compares. `slot->Set((int)g_raceState.racers[i], ...)`: 113 -> 45. Same
   function: the game reads the 2^-16 pool const (`g_k384208`, not a literal) and a `x * 0.5f + 0.5f` the
   compiler reassociated (esc384) split as `f = (..) * 0.5f; (f + 0.5f) * layer` (126 -> 113).
4. **Variables in a nested block after a statement's temporary share its slot.** DrawShadow 0x19A7C0's frame
   was 0x20 too big: the game puts the LookAt result temp at the same slot as the two CMoveSegments. Moving the
   segments (and the call) into an inner `{ }` block after the `m2 = LookAt(...)` statements gave frame 0xbc
   (120 -> 87). Also: `strength * 2.0f * (10.0f / 3.0f)` folds to one multiply; the game's two `mulss` need
   `s2 = strength * 2.0f;` as its own statement (124 -> 120); MinF argument order follows the game's slot
   order (`MinF(age * 0.8f, 1.0f)`).
5. EF170 (merge item from esc392): the bool return with every stand-in changed gave 89 -> 85; `text =
   g_feTextHeap; g_feTextHeap += 6;` (the game's `mov eax,ecx; add ecx,0xc`) 85 -> 45; `i++` before `item++`
   45 -> 30.
6. Not reproduced: 0x1C3DB0 has every local 0x10 higher than ours and the pivot pointer in callee-saved EBX
   (a 16-byte object we lack, esc378 class; `CVec4 tint;` then assign 137); 0x13B270's
   `comiss xmm6(eps),[abs]; jae` (ours loads the Abs slot: `g_k384208 < Abs(..)` still compiles as `abs > eps`).

## esc396: two index forms of one element; store order keeps a load in its arm (2026-11-04)

1. **Undistributed vs distributed index (BuildTangents 0x163870, 33 -> MATCH).** The game's last-key block
   reads through `lea ecx,[eax+eax*2-3]; shl ecx,4; add ecx,esi` (index (n-1)*3 computed as one value, then
   `[ecx+esi-0x30]`, `[ecx+esi]`, `[ecx-0x20]`, `[ecx-0x10]`) and then stores through a freshly built
   `lea edx,[eax+eax*2]; shl edx,4; [edx+esi-0x20]` (the -1 folded into the displacement). Every pointer
   form (`last = &k[m_964-1]`, `k + m_964 - 1`, `k + (m_964 - 1)`) and the store through `k[m_964-1]` alone
   gave one distributed base for everything (33). Source that matches:
   ```cpp
   int j = m_964 - 1;
   CVec4 d = Vec4Sub(k[j].pos, k[j - 1].pos);   // ... DivSplat(q, k[j - 1].dt), k[j - 1].tan
   k[m_964 - 1].tan = r;
   ```
   Rule: an index local keeps its own `-1` inside the scaled multiply (`lea [n+n*2-3]`); an index expression
   written inline is distributed into the displacement. When the game shows both shapes for the same element,
   write both forms.
2. **Store order decides whether a common load is hoisted (C_vt_003ABEDC::Slot0 0x72810, 32 -> 27).** Both
   arms of `if (held)` start with `g_textBank` (game: ECX in one arm, EAX in the other); ours loaded it once
   above the `je`. The game's arm-1 store order is `mov word [list.pos],bx; mov [text],eax`. Reading the
   string into a local and storing `list.pos` before `text` keeps the load in each arm; pos-first without
   the local scores 34 (the old 32 had the hoist), the local with text-first 32. Left: a whole-body register
   rotation (this ESI/EBP).
3. **A faithful clobber set is not always the lever.** 0x66AC0's IsTeamEvent stand-in clobbered ECX
   (xmmclobber GP row); the src body (EAX only) left the caller at 38. Kept as the more faithful stand-in.
4. Negative results (in the notes): 0xDF6E0 LayoutBase coalesced with the EBX zero (base local, init-0
   switch, pos read first: 16-18); 0xB1EA0 texts IV always set up before cells whatever the declaration
   scope or order (23-58); 0x1014F0 msg wrapper / inline args / late CONV_STACK all 39; 0xF2220 compound
   assignment corners (104).

## esc397: jump tails that hide statements; inlined AddChild + double reset; per-statement inline_depth for raw-SSE bodies (2026-11-04)

Eight 128-133 near-misses; six moved, none matched (harness evidence only), one behaviour fix.

1. **A switch arm that jumps into another arm's call tail runs that arm's following statements too.** 0x76FD0
   ForceCompletion case 1 ends `push 5 / push 2; jmp 0x77019`, and 0x77019 is case 0's `call Retire;
   mov cx,[esi+0x1c]; mov [g_block73B8A0],cx; jmp end`: case 1 also stores the entered position after Retire.
   Our source left the store out (behaviour bug); adding it put `menu` in ESI for cases 0/1 (the store needs it
   after the call) and made both cases the same instructions (128 -> 119). When the game's arms share a tail,
   read the whole tail before deciding which statements belong to an arm.
2. **The inlined CGt2dFrame::AddChild in a widget's set-up is followed by a second reset through the member.**
   0xBD180 allocates its preview node from g_feTexDict.m_textureId's block list in place: the parent link at
   +0x48 first, the eight pos/size/colour stores, the member store, then the same eight stores again through the
   member (`ResetSprite(spr); m_x = spr; ResetSprite(m_x);`, as C_vt_003AB560's Func_BAB00 / C_vt_003AB480).
   The link uses the `CFeBlock *u = list->used; if (!u) block->next = u; else {..}` form. 128 -> 78 -> 63.
3. **A char stack parameter the caller passes as a raw dword is an int.** SetVariant(char) made the caller
   zero-extend (`xor ecx,ecx; mov cl,al; push ecx`); the game pushes EAX straight from an int field and the
   callee stores the low byte. `SetVariant(int)` + `(char)variant` in the body: SetVariant 0xBE1B0 still MATCH.
4. **A header-inline rewrite of a raw-SSE body under a file-wide `#pragma inline_depth(0)`.** CTrafficAxle::Follow
   0x19DFD0 (133 -> 67): Vec4Add/Vec4Sub/operator*(float) and a `float t = s; _mm_div_ps(v, _mm_load1_ps(&t))`
   helper at inline_depth(), `#pragma inline_depth(0)` before each Normalise/Dot/Length (esc392). The game's
   q1 then stays in BX and the point loads follow. `CVec4 pos = m_pos` is a memberwise copy (four integer moves):
   assign `.v` instead. `pos -= tgt` was called out of line (83).
5. **Arms that end with the same store of different values: one variable assigned in each arm, the store after.**
   0x6A480's racer loop stores msg[11] from EDX at the join of the kind 0 / kind 1 arms (tail-merged); `sent =
   out;` / `sent = outB;` then `msg[11] = sent;` gave 129 -> 97.
6. **A local the game keeps alone in a 16-byte slot with an unused 8 bytes after it.** DrawFeIconBox 0xED280:
   the placed position at +0x70 (+0x78 unused) next to white at +0x80. Assigning `at` apart from its
   declaration gave the game's pivot-first product (130 -> 121); at + white as the pos/colour of one
   SFeIconRect local put both at the game's offsets (96), but the game reuses at's slot for the Vec4Min result,
   so the real source has a plain CVec2 there; the tint product still lands at +0x90 (game +0x20).
7. Negative results (in the notes): 0xF1DB0's up-counting `cmp 9` loop counter (indexed for: still dec/jne);
   0x6A480 FindSlotInline early-return form (135-148); 0x1CC910 `g_streamBaseVolume * level` split or
   `freq * (base * level)` (both 156, the game multiplies base, level, freq in order); 0xD3060 not attempted.

## esc398: a register argument reloaded from the wrong spill; CVec2 locals end and-esp frames; if/else byte stores (2026-11-04)

1. **A "callee-saved home swap" can be one wrong register argument (behaviour fix).** 0xDD9C0 (SatNav teardown)
   scored 129 with 59 regalloc rows that read as "the game keeps the zero in EBX and layer+0x10 in EBP, ours the
   reverse". The game's `mov ebp,[esp+0x10]; mov ecx,ebp` before the 0x248 Free reloads the spill slot that the
   prologue filled with `lea ecx,[eax+0x13]` (l13), so that Free takes layer+0x13; ours passed l10, which kept l10
   live in a callee-saved register and swapped every home after it. Fixing the argument gave MATCH. Before tuning a
   regalloc-heavy function, follow each register argument the game reloads from a stack slot back to the
   instruction that filled that slot (the prologue's `lea`/`mov` of the local) and compare it with ours.
   fieldcheck --args only checks constants; register arguments need this by hand.
2. **A float pair local as CVec2 removes the `and esp,-8`.** BuildUiStrip 0x1C0430 (entry-aligned EBP frame in the
   game, `ebp8`): the normal as `CVec2 n(0 - dy, dx)` scaled in place (`n.x *= inv; n.y *= inv; n.x *= t;
   n.y *= t;`, thickness halved in place) instead of float nx/ny/ox/oy gave the game's frame, the count-slot
   reuse for the Sqrt input and xmm3 thickness (135 -> 76). `1.0f` instead of `g_k3B168C[0]` hoists the constant
   into XMM5 as the game (the incomplete extern array is re-read after every store). CONV_STACK(count/uvs) and
   segs indexed (`segs[i].x`) with corners walked as `*corners++` and `uvs += 2` at the end of the body gave the
   game's eax/ecx/xmm3 + two stack params (44). Header pointer walks (69-87) and all-index forms (76-78) were worse.
3. **A byte the game stores in two arms (`jge; mov [eax],0x26; jmp; mov [eax],0x1a`) is an if/else with the store
   in each arm**, not `x = c ? a : b` (which became setge/dec/and/add). The ternary's extra register also hoisted
   the zero into EBX and pushed one more callee-saved register, which explained the `sub esp,0x28` vs 0x2c "frame"
   difference (0x11BC60 134 -> 58; `CVec4 *pos = &m->row[3]` for the q copy 58 -> 46).
4. **Matrix temporaries the game puts in one slot = one variable reused for the results.** 0x10A490: d (the
   diagonal), the first product and the second product all live at esp+0x30 in the game. `d = *Mat3Mul(&tmp, d,
   rt); d = *Mat3Mul(&tmp, r, d);` gives the game's 0xEC frame (ours 0x11C) but scores 196 (r and tmp slots swap);
   no declaration order changed that. Open lead.
5. **Negative results.** 0xB1190: the real out-of-line CFeListPos::Prev in the driver is called, not inlined, by
   our harness (171), so the game's re-read of view->pos after the inlined decrement stays open; `int count = total`
   before the Up store reproduces the re-read but reorders the adds and stores (129). 0xC0230: dead-asm pinned
   helper params or local copies, and `const float &` copies, all 155; SSE scalar intrinsics on the param
   addresses 122 (kept). 0x178B80 not attempted (long convention history in its note).

## esc399: re-read globals are escaped; by-value helper params hold a global across a call; per-call CVec2 scopes (2026-11-04)

1. **A global the game re-reads after unrelated stores is address-escaped.** C_vt_003AB498::Setup 0xD0150 reads
   s_border (0x407B00/0x407B04, `{16,16}`) four times, once after each store through m_clip (`subss xmm1,[0x407b00]`
   after `mov [eax],ecx`); ours loaded both floats once into XMM2/XMM3. LTCG keeps a global in a register across a
   store through a pointer only when it can prove the address never escapes. Making s_border non-static alone
   changed nothing (138); adding a driver array `void *volatile g_w498BorderEscape[] = { &s_border };` gave the
   game's reloads (138 -> 92; Release/ScrollDown/ScrollUp/PlaceCursor stay MATCH). The XBE has no data pointer
   to 0x407B00 (dword search), so where the game's escape comes from is open: the coordinator should check the
   function in ltcgfull. The reverse case (the game hoists globals into XMM across a loop of stores, ours
   reloads) means something in our build escapes them (0xEAA10's note).
2. **A global held in a callee-saved register across a virtual call = a by-value inline helper parameter.**
   HandleJoinInfo 0xFDBA0: the game loads g_73B938 into EDI before `call [edx+0xec]` (AddScore(-f98)) and pushes
   EDI for the next AddScore. The C order `AddScore(-f98); AddScore(g_73B938);` must re-read it after the
   virtual call. `static __forceinline void ModeMoveScore(int sub, int add)` evaluates both arguments first.
   With one `CRacerEndBlock *e = RACER() + 0x16d0` pointer for `ns->m_44 += e->f98 - g_73B938` (folds to
   `[racer+0x1768]`) and the second f98 read (`add eax,0x16d0` kept, `[eax+0x98]` after the store), 114 -> 97.
3. **Stand-in conventions from the real body's register use (esc382 again).** 0x198250's stand-in came out
   this=EAX, then ESI. The real body keeps `other` (computed from racer) in ESI across a second virtual call, so
   LTCG leaves `this` in the callers' EDI. A stand-in with that shape (opaque call, `other` from racer, a second
   call, then the swap) gives EDI. ApplyPendingProfile 0x61E00: the real body with ProfileAdd (ESI/EDI + 2 stack),
   ApplyProfile (EAX) and RefreshMenuLists (stack) stand-ins gives req=EBX, delta=EDI. Together 138 -> 131.
4. **Per-call CVec2 scopes for repeated constant arguments.** 0xCB5F0's two SetImage calls both pass an (80,40)
   size. The game stores 80/40 again into a fresh slot for the second call, keeps 80/40/s_icon_x/s_textY in
   xmm2/3/4/1 across the first call (SetImage is an XMM leaf) and re-reads s_barW. The fix: `float iconX =
   s_icon_x, iconY = s_textY;` and each call in its own block with its own `CVec2 imgSize(80,40), imgPos(..)`
   (136 -> 108 for the first form, 102 with the second call scoped too).
5. **Frame slots ignore declaration order.** On top of 4, five declaration orders (size/uv/pos in the second
   image block, textPos before the colours, col after the float locals) all produced exactly the same slots
   (102). Don't spend variants on declaration order to move a local's slot. Scoping and sharing do change it:
   one shared CVec4 for both colours 110, the second block unscoped 108.
6. **`int j = n - 1` (esc396) in CSkid::AddPoint 0x3B430, 138 -> 43.** The game's `dec eax; shl eax,5; mov edi,eax`
   and `add eax,-2; shl eax,5` are index locals j/k. The side stores through skids.h's CopyXYZ give the game's
   `lea eax,[edx+eax+0x10]` and then +4/+8. Left: ours spills &pts[j] from the `last` read for the straight-path
   store (the game recomputes `[edi+ebx]`). An alias `q = pts` for the store changed nothing.

## esc400: inlined helpers on a sub-object; out-pointer stand-ins that hide memory effects; values per case, one call (2026-11-04)

1. **`add reg,K` then small displacements in an inlined copy = the helper takes a pointer to the sub-object.**
   CB3SatNavComponent::Func_DAC70 0xDAC70 expands SetPhase 0xD7730 twice; the game computes `add eax,0x20` once
   and stores at `[eax+4]`/`[eax+8]` (CFeFlashParams m_24/m_28 at sprite+0x24/+0x28), where ours folded
   `[eax+0x24]`. The out-of-line SetPhase uses `[eax+0x24]` (folded). The fix is a forceinline helper taking
   `CFeFlashParams *` called with `&spr->p` (139 -> 124). Then copy the out-of-line copy's statement form: SetPhase
   stores m_24 in each arm, and our helper's single store of an `a` temporary gave other XMM homes (124 -> 53).
   Finally the sprite pointer is a local tested at the loop head (`mov eax,[edi]; test eax,eax`, not `cmp [edi],0`)
   and used for the else arm's two stores, while the m_2c stores keep `Spr(i)` (re-read). Result: MATCH, including
   the game's `jmp head; lea esp,[esp]` loop-head pad, which follows from the code size in front of the loop (esc166).
2. **A caller that re-reads a member pointer after a callee that only writes `*out`: make the stand-in's memory
   effect unknown.** CB3TableComponent::Func_ED6C0 0xED6C0 calls FeTextCharPos 0x1C3380 and FeTextCharSize
   0x1C34A0. Both game bodies only store through their out pointer, yet the game reloads `m_18` and `m_18[i]` after
   each call. With the real bodies as stand-ins, LTCG proved the widget unchanged and kept `&m_18[i]` in ESI. One
   `*g_wild9 = 0;` per stand-in (a store through a `static int *volatile` pointer: no call, no XMM clobber) gives
   the game's reloads (140 -> 96). The game's LTCG evidently does not see these callees' writes as precisely as ours
   does. Then the two `k * 38`/`k * 19` products written inline in place of the k19/k38 locals: 96 -> 73.
3. **Per-case values with one call after the switch.** OpenDetail 0x80730's inlined switch has three
   `Setup(first, lo, hi, 0, 1, 0)` calls in our source; the game's default arm is `xor eax,eax; xor ecx,ecx; jmp`
   into the shared call, and its zero arguments are pushed from ECX. That is `int lo, hi;` set per case
   (default 0/0) and ONE call after the switch (140 -> 48). Also, of two cases with identical call tails the one
   written LAST keeps the tail and the earlier one jumps into it: the caption switch matched once case 1 was written
   before case 2 (the game's case 2 falls into the SetText and case 1 jumps back), 48 -> 33 -> 11 after a goto-shared
   tail was replaced with plain calls.

## esc401: copy kinds name the source form; two slots from one lea; temporaries in declaration order (2026-11-04)

1. **The instruction kind of each struct copy tells construct from assign.** C_vt_003A94FC::V02 0x15F0A0 (orbit
   camera Enter) had a frame 0x30 smaller than the game's. The game's tail is LookBasis 0xBFB50 writing its result
   slot (EBX = `lea [esp+0xd0]`), `m.row[3] = q` stored INTO that slot (so `m` is the slot: `CMatrix m =
   LookBasisCall(..)`), a `rep movsd` of m into a second matrix (the compiler-generated copy constructor:
   `CMatrix r = m;`), then four `movaps` rows into a third matrix that CQuatPos::FromMatrix's GetQuatOf 0x11B10
   reads (an assignment: `CMatrix r2; r2 = r;`), the pose position coming from r.row[3]. Ours had `CMatrix m; m =
   LookBasisCall(..)` (an assignment: movaps rows out of the slot) and one `CMatrix r = m`, so the copies came out
   in the opposite order. Same for vectors: `CVec4 d = live->m_pos;` copy-constructs with four dword moves, the
   game's `movaps [edi+0x30]` is `d.v = live->m_pos.v`; and the game reads TransformPoint's result through
   `[eax]` and keeps q in its own slot (`CVec4 q; q = TransformPoint(..)`, the esc179/retslot rule). 143 -> 98 ->
   73; the same three changes on the twin Update 0x15F270: 217 -> 147. Left in both: slot packing.
2. **One `lea` stored into two slots is two locals.** RenderLobbyCube 0x3FEE0 computes `lea eax,[ebx+0x580]` once
   and stores it to [esp+0x34] (XGMatrixMultiply's out) and [esp+0x3c] (the inlined XGMatrixTranspose's input).
   A second local `char *transIn = gm + 0x580;` declared after viewProjT and used only for the transpose: 139 ->
   122, and the frame is the game's 0x64. (On the twin RenderEnvCube 0x3FA20 esc386 found the same change worse,
   138 vs 103, so score it per function.)
3. **Per-call temporaries follow the declaration order.** FxInit17EE00 0x17EE00 reads three components of a
   by-value `FxEnvColour()` (`return *(const CVec4 *)&g_environment..`), one temporary per call, each a four-dword
   copy. The game's temporaries sit at +0x20 (z read), +0x30 (y), +0x40 (x) with the loads in z,y,x,w order;
   ours had y first. Declaring `ey` before `ez` (the sum stays `ez + ey + ex`): 144 -> 135.
4. **A stack `this` that survives a plain caller is the body's.** FeListScroll 0xEAC60 (game this=ESI, ret 4)
   comes out with this on the stack (ret 8). R7d says a callee-saved parameter's home follows the caller's
   alignment context, and its only caller Select 0xEAA10 is `and esp,-16`. Probe: a second call from a plain
   `static __declspec(noinline)` driver helper with no aligned object: still ret 8, so the cause is the body (ours
   homes this in EDI, reuses EDI for locals and reloads [ebp+8]; the game never writes ESI). Run this probe
   before reshaping callers.

Negative results (score unchanged, for the next attempt): CTrail::AddPoint 0x365D0 (big=ECX/height=XMM4 vs the
game's AL/XMM5) does not depend on the dead-asm pins' register (`mov edx, this` instead of `mov eax`), on
dropping CONV_STACK_THIS, or on a ternary pool select. 0x14F690's in-line CRandom steps: an inline
`StepSeed(int *)` plus the member read `(unsigned)m_randA` gave the game's `(hi + b) + lo` order (139 -> 129), but
the game's B-into-A's-register and m_randA reload for the sign test did not follow from `seed[1] = seed[0] +
seed[1]` or a helper returning `(unsigned)seed[0]`.

## esc406: fieldcheck.py --codeargs (code addresses used as data) (2026-11-04)

esc404 found by reading that 0xEBE20 passed `g_2dTextDraw[1]` (Draw2DTextShadowA 0x1C2110) as a sprite's draw
callback where the game pushes Draw2DTextB 0x1C51A0. The harness masks addresses, the harness table was `{0, 0}`,
and `--args` (esc393) compares only integer constants, so no tool saw it.

- **`python tools/fieldcheck.py --codeargs [--tu S] [--va 0x..] [--matches]`** (tests: `tools/test_fieldcheck.py`
  class CodeArgs). Per NONMATCHING function, every code address used as data on both sides: immediates of
  `push`/`mov`/`cmp` (a pushed callback, `mov [reg+k], F` = a field store such as `spr->draw = F`, `mov reg, F`),
  and 4-byte loads from an absolute address that holds a function pointer in the game (`push [0x3A7AE0]` =
  g_2dTextDraw[1]; ours through the harness map and the symbol's game address, AbsMap as in esc389). The game's
  immediates count when they are a function start (start lists, symbols.csv function rows, FUNCTION annotations,
  prototypes with an address comment); ours are mapped to game VAs through the TU's annotations, the names of the
  functions the game uses (retslot.resolve), then the undecorated name in that index (`?Draw@CFoo@@..` ->
  `CFoo::Draw`). Both listings are clipped at the next function start (disasm_func only stops at int3). Each
  reference gets a slot: (callee, n-th site of that callee, push position) or the store displacement.
  Comparison as multisets: same function and form = fine; same function, direct vs table load = TABLE; the rest
  pair by slot, then by context in address order: DIFF (another function), DIFF/T (one side a table load: the
  esc404 shape), UNNAMED (ours has no game address: a driver stub), NULL (ours has the constant 0 in the same
  slot: a zero `const` harness table folded into the push), UNDEF (game-only, and the harness defines no symbol for
  it: our push/store holds 0 under /FORCE:UNRESOLVED, read the source), MISSING, EXTRA. Hidden: count
  differences (the game keeps `mov ecx, offset F` in a register for two stores), references found inside a callee
  the other side calls instead of expanding it (game body of the callee, two levels: SetupBar/SetupPanelEx
  inlined in the game, called here), the identical-folded empty constructor 0x1A9C40 (`mov eax,ecx; ret`) the
  eh vector constructor iterator takes, integer immediates outside push/mov/cmp (0x1A4710 `add edi, 0x363C0`), and
  a slot where ours has the same integer (0x22F60 stores the size 0x20800 = CGameOptions::Apply's VA).
  Output build/reports/codeargs.tsv, about a minute tree-wide, no compile.
- **Validation.** The pre-esc404 widgets_007 (9d408934~1, built in a scratch harness dir: score 762 as recorded)
  gives `0xebe20 NULL 0x1c51a0 Draw2DTextB push@0xec046  ours: 0`. `--matches` over 3292 MATCH functions gives
  only UNNAMED rows (9 in 5 functions: NetSessionLobbyCallbackA/B for Func_FD710/NotifyLobbyEvent 0xFD710/0xFD720,
  LobbyStateCallback for LobbyLoginCallback 0x1BA500, DvdFFlush for the folded return-0 body 0x24B90): names
  without an address, not bugs.
- **Result at HEAD: one behaviour bug.** 0xBA1C0 CB3BackgroundComponent::Func_BA1C0 (C_vt_003AB4F0.cpp,
  BA1C0Sprite) gave the +0x3C/+0x40 icon quads DrawFeQuadIcon90 (0xF9650, texture 0x90); the game loads
  `mov ecx, 0xF96A0` (DrawFeQuadIcon92, texture 0x92) at 0xBA5D0 and stores it at 0xBA5D5 and 0xBA68C. Fixed, plus a
  distinct DrawFeQuadIcon92 stub in the driver; score 377 -> 377. Remaining 15 rows in 8 functions are false
  positives: UNDEF (0xA9D10/0x9CB60 g_2dTextDrawB[1], 0xEF600 Draw2DTextB, 0xD2020 cell callbacks and
  DrawFePanelEx: the source names the right function, the harness defines none), UNNAMED/EXTRA naming
  (0x98E80, 0x9D580), 0xC1BD0 (source stores DrawFeCellFitB in both arms), 0x1659A0 (FlowKindCallback passed to a
  stand-in Cast that LTCG specialised into a direct call).
- **Split lesson.** symbols.csv rows from the ps2 map can sit inside a function: 0xA1C90
  CB3OnlineLobbyPage::SetupTableData is mid-0xA1AC0 (one `ret`, at 0xA2639). Clipping at symbols.csv addresses lost
  the whole second half of 0xA1AC0; function ends now come only from the start lists and FUNCTION annotations.
- **Rule.** Give every callback a source passes a harness definition with a distinct body (ICF folds identical
  stubs into one address, so DIFF cannot be seen), never a `const` table of zeros (esc404).

## esc404: a stack param from a body with too FEW memory re-reads; const draw tables hide wrong callbacks; untrusted calls for providers (2026-11-04)

Func_EBE20 0xEBE20 (widgets_007, 762 -> 224). The game takes page=ECX and keeps `w` on the stack (ret 0xC);
ours took page=EAX and w=EBX (ret 8). This is the mirror of esc402: there our body held one value too many
(a hoisted `m_cc`); here it held too few memory accesses. The game's body re-reads the widget rows at every use
(`mov eax,[ebx-4]` for w+0x80+i*12 after each store through another pointer, `[ecx-0x14]` for the node row),
builds every position as a by-value CVec2 operator temporary (`CVec2(left, y + 3) - size * CVec2(0, 0)`,
`off = spr->size * CVec2(0.5f, 0.5f)`, `node->pos = spr->pos + off`, `spr->pos = CVec2(0, 0) - off`: each
result goes through a stack slot and two integer moves) and expands CGt2dFrame::AddChild in place (a
`static __forceinline` copy of the 0x1C1530 body with the parent stored first, the per-TU FeAddChildInline
that 13 widget TUs already carry). Our draft kept `a`, `b`, `n1`, `n2` in locals and wrote scalar float
statements: with fewer loads and no temporaries the allocator had room for `w` in EBX. Writing the
member-re-read form put `w` on the stack (544, then 251 with the inlined AddChild); the last step to page=ECX
was the owner select as a ternary (`d4 ? d4 : d0`, one store after the join, esc402): the if/assign form
stored per arm into ECX and pushed page into EAX. Further: uv0/uv1/pivot/anchor.x as CVec2 locals set once
before the loop (the game copies them memberwise from their slots into each sprite: the stores are hoisted
only because they are declared outside the loop), and `float left = g_fe_571B24` before the loop with the
global ESCAPED in the driver (the game keeps it in XMM7; unescaped, LTCG re-reads the global at the use and
the local costs nothing: 251 -> 237). Declaring `left` first was worse (245): the remaining difference is the
choice of which of five invariants (0, 1, 0.5, left, x0) loses an XMM register, plus `i` vs `owner` in EDI.

BEHAVIOUR FIX found by reading the operand, not by a tool: the game pushes the immediate 0x1C51A0
(Draw2DTextB) as the label sprite's draw callback; ours passed `g_2dTextDraw[1]` (Draw2DTextShadowA,
0x1C2110). The harness defined `const g_2dTextDraw[2] = { 0, 0 }`, so our build pushed the constant 0, an
immediate that fieldcheck --args and datacheck cannot pair with an address. Rule: a harness that defines a
const function-pointer table as zeros hides which entry (or which direct function) the source names; give
such tables distinct stub entries (as render2d_005/C_vt_003AB5D0 do), and treat a `push imm` of a function
address in the game where ours pushes 0 as a wrong callback.

Caller effect: FeListScroll 0xEAC60 went 417 -> 437 with the callee's right convention (ours now homes `cur`
in EBX from entry, frame 0x94 vs 0xa4). Kept: the callee gained 538.

C_vt_003ABEE4::Activate 0x7BE00 (149 -> 52): alignscan says realign8+pad (a provider: `and esp,-8`, `push ecx`
pad, every call aligned), ours had no frame at all, kept a zero in EBX and `this` in EBP. The driver called
Activate directly from HarnessEntry, which made it AE (no realign). Calling it through
`ALIGN_UNTRUSTED_CALL(g_ee4Screen.Activate())` (align.h) gave the game's prologue, this=EBX from [ebp+8] and
immediate zero stores; the rest is scheduling. Check `python tools/alignaudit.py <src>` for AND-MISSING on
every NONMATCHING provider before register work: the zero-register and `this` homes follow from the frame.

DrawFeIconBox 0xED280 (96, unchanged): separate `CVec4 white` / `CVec2 at` locals give the game's frame size
(0xc4, the Vec4Min result then shares `at`'s dead 16-byte slot) but a worse slot order (121); the one-struct
form stays the best score. MSVC canonicalises `a + b` / `a * b` of two CVec2 memory operands: swapping the
operands in the source did not change which one is loaded first.

0xE0080 (no edit): the `&m_isVehicle` value is stored into the second dword of the first GetLayoutPointAt
result slot in BOTH arms (and pushed as an extra cdecl argument in the reverse arm), but not for the later
calls, so it belongs to the temporaries passed to FeSlotSlideTo/From, not to the callee's declaration.

## esc403: memset intrinsics do not feed the zero register; tail-merged return blocks (2026-11-04)

**Small memset blocks.** C_vt_003B122C::Init 0x17D790 (149 -> 12). The game's per-player loop clears a 3-byte
flag group twice as `mov ecx,ebp; xor eax,eax; mov word ptr [ecx],ax; mov byte ptr [ecx+2],al` (x2), with a fresh
`xor eax,eax` right after `mov eax,9` and a pointer copy into ECX. That is the inline expansion of
`memset(p, 0, 3)`: the intrinsic makes its own zero and its own destination register. Our source wrote the block
by hand (`*(short *)p = 0; p[2] = false;`), and those four zero stores pushed the function over esc50's
">= 4 zero stores" threshold: ours had a function-wide `xor ebx,ebx` (`push ebx` in the prologue, `bl`/`bx` in
every store), and the loop walkers were moved off EBX/EBP. With two `memset(m_flags3[k], 0, sizeof m_flags3[k])`
calls the EBX zero disappears; the first loop then zeroes through a per-loop hoisted EDX (`mov [ecx-0x108],edx;
mov [ecx],edx`, byte store as an immediate) and the tail through `xor edi,edi`, exactly as in the game. Left: the
mode-object reloads before the three vcalls pick EAX where the game picks EDX/ECX (12; inverted if/else 46).
Signature to look for: a `xor eax,eax` rematerialised in the middle of a block next to word/byte stores through
a register copy of a pointer, in a function whose game version has no callee-saved zero register.

**Tail-merged return blocks.** CNetSession::IsClockStable 0xFE6F0 (36, unchanged). The game keeps the shared
`xor al,al; pop esi; ret` block right after the first `jge` and has the two later float `ja`s jump back to it.
Ours sinks the merged block to the end in every form that merges it (if/else, early return, two ifs, goto to a
label inside the early block: all 36). With `return !(avg > .05f || avg < -.05f)` the two returns differ (int
form) and are not merged: the early `return false` then stays inline (54, other rows worse). So the position of a
merged block follows the merge, not the source position of its first copy; the game's layout needs a form that
merges into the early copy, still unknown.

**Negative results.** OpenDetail 0x80730 (11): as a member `bool CDetailView::Open(int a, int b)` the homes stay
swapped (this=EAX); CONV_STACK_THIS sends `a` to the stack as well (75), so in ours `a` is a stack param on its own
merit (R2), while the game gives it EAX. The SetCurrentScreen inline (screenmgr.h) is the same code as the
open-coded block. DrawCollisionTris 0x116E30: moving the colour g/a stores into the loop (to get them sunk past
the loop guard by store hoisting) keeps them in the loop (156 vs 145).

## esc402: a stack `this` from one hoisted member load; explicit switch cases; macro vs function arg order (2026-11-04)

FeListScroll 0xEAC60 (widgets_007, 0x94F bytes) came out with `this` and `cur` on the stack (ret 8, `this`
homed in EDI and reloaded from [ebp+8]) where the game has this=ESI for the whole body (ESI never written or
saved; `ret 4`). esc401 had shown it is a body effect (a plain noinline driver caller gave the same). The
bisection: `#if 0` around switch cases, re-scoring the convention line of `harness.py --show`: with only the
mode 3/4 case `this` became a register param; adding mode 0 alone put it back on the stack. Mode 0's loop
held a `char *buf = Raw<char *>(0xCC)` local hoisted above the loop (and a `dst = buf + k*0x20` pointer),
which the game does not have: it re-reads `[esi+0xcc]` at every use (`mov eax,[esi+0xcc]; add eax,ebx`),
three times per iteration. One extra long-lived value in a loop that already used EBX/EDI/ESI was enough for
LTCG to give up the register `this`. Writing the cell address as an accessor (`ListCell(this, k)`) in all
three record modes: convention SAME, 949 -> 527.

Rule: a param that our build puts on the stack while the game keeps it in a callee-saved register is a
register-pressure verdict on the body. Look for values the game re-reads (a member or global loaded at each
use) that our source caches in a local, and bisect by case/block with `#if 0` to find the block that flips it.

Other levers from the same function:
- `switch (m)` with a 5-entry jump table and `cmp eax,4; ja exit` where entries 3 and 4 point at the same
  block: the source has `case 3: case 4:`; `default:` gave a compare chain and also ran the block for every
  other mode (behaviour fix, 1190 -> 949).
- The one-line `LS_SIGNED(dst, val)` statement macro fixed `p = dst; v = val` order; the game reads the value
  first (`mov ecx,[rec+0x18]` before `mov eax,[esi+0xcc]`). A `static __forceinline` function evaluates its
  arguments right to left: value first (513 -> 500).
- Record loops: the game's loop pointer sits at row+0x13 (`lea ecx,[edi+0x13]`, fields at [eax-1], [eax],
  [eax+5]) in modes 1 and 2. A typed `const SResultRow *rows = ...events[idx].results.rows;` indexed
  `rows[k].colour`/`rows[k].name` reproduces it in mode 2 (494 -> 417), mode 1's `SRecordRow` the same
  (500 -> 490); the full `((SRecords *)&g_progress)->events[idx]...` expression per access was worse (506).
  include/profile/records.h's SResultRow got its fields (name, car, colour, value, name2; layout unchanged).
- Mode 2's default-name arm stores no `frames[k] = -999` (0xEB133-0xEB13E): behaviour fix.
- Neutral: declaring the six arrays at the top or in reverse order (slot order did not move at all);
  worse: moving `m_5c = spr` above the `anchor` CVec2 in ListPanel (462).
- Caller Select 0xEAA10 139 -> 136 from the callee's convention alone.

0x1489B0 (audio_014, CAmbientSlot::UpdateDoppler): the game loads `r->m_driver` once right after the
`r->m_dc = dist` store (`mov edx,[eax]`) and uses it for m_speed, m_pos and m_at; a `Driver *drv =
r->m_driver;` local at that point gives that load, EBX for the pos copy and the third callee-saved push
(145 -> 109). A `const float *pd = &dist` for the `_mm_load1_ps` was neutral.

## esc405: a spilled result flag means one shared exit; ECX stand-ins; dead stores that disagree per caller

**One `return flag` at the end (0x1A9600 ApplyNiceOncomingBehaviour, traffic_005, 152 -> MATCH).** The game
stores `mov byte [esp+0x13],0` at entry and its failure exits read it back (`mov cl,[esp+0x13]`), falling into
the success path's own exit block (`mov cl,1; ...; jbe exit; ...; exit: pop edi; mov al,cl`). That is a phi at
one exit, not early `return false`s: the source had `bool dodged = false; ... if (!ok) goto done; ...
dodged = true; if (..) StartHorn(i); done: return dodged;`. The flag is live across the GetFrame call, so MSVC
spills its 0 instead of rematerialising it. Early `return dodged;` statements fold to `xor al,al` per exit;
neither `bool dodgedSlot[1]` nor CONV_STACK(dodged) changed a byte (96 both). The same function's other levers:
- the `side` test the game writes as `comiss side,[-20]; jbe fail; comiss 20,side; jbe fail` is
  `if (!(side > -20.0f && side < 20.0f))`, not `side <= -20 || side >= 20` (`comiss -20,side; jae`): 50 -> 38;
- `lea edi,[edi+ebx+0x30]` and later `movaps xmm1,[edi]` = a `const CVec4 *racerPos = &racers[i].pos;` pointer
  (the old note's "racers[i].pos instead of the racer pointer: worse" was measured with the wrong GetFrame
  convention): 38 -> 1;
- the frame (0x68 vs our 0x78) = the GetFrame out-local is a CMatrix: GetFrame 0x19FFA0 writes only `out->m`,
  and the game reserves 0x40 bytes, not the 0x50 CTrafficFrame: 1 -> MATCH. Caller 0x1A9170 60 -> 38.

**ECX for a stand-in's `this`.** The GetFrame stand-in read `this` after its opaque `g_fp()` call, so LTCG gave
it ESI (callee-saved); reading the fields first gave EAX (R3, first scratch); `g_sink = 1 << (int)this;` as the
first statement (a shift count must be in CL) gives ECX, the game's register. 0x1A9600 152 -> 96 from the
stand-in alone (harness/traffic/traffic_005.drv.cpp).

**Dead stores can disagree between callers of one callee (0x142990, audio_014).** The game keeps every
overwritten CSoundParams default in AmbientLoopStart (xyz = FLT_MIN, m_sound 0 through an EBX zero, looped 0,
volume, min/max distance), i.e. params escapes there (esc21), but AmbientSlotStartA/B 0x147EA0/0x147F90 in the
same TU, also calling Play 0x1CD8D0, drop theirs and need a non-escaping Play stand-in. Making the stand-in
escape (`g_abEscapeParams = params`) took 0x142990 150 -> 50 and cost both MATCHes, so it was reverted. Since
escape is flow-insensitive, something in 0x142990's own body must expose `&params`; not found yet.

**Smaller ones.** 0x1C99D0 FindBankSound 149 -> 133: the game's 64-bit compare starts `cmp keyhi, ekeyhi`
(key first), which is `if (key < ekey) .. else if (key > ekey)`; `ekey > key` puts ekey first (135); and
`if (!target || !entries[0x3A9]) return 0;` with the count read after gives the game's single early-exit block
(133). 0x1B2CE0 Utf8ToUnicodeChecked 153 -> 99 with esc68's `kTrailingBytesForUTF8[(UTF8)*src]` index.

## esc408: a call inside another call's argument list; a register param chosen by the callee's body; symstarts.py (2026-11-04)

**A call the game makes BETWEEN the pushes of another call is written inside that call's argument list.**
FlushLink 0x1A6A30 (src/world/trafficmodels.cpp): the game pushes SpawnOnLink's last five arguments
(arg[2], arg[1], arg[0], m_times[link][type], nodeValue), then calls CCurve::ParamAt 0x19E160 (path in EAX, param
in XMM0), then pushes its XMM0 result and the remaining arguments (0x1A6AC3..0x1A6AFA). MSVC evaluates the
arguments right to left and pushes each as it goes, so a call that sits among the pushes is an argument
expression; a `float t = path->curve.ParamAt(ev->param);` local put the call before every push (163). Written
inline: 163 -> 103. Signature: `call` with pushes on both sides that belong to one later call. Also: a value the game
derives with a compare on MEMORY (`cmp byte [esi+0x18],4; setne`) while it loads the same field into a register
separately (`movzx edi,[esi+0x18]`) is computed from the field, not from the register local (`mask` from
`ev->type` declared before `int c0 = ev->type`): 103 -> 101.

**Which of a callee's params gets the register is decided by the callee's BODY, so a wrong register at a call
site can be the callee's fault.** FxUpdate_1839E0 0x1839E0 (src/physics/corona.cpp) kept fx in EBX for its whole
body; the game keeps fx in its stack slot and loads car into EBX per switch case. Cause: FxCarEffects185360
0x185360 is called `push 1/0; push fx` with car in EBX (its body reads [ebx+0x160] first), but our draft of it
(same TU, so LTCG chose from its body) gave EBX to fx and took car on the stack. CONV_STACK(fx) in the callee
moved fx to the stack but car did not take the register (it stays [ebp+0x10]: 158 -> 152); declaring the callee
(car, fx, player) gives the game's stack order fx, player and 154, with car still on the stack until the
callee's own body is closer to the game (its draft scores 2032). Check `conv callee` lines of `harness.py --show`
*and* the pushes: convprobe reports a register param of an aligned-frame callee by its first read.

**Smaller ones.** RoadLinkReaches 0x178630 157 -> 125: the game's two walks are plain loops (`while (id != 0xFF)`
with a break for the blocked link-0 walk, `for (;;)` returning false for link 1), not done-flag loops; the
loop-invariant `seg->m_track->m_nodes` is a local above the loop (the game's [esp+0x14] reloaded at the latch),
while link 1 re-reads it through seg (ours CSEs it: the remaining difference). Construct 0x17E8A0: a colour
scale written as a struct returned by value and assigned costs 161 -> 581 (four dword copies through a temporary).

**tools/symstarts.py** checks every `func` row of config/symbols.csv against orig/default.xbe: a row that is no
known start (Ghidra's functions.csv, function_starts_vtable_agent.csv, `// FUNCTION:` annotations) is
MISALIGNED (not an instruction boundary of the containing function's linear disassembly), MID (a boundary inside
a function, not after ret/jmp/padding), FALLIN (a Ghidra-only start where the previous function falls through:
a false split), MERGED (a boundary after ret/jmp/padding inside a Ghidra function: a real start Ghidra merged),
GAP-PAD / GAP-RET (outside every Ghidra function after padding or a ret/jmp: library code such as DSOUND is packed
without padding). On 2026-11-04 (after esc406 dropped 0xA1C90): 2813 START, 23 GAP-PAD (D3D render-state
setters 0x354980.. and 0x34E530, 0x3574A0, cilmatch rows), 3 GAP-RET (0xFD7D0 HandleFD7D0 after `ret 4`,
0x94DD0 LobbyAddDone after `jmp`, 0x2F8CA1 ApuInterruptDpcRoutine after `ret 4`), no MISALIGNED/MID/FALLIN.

## esc407: an unsigned short register param goes to the stack; index-form reads escape CSE; in-place float helpers (2026-11-04)

**A small-integer param that the game's LTCG-custom body uses unextended is `int`.** CRoadSeg::FindFreeRoadNode
0x18E2F0 (src/vehicle/vehiclemodel.cpp): the game takes node=ECX, this=EDX, ret 0x10 and indexes with ECX directly
(`lea esi,[ebp+ecx*4]`, no movzx). Declared `unsigned short node`, our body read it as `movzx ecx,word [esp+4]` and
LTCG left it on the stack (ret 0x14) whatever the body did; `int node` gave the game's convention at once (72 -> 27).
The callers (0x1709F0 in src/ai/C_vt_003B1204.cpp, the MVP-only 0x18C940) pass their int node WITHOUT the old
`(unsigned short)` cast, so they emit no movzx either: 0x1709F0 stayed MATCH. (esc293 had tried `int node` but kept
the casts at the call sites, which cost 0x1709F0 a `movzx ecx,si`.) Signature: convverdict DIFF with ours one
stack dword more, and a `movzx r,word [esp+k]` as the body's first use of that param.

**Before that, in the same body (146 -> 72):**
- the esc405 shape for a search loop: the game stores `found` (0) into flag's dead arg slot and the loop exit reads
  it back (`mov al,[esp+0x1c]`) while the early exit returns `mov al,cl`; ours folded to `xor al,al`. Source: `found
  = true; break;` on success, then `if (found) { *outSeg = s; *outNode = nextNode; } return found;` with `s`
  declared above the loop (146 -> 112). The success stores and `mov al,1` still come out as their own tail.
- MSVC does not CSE `g_roadSegs[next].m_track` (scaled-index addressing `[ebx*8+0x60ea30]`) with `s->m_track`
  (`s = &g_roadSegs[next]`, `[ebx+4]`). The game reads the node flags through the index form at the loop head
  and re-reads `s->m_track->m_nodes` at the latch after a read-only callee (IsRacerIdFree 0x18E2A0; rocallee
  SAME-RO); ours, with both through `s`, kept the head's pointer across the call: write the head read in the
  index form (112 -> 87). Same symptom as esc408's RoadLinkReaches 0x178630 latch re-read (untested there).
- `int dir = !flag;` before `nodes = m_track->m_nodes;` gave the game's entry (`xor eax,eax; test bl,bl; sete al`)
  and moved our `this` out of EAX (87 -> 72).
- A third harness call site (the game has three) changed nothing here: the convention came from the body.

**An inline float helper that returns its modified argument (`h = Boost(h, s)`) costs a fresh XMM for whatever
follows; one that updates the caller's variable through a reference keeps it in place.** CMenuInput::Update
0x19A10 (src/game/game_009.cpp): after StickBoost the game clamps h in XMM1 itself (`movaps xmm1,xmm0` in the
-1 arm); ours copied h to XMM0 before the branch, which pushed every later XMM number up by one. `static inline
void StickBoost(float &digital, float stick)` called as `StickBoost(h, sx);`: 109 -> 28. Also: the second clamp
written `if (v < -1 || v > 1) v = v < -1 ? -1 : 1;` re-tests; the game's is `if (v < -1) v = -1; else if (v > 1)
v = 1;` with both arms tail-merged through one constant register (154 -> 109).

**Not solved (notes in the source):** FeTextRectsB 0x1C4FA0 152 (n and ctx swap EAX and the arg slot); the
FormatWithText-style ordering items of 0x9D580/0x8E8D0 were not reached; Func_2A180 0x2A180 155: removing the
`volatile` from the mode param puts mode in ESI as in the game but loses the game's four -1 registers (166), and
a payload store loop (197) fully unrolls through one register; CNetSession::Func_1B7AB0 0x1B7AB0 153: the game
hoists `mov dl,1` and tests `test byte [m],dl` / clears `and byte [m],0xfe` in memory (untried lead: the test
written against a non-constant mask variable).

## esc409: one local per index offset (rematerialised, not folded); escaped globals keep a store first (2026-11-04)

**An index the game computes as `lea ecx,[reg+k]; shl ecx,4; lea edx,[ecx+base+4]` (the +k NOT folded into the
displacement) is a named local `int layerK = layer + k;`, one per offset.** CB3VOptionsSelectComponent::Release
0xF0910 (src/frontend/widgets/C_vt_003AB4C8.cpp) frees four item columns on layers +1..+4 through the inlined
FeFree (`&m_layers[layer].blocks`, 16-byte elements). Written as `FreeInline(p, layer + 1)` MSVC folds the +1 into
the address (`shl; lea [ecx+edx+0x14]`) and, with nothing to hold, homes this/layer differently (this=EBP); with
`int layer1 = layer + 1, layer2 .., layer3 .., layer4 ..;` declared at the top, the spilled one (layer2) gets its
stack slot and the others are REMATERIALISED from the layer register at each use as `lea ecx,[ebp+k]`, which is
the game's code, and this goes back to EDI: 164 -> 20. Shift arithmetic in a local copy of the helper
(`(char *)m_layers + (layer << 4)`) still folds (164, tested). The game's E3980 sibling (`rowLayer*16` hoisted,
+4 in the loop lea) is a related but different case (90, untested with this form).

**A plain global the game loads AFTER a member store (`mov [edi+0xa],bl` then `mov eax,[g]`) while ours hoists
the load above the store is address-taken in the game:** escape it in the driver
(`void *volatile g_escape4C8[] = { &g_feScreenPhase };`, the same as C_vt_003AB480.drv.cpp); then put the store
right after the first statement the game schedules before it (`int layer = m_layer; m_active = false;`): 20 -> 4.

Negative results: CSurfaces Func_114730 0x114730: `do { if (!(mask & bit)) break; bit <<= 1; } while (++i < 16);`
is the game's loop shape but moves slot ESI -> EBX (196 vs 159 kept); `while (i < 16 && (mask & bit))` unrolls.
SampleLight 0x19D400: `(c-a)*v + ((b-a)*u + a)` builds the same code as base/s/t temps. CastWheelRay 0x123790:
`this` on the stack in ours is body-driven (driver entry removal and the caller's CONV_STACK_THIS: no change).
CMaskScreenView::Func_87600 0x87600: dropping the `items` pointer local (cast at each use) frees the bit register
(161 -> 155); the hoisted constant 8 (EBX) is left.

## esc410: member displacement folded into a scaled index; inline pops that return 0; bool locals (2026-11-04)

**A field displacement folded INTO the scaled index** (`lea edx,[ebx+ebx*2+0x21]; mov eax,[esi+edx*4]`, no
displacement) is a pointer table indexed from `this` with the constant inside the index:
`((CFeSpriteDef **)this)[band * 3 + 0x21]` (0x84 = 0x21*4). Every struct or array form off a `this+0x80` base
(`bands[band].bar` on a `SGoalBand *`, a flat `CFeSpriteDef **bands = &Raw<..>(0x80); bands[band * 3 + 1]`)
folds the constant into the displacement (`lea edx,[ebx+ebx*2]; mov eax,[esi+edx*4+0x84]`). The same function's
`[esi+edx*4+0x80]` icon read stays a struct/array read (C_vt_003AB520::Slot0 0xEA220 145 -> 110). The mirror of
esc409 (+k kept outside the scale = a named `layer + k` local).

**Two induction variables in a short scan** (`cmp byte [eax],0; inc ecx; inc eax`) come from the index form
`g_savedGoalMet[n * 5 + i]`; the hand-written pointer walk (`for (; i < 5; i++, met++) if (!*met)`) is the one
that collapses to `[eax+ecx]` (0xEA220 107 -> 100). A `char` local the game tests as `test cl,cl` and compares
as `movsx edi,cl` is `char`, not `int` (110 -> 107). A by-value `CVec2(w + 1, w + 1)` the game builds (and
spills) BEFORE an earlier statement's stores is a named local declared above that statement (100 -> 52).

**An inline pop that returns 0** (`cmp eax,ebx; jne L; xor eax,eax; jmp tail` with the found block already in
EAX) is its own `static __forceinline CFeBlock *Take(list) { if (!block) return 0; ...; return block; }`: the
explicit `return 0` re-zeroes EAX, where one inline with `if (block) {...}` around the unlink falls through with
no zeroing. Keep the list head in a local (`CFeBlock *used = list->used;`, no re-read after the block->next
store) and the empty test first (`if (!used) block->next = 0; else {..}`): Rebuild 0xDD250 154 -> 96 -> 74.

**`setne al; test al,al; jne` inside a pad scan** = `bool pressed = false; if (p) pressed = p->rep[n].pressed != 0;
if (pressed) ...` (as C_vt_003ABE14.cpp's matching loops), not `if (p && p->rep[n].pressed)` (Slot0 0x9D580
140 -> 97). Three if/else arms that each load a string into EAX, ECX, EDX in turn and share one push tail = one
call per arm (`if (..) F(a, ..); else if (..) F(b, ..); else F(c, ..);`), not a `text` local or a ternary
argument (97 -> 95).

**A stand-in whose game body keeps a caller register** (xmmclobber --gp: 0x1B81B0 game clobbers eax/edx only;
the caller's `mov edi,ecx` after the call): a register-only leaf loop that reads `this` each iteration (so ECX is
not strength-reduced into a pointer) plus `PIN_METHOD` so LTCG keeps `this` in ECX (unpinned, the body moves
`this` to EAX/EDX and a sibling MATCH is lost). Faithful but score-neutral here (95 -> 109 overall, because the
2-byte `mov edi,ecx` shifts every later jump while the FormatWithText difference is left).

Negative results: eatos 0x8E8D0 moving the `badmail:` block after `check:`/return in source builds identical code
(block order is the compiler's); C_vt_003AB4D0 0xDD250 a `*(short *)(this + 0x252) = 12` store (other type than
the `unsigned short &Count()` read) still forwards 12 into the loop guard.

## esc411: indexed arrays, not hand-walked pointers; recomputed loop bounds; inline wcscat shape (2026-11-04)

**Hand-walked pointers and offset counters cost the callee-saved homes.** CVehicleSoundBank::Play 0x149510 walked
`Stream **sp = r->streams; ... sp++` and `unsigned off = 0; ... off += 16` beside `i`. The game: `lea ebp,[esi+0x68]`
/ `add ebp,4` in EBP all through, `this` in ESI with a spill around the inner channel loops (where ESI is the
counter), `off` initialised AFTER the zero-trip `jbe` (inside the push block), `i` before it. Ours gave `this` EBP
and spilled `sp`. Writing `r->streams[i]` at every use (the compiler's own induction pointer outranks a named one)
took 157 -> 22, `entries[i * 16 + 0xD]` instead of the counter put the strength-reduced IV in the preheader
(22 -> 14). A count read `mov al,[eax+0x2c]; movzx edi,al` (byte load, then a separate extend) is an
`unsigned char n` local compared against an int counter (170 -> 157). Rule: when the game has a register stepping
by the element size that no source variable explains, write the array index, not a pointer local; when a byte
counter's zero store sits after the loop's zero-trip test, it is `i * k`, not a second counter. Left (14): the
tuning-tail constant preloads (source order of the stores does not move them: same 14).

**A loop bound the game recomputes while the body indexes with a register.** SetupSingleRace 0x5F0A0: the game
holds `slot = m_used + i` in EDI (`lea edi,[eax+ebp]`, `test edi,edi`, `[ebx+edi*8+0x80]`, `m_colours[slot] =
best` after the loop) but builds the j-loop's down-counter from `mov eax,[ebx+0x14]; add eax,ebp` again. That is
`for (j = 0; j < request->m_used + i; j++)` with `slot` used only for the indexing (160 -> 122); `j < slot`
copies slot into the counter and changes the allocation. Also a stand-in convention fix: PickEventCar 0x5EC40
takes request on the stack (`push ebx` at both sites) and the driver's stub took it in EDX: `CONV_STACK(request)`
(172 -> 160, picks back to ESI as in the game). Left: one EDI/EBP swap (stage/slot vs i), permuter.

**Inline wcscat with a global source** (0x84570, three line-break appends): the game sets the source pointer
first (`mov ecx,0x3EAFE0` BEFORE the end scan `mov eax,edi; add eax,2 ..`) and copies with two walking pointers
(`mov dx,[ecx+2]; add ecx,2; add eax,2; mov [eax],dx`). The header `WStrCpy` gave the `sub ecx,eax` offset form
here; `const UTF16 *src = g_lineBreak; while (*s) s++; *s = *src; while (*src) *++s = *++src;` gives the game's
(166 -> 104; declaring `src` after the scan: 66). Then `g_textBank`, which the game re-reads after every inline
copy (stores through `UTF16 *`), was CSE'd into ESI in ours: escape it in the driver (esc409's rule; 104 -> 49).
And a CVec4 colour whose x/y/z the game stores from the splat BEFORE computing w (`movss [esp+0x30..0x38],xmm0`
then cvtsi2ss/mulss/subss) = `color.x = color.y = color.z = one` first, `color.w = one - k*d` last, not a
`float a` computed above (49 -> 17).

Negative results: 0x38D10 Render_Begin `CVec4 negCol = -col` direct or assigned builds the same 174 as the
NegatedColour helper (the operator- temp still shares lightB's slot); 0x103950 `{ }` blocks round the Vec4Max /
Vec4Min statements leave the asm temps in two slots (game: one shared slot 0x50), 174. IntToWStr stand-in in
C_vt_003ABED4.widgets.cpp: a shift-count body (`<<` and the shared common/inttowstr_leaf.h `>>`) and `value / 10`
both move `value` to the stack in this TU (17 -> 30..54); the old body keeps EDX (game ECX).

## esc412: CVec2 temp-then-copy, per-arm calls give the packed frame, push-driven 0x10 shifts (2026-11-04)

**A float pair the game stores to one stack slot and then copies by dwords to another** (`movss [esp+0x30],xmm0
.. mov edx,[esp+0x30] .. mov [esp+0x38],edx`, reads later from the copy) is a CVec2 declared, then assigned from a
temporary: `CVec2 v; v = <CVec2 expr>;`. Draw2DTextBoxA 0x1C2BC0: `CVec2 scale2; scale2 = spr->size *
ctx->invSize;` plus `CVec2 origin(0.0f, y)` scoped in the draw block (134 -> 43). The same shape was what esc398
read as "helper param homes" in Func_C0230 0xC0230 (`movss [esp+0x10],a-b; mov edx,[esp+0x10]; mov [esp+0x20],edx;
divss xmm0,[esp+0x20]`): `CVec2 v; v = CVec2(a, c) - CVec2(b, d); k = 1.0f / v.x; AtanDeg(k * v.y)`, with the later
`k * a * v.y` reading [esp+0x24] (122 -> 96, the SSE ReciprocalOf/ScaleBy helpers dropped). Copy-init (`CVec2 v =
..`) has no copy; declare-then-assign does. Not universal: DrawFeCellTextXformA 0x1C3DB0 got worse with it (126 ->
131/137).

**A pointer member the game re-reads at every use** (`mov eax,[esi+0xc]` three times for ctx->params in 0x1C2BC0)
is written `ctx->params->x` each time, not a `p` local (163 -> 134).

**Frame too big by 16 with separate CVec4 slots** (0xE1CA0: game 0x34, ours 0x44) where the game writes the zero
CVec2 pairs in BOTH arms of the final if/else and tail-merges one call: two calls, one per arm, each with its own
block-scoped `CVec2 origin(0, 0), scale(0, 0)` (164 -> 96). The block-scoped pairs then share slots with the colour
temporaries; scoping colour/scale/origin in an inner block of the one-call form did not change the frame. Same
function: `colour.x = colour.y = colour.z = 1.0f` for the game's z, y, x store order; `list = &m_list` assigned
inside each arm (the game's `lea edi,[ebx+0x294]` per arm) and the post-join stores through `this` (`mov
[ebx+0x2a0]`, the arms' pointers are not one value); a member the game loads before an unrelated early-return test
(`mov ecx,[ebx+0x264]` before `je`) read into a local there (58 -> 50 overall).

**Every game local 0x10 higher plus one more callee-saved push** under `and esp,-16`: one extra push costs 4 + 12
bytes of pad (0x1C3DB0: game sub 0xb4 + ebx/esi/edi = 0xc0, ours sub 0xa8 + esi/edi = 0xb0). It is not a missing
16-byte object: fix the register that needs the extra callee-saved home (here pivot in EBX) and the frame follows.
The same holds for 0x12CEF0's spilled `n`: ours spills it and reuses EBX, which shifts every aligned slot by 0x10.

**if/else arm order**: `test dl,dl; je L` with the slot-0-empty case falling through = `if (empty[0]) { .. }` first;
writing `if (!empty[0])` first flips the whole block layout (NewestSaveSlot 0xD29C0 170 -> 110; stamp before empty
in the unrolled fill loop 104). A shared tail the game keeps in the MIDDLE with a later arm jumping back (esc33) did
not reproduce: the two source copies differ by one register (`cmp esi,[mem]` vs `cmp esi,eax`) and do not merge
(112).

## esc413: one-path param reassignment, single stores after a conditional, switch on a global (2026-11-04)

- **A param reassigned on one path only.** CB3PostEventComponent::Func_E84E0 0xE84E0: the game adds dt to the
  state clock, tests `m_134 == 1`, and only on that path stores the new clock value into dt's own slot
  (`movss [esp+0x2c],xmm0` at 0xE85DD); the other path reloads the ORIGINAL dt (`movss xmm0,[esp+0x2c]` at
  0xE868E) for the later `ClampF(dt, ..)` / `dt <= 1.0f` tests. Our source had `dt = *clock + dt; *clock = dt;`
  before the test, so the m_134 == 2 path used the clock where the game uses the frame delta. **Behaviour fix**:
  `*clock = *clock + dt; if (m_134 == 1) { dt = *clock; ... }` (177 -> 140), then the 0x571A7C test as
  `if (g > dt) frac; else { flag; 0 }` (arm order) and the loop's `d0` as dt again (the game spills it to the dt
  slot). Signature: a param slot that is re-read at a join and written on only one of the incoming paths.
- **comiss operand order.** MSVC emits `comiss <right>,<left>` for `<`/`<=`/`>=` against a constant, so
  `0.0f <= dt` and `dt >= 0.0f` both gave `comiss dt,0; jb`; the game's `comiss 0,dt; ja` came from `!(0.0f > dt)`
  and its `comiss 1,dt; jb` from `dt <= 1.0f` (0xE84E0 140 -> 134).
- **One store after a conditional update.** AILaneStep 0x1772A0: `xor edx,edx; mov dx,[ebx]` before `if (back)`,
  the false arm jumping straight to `mov [ebx],dx` = `na = *a; if (back) na = Wrap(..); *a = na;` (the store in
  the if gave a second copy: 177 -> 146). The per-arm `xor ecx,ecx; mov cx,ax` after `_ftol` came from declaring
  the sum `unsigned short total = extra + base` (the widening is then don't-care in the upper half: 146 -> 139);
  na/nc as `int na = (unsigned short)*a` 135. Not: a `base` local with the add after the join (156), ternary
  stores (139), the wrap returning int (140).
- **switch on a global with a leftover `dec eax`.** C_vt_003AC10C::OnMessage 0x64580: results 0x30/0x31/0x32 load
  the save-screen state with `mov eax,[0x55C508]; sub eax,2; jne` and 0x31/0x32 jump into 0x30's `dec eax; ret`
  = each is `switch (g_flowSaveScrState) { case 2: ..; case 3: .. }`, case 3 empty. With truly empty cases the
  compiler deletes the switch (`cmp [g],2` or nothing, 173); a call to an empty static helper in the empty cases
  keeps it (149). Left: 0x30's `je` to the common exit and its `dec eax`.
- Tried without effect (recorded in the notes): 0x1742F0's walks as esc164 do-whiles (178 -> 198), 0xD5AD0's
  layer-list expression forms (179), 0x163A90's non-const `three`/`half` locals (propagated, 183); 0x163A90's tail
  stores index `k[path->m_964 - 1]` / `k[path->m_964 - 2]` (the game re-reads m_964: 183 -> 179).

## esc414: real leaf bodies for MORE! callees, hoisted conversions, per-arm call first (2026-11-04)

- **xmmclobber `MORE!` with a MATCHing call-free game callee: put its real body in the driver.**
  CB3TrafficVehicle::Update 0x1A6B40: xmmclobber listed Clear 0x1A0600 as `MORE!` (game writes xmm0,eax,ecx,edx;
  the game keeps the loops' zero in XMM2 across it into the inlined FreeRoute's zero stores) and Unlink 0x1A06F0
  as MORE (eax,ecx,edx). The `g_fp()` stand-ins clobbered everything, so ours re-made the zero and shifted the
  XMM homes of the whole near-racer block. Both game bodies are leaves and MATCH in src/world/trafficmodels.cpp:
  copying them into harness/traffic/traffic_003.drv.cpp (plus definitions of g_trafficCars/g_laneCars) gave
  184 -> 128. This respects esc346's caution (no register-only clobbers for a memory-writing callee): the real
  body writes the memory it writes in the game.
- **An instruction above an unrelated branch = its statement precedes the branch.** The game's
  `cvttss2si edx,[eax+0x30]` sits between `cmp byte [eax+0x46],bl` and its `je`: `(int)route->pathParam` is a
  local computed before `if (route->mode)`, not inside the arm that uses it (MSVC does not hoist a conversion
  above a branch on its own): 0x1A6B40 128 -> 97. Then `if (m_brakeTime >= 0) { float brake = m_brakeTime +
  g_frameTime; ..}` 97 -> 93 (a by-value `brake` local before the test, `+=`, or `g + brake` were 97).
- **Ours hoists statements both if-arms START with above the branch.** COnlineScreen3ABECC::Func_9AFE0 0x9AFE0:
  body3's arms both began `title = ..; style = ..;`, so ours stored them before `cmp [+0x210],1; jle`, the game
  in each arm. The game's then-arm calls BodyDisabled first: `char d3 = BodyDisabled(..);` as the arm's first
  statement (184 -> 136). Then each style source (`*(int *)(p + 0x11C)`, `+0x210`) read into a local before the
  title store, matching the game's load-before-store schedule (136 -> 121 -> 114). The same blocks in 0x9B530:
  322 -> 283.
- **Two-bit merge as plain masks.** CNetPlayer::Func_1B6E10 0x1B6E10's inlined SealMsg: the game keeps
  `flags & 1` / `flags & 2` (`and dl,1; and bl,2`, bit 1 unshifted) and rebuilds with `and al,0xfe; or al,dl;
  and al,0xfd; or al,bl` = `s = (s & 0xfe) | k0; s = (s & 0xfd) | k1;` with unsigned char masks. The bitfield
  struct form shifted bit 1 (`shr al,1` / `shl al,1`); the masks also fixed `msg->flags |= 2` into the game's
  `or byte [ebp],2` (184 -> 182).
- **Byte extraction through a union.** An IPv4 address printed as `shr 24; and 0xff` / `shr 16; movzx dl` /
  `movzx ah` / `and 0xff`, with the dword stored to a stack slot nobody reads = a `union { unsigned addr;
  unsigned char b[4]; }` local passed as b[3]..b[0] (182 -> 181; the shift-and-mask form gave no `and` at all).
- **declared-then-assigned CVec2 (esc412) in the siblings.** Draw2DTextBoxShadowA 0x1C2D90: scale2/off declared
  then assigned, lineH right after scale2, the shadow origin a block-scoped declared-then-assigned local and the
  plain origin a separate direct-constructed one (250 -> 199). Draw2DTextBoxOutlineA 0x1C3020: `p` kept for
  size/font but lineH/off re-read ctx->params (the game reloads after the scale2 copy; 206 -> 182); dropping `p`
  entirely was worse (245). Not universal, measure per function.

## esc420: which copy of a shared block survives; duplicate stores and calls the game keeps (2026-11-04)

Block placement of shared code. MSVC merges IR-identical blocks (and the single block behind a `goto` label) into
one copy and lays it out after its LAST predecessor. Copies that differ at the IR level but end in the same
machine code are cross-jumped late, and the late pass keeps the FIRST copy: the later arm ends in `jmp` back to
it. So a game arm that jumps BACK to an earlier copy was written out in full (not `goto`, not one shared arm)
and differs from the first copy in the IR:
- 0x6D4C0 (flow_019): `else if (c == 2) { Show(0x81, 0x44F, 2); return; }` with its own `return` (the other
  arms fall to one `return` after the chain): the game's `cmp eax,2; je <c==0 block>`; 143 -> 122. goto into the
  c==0 arm and a switch (jump table) did not help.
- 0x7F1E0 (screens_019): result 3's close tail and result 2 case 13's FeStartScreenBack written in full instead of
  `goto close` / `goto leave` (each first copy sits behind a statement in its own block, so the copies are
  IR-distinct): 193 -> 164 -> 100. It does not always work: result 11's `goto test` (the test, then the have/else
  arms) as a full copy was worse (153; `if (empty) goto have;` + an else copy 310), because the copied arms
  are identical to the labelled blocks and merge back with them.
- 0x6D4C0's Joined block vs the first arm (both GetGameParams, |= 1, 0x13A8 = 1, m_done = 1, Open): with the
  same text they merged whole; writing one block's two byte stores in the other order keeps two blocks, and the
  late pass cross-jumps their common tail as the game does (156 -> 143).

Switch cases the game keeps apart although their source is identical (`case 4: st->JoinResult(b); case 5:
st->JoinResult(b);`: two `push ebx; call 0x6E060; epilogue` blocks, ours one) called two DIFFERENT functions
with identical bodies, which the linker's identical-code folding then gave one address. 0x6D4C0's case 5 now
calls CLobbyFlowState::RejoinResult (a copy of JoinResult's body, a member so that it gets the same stack-this
convention; the harness link folds the two the same way): 193 -> 156. A free `static noinline` copy got a
caller-pop convention (165).

Duplicate stores. Two identical member store pairs in a row (`rectMin.x = 0; rectMin.y = 0;` twice) fold into
one in our build, but the game keeps both (0x526C0 CB3HUDManager::Construct, `movss [esi-4],xmm2; movss
[esi],xmm2` twice per loop). One pair written through a `CVec2 *r = &players[i].rectMin` pointer keeps both, and
the removed pair had freed a register: this moved from ESI to EDI, the zero from a rematerialised EAX to EBX and
the loop counter to a stack slot, all as in the game: 191 -> 31. A dropped duplicate store is worth checking
whenever the instruction counts differ by a few and the registers are shifted everywhere.

Float operand copies. `fld [esp+a]` for one ATan2 operand read straight from the vector and `movss xmm0,[d+8];
movss [esp+b],xmm0` copying the other to its own slot first = that operand is a named local (`float dz = d.z;
ATan2(d.x, dz)`): 0x15A030 195 -> 134 (frame repacked too). A dir->x the game loads first and keeps in a register
for a second use = `float dx = dir->x;` (0x5DD40 196 -> 194).

Stand-in: a thin wrapper the game forwards `this` through (Func_D0860 = `Func_D0890(flag, a,
g_textBank->strings[textId], b, c)`, this=EBX) needs its real body; an opaque stand-in put this in EAX (0x7F1E0
100 -> 96 with CONV_STACK on the four stack params; textId still lands on the stack/EAX, game EDX).

## esc418: working the strict live-across rows (xmmclobber --gp `!`) (2026-11-04)

Every `!` row of `xmmclobber.py --gp` filtered to the strict predicate (`(game_live - our_live) & extra` or
`(our_live - game_live) & missing`; build/agent_esc418/strict.py), stand-in changed, whole TU re-scored
(build/reports/esc418.txt has the table):

- **Strict rows on a stand-in mostly pay** (7 kept of 10 tried, 0 MATCH change): CLOB_XMM1-4 in GetChannelRisk
  0x16FCD0 (0x16AAC0 450 -> 439), CLOB_XMM2/3 in the MeasureFeText 0xF67B0 leaf (0x58F80 1282 -> 1259),
  XmmBusy4 -> XmmBusy3 in AILaneLength 0x1742F0 (game leaf writes XMM0-2; 0x16D420 1734 -> 1725), the game's set
  in the SetupFontText textpanel stub (opt-in `#define TP_FONTTEXT_CLOB` before textpanel_stubs.h: 0xA9D10
  376 -> 374, 0x9CB60 716 -> 705). Neutral or worse: CLOB_ECX in CFeTexDict::Alloc (0xF0EA0 291), VelocityAt
  CLOB_XMM3 alone in surfaces (0x113960 -19, 0x1121F0 +20: esc346's split again; 0x1121F0 is 0x947 vs 0xC75 bytes,
  so its score moves with any regalloc shift).
- **esc346's "never replace an opaque call for a memory-writing callee" is not absolute: measure.** Two callees
  that write memory and call out, but whose transitive set is narrow, gained from exact register clobbers in place
  of g_clob(): SetupTextBox 0x1C2790 in C_vt_003AB508 (xmm0-5/ecx/edx; XMM7 live across it: 0xBC4F0 329 -> 310)
  and CB3TableComponent::Func_ED140 0xED140 in C_vt_003AC094 (eax/ecx/edx; XMM4 live: 0xAF090 215 -> 211).
  SUiPanel::Init 0x1C0520 in C_vt_003AB4D0 went the other way again (TU 11696 -> 11773, 0xE1CA0 50 -> 91), also
  with a store through an unknown pointer (`*g_anyPtr = this`, int *volatile) for the memory side. That store made
  no difference in 0xAF090 (211 with and without); kept for faithfulness.
- **Not levers:** rows whose callee is our own src function (0x104E20 -> Func_104890 0x104890, NONMATCHING;
  0x194EE0 -> DetectNormalNearMiss, same TU), and `order`-paired rows (0x4C390: the game callee PlayBoostGain
  0x140DF0 was UNRESOLVED in the harness; a this=EAX stand-in fixed the convention, score 6053 unchanged;
  0xD0890: structural, ours 157 vs 321 insns). Live registers inside the game callee's own set stay mis-scans
  (esc416).
- **Tool fix (xmmclobber.py):** a switch's jump table emitted inside the function's range was decoded as code
  (`jmp <far>` entries), so the function came out ALL: Utf8ToUnicodeChecked 0x1B2CE0, a real leaf in
  C_vt_003AB508's harness, showed as a MORE! row. The write-set scan now stops at the lowest in-range table
  address (both sides).

## esc416: real leaf bodies for xmmclobber MORE rows: only live-across rows move (2026-11-04)

A systemic pass over esc414's lever (put a MATCHing game leaf's real body in the driver instead of a `g_fp()`
stand-in) and its mirror (give a stand-in the game's exact clobber set). 19 trials over 16 TUs, every TU
re-scored whole (build/reports/esc416.txt has the table):

- **Rows without a live-across difference never moved.** Real bodies with the game's exact size and convention
  (Orthonormalise 0xFF270 + AbsVec 0xFF090: 0x2D5 bytes, matrix in ESI, in cameratuning, C_vt_003B1188, players,
  playercarrumble; Utf8ToUnicode 0x1B2C60: 0x6A bytes, eax/edx, in screens_026, screens_030, online_002,
  C_vt_003ABFAC, C_vt_003ABEBC; NormaliseLook 0x40AE0 in physics_002, C_vt_003B1188) changed no score at all:
  in those callers nothing is held in a caller-saved register across the call, so the clobber set is unused.
  One was worse (cameratuning: NormaliseLook real 0x15F5E0 1021 -> 1012 but 0x162440 83 -> 143). Don't apply
  real bodies wholesale from MORE rows.
- **The predictor is a register the game keeps live across the call** that the stand-in's set contradicts:
  `(game_live - our_live) & extra` (MORE) or `(our_live - game_live) & missing` (FEWER). Small wins, all from
  such rows: CRaceClock::Update 0x1B5AC0 real (+ApplyRate; game set has no ECX, ECX live) 0x15F10 424 -> 420;
  SphereInFrustum 0x1B06E0 + NormaliseLook real (XMM6 live) 0x1A4710 1899 -> 1897; CLOB_ECX/CLOB_EDX in
  FindTrackIndex's call-free stand-in (game writes eax,ecx,edx; ours kept EDX) 0x521F0 269 -> 266; the same in
  AcquireSlot's (game ALL; ours kept ECX) 0x1674B0 493 -> 491. Live-across rows that did not move: Clear/Unlink
  in surfaces (below), CurrentEvent 0x19A030 noinline (EDX live, 0x18F060 1880 -> 1881), WorldSectionAt
  CLOB_XMM1-3 (0x105BD0 328, neutral), GetTrackInfo 0x1586F0 real in C_vt_003AB4D0 (XMM6 live, 0xDB4E0 1406, neutral).
- **xmmclobber.py now finds those rows**: live-across follows a jcc's fall-through (it stopped at the first
  branch, so most live values were missed: 10 -> 35 `!` rows with --gp), and `--gp` adds ECX/EDX (partial
  cl/dx reads count) with `!` when a live register is in the extra/missing set. A live register INSIDE the game
  callee's own set (e.g. `ecx` live after a callee that writes ecx) is a mis-scan (an address re-derived after
  the call, an `edx:eax` return), not a lever.
- **A real body is specialised by its harness context: check the `conv callee` line.** Clear 0x1A0600's real
  body in surfaces' driver built 0xC0 bytes with this=ESI (the game's and traffic_003's: 0xEE, EAX), also with a
  second exported call site against single-site specialisation (esc154); 0x114910 131 -> 132, reverted.
- **Facility**: real-body headers under harness/ (`#include "<dir>/<name>_real.h"` in place of the stand-in;
  keep in step with src/, as esc186's normaliselook_real.h / utf8_real.h): new
  harness/cg1/timer/raceclock_real.h (used by gameobj), harness/world/trafficroute_real.h (Unlink + Clear; the
  including driver defines g_trafficCars/g_laneCars/g_trafficSystem) and harness/net/orthonormalise_real.h
  (Orthonormalise + AbsVec), the last two ready but unused after the trials above. A TU that `#include`s a whole
  src file under `#define X X_real` (C_vt_003ABFAC.unicode.cpp) gets a real body by dropping the rename.

## esc415: per-arm tails, member-array views, fresh zero temporaries, exact-clobber stand-ins (2026-11-04)

**Per-arm tails vs one shared tail.** C_vt_003AC150::Func_6A130 0x6A130's racer loop: `if (kind == 0 && has &&
!SENT(i)) {A} else if (kind == 1 && has && !SENT(i)) {B} else continue; <Key; ResetResultWidgets; SENT(i) = 1>`
gave net=EBP / this=EDI / the slot pointer in EDI everywhere (186). Writing the Key/Reset/SENT tail inside each arm
(the game cross-jumps arm A's end into arm B's copy: `jmp +0x214`) gave the game's homes net=EDI, this=EBX,
slot=EBP: 186 -> 61; plain `if` + `if` and `if` + `else if` build the same code. The sibling 0x6A480 (tail ends in
a screen vcall) went 97 -> 161 with the same change, so measure. Left in 0x6A130: our compiler threads arm A's
has/SENT failures straight to the latch, the game re-tests `kind == 1` (so its SENT test is `cmp [..],al` with AL =
kind = 0); and the player loops' i/out2 take the two dead param homes the other way round.

**Member-array view.** C_vt_003AB4B8::CreateEntry 0xC2FC0 wrote its text-box params through
`CFeTextBoxParams *all = (CFeTextBoxParams *)m_20; all[slot].f`, which folds +0x20 into a pointer (`lea esi,
[ebx+ecx*8+0x20]`, every store off ESI). The game: `lea eax,[ebx+ecx*8]` then `[eax+0x20]`, `[eax+0x24]`.., the
pointer `lea esi,[eax+0x20]` only for the call argument, and the font through `lea edx,[edi+edi*2+6];
mov [ebx+edx*8],ecx`. A local `struct SBadgeView { char pad[0x20]; CFeTextBoxParams params[2]; };` and
`((SBadgeView *)this)->params[slot].f` give all three (192 -> 137, with the next item).

**Fresh zero temporary for a later call.** The game's inlined Place multiplied the pivot by XMM7 (a zero kept
since before SetupTextBox), ours read the `pivot` local from the stack: its address had escaped to SetupTextBox.
`Place(anchor, CVec2(0.0f, 0.0f), size, black, ..)` instead of `pivot`. For XMM7 to survive the call the stand-in
must not clobber it: xmmclobber listed SetupTextBox 0x1C2790 `MORE!` (game XMM0-5 + EAX/ECX/EDX, ours ALL), so its
g_clob() became CLOB_XMM0..5 + CLOB_ECX/EDX + a store through the escaped pointer; that moved the stand-in's `this`
from ESI to EAX (convention DIFF) until `__asm { xor eax, eax }` sat before its field reads. Then `pad * 2.0f` as a
local computed before `CFeSprite *label = m_label[slot]` (the game loads label after pad.x*2): 104 -> 76.
Negative results (0xC2FC0): white/pivot in a block scope 114, `number` in a block scope 132, `offset =
CVec2(1.1f, 1.1f)` 118; operand order of the size add and y-then-x stores are neutral.

**Negative results, Slot0 0xAA4D0 (186):** the game cross-jumps case 1's Pressed10 back tail into the MenuBack copy
and keeps case 2's PlayFeBackSound enabled arm as its own fall-through copy with an epilogue; ours cross-jumps case
2's arm into case 1's. A goto-shared tail builds identical code with the label in either arm (218: block layout is
the compiler's), and escaping g_fe_557A68 in the driver without the volatile casts keeps the backStarted load above
the store (186).

## esc417: driver inliner threshold per TU, per-function address exposure, dead-param slot reuse

1. **A TransformPoint call where the game expands it = the driver's `-inlT` is too low for this module.**
   corona.drv.cpp had `/d2:"-inlT56 -inlfcsw20"`; at T56 (and T57) the module calls TransformPoint 0x13CA0 out of
   line in 0x180EE0 and 0x181780, whose game copies expand it. T60, T66 and T72 give identical full-TU builds that
   change only those two functions (189 -> 81, 191 -> 76; 22/54 matches kept). Check the inline-vs-call shape of
   every NONMATCHING function in a TU after a threshold is chosen for one function; sweep with
   `HARNESS_LINKFLAGS='/d2:"-inlT<n> -inlfcsw20" /FORCE:UNRESOLVED'` (it replaces the driver's flags).
2. **The game keeps an inline ctor's dead stores (overwritten later in the same block) = that local is
   address-exposed in that function.** AmbientLoopStartSkid 0x142CD0 keeps CSoundParams' FLT_MIN/-1/0 stores across
   loads through `r->owner`; the sibling 0x147EA0/0x147F90 drop theirs, so the reason is not the callee (an escaping
   Play stand-in gives 0x142CD0 129 but costs both siblings their MATCH). A dead `if (0) { __asm lea eax, params }`
   in the function itself exposes the address with no code: 191 -> 129, and with the sound/frequency tail written in
   each arm (the game duplicates it) 75. `CONV_STACK_ASM(params.m_x)` (`mov eax, member`) is NOT equivalent (161):
   the asm-read form changes more than the exposure. Not landed: the TU had no `__asm` (gate), so the lea form needs
   a conv.h macro (proposed `CONV_EXPOSE(x)`; merge item).
3. **A local in the dead `this`/param slot (`mov [esp+argslot], k`) means the param is NOT pinned.** CONV_STACK_THIS
   (dead `__asm mov eax, this`) pins the slot; dropping it in UpdateHints 0xA30D0 kept the stack convention and let
   our build reuse the slot (score-neutral, 191, ours puts a different local there).
4. **esc402 confirmed for a draft with the wrong convention.** 0x82FC0's `SMenuBody *body = (SMenuBody *)m_08` held
   `lea esi,[edi+8]` all function long; re-addressing from `this` at every use moved `this` from the stack to EAX
   (the game's ret 4) at once, 186 -> 155. Then: a game store our source lacked (columns = 4, BEHAVIOUR FIX, 144), the
   loop index written as the existing `player` variable (the game stores its final 4 into player's slot, 111), the
   header pointer assigned in each arm (`lea eax,[edi+4]` per arm, 96), g_textBank escaped in the driver (the game
   reloads it every loop iteration, esc399: 64).

## esc419: CONV_EXPOSE, and the -inlT57/58 boundary (2026-11-04)

Report build/reports/esc419.txt. Its scripts were promoted by tools1104b: `tools/tsweep.py` (compile a TU once,
link it per -inlT, score every function, MATCHes lost/gained against the driver's own setting), `tools/inlcmp.py`
(inline-vs-call candidates -> build/reports/inlcmp.tsv, with the driver's -inlT per row) and
`research/esc27/harnessn.py` (hn2.py, the re-calibrated probe; it replaced the esc27 version).

1. **`CONV_EXPOSE(local)` (include/core/conv.h) = a dead `if (0) { __asm lea eax, local }`.** It makes one local
   address-exposed in one function and emits nothing. Use it where the game keeps an inline ctor's dead stores
   (overwritten later in the same block) while sibling functions with the same callee drop theirs: the exposure
   belongs to that function, not to the callee stand-in (esc21's escaping stand-in moves every caller at once).
   AmbientLoopStartSkid 0x142CD0 161 -> 75 (esc417's proven number; the macro replaces CONV_STACK_ASM(params.m_20)),
   AmbientLoopStart 0x142990 150 -> 50 (esc405's escape gave the same 50 but cost 0x147EA0/0x147F90; with
   CONV_EXPOSE both keep MATCH, audio_014 38/53). Adding the macro alone changed nothing (audio_014 rebuilt 38/53).
   The gate accepts it: its inline-asm rule looks for the `__asm` token, which only the header has.
   - **Limit: each exposed local gets its own frame slot.** OpenOnlineScreen98E80 0x98E80's two dead `[ebp-8]`
     stores (the CgsID low dwords) come back with CONV_EXPOSE on two locals (exact instruction shape) but the frame
     grows 8 (0xd4 vs 0xcc: the game's slot is shared with an earlier float temporary): 10 -> 14. One reused
     exposed local 22, two `{ }`-scoped ones 20 (scopes do not share slots of exposed locals), the exposed local in
     a static inline helper 21 (the exposure is lost when the helper is expanded). Not kept. So CONV_EXPOSE fits a
     local the function already has its own slot for (a struct like CSoundParams), not a shared spill slot.
2. **The driver threshold boundary is T57/T58, and it cuts both ways.** Single-step sweeps
   (`HARNESS_LINKFLAGS='/d2:"-inlT<n> -inlfcsw20"'`, now `python tools/tsweep.py <tu> --t 56,57,58,60`) on the TUs where the three
   threshold changes are known:

   | TU | T56 | T57 | T58 | T59/T60 | needs |
   |---|---|---|---|---|---|
   | physics/corona | 0x180EE0 185, 0x181780 194 | same | 77, 54 (TransformPoint expanded) | same | >= 58 |
   | ai/ai_016 | 61/82 | 61/82 | 60/82 (CheckForDrift 0x171BE0 expands a cross product the game keeps) | 60/82 | <= 57 |
   | vehicle/playercarrumble | loses 0x11A330 (esc193) | 33/58 | 32/58, 0x11AEF0 392 -> 718 | 32/58 | = 57 |

   Different callees flip at the same step, in opposite directions relative to the game, so no single harness
   threshold reproduces the game's per-site decisions (its `count` and running expansions differ from a harness
   program's). The program-size bracket is NOT the reason: a re-calibrated esc27 probe (research/esc27/harnessn.py, bisection, fcsw 20)
   flips at T19 alone, in corona's harness and in physics_002's: every harness link is in the same bracket.
   **Rule for choosing a driver's threshold:** keep T56; when a NONMATCHING function's harness build calls a header
   inline out of line that the game's copy expands, try T57 and T58 (then 60 and 64: 64 loses physics_002 matches)
   and keep the lowest that expands it, only if no MATCH in the TU moves and the TU's other NONMATCHING scores do not
   get worse (score every NONMATCHING va of the TU at both settings: tools/tsweep.py prints LOST/gained/better/worse
   per setting and a table of the functions that change). The
   converse (ours expands what the game calls) means lower it, down to T49 (esc27's 0xF3000 bound).
3. **Sweep results (no driver changed).** Candidates came from tools/inlcmp.py (game call targets by
   disassembly over build/map/functions.csv sizes vs our last harness DLL, names via symbols.csv; build/map/calls.csv
   misses many callers, so do not use it for this): physics_002 (T60 same 35/58, T64 loses 3), vehicle_004 (T60-68
   same, 0x10B500 874), C_vt_003B1188 (T60-68 same, 0x126D40 523), physics_001 (0x1270D0 already 1), C_vt_003AB4D0
   (T60 same matches, 0xDB4E0 1406 -> 1447), surfaces (T60: 0x112E70 400 -> 384 but 0x113960 313 -> 428; not kept).
   Most inlcmp rows are not threshold cases: TUs without a driver threshold run at the default (T74, effectively
   higher than the game's), so their extra out-of-line calls are stand-ins or source shape, not the inliner.

## esc421: char loop counters, one zero register per unrolled loop, shared flag blocks (2026-11-04)

Report build/reports/esc421.txt; scratch build/agent_esc421/.

1. **`char` counters keep small loops rolled.** Func_8D790 (0x8D790) fills `CPad *players[4]` with a runtime loop
   (`lea ecx,[esp+0x18]; mov eax,0x4AE724; mov edx,4; L: mov [ecx],eax; add eax,0x188; add ecx,4; dec edx; jne L`) and
   then null-tests each entry in a second rolled loop. With `int i` both loops unroll and the array folds into four
   constant-address stores (199); with `char i` (the form CInput::GetPads 0x17BB0 and OnlineReadPadChar 0xB4100 use)
   both stay loops (190 -> 94). Lookup: byte pattern `05 88 01 00 00 83 C1 04 4A 75` finds the other copies.
2. **esc44/R11 + esc57 on the same function.** SetupFull 0xC7F10 (leaf, this=EAX, pivot=ECX, anchor=EDX) came out
   with `this` on the stack until the call went through a `static __forceinline` wrapper (the caller owns CVec2
   locals, R11): 91 -> 84. C_vt_003AB510::Func_EE710's stand-in got EBX with two volatile-loaded locals live across
   its calls (rule line 321): 84 -> 17; the last 17 were the inlined SetMode's `m_mode == 4` re-test, gone with
   `#define MUSIC_MODE_VOLATILE` (empty) at the top of the TU: MATCH. The wrapper alone did not move EE710.
   **Behaviour fix:** the draft passed (0,0) as the anchor and (0, y) as the pivot; the game's ECX (pivot) points at
   the (0,0) pair.
3. **One zero register per fully unrolled loop.** HudResetSigns 0x4DA90 zeroes three arrays with EAX/ECX/EDX zeros;
   the 20 ECX stores are ONE loop of 20 (the draft's 11 + 9 split gave two registers), the 17 EDX stores one loop of
   17. The 1.2 pad pair copied with `movss [esp+8]; mov eax,[esp+8]` = a CVec2 local struct-assigned. 200 -> 69;
   left: the five scalar texture stores take B's EDX zero in ours (game: tex's EAX) in every order tried.
4. **A flag the game re-tests inside a merged block** (`call CCC90; ...; test bl,bl; je`) = one block both arms reach
   by `goto`, so the flag is not constant there: LobbyGameInfoCb 0x95190 `if (alt) { if (pal) goto regionOk; } else
   if (!pal) goto regionOk; CCC90(); text = alt ? B28 : B27; goto prompt;` 202 -> 117 (ternary condition 172 with a
   sete; per-arm copies 229).
5. **DrawGlowPool 0x42BC0**: colours of the four vertices first, each corner stored into its vertex right after it
   is computed, uvs last (199 -> 106); `g_k384208 >= Abs(range)` for `comiss k,abs; jae`; g_2dBoundTexture escaped in
   the driver because the game re-reads `pool->max` after storing it (-> 98). Its 70 stack-slot rows do not move with
   the declaration order of c0..c3 or hoisting p (all 106).
6. Negative: CCarControls::Receive 0x18FFB0's `mov ecx,edx; sub ecx,edx` (base - base unfolded) is not source
   arithmetic: Tell/Seek helpers, unsigned forms and explicit `(int)base - (int)base` all fold (200).

## esc422: compound CVec2 assignment, per-member writes, an aligned driver that moved `this` (2026-11-04)

Seven ~200-score near-misses; no MATCH, six improved (scores from `harness.py --only`, knob runs in
build/agent_esc422/).

1. **`v += expr` vs `v = expr + v`.** DrawFeRowText 0xE3B70: `r.size = (r.size * p) * k + r.size` builds the sum in a
   temporary ([esp+0x20], int copy-out) and reloads it; the game keeps both halves in XMM0/XMM1, subtracts them from
   spr->size while still in registers and stores them into r.size afterwards. `r.size += ..; r.pos += ..;` with
   CVec2::operator+= (x += o.x; y += o.y) gives that: 209 -> 89. Member-wise `r.size.x = g.x + r.size.x` (both
   blocks) 135, first block only 122. Left: the first block's add order (game: temp + register) and a second copy of
   grow in block 2.
2. **Per-member pos writes.** CB3HUDPos::Init 0x53ED0: both compact arms wrote `pos = CVec2(a, b)` (temp + copy);
   the game stores the halves straight into pos: `pos.x = ..; pos.y = ..;` 185 -> 106 (the rest is a 0x10-larger
   frame).
3. **R7d in the driver, found by the conv verdict.** The same Init had `this` on the stack (game EBX) through four
   declaration orders (esc228). The driver's HarnessEntry also ran `g_out = ..PivotPos(g_pivot)` (a CVec2 result),
   which aligned HarnessEntry and re-homed Init's EBX param. Moving the Init calls alone into a noinline helper did
   nothing (HarnessEntry is still up the chain); moving the PivotPos call into its own noinline helper gave this=EBX
   (`conv target .. SAME`, 206 -> 185). harness/hud/hud_010.drv.cpp.
4. **Twins.** Draw2DRects 0x1C7430 is the textured twin of Draw2DFlatRects 0x1C75C0 (esc265/esc340): room computed
   ONCE before a do-while (later passes see n = 0 and flush; count <= 0 still queues one rect), MinU, `*corners++`,
   a second pointer `w = v + 2`. 204 -> 86. The corners the game builds as `mov ecx,[x]` (int) plus `movss xmm0,[y]`
   come from `float x = src.x; float y = src2.y; dst.x = x; dst.y = y;` (the y load crosses the x store, so it stays
   a float load): 86 -> 83. Left: batch count in ESI with the entry jmp (as 0x1C75C0), second base v+0x54 vs v+0x40.
5. **The compiler unrolls a plain 24-loop 8x.** 0x17F360's `mov edx,3` loop of 8 inlined bodies is what
   `for (i = 0; i < 24; i++)` produces (score identical to the hand 3x8 do-while). Computing z into a float local
   before the CVec4 copy loads wobbleB first as in the game (200 -> 181). Left: induction base, an 11-byte loop-head
   pad the game lacks at the same +0x35 offset (loopcmp: game "need 11, > 8", no pad).
6. **Slot packing by declaration.** FeTextBoxRectsA 0x1C28E0: `int n = 0; CVec2 sc;` declared first (sc assigned
   later) gives n its own top pair and lets sc reuse base's slot as in the game (210 -> 197); `sc = ts * base`
   (reversed: the game loads base first) 195.
7. Func_18E3E0 0x18E3E0: road-point indices read as four `unsigned short` locals after the switch, T after them
   (211 -> 153). Left: the game reloads m_seg->m_track after the switch; frame 0xE4 vs 0x104.

## esc423: how far the aligned-driver lever (esc422) reaches; a param the game re-reads from its member (2026-11-04)

Systemic follow-up to esc422 item 3 (0x53ED0: `this`=EBX on the stack because HarnessEntry was aligned by a CVec2
call for another case). Logs and scripts in build/agent_esc423/.

1. **tools/alignconv.py** (new, test tools/test_alignconv.py). For every NONMATCHING target in progress.py's
   harness builds it compares convprobe.analyse on the game and on our DLL and keeps those with a game register
   input ours lacks (`lost`; `ebx(fwd)` = the game only forwards it to a callee, convprobe's fwd tag). It
   disassembles our whole DLL for `and esp,0xfffffff0/8` prologues and the direct-call graph, so each row shows
   the aligned functions ABOVE the target (`_HarnessEntry@1` = direct caller, `@2` = one helper in between),
   whether our HarnessEntry is aligned, and the game callers' frame kinds (alignscan: aligned/total).
   cand=yes = lost register + an aligned ancestor in ours + at least one plain game caller. The target's own
   frame is NOT a criterion: 0x53ED0 is realign16 in the game and in ours, its game caller 0x52D50 plain; a
   rebuild of hud_010 with the pre-esc422 driver (`/DKH0`) shows it as `lost[ebx] entry=yes direct=yes`, the
   restored driver as no row. `--any` adds cand=ctx rows (same registers, aligned ancestor, all game callers
   plain); cand=rehome is the reverse R7d side (ours has a callee-saved register param the game reads from the
   stack while every game caller is aligned). ~50 s tree-wide, no compile.
2. **The lever is nearly exhausted.** Tree-wide: 55 NONMATCHING targets lose a register; 8 are cand=yes; 0 rehome.
   One driver build each (TU MATCH counts unchanged in every probe):
   - 0x8C920 C_vt_003ABF1C::Start (mode EAX in the game, ours stack + ret 4; HarnessEntry has ALIGNED_FRAME):
     a plain noinline call site shaped like the game caller 0x6A100: 585, still DIFF; the same site as its own
     export (no aligned ancestor at all): 658, still DIFF. Not R7d (see 3).
   - 0x1434E0 CAudioGame1A90::Init (this EAX, ours stack; HarnessEntry realign8 from its `CgsID` (__int64)
     uses): the Init helper moved to its own export: every score in the TU identical. Reverted.
   - 0x57FA0 ShowBarEntry (game EAX+EBX, ours EAX+ESI; HarnessEntry has ALIGN_PROVIDER for PlaceBarGauge): the
     provider moved into a noinline helper and the direct ShowBarEntry call dropped (the real StepBarWidget
     0x57040 is its one caller, as in the game): every score identical. Reverted.
   - 0x1AA100 / 0x1AB1A0 under the esc163 FrameStepAligned helper: without its ALIGN_PROVIDER 0x1AA100 368 -> 376,
     0x1AB1A0 unchanged. Reverted. (0x1AA100's `ebx` is a convprobe artefact anyway: `inc edi; add ebx,4` loop
     increments reached through a jump-table path, 0x1AA52E; the game pushes EBX at entry.)
   - same-convention ctx rows: InitBlurView 0x2EBE0 (6), SetView 0x2F380, InitBlurEffects 0x2EF90 called from a
     separate plain export instead of the aligned HarnessEntry: all 28 radialblur scores identical.
   - not driver-shaped: 0x1C6660 (the driver's constant 0xF0 argument and the known dead totalSize: esc293/374),
     0x1A6680 (the game's chain is aligned too: Advance 0x19F1C0 realign16), 0x183140 and 0x1AB1A0 (scratch
     register swaps: esc224/mixconv), 0xD0890 (7 of 26 game callers aligned).
   So: run one driver build to prove R7d before chasing it. The convention changes only for `this`/params of a
   function whose CALLER chain in ours carries an `and esp` the game's does not, and in the current tree that is
   no longer the common cause of a lost register.
3. **A param the game stores into a member and re-reads from there.** Start 0x8C920 begins with
   `mov [esi+0x20],eax` and later reads `mov eax,[esi+0x20]` (0x8CD27) for the switch; our C stored the member but
   switched on the `mode` param, keeping it live across ~40 calls, so LTCG left it on the stack (ret 4). Reading
   the member (`switch (*(int *)(p + 0x20))`) gives the game's convention (regs[eax esi], caller-pop: conv SAME)
   and 585 -> 579. build/agent_esc423/storeread.py scans every lost-register row for the shape (store of the
   register in the first 16 instructions, later read of the same [base+off]); no other target has it today, but
   check it first for any new "param in a register in the game, on the stack in ours" verdict.

## esc424: a sibling's alignment+exposure pair, a dead copy-out, struct copies from stack locals, 64-bit ids (2026-11-04)

1. **A function whose MATCHing sibling uses CONV_ALIGN16_OBJ() wants it too.** 0x148520 AmbientPlayAt
   (audio_014) runs in `and esp,-16` like its sibling Func_1486D0 0x1486D0 (MATCH with CONV_ALIGN16_OBJ());
   CONV_ALIGN_NEED in the body and ALIGN_NEED in the stand-ins (earlier attempts) never realigned it. The
   macro alone: 204 -> 152 (frame layout now identical). The rest was the CSoundParams ctor's dead stores
   the game keeps: CONV_EXPOSE(params) (esc419) right after the declaration: 152 -> 13; a store order
   (m_sound after m_minDistance): 6. Left: FindListener's `mov edx,const; mov ecx,esi` vs the game's ecx
   first. Rule: before inventing an alignment lever, copy the sibling's macros.
2. **A by-value matrix result copied row by row into a local, with the 4th row overwritten right after,
   is `m = A * B; m.row[3] = ..`** (the copy of row 3 dies), not a `t` temp plus 3 row copies (0x1019B0
   loop 2, 211 -> 198).
3. **A struct copy from an address-escaped stack local became 16 `mov` dword pairs where the game keeps
   4 movaps**: a forceinline `*dst = *(const SMat4 *)&m` whose source is a stack local (passed to
   Orthonormalise first). Writing the four rows one by one (`dst->r[0] = m.r[0]; ..`) restores movaps
   (0x1019B0 198 -> 98). The same helper copying from a member (`&e->a`) used movaps; only the stack
   source degraded.
4. **Two id halves compared with both loads before the first `cmp`** (`mov eax,[ecx+8]; cmp eax,lo;
   mov ecx,[ecx+0xc]; jne ..; cmp ecx,hi`) = one 64-bit compare (`unsigned __int64 id == 0x..ui64`), not
   `lo == a && hi == b` (which compares the high half from memory): 0x154A70.
5. **Slot order of escaping CVec2 locals is set by where they are first constructed, not by declaration
   order.** 0xAF090: v1/v2 constructed after the item loop (as the game stores them, right before the row
   loop) kept all three CVec2 in stack slots (211 -> 163); reordering declarations at the same point did
   nothing (163), declaring them uninitialised before v0 and assigning later was worse (196). Likewise
   0x1B1370's scalars in the game's slot order: no change.
6. **The harness conv verdict "DIFF(regs)" on a real CgsIDToString (ours regs[edx ebx edi]) is a false
   positive**: the body calls __aulldvrm, which returns the remainder in EBX:ECX, and the probe counts the
   reads after the call as incoming registers. Not a stand-in lever (0x9BF20).
7. Negative: CSparkPool::Add 0x43FC0 (pos=EAX, vel=EDI, height=XMM5, pool+time on the stack): esc224 order
   `Add(time, height, vel, pos)` + CONV_STACK(time) put everything on the stack (216), a second driver call
   site changed nothing (216). 0x154A70's flow-stop block placement (game: after the shutdown block) resists
   a negated condition, a goto to a later label and an inline bool helper.

## esc425: inline_depth(0) vector copies, a per-unit stand-in convention, shared loop counters (2026-11-04)

Eight gameplay near-misses (scores 88-228); six attempted, 0 MATCH, five improved.

1. **Under `#pragma inline_depth(0)` a CVec4 copy the game does with an inline `movaps` while it still
   calls operator- out of line = the `__m128` member assigned (`dir->v = (-*dir).v;`, `a->v = b->v`)**, not
   `*dir = -*dir` (that calls the out-of-line CVec4::operator= under depth 0, and in a loop also pushes
   the counter onto the stack). CEnvironment::LoadStep 0x1888F0 225 -> 173 (the m_entries copy loop got the
   game's `mov ecx,2 ... dec ecx; jne` shape back). Look for `call` to a CVec4 operator in our build where
   the game has movaps pairs in any inline_depth(0) region.
2. **A shared stand-in that gets the wrong convention in one unit: give that unit its own copy behind a
   guard macro** (`#ifndef HUD_SETTEXT_OWN` in harness/hud/hud_standins.h; awards.standins.cpp defines it
   and the hud_013 form with CONV_STACK_THIS/CONV_STACK(pos) etc.). The conv verdict for CFeSprite::SetText
   0xF68E0 went DIFF(regs+ret) (ours this=EBX, then pos=EDI) -> SAME, 0x5A010 119 -> 110, and only then did
   the statement-order fix in item 4 pay (-> 92). Other units' preprocessed text is unchanged.
3. **A loop counter in the same stack slot as an earlier loop's counter = one variable for both loops**
   (`int i;` declared once, `for (i = 0; ...)` twice), and floats written in both loops declared once at
   the top before it (`float dist, time; int i;`). CheckNoGoZones 0x16F6C0 220 -> 213 (shared i alone with
   per-loop floats: 240, worse: the declaration order sets the slots).
4. **Per-call CVec2 temporaries** (extends esc415): when the game re-stores a zero CVec2 before each of two
   calls and rebuilds pos with y kept in an XMM register, give each call its own `{ CVec2 zero(0,0);
   CVec2 pos(x, y); call(&pos, &zero); }` block and compute x before the next member load the game does
   after it (`float nx = (float)(int)(..); spr = m_nextCount;`): 0x5A010 221 -> 92 together with esc203's
   `g_k3A7F34 * g_k3A7F34 + g_k3A7950` (the game keeps 10.0 in XMM1 and multiplies twice; a literal folds to
   one `mulss 100`) and the label's pos.x/size.x read into float locals first (game loads both, adds late).
5. esc373's aggregate (`struct STri3 { CVec4 a, b, c; } p;`) applies to the sibling StreamDebugCallbackLines
   0x116520 as well: 88 -> 71 (copies at the game's +0x40/+0x50/+0x60).
6. SetCubeFaceView 0x40CF0: building the three rows into r0/r1/r2 and storing them after the switch puts
   the first two rows in XMM2/XMM1 as the game does (218 -> 216); the remaining gap is the build hoisting
   0.0/1.0 into XMM3/XMM4 for the whole function (game: per case and again after NormaliseLook), with no
   clobber-set difference in xmmclobber. Negative: BoostFlameSide3 0x4A470 places pts below uvs whatever the
   declaration order (228 unchanged).

## esc426: member pointers never cached, values beside address-taken copies, one in-place temp (2026-11-04)

1. **A member pointer the game re-reads after every store through it is never held in a local.**
   0x122830 (Func_122830, C_vt_003B1188.cpp) loads `[esi+0xCC4]` (the damage block) again before each
   store through it: MSVC separates `this+k` stores from `this+0xCC4` (same base, other offset), but not a
   store through the loaded pointer. Writing `CarField<char *>(c, 0xCC4)[k] = 0` at every use instead of
   `char *d = ...` once, plus each 4-float group as one pointer local (`float *z = d + 0xFF0; z[0..3] = 0`:
   the game keeps the pointer's dead `add eax,0xFF0` after the group, and ours does too), took 187 -> 77.
   A `memset(d + 0xFF0, 0, 0x20)` there was two such groups. The same function's call arguments came from
   the members (`BindPartFx(m_cc4, m_cc0)`), not the params, after the wheel loop.
2. **An undefined callee in the harness is an opaque cdecl call**: Func_1318F0 (game fx=EAX, two stack args,
   aligned) had no stand-in in the C_vt_003B1188 harness; defining one (CONV_STACK both args, ALIGN_NEED)
   was score-neutral here, but the conv verdict only reads "agree" with it.
3. **SIMD values kept in registers beside address-taken copies**: SphereBoxClass 0x1B1F90's asm helpers
   (Vec4Min/Vec4Max/AbsVec4) take their operands by address, so the CVec4 locals live in memory; the game
   still squares d1/d2 from XMM copies made before the stores (`movaps xmm4,xmm2` next to
   `movaps [esp+0x60],xmm2`). Source: `__m128 v1 = _mm_sub_ps(..); d1.v = v1;` and `_mm_mul_ps(v1, v1)`
   for the squares (236 -> 175). One stack slot written three times (|lo|, *big, min) = one variable
   updated in place: `below = below * big; below = Vec4Min(below, one);` (175 -> 108; the asm results'
   shared slot then needs the copy-out the game has).
4. **esc44 again**: UpdateLights 0x18BF70 (vehicle_009) had `this` in EBX because CModelFx1::Update
   (this=EBX) was called straight from its aligned body; the `static __forceinline` wrapper
   `UpdateFx1(fx, player)` restored the callee's EBX and moved our this to ESI as the game's
   (237 -> 32). A stand-in that ignores `this` shows `regs[-]` in the conv verdict (SetColour, game ECX):
   use `this` in it. Then esc414 (the material load sits between the `on` test and its jcc: a statement
   before the if) and the indexed form -> 10 (regalloc only).
5. **A float the game initialises at entry and overwrites on one path** (`movss [esp+0xc], 1.0` beside the
   sign vectors, the quotient stored over it) is `float inv = 1.0f; if (!IsNearZero(det)) inv = 1.0f / det;`,
   not an if/else (MatrixInverse 0x32930 246 -> 242); exposing inv with CONV_EXPOSE was worse (244).
6. **Pair differences built in a temp slot and copied as ints** into a struct's dx/dy = a CVec2 operator-
   result assigned through a CVec2 view: `*(CVec2 *)&segs[0].dx = pt[1] - pt[0];` after the origin copies
   (UiItemDrawLeaf 0x1C0BD0 242 -> 146; before the origin copies 189). Operand order of a scalar product
   did not change its load order there.
7. Negative: FxSpawnGlass 0x1824C0's convention is now DIFF (ours kind/tbl one register + 10 stack, game
   tbl=EAX/kind=ECX + 9 stack); the esc179 note recorded SAME, so the corona driver's -inlT60 (esc417) or a
   later change moved it; not chased (budget).

## esc427: re-read fields, one full-expression per return pair, out-of-line arms (2026-11-05)

Eight gameplay targets (scores from per-TU harness builds; 0 MATCH change in every TU).

1. **Re-read the field at each use.** DrawFeCellTextFit 0x1C4030 cached `cell->params` in a local; the game
   reloads it (`mov edx,[ebp+0x18]; mov eax,[edx+0x24]`) after WStrCopy, every HudFontTextWidth call and the
   `buf[n] = 0` store (an unsigned short store may alias it). Writing `((const CFeTextBoxLayout *)cell->params)->x`
   at every use: 244 -> 65 (the ellipsis as the `L"\x2026"` literal at .rdata 0x3A7B60 alone had made it 228 ->
   244, because the old stack array had hidden the aliasing). Then DrawFeCellFitB 0x1C3750's `buf[--n] = 0` loop
   (65 -> 22) and the xf tail as `out.pos * xf->scale`, `scaled + xf->offset` (-> 19/20). The CVec2 operand
   order flips with unrelated edits there (`cell->pivot * *limit` fixes the off product but flips the tail:
   37, 57), as esc371 saw in the sibling. StepLink 0x1A5910: the game reloads ring->tail after the
   `data[tail] = g` byte store: store through `ring->tail` and read tail/count after it (217 -> 210).
2. **Two by-value results in their own slots.** Func_12A8B0 0x12A8B0's frame was 0x40 smaller than the
   game's: its two PartMatrix (64-byte) results shared one return slot, as a separate statement each.
   `d.v = _mm_sub_ps(PartMatrix(b).row[3].v, PartMatrix(a).row[3].v)` (MSVC evaluates the arguments right
   to left, so a is still called first) keeps both temporaries alive to the end of the full-expression:
   frame 0xe8 as in the game, 249 -> 210; the PartPos pair likewise, and the clamp's hi/lo declared (hi
   first) before the Length calls, because the game stores 1.0/0.0 before them (-> 205).
3. **An arm laid out at the end that jumps back.** CBoostBar::UpdateEffects 0x1797F0: when the flag is
   clear, the game tests m_self->m_boosting at the END of the function (0x179A0B) and either jumps to the
   grow arm or runs the 2.0/0.0 arm and jumps back into the shared MaxF store tail (0x1798F2). A `bool grow`
   merged into one if/else lays both arms inline. `if (flag) {..} else if (!m_self->m_boosting) { ..; goto
   flame_done; }` followed by the grow arm gives the game's layout: 250 -> 103. What is left is XMM
   numbering only. CFrameTimer::Update 0x1B58E0: an early return the game places after the main path (jle
   forward to the return block) = `if (m_pending > 0) {..} else { ..; return }` (254 -> 210); the accum sum
   through an `__int64` local gives 177 but grows the frame by 8 (accum lives across __allmul).
4. **hud_006 (0x51230 259 -> 88).** esc425's per-unit SetText stand-in (HUD_SETTEXT_OWN; conv
   DIFF(regs+ret) -> SAME, 225). The boost icon's `pos = (label.x - 4, 19) - (size.x, size.y * 0.5)` is the
   header-inline `CHudSprite::Place(anchor, CVec2(1, 0.5f), s_iconSize, white, fn)`: its by-reference
   arguments get the game's 0x44 frame (was 0x34, 145). The chained `white.x = white.y = .. = 1.0f` stores w
   first; four statements store x..w as the game does (94); the declaration order of `recent`/`pad` follows
   the game's entry stores (88).
5. Negative: FindLink 0x1A0750's 16-bit `mov cx,bx; dec cx` clamp is not reproduced by
   `last = (unsigned short)count; last--;` (folds to the same `lea ecx,[edi-1]`). RunLink 0x1A6070: a
   `CTrafficCar *car` pointer for the next-car lookup gives the game's single `add ecx, base` (256 -> 246),
   but the game's re-test of the computed `sc` pointer (`test ecx,ecx`) survives only there: ours threads the
   `c == 0xFF` branch with either the ternary or the if form. InitCamTuning 0x160B90 (store/push scheduling)
   was not attempted.

## esc428: do-while loops, short fall-through arms, element-wise CVec2 stores (2026-11-05)

1. **No zero-trip test = do-while.** StrikePipDrawNear 0x55150: the game loads the count into EBX, jumps
   into the middle of the loop body (`jmp +0x153`) and closes with `dec ebx; jne`; there is no `test/je`
   before the first iteration. `for (; n; n--)` gives our `je` past the loop and a different layout;
   `do { .. } while (--n);` gives the game's (269 -> 243). Behaviour: identical for count > 0, which is the
   only case this callback serves (the count == 0 marker uses StrikePipDrawFar).
2. **Copy the MATCHing-or-closer sibling's set-up shape.** 0x55150's uv/corner arrays were built from
   CVec2 temporaries (dword copies through slots); the game stores them with movss element by element in
   StrikePipDrawFar's order: `uv[1].x = uv[1].y = 1.0f` first, then `corners[1] = spr->size` and the
   `corners[0]`/`uv[0]` zeros after the half/centre maths, all hoisted above the loop although the loop
   body overwrites `corners` (243 -> 202). A value the game keeps in XMM1 across the loop, recomputed from
   `[esi+8]` beside the CVec2 `half` temp, is a separate scalar `float hx = spr->size.x * 0.5f` (-> 170);
   `(float)ctx->count` read before `int n = ctx->count` gives the game's `cvtsi2ss xmm0,[edi+8]` (-> 168).
3. **Short fall-through arm.** CB3HUDPos::Refresh 0x542D0: `xorps xmm0,xmm0; comiss xmm0,[ebx+0x4c]; jb
   long-arm`, with `t = 1.0` as the fall-through, is `if (m_leadFlash <= 0.0f) t = 1.0f; else {..}`; our
   `if (m_leadFlash > 0.0f) {..} else t = 1.0f;` cached the member in XMM2 and inverted the jump. Together
   with pos/pivot written as member stores in the game's movss order (compact arm pos.x, pos.y, pivot.x,
   pivot.y; other arm pos.x, pos.y, pivot.x, pivot.y with height last) and the closing
   `m_sprites[POSITION]->pos/size` update read at every use (the game reloads `[ebx+0x2c]` after the pos
   store): 231 -> 67 -> 48; the text digits in the game's order (m_posText before m_totalText) -> 32; the
   else arm's pos.y before pivot -> 23. Left: dword-copy store order of colour2 and a late pos store.
4. **Member pointer at every use (esc426/427 again).** CLetterboxWidget::UpdateTransition 0x50F60: the
   game reloads `m_prompt` (`[edi+0x34]`) for the colour store: dropping the `prompt` local and storing pos
   after the colour is built 261 -> 251. The real problem (the game keeps fadeIn in EBX and spills the view
   pointer; ours gives the view EBX) is unsolved; declaring `pool` before `view` changed nothing.
5. **Negative results.** CSfxPlayer::Init 0x13FE10: interleaving `vol[i] = SFX_F(..); *vol[i] = v;` per
   element (the game's visible order) scored 376 vs 261. CCarView::Func_125490: shared `sk`/`nk` products
   for D and G scored 285 vs 245 (the game does not CSE them; it CSEs only the splat of k, kept at
   [esp+0x20]). FxSpawnGlass 0x1824C0: its convention verdict DIFF (ours tbl=EAX only, game tbl=EAX,
   kind=ECX) is the same at -inlT56 and at the default threshold (HARNESS_LINKFLAGS='/d2:"-inlfcsw20"'), so
   esc417's T60 is not the cause; the esc224 order (stack params first, kind and tbl last) gives no
   register param at all (ret 0x2c).
6. **Merge item applied.** CVehicle::Func_122830 returns bool (`mov al,1` at 0x122C11; esc374):
   vehiclesim.h, the definition (`return true;`) and both harness stand-ins; 0x122830 77 -> 73, no status
   change in C_vt_003B1188, playercarrumble or surfaces (the only TUs that reference it).

## esc429: per-unit stand-in conventions, library calls that LTCG re-registers, k-indexed loops (2026-11-05)

1. **A stand-in's convention is per unit (esc425 again).** hud_012.standins.cpp carried its own copy of
   the full CFeSprite::SetText body, which LTCG built as this=EBX, ret 0x1c; the game's 0xF68E0 takes this
   and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX. Replacing it with hud_006's CONV_STACK form
   (guarded `H12_SETTEXT_OWN`) gave conv SAME and CB3HUDScore::Refresh 0x585B0 252 -> 185 and ShowBarEntry
   0x57FA0 344 -> 339 with no source change. Check every unit's `conv callee` line for SetText-like shared
   bodies copied into a unit file: the copy does not inherit the fix made in hud_standins.h.
2. **d3d8ltcg.lib functions get register conventions too.** render_003's driver linked the LTCG
   D3DDevice_SetPalette and LTCG passed stage 0 in EAX (`xor eax,eax; push ecx`) where the game pushes both
   (`push ecx; push 0`, 0xF2AD7). render_007's driver already pins it with
   `void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;` (address taken = stays __stdcall);
   adding that line moved DrawFeMenuText 0xF29B0 283 -> 280. convverdict only lists game-code callees, so
   this does not show as DIFF: look for `push 0` vs `xor eax,eax` rows at library call sites.
3. **A loop whose tail indexes by the counter.** CEnvironment::PrepareView 0x1891F0 writes the last band
   after the loop as `[esp+edi*8+0x54]` (edi = k = 24): the source indexes corners/uvs by k, not by 2*i,
   and carries `(float)k` in a float (`y`) from one band to the next (the game stores XMM1 from the
   previous `cvtsi2ss` at the top of the body). k-indexed `while (k < 24)` with `y` 259 -> 244; a for-i body
   with only the k-indexed tail scored 254. Also: a value the game stores on the fall-through of a pointer
   test (`jne compute; movss c; store; jmp`) is `if (!p) u = c; else u = ...`, not `u = c; if (p) u = ...`
   (279 -> 259 with the `> 0` byte test that gives `jbe`).
4. **Behaviour fix from a register trace.** CB3TrafficVehicle::Drive 0x1A7910: XMM2 holds g, then is
   reloaded with g_frameTime (0x1A7A86) for `step = (m_speed + g) * ft`, and is then multiplied by 225.0
   (0x1A7AE7) for the k test: the test is `g_frameTime * 225 > m_speed * step`, not `g * 225`. The source
   had read the register as still holding g. Score 276 -> 289 (the game re-reads g_frameTime for the k arm;
   ours keeps it in XMM7); kept for behaviour.
5. **Negative results.** Physics BuildHull 0x128180: a __forceinline helper returning the unused `p + base`
   does not keep the game's dead `add eax,base` (281 unchanged; even the live `t += 3; t[1]` is folded into
   [eax+4] by ours). UpdateEngine 0x136610: `(signed char) & 0xFF` and unsigned char locals compile like
   the plain unsigned char read (the game's `xor edx,edx; mov dl,..; and edx,0xff` is not reproduced).
   CShotTree::Cast 0x1AFC90: per-axis float locals for the SlabClip args 284 -> 289. Refresh 0x585B0:
   function-scope pivot/pos shared by both SetText calls 185 -> 285. Drive: a `ft` local 289 -> 297.

## esc430: old convention claims, SSE-vs-x87 fractions, memory-operand truncation (2026-11-05)

1. **Re-check a convention claim older than convverdict before bisecting it.** esc179 (a9ab3b70) recorded
   FxSpawnGlass 0x1824C0 as "convention matches (tbl=EAX, kind=ECX, ret 0x24)"; esc428 read today's DIFF
   (kind on the stack, ret 0x28) as a regression. Building a9ab3b70's own src/include/harness/config with
   today's harness (`git archive a9ab3b70 src include harness config | tar -x -C build/<scratch>`, then
   `B3_SRC_ROOT=<scratch> B3_INPUT_ROOT=<repo> python tools/harness.py ...`) gives the SAME DIFF; harness.py
   changed only in reporting, CRT stubs and support.lib pool constants since. So the old claim was a
   by-eye misreading (the driver comment `eax = 0, ecx = 0xc` describes the game's call site). Notes written
   before 2026-11-03 (tools/convverdict.py) that say "convention matches" are unverified. In our body kind is
   register-ineligible: (tbl, kind) declaration order gives identical bytes and CONV_STACK(tbl) leaves no
   register param; the sibling FxSpawnSteam with the same single `&g_fxSteamKinds[kind]` use gets EAX. Open.
2. **A fraction the game computes in SSE at a join and spills for an x87 conversion** (`cvtsi2ss xmm1,eax;
   subss xmm0,xmm1; movss [esp+k],xmm0` before `if (tbl)`, then `fld [esp+k]; fmul; call __ftol2` inside it)
   while ours does `fild [last]; fsubr [sum]` inside the arm = the subtraction written in EACH arm of the
   preceding if/else (`frac = sum - (float)n1;` / `frac = sum - (float)n0;`), not once after it from a
   `last` local: FxSpawnSteam 0x1820D0 251 -> 223, FxSpawnGlass 0x1824C0 231 -> 215 (no other corona score
   moved).
3. **Each lerp stored to its own stack float and converted with `cvttss2si eax,[esp+k]`** (the result moved on
   to ECX/EDX at once) is core/ftoi.h's FloatToInt (asm-named argument), not `(int)expr` (ours: x87 + _ftol2)
   or `(unsigned char)`: DrawSkids 0x3BA10 267 -> 221. The game's byte-register pack after it (`xor ebx,ebx;
   mov bh,al; mov bl,dl; movzx`) comes from unsigned char components and a Horner expression
   `((c3 << 8 | c1) << 8 | c2) << 8 | c0`, which reproduces those forms but scheduled the pack later (232):
   kept the int form.

## esc431: duplicated stand-ins with the wrong convention (2026-11-05)

A sweep of `tools/standinaudit.py --conv` (build/reports/standinaudit.tsv) for unit files that carry their own
copy of a commonly stubbed game function, compared with a copy that is SAME elsewhere. 116 DIFF rows have
NONMATCHING callers; outside the low-priority TUs, 15 copies were re-tried (per-copy table: build/reports/
esc431.txt). Kept: 7 copies in 5 TUs; reverted: 6; no MATCH changed.

1. **A stand-in that never uses some of its stack parameters loses them.** LTCG drops dead parameters, so the
   callee's `ret` shrinks and the caller pushes less than the game: hud_012.step.cpp's CSfxPlayer::Play
   (`g_stepSink = channel + (int)id;`) came out ret 8 where the game's 0x141010 is ret 0x18. fe_standins.h's
   FE_STANDIN_PLAY form (CONV_STACK on every stack parameter, all of them summed after the call) fixed it:
   0x57040 StepBarWidget 1948 -> 1911. A DIFF:ret row whose build side has FEWER stack slots than the game is
   this case.
2. **A library stand-in (d3d8ltcg.lib, RenderWare) gets register parameters from LTCG** like any of our
   functions. Where the game pushes every argument, take the stand-in's address (esc429's SetPalette line):
   water.cube.cpp's CreateTexture2 / CreateSurface2 / GetCubeMapSurface2 / LockRect, `void *volatile
   g_pinCube[] = { (void *)&.. }`, 0x40B90 292 -> 270; water.blur.cpp's RwXbDrawWithState (cdecl), 0x41EC0
   914 -> 877. A game function whose arguments are all pushed and caller-popped can also take CONV_STACK on
   each parameter (track_002's DrawShadowConst5 0x43EC0: 0x2C640 1413 -> 1409). The address pin is not free
   for game functions: OpenCarShow 0x717B0 pinned in flow_019 cost 0x6DE50 217 -> 229 (reverted).
3. **Copy the SAME body exactly, including its loop shape.** C_vt_003AB374's own SetVisible (a `for` loop)
   came out this=ESI; C_vt_003AB32C's if + do-while copy of the same body is this=EDI like the game's 0x4E300:
   0x50F60 251 -> 231. C_vt_003ABEFC's leaf ButtonAPressed (player=EAX, edge=ECX, ret 4) -> the gamemodes_007
   / C_vt_003ABF14 form (player sunk, opaque call, edge + *this after it, m_b38 store): 0x787C0 97 -> 95; its
   Func_154A0 -> flow_003.stepb's esc77 form (a local loaded before the first of two calls takes ESI, `this`
   keeps EDI): 95 -> 93.
4. **A SAME convention does not always score better.** hud_013's SetText in hud_012's form (CONV_STACK(pos),
   text/pivot into an own sink, own call) is SAME but moved 0x58AD0 429 -> 424 and 0x58F80 1259 -> 1278: kept
   off behind `#ifdef H13_SETTEXT_SAME`. Summing into a shared sink with `+=` (`g_initI += (int)pivot`) put
   pivot on the stack too (ret 0x24): esc366's own-sink rule applies to stand-ins copied between units. Neutral
   (reverted): AC06C ButtonAPressed (137), hud_012.show SetupTextBox reading this before the call (339),
   screens_004 SetupFull leaf form (27); AB508 SetupTextBox with `xor eax,eax` in its asm clobber 310 -> 313.

standinaudit false positives seen in this sweep (the VA comes from a comment that names two functions):
CB3BackgroundComponent::Start paired with 0xBA100 (Update; six rows), IntToWStr with 0x4F630 (that is
CB3HUDCrashStyle::SetCount; four rows in hud_standins.h), CSfxPlayer::PlaySwoosh with 0x141010, and hud_013's
CFeTexDict::Alloc 0x1C6850 (convverdict pairs the game's call with our FreeInline; Init inlines Alloc in the
game, and an unpinned noinline Alloc cost 0x58AD0 426 -> 612).

Consolidation (proposal, not done): the most-copied stand-ins are C_vt_003AB4B8::Release 0x20CD0 (42 files),
Utf8ToUnicode 0x1B2C60 (37), CFeTexDict::Alloc 0x1C6850 (36), IsShowingReplay 0x17310 (32), CSfxPlayer::Play
0x141010 (31), Flush2D (31), Draw2DSprite (28). Almost all copies are SAME already; the DIFF ones with
NONMATCHING callers are listed above. A shared header per callee with an opt-in macro (fe_standins.h's
FE_STANDIN_PLAY, hud_standins.h's HUD_SETTEXT_OWN) is the pattern to copy, but each copy's sink names and
clobber sets are tuned to its unit (esc366, esc418), so moving them is a per-unit measured change, not a bulk
rewrite.

## esc432: caller-pop register-`this` functions, double identity, by-value component copies (2026-11-05)

1. **conv `DIFF(ret)`: game `ret` (caller-pop), ours `ret 4`, same registers = a free function, not a member.**
   0x3C390 takes the pool in EDI and the time on the stack; its one caller 0x17F790 pops the argument
   (`push eax; call; add esp,4`). Declared `void CShapeParticlePool::Draw(float)` it is callee-pop (R1: members
   are callee-pop). As `void DrawShapePool(CShapeParticlePool *pool, float time)` LTCG still gives the pool
   EDI and the verdict is SAME. corona.cpp already called it as a free function (non-MVP path); the header
   member was removed and a free declaration added (include/render/shapeparticles.h).
2. **A matrix the game fills with a full identity before an opaque XG call and again after it** (12 zeros and 4
   ones at [esp+0x20..0x5c], then after `call 0x1CF251` nine zeros, two ones, the translation, and the last
   two ones) = `XGMatrixIdentity(&world)` written twice, the translation stored after the second. The first set
   is dead but stays because `world`'s address escapes to XGMatrixMultiply later. This removed the 0x40 frame
   difference esc430 reported (0x178 = ours with the axis copies below).
3. **An XGVECTOR3 built from three movaps copies of one CVec4** (copies at +0x150/+0x160/+0x170, x read from
   one, y from another, z from the third) = three by-value accessors inlined, one per component. CVec4 cannot
   be a by-value parameter (C2719, align 16), so the accessor takes `__m128` and copies it:
   `static inline float Vec4X(__m128 v) { CVec4 c(v); return c.x; }`. Named `XGVECTOR3 dir(..)` before the
   first identity gave the game's slot layout (74); the same temporary in the argument list scheduled the
   identity zeros first (101).
4. **Three clamped components computed z, y, x into slots, then stored x, y, z, w** = three locals in that order
   (`float tz = MinF(..); float ty = ..; float tx = ..;`) followed by the member stores; a CVec4 built with
   `_mm_setr_ps` adds a movaps copy.
5. **0x104E20:** `movsx ebx, byte [..]; test bl,1` = an `int` local loaded from the signed char, not a
   `signed char` local (ours tested the byte with a constant held in BL); `comiss xmm4(0),[m]; jb skip` =
   `if (0.0f >= m && ..)`, not `!(0.0f < m)` (287 -> 280). Still open there: the game shrink-wraps EBX (its
   early return pops only ESI/ECX and keeps a separate copy of the tail's three stores), ours pushes EBX at
   entry for the byte constant 1 and tail-merges the copies.

## esc433: `0 - a*K` folding, CMatrix assignment through a pointer, forceinline helpers (2026-11-05)

Report: build/reports/esc433.txt (filed under docs/research/ by the coordinator).

1. **`0.0f - a * K` in one expression folds to `a * -K`.** VC 7.1 rewrites the subtraction from zero of a product
   with a literal into a multiply by the negated literal, so ours reads `-57.29578f` from the pool where the game
   keeps `57.29578f` and does `xorps r,r; subss r,x`. Name the product first: `float p = ATan2(..) * RAD_TO_DEG;
   float pn = 0.0f - p;`. Signature: `tools/constset.py` lists `-K` in ours_only and `K` in game_only (or as a
   count difference). Cases: CCamRig::Prepare 0x15A970 (two sites, 247 -> 213, constset clean), DrawGlobe
   0xF31E0 (`latScale = 0.0f - latDeg * 1.1428572f`, 2535 -> 2524). Not every row is this: water 0x41EC0's
   `0.0f - (..) * tapX * 0.05f` split fixed the constant but scored 877 -> 890 (reverted; its expression shape
   differs elsewhere), and playercarrumble 0x117F90's `b + (int)(x * 31.0f)` -> `b - (int)(x * -31.0f)` is an
   integer add/sub rewrite that a temp does not stop (esc262).
2. **CMatrix assignment `look = m_mat;`** copies the four rows with movaps through a pointer register
   (`lea esi,[edi+0x40]; movaps xmm0,[esi+0x10]`); four `look.row[k].v = m_mat.row[k].v` statements address the
   rows off `this` (`[edi+0x50]`). A load the game hoists above the copy (`mov ebx,[..+0x204]` before the rows)
   is a pointer computed before it in the source (0x15A970 290 -> 247).
3. **CVec4 copy-construct vs `.v` assignment** (esc401 again): `CVec4 A0 = *c1;` gave four dword moves through
   EBX where the game copies with movaps; `CVec4 A0; A0.v = c1->v;` matched the instruction count (0x130C80
   289 -> 206, 564 -> 548 instructions = the game's).
4. **A `static inline` helper the game expands at every use** (three FrameHold calls: inline strlen + atol) may
   stay out of line in ours under /Ob1 and LTCG; `__forceinline` (0x19B1E0 292 -> 176). Escaping the globals
   the function stores (g_texAnimTick/Phase) then reproduced the game's re-read of `owner->set` and its
   duplicate `numActive > 0` test (176 -> 124); the driver note that blamed the escape for an EBX home was the
   out-of-line call.
5. **CONV_STACK on a pointer param the game reads from [ebp+8]** (DrawGlobeQuads 0xF59B0: ours had it in EDI,
   290 -> 269, frame then 0x24 = the game's).
6. **tools/standinaudit.py pairing** (Part A): slash lists `0xA / 0xB Name1 / Name2` pair by position; an
   address paired with the definition's own name wins anywhere in the comment block; a fallback address must
   be a game function start (functions.csv), and a prose address must not be symbols.csv's name for another
   function. DIFF rows 588 -> 462 (105 call-site/prose rows on driver caller helpers dropped, ~20 re-paired).

