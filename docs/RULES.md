# Matching rules sheet (read this instead of the long docs)

Dense digest of DECOMP_WORKFLOW.md, research/ltcg-conventions.md, research/ltcg-matching.md, research/consolidation-3.md
and the wave/batch reports. One line per rule; the evidence (addresses, cases) is in those docs. Flags are fixed:
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL` (game code is /GL + /LTCG, so a function's bytes depend on its callers and callees).

## Workflow
- Context first: your batch's `build/ctxpack_<name>.md` has disassembly, pseudo-C, conventions, callees, globals, fields, call sites, files.
- **Iterate with `python tools/tryfn.py 0x<va> [0x<va2>]`.** It finds the TU, driver and stand-ins, builds them, and prints the diff for only those functions (one status line for the rest). Exit 0 = all MATCH. Don't write your own wrapper scripts for this.
- Whole TU: `python tools/harness.py src/<tu>.cpp harness/<tu>.drv.cpp [harness/<tu>.*.cpp] --flags "<flags>" --show [--only 0x<va>]` (exit 0 = all MATCH).
- `--dump <sym>` shows what LTCG built for any symbol (stand-in, HarnessEntry): use it to read the convention it chose.
- `python tools/convprobe.py xbe 0x<va> --callers 3 [--dis x]`: original convention + call-site set-up.
- `python tools/alignscan.py 0x<va> --callers` / `--hint`: original stack-alignment mode (realign/pad/aligned calls, R7b).
- `python tools/alignaudit.py src/<tu>.cpp [--build]`: frame class of game vs our latest harness build (AND-MISSING/AND-EXTRA/AND-WIDTH/EBP/PAD/SIZE) per target; run progress.py on the TU first, the build may be stale (esc34).
- `python tools/convprobe.py match <src> <drv> [stand-ins] --target 0x<va>=<sym>`: build vs original conventions; SAME/DIFF per stand-in (compares register *sets*, not roles: confirm with --dump).
- `python tools/variants.py <tu> 0x<va> variants.txt` (blocks split by `=== name` lines; a block must start with the function, not a static).
- `python tools/xbedis.py orig/default.xbe 0x<va> N`, `python tools/xbedata.py 0x<va> N --as float|ptr|str|wstr`.
- `python tools/progress.py <filter>` before and after each TU: no previously matching function may regress (editing a caller can change a matched callee).
- Annotate `// FUNCTION: 0x<va>` directly above the definition (operators/ctors/dtors: add the map symbol, e.g. `??0CFoo@@`).
- Give up after the retry budget: `// FUNCTION: 0x<va> (NONMATCHING <what differs>; tried: <list>)`, leave the file compiling.
- A harness MATCH is per-function evidence only, never "byte-identical". Jump-table functions may MATCH partially (window stops at the table).
- The harness ends a function at a direct backward `jmp` that nothing branches past (a loop or a shared tail placed last), and follows switch jump tables. If the extent still looks wrong (a false start inside the function), say so in the report and give the address.

## Files
- src/<tu>.cpp = one original TU (ranges config/tu_split.csv); types in include/ (only ADD declarations to shared headers).
- harness/<tu>.drv.cpp: `extern "C" __declspec(dllexport) void HarnessEntry(...)` calling targets like the original call sites; defines globals owned by other TUs.
- harness/<tu>.<name>.nogl.cpp is compiled without /GL (non-LTCG library stand-ins).
- harness/<tu>.<name>.cpp: extra stand-ins; progress.py links every one, so check for an existing stand-in first (duplicates silently zero the TU).
- A matched callee in another TU is the best stand-in: a harness file can `#include "../../src/<x>.cpp"` (plus that file's stand-ins).
- Globals of classes with virtuals: raw storage + `#pragma comment(linker, "/alternatename:?g_x@@3VCX@@A=_g_xStorage")`; never put a polymorphic member in g_race-like aggregates.
- Keep a polymorphic class's vtable alive in the driver (one dummy instance) or /OPT:REF drops overrides.

## Conventions (ltcg-conventions.md R1-R7)
- R1 Custom convention only if every caller is visible: address-taken, virtual, dllexport and one member of each recursive cycle keep the declared one.
- R2 A parameter stays on the stack if: address taken (even dead code), named in inline asm, first use is a memory operand or byte/word-width, first used late / on one branch, used once after a call, or double/__int64/struct-by-value.
- R3 Scratch params take EAX, ECX, EDX in declaration order unless the first use demands one (shift count = ECX, pinned thiscall `this` = ECX, pinned __fastcall 2nd = EDX).
- R3 Params used >= 2 times after a call get ESI, EDI, EBX in *reverse* declaration order (last-declared gets ESI); locals created later take ESI first; use count beats order.
- R3 A callee-saved param arrives directly only if the function never writes that register; otherwise it arrives in a scratch register and is copied (`mov esi,eax`).
- R3 Floats: XMM0, XMM1 by the same rule; float return XMM0; 8-byte struct return EDX:EAX; bigger struct return = hidden slot in EAX.
- R8 A float param's XMMn = the callee's own allocation: lowest XMM not clobbered by the direct callees it is live across (callers know exact XMM clobbers), else after other live floats; several take XMMn, n+1 in first-use order; forwarded floats keep the inner callee's XMM; a float after 8+ stack dwords in the declaration stays on the stack; an out-of-line `inline` (COMDAT) callee counts as clobbering everything.
- R8b (esc11) Inside a body XMM numbers follow reference weight: a float/CVec4 copied *before* a branch and reassigned in it outranks its source (takes XMM0); make the copy at the top of each arm and the source keeps XMM0 (0xE1130). Same registers but hoisted constants loaded in another order = hoist order, not allocation (0x179D0, 0x24A40, 0x380D0; unsolved).
- R8c (esc26) Param in a higher XMM than the game = extra XMM values live in OUR body: check for missing code (0x1634A0 lacked a whole loop), two-arg constructors that load all args before storing (`CVec2 sz(a*s,b*s)` vs `*size * s`, 0xD7E00), and stores forwarded into later reads (0x159E80 fov). `p.Dot(p)` through one reference gives `mov ecx,eax` (0x1B0500). Equal-standing swaps (game: first-defined gets the lower XMM) are unsolved.
- R8d (esc38) Before calling an XMM diff a tie, look for (1) `x * -c + d` in one expression (VC folds it to `d - x*c`, one extra live XMM; the game's `mulss [-c]; addss [d]` = separate statements, often `LerpF` in core/maths.h; odd .rdata like 0.20000005 = `1.2f - 1.0f`, list them with `tools/oddconst.py`; 0xC4450), and (2) an escaped global that the game never writes (`standinaudit.py --esc --tu`, which now follows shared harness headers; g_sfxGainCScale, 0x135740). The harness masks constants, so it can't see a wrong literal value. Pure two-value ties don't respond to operand, declaration or store order (lab).
- R9 Call sites set up args right to left in declaration order (register args too) and `this` last: swapped `lea eax`/`lea edx` with right registers = swap the declaration (Utf8ToUnicode(src,dst,size)); `lea edi` before `push obj` = obj is `this` (0x1AE200).
- R10 A leaf's pointer param in EAX against R3 order is often returned (WStrCpy 0x1B2DF0 returns the end of the copy).
- R3b (esc24) ESI/EDI swapped or scratch params arriving in the wrong EAX/ECX/EDX with identical ops = a named copy local the original did not have (`int n = g_x.count`, `nodes = seg->m_track->m_nodes`, `int p = node`, `n = *node` at the top): re-read the expression / use the param, declare locals after the early returns, then fix callee-saved homes by param order (0x1727C0, 0x174FE0, 0x175020, 0x178D20, 0x174F70; ltcg-matching.md "Copy locals").
- (esc24) Pushes at entry + one shared `return 0` (game) vs shrink-wrapped pushes (ours) in a lookup+check: null-result variable (`s = 0; if (id != 0xFF) {..s = ..} if (s) {..ok flag..} return 0;`) instead of early returns (0x175020, 0x1750C0). Dead `test eax,eax; jne next` after the last call = `if (!r) { r = f(); if (!r) return 0; } return r;` (0x174F70).
- R3c (esc25) A callee "that must stay disabled" because its real body costs a caller: fix the callee's entry instead. A named copy of a global (`int root = g_feTextureId;`) swaps scratch params (0xEDAF0: mode=AL/text=ECX only without it; 0xEDA80 then MATCHes); of tied pointer params the last-declared gets the register; when one of three scratch candidates must leave, the first-declared goes to ESI (0x163630 is a member of the *previous* key: `Hermite(m1, next, m0, t)`). ltcg-matching.md "Disabled callees".
- R3d (esc28) A disabled callee can cost a *sibling*, not through its own convention: any CVec2 local in a dead (uncalled) CHud::Setup moved the Init stand-ins' `player` (EDX) to the stack in its callees 0x53300/0x53420 (alignment classification sees dead /GL functions; only `#if 0` removes them); an inline 64-bit select in a loop in PickEventCar flips 0x5F4A0's lo/hi pair. Bisect the body before blaming the convention. ltcg-matching.md "Disabled callees" esc28.
- R4 No two-register limit: a third int on the stack is a body cause (R2), not a limit.
- R5 Callee-pop (`ret N`) only from the declaration: member function, `__stdcall` or `__fastcall`. `ret N` with no `this` = `__stdcall` (or member with unused this). No `ret` and caller doesn't pop = `__declspec(noreturn)`.
- R6 Callers learn the callee's clobber set: a stand-in's registers *and memory side effects* are part of its interface.
- R7 Callers, caller count, definition/module order, flags and names do not change a callee's convention (exception seen: rewriting a caller moved Alloc's param, so re-run the whole TU).
- R11 (esc19) A CVec2/CVec4/__m128/any `__declspec(align)` object written in a function's own body (local or temporary, even optimised away) limits every callee below it (transitively) to two EAX/ECX/EDX params (the third goes to the stack, ret+4). doubles, provider `and esp` and an aligned local inside an inline helper that calls nothing don't. Driver: no vector locals/temps in HarnessEntry (noinline helper). Source: a caller that only stores a vector wrote it in an inline helper (0x4D8B0 -> 0x487A0 MATCH, 0x4B1C0).
- R7d (esc10) EBX param direct in the game but `push ebx; mov ebx,[esp+N]` here (or the reverse) = the driver's alignment context: direct -> call the target from a driver function with no CVec2/CVec4 locals/temps and no ALIGN_PROVIDER (globals for args, CVec4 calls in their own noinline helper, ALIGN_TAKE for its callback); re-homed -> call it from a noinline helper with an escaping CVec4 local (+ALIGN_PROVIDER/ALIGN_NEED if it pads). Read the form off the callee, not the caller (0x18E2A0, 0x101080, 0x1633F0, 0x18E050).
- `this` on the stack: `CONV_STACK_THIS()` (dead asm); stack param: `CONV_STACK(p)`; ref param: `CONV_STACK_ASM(p)` (include/core/conv.h, emit no code). Prefer natural body shape in src/.
- A parameter reloaded from its stack slot at every use: declare it `volatile`.
- An unused trailing stack param is dropped (ret shrinks) unless the function is address-taken: pin it (PIN_METHOD) in the driver.
- A dead loop counter in the caller = a parameter the callee never uses (LTCG drops it, the caller's IV survives): add the param.
- If/else arms ending in the same inlined call with one shared tail in the game: write the call in each arm (the compiler tail-merges it). One call after the if/else gives other registers or schedule (esc8: FeSetPrompt callbacks 0xADF10, 0x94E90, 0xB01F0).
- A stand-in for an `and esp,-16` callee gets a CVec4 (16-class) local, not a CVec2: a CVec2 makes it W and can turn a caller's pad into `and esp,-8` (esc8: 0xA9420).
- A param forwarded into a callee register from two call sites arrives in ECX/EAX and is copied; two identical call tails in the game are one call the compiler tail-duplicated (0x162EF0: helper returning CVec4, then one call).

- R3e (esc31) Hidden return slot pushed while a later param takes EAX (CMatrix::Rotation 0x11900) = the callee calls something before using the slot: in a harness its inline callee (Normalise) got expanded; use the game thresholds `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` in every caller driver (0x3A740, 0x18DA00, 0x170B30).
- R6b (esc31) A param in EBX/ESI/EDI across a leaf callee that never touches EDX (ours keeps it in DL/EDX) = that callee is an out-of-line copy of a header inline: a COMDAT callee clobbers all scratch regs, integer too (SetBox 0x38C60 -> Setup 0x3A740 MATCH).
- R6c (esc32) A missing callee-saved zero (game `xor ebx,ebx` + `cmp al,bl`/BL stores, ours EDI=0 or immediates/`test`) is often a callee-saved register stolen by a value LTCG wrongly thinks survives a call: a global the game reloads after the call (`mov ecx,[g]` each iteration). Make the harness callee as opaque as the original (a stand-in for a helper with hand asm must expand the asm too, e.g. ClampF in ClampedDot 0xFF0E0), and do not put globals the game never writes in a `harness_escape` array (0x3EC414): 0x14D5F0, 0x14D8A0, 0x14DB50, 0x1516C0 MATCH.
- R6d (esc35) Audit stand-ins/escapes with `tools/standinaudit.py --tu <src>`: give an asm original's plain stand-in `ASM_OPAQUE()` (harness/common/pin.h, `__asm { nop }`; an empty `__asm {}` is NOT opaque), drop initialised-data globals the XBE never stores to from escape arrays (audio_015: 0x151990 MATCH from dropping 0x3EC408-0x3EC41C), keep .bss ones (written via an enclosing object). Apply one at a time and keep only score-neutral/positive changes.
- R6e (esc39) A helper expanded in some functions and `call`ed in others, all-or-nothing per caller, with callers keeping EDX/XMM3+ across the call, and still expanded under `/d2:"-inlT10"` = two definitions (header inline + plain function at the call target, mid-module): give the plain one its own name/type and use it at the call sites, never inline_depth(0)/noinline (COMDAT-like, clobbers all). CSoundParams (inline) vs CgsSoundParams (plain ctor 0x1CD180, harness/common/cgssoundparams.h): 0x152330, 0x136C50 MATCH. ltcg-matching.md esc39.

## Stand-in recipes
1. Declaration: callee-pop = member (or `__stdcall`); caller-pop = free/static; no ret = `__declspec(noreturn)` + `for (;;) g_fp();`.
2. Pin every stack param (`CONV_STACK`) and stack `this` (`CONV_STACK_THIS`), all of them, or another build moves them back. For thiscall with stack args pin only the args, not `this`.
3. Scratch params: use them first, before any call, in declaration order. ECX: use as shift count (`g_s = x << (int)this`) or busy ECX at entry (`g_x <<= g_sh`). EDX: 2nd arg of a pinned `__fastcall` sink.
4. Callee-saved params: use >= 2 times after an opaque call, only load/store through them (`a + b` writes the register). ESI = last-declared.
5. `this` in EDI: give a later param or a local more uses (it takes ESI). `this` in EBX direct (esc15, e42): use it after an opaque call and twice after a loop but **never inside the loop**; the loop has two int locals (`int *p=g_arr; for (int n=g_n; n; n--, p++) { g_fp(); *p = n; }`, no byte store: that wants BL). Fails when any caller up the chain holds a CVec4/`__m128` (16-class re-homes EBX params on the stack, e43): move those into a noinline helper. (`__asm xor esi/edi` does not work: asm sends params to the stack.)
6. Clobbers: if the original calls anything, call `static void (*volatile g_fp)(); g_fp();` (clobbers EAX/ECX/EDX/XMM). If the original is a leaf, write a leaf with the same shape.
7. Distinct bodies: ICF folds identical stand-ins ("addresses map inconsistently"); give each its own global.
8. Non-LTCG library stubs (CRT/XAPI/RW/EA): store every pointer arg to a `const void *volatile` global, write out-buffers, clobber via g_fp. Otherwise LTCG packs the caller's stack buffers or keeps values live.
9. LTCG stand-ins that receive a block/pointer must also let it escape, or the caller's stores get deleted/reordered.
10. Standard-convention callees (push args, this=ECX): `PIN_FUNC`/`PIN_METHOD` (harness/common/pin.h) + opaque call. Callbacks with stack args need an address-taken use in the driver.
11. Virtual slot reached only through the vtable: non-virtual placeholder + PIN_METHOD keeps this=ECX.
12. d3d8ltcg/xgraphics functions inlined into game code: `__forceinline` stand-in copying the library shape + `PIN_FUNC` (address keeps the external copy).
13. A stand-in's internal shape can decide the caller's homes: when a convention/clobber stays wrong, use the real callee body.
14. Float param in XMMn: `g_a = f; XmmBusy<n>(); g_b = f;` then `g_fp()` (harness/common/xmmparam.h; static helper, no asm in the stand-in itself; R8). ctxpack prints the XMM of each callee. Callee-pop with EDX + stack args and ECX unread (0x175570): pinned `__fastcall` with a dummy first param (PIN_FUNC).
15. Stack-arg order from the pushes: last pushed = first stack param (0x162F60 is Emit(ctl=ESI, s, pos), not (ctl, pos, s)).
16. this=EDX/index=ECX: first statement `FSink(index, (int)this)` with an address-taken `__fastcall FSink` (e42 C1). EAX for a non-first param: `CONV_STACK` the earlier ones, then use it first (e42 D2).
17. CIL libraries (d3d8ltcg, xgraphicsltcg): no stand-ins; link the real lib: `// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xmv.lib xboxkrnl.lib /FORCE:UNRESOLVED` in the driver (esc15: 0x1C8DA0, 0x1C9200, 0x1C8E20 match). Stand-ins the game calls out of line need `__declspec(noinline)` (0x17CBB0's was being inlined).
18. Register params may sit anywhere in the declaration (only stack params' order is fixed by the pushes); reorder them to fix swapped ESI/EDI/EBP homes (R3 reverse order; 0x10DCA0 `(table, car, slot, zeroB, zeroA)`).
19. D3D/XGRPH names: `build/d3dnames.csv` (tools/cilmatch.py, esc16). Internal `D3D::` callees in game code (LazySetState 0x358FB0, SetFence 0x351490, MakeRequestedSpace 0x3518E0, BlockOnTime 0x351770) mean an inlined d3d8 API (`D3DDevice_Begin`/`End`/`SetVertexData*`/`SetTile`/`VertexBuffer_Lock`); call that API and link the real lib, never a stand-in named after the internal.

## Aliasing and escape (most common hidden cause)
- Globals whose address the game takes (anything inside g_race/g_netSession/g_widgetMgr, anything reached by `&`) must be address-taken in the driver: `void *volatile harness_escape[] = {&g_x, ...};`. Otherwise LTCG hoists loads above `this->` stores, sinks stores, folds never-written globals.
- The reverse also happens (g_aiTuning must NOT be escaped): escape only what the original evidently reloads.
- A loop bound reloaded after each store = the stored array is a member of the bound's aggregate (0x25850: AI drivers inside g_raceState); model the member, don't use `volatile`.
- Dead stores (esc21): a local block keeps overwritten default stores only if a callee lets its address escape (stores it / hands it to non-LTCG code) AND a load through a memory-loaded pointer sits between the stores; so a block-consuming stand-in must escape exactly when the real callee does (SetParams 0x1CC3E0, PlaceVoice 0x1CA9A0 escape: 0x159330 MATCH; Play 0x1CD8D0 doesn't: 0x147EA0/0x147F90 MATCH) and must read the block (else every store is deleted). Kept defaults show the ctor's statement order (`a = b = c = k` stores c first). ltcg-matching.md "Dead stores".
- Escaping a global also stops LTCG sinking its load past a call; tables of constants owned by another TU need a dynamic initialiser in the harness or they fold.

## Alignment frames
- R7b (esc5, harness/common/align.h, `python tools/alignscan.py 0x<va> --hint`, ctxpack "alignment"): W = holds a CVec2/double (even deleted; not __int64, not CVec4); NEED = W or calls a W directly; an aligned function pads for NEED callees; a callee is aligned if one caller aligns for it; a non-aligned function realigns (`and esp,-8`, no local) only as a provider of >= 4 W (itself + distinct callees). Pad target: `ALIGN_NEED()` in its callees' stand-ins + call it from `ALIGN_PROVIDER()`; `and esp` target: make 4 W, don't call it from a provider; deleted original temporary: `CONV_ALIGN_NEED()`.
- R7c (esc7, ltcg-matching.md "Address-taken functions"): taking an address in aligned-mode code = an aligned call edge; the cdecl callee gets an aligned entry for its own arg bytes (push ecx pad); data-only refs (vtables, static `g_pin = &f` initialisers) give none. Harness: `ALIGN_TAKE(g_x = &Cb)` (align.h) instead of static pin arrays; check the real pointer types arg count (buddy callbacks are `cb(ok, user)`: 2 args).
- `and esp,-8` / dead `push ecx`/`pop ecx` / non-tail final call = stack-alignment mode propagated through the call graph from a function holding an 8/16-aligned local (named CVec2/CVec4/__m128).
- Reproduce: callee stand-ins hold a named escaping aligned local; >= 2 caller helpers with aligned frames in the driver; HarnessEntry with an aligned local (see the `*_ALIGNED_FRAME()` macros in harness/frontend/{online/online,screens/screen,widgets/widget}_standins.h).
- A named CVec2 local (`CVec2 p(x,y); s->pos = p;`) vs a temporary (`s->pos = CVec2(x,y)`) decides whether a leaf gets `and esp`. A dead CVec4 local reproduces `and esp,-16`.
- An aligned frame anywhere up the call chain (CVec4 temp in HarnessEntry!) puts callees in alignment mode; one with wrong push parity re-homes a direct EBX param on the stack (`push ebx; mov ebx,[esp+8]`, 0x14ECB0). Wrap CVec4-returning calls in a noinline driver helper unless the original chain is aligned (R7a).
- A noinline helper under an aligned HarnessEntry is still aligned: put the aligned local and its calls in their own helper, keep HarnessEntry unaligned (WStrFormat EBX arg4, 0xD2A90).
- (esc29) ALIGN_UNTRUSTED_CALL inside an aligned HarnessEntry is an aligned edge (R7c): the helper becomes AE and re-homes EBX/EDI `this` of the targets it calls. For a game target reached from a realigning virtual (this=EBX/EDI direct): no aligned object in HarnessEntry, aligned frame in a noinline AlignedHelper (+ALIGN_PROVIDER), target from a plain helper (0x94690, 0x94860, 0x94A30, 0x94C00, 0x931B0).
- (esc30) A CVec2 temporary stored straight into a member (`p->size = CVec2(s, s)`) does not make a function W: add CONV_ALIGN_NEED() when alignscan lists it as an 8-aligned-frame callee (0xE8A70 -> caller 0xE8B70 MATCH). `a = b` on CVec4 returns a temporary that realigns the frame (`and esp,-16`); copy `.v` (0xE79A0). One mis-shaped caller can force a callee's EBX param onto the stack for all callers (0xE79A0 via 0xE6200).
- (esc30) SIB order `[index + base]` (game `[edx+eax+0x1c0]`, a=EDX, this=EAX): write integer address arithmetic `(T *)(a + (int)this + 0x1c0)` in a member; pointer forms give `[base + index]` (0xE8420).
- (esc34) `and esp,-8` with no local in a virtual/callback/main = its own deleted aligned object + aligned-mode callees: try `CONV_ALIGN_NEED()` first (0x4D800), else `CONV_ALIGN_OBJ()` (dead CVec2, include/core/conv.h; 0x8CDB0, 0xB5A40, 0x1C8C10); the CVec2 is W under R11 (cost 0x4B1C0), so re-check the TU. If neither realigns, the callees' stand-ins lack ALIGN_NEED (main 0x156400 needed both: CONV_ALIGN_OBJ + ALIGN_NEED in 3+ callee stand-ins).
- (esc37) A wrong this/param register is usually a symptom; fix the cause: (a) a callee-saved param pushed/copied instead of direct = the body needs that register for a temp: CSE the duplicated expression into one local and fix zeroing/declaration order (0x1CE3B0); (b) scratch this in ECX vs EAX = byte temps: a hand-written bit trick (`(~b>>4)&2`) is the compiler's form of if/else storing 0/2 (0x153230); (c) this/local ESI<->EDI swapped = an unpinned standard-convention stand-in (`mov ecx,esi`+pushes in the game): PIN_METHOD it (0x1357E0); (d) a param kept in EDX across an out-of-line header-inline callee in the game cannot be reproduced with inline_depth(0) (the COMDAT clobbers all); declared-only + plain definition matched 0x152330 (experiment, ltcg-matching.md esc37). Loads of stack params only inside a guard (push edi after jle) = an indexed `p + i * n`, not a walked pointer (0x1CE050).
- (esc36) Realigning dispatcher: put `CONV_ALIGN_NEED()` in the dispatcher *and* its real same-TU callees (0x85840, 0x97AF0), not a CVec2 (R11 pushed 0x97EE0's this to the stack). Call a virtual-only target through its vtable (static instance + volatile pointer, non-aligned HarnessEntry), not directly: a direct call changes its convention and frame (0x70CB0).
- (esc29) `test; mov ecx,W; jne Fail` + `mov ecx,W; jmp Fail` stubs = the failing call+prompt written again in the inner arm with its own `return` (0x94690, 0x944B0). `mov edx,[obj]; mov ecx,obj; call [edx+4]` = call through a base pointer (`CFeWidget *p = &obj; p->Release();`).

## Declaration order
- Parameter declaration order shows in the caller's argument set-up order even when registers don't change (RegisterFloat; swap two pointer params when their registers come out swapped).
- Struct field stores are emitted in field-declaration order more often than source order; constructors: assign in declaration order.
- Store order of independent globals is a permutation of source order: brute-force small permutations with variants.py.
- Local declaration order sets stack-slot and load order; `= {0}` locals and `memset` choices matter.

## Branches, returns, bool
- `if (c) return true; return false;` (or `c ? true : false`) gives `cmp; setcc al`; `return c;` gives `xor/setcc cl; mov al,cl` or `neg/sbb`.
- `mov eax,1 / xor eax,eax` = an `int` return, not bool; `mov al,1` = bool. Callers' use of the result (test al vs int) is part of the shape.
- Early returns (`if (bad) return 0; ...`) vs one wrapping `if` give different layouts: copy the original's block order.
- (esc23) Layout = source order, then-arm falls through after its test, EXCEPT: `if (A || B) S1 else S2` / `if (A || B) return K; rest` puts S1 last (split into separate `if`s to put it after the tests; l05).
- (esc23) Identical exit blocks merge at the LAST copy; `if (A) goto f; if (B) goto f;` puts f right after the B test. Two separate `return K;` can be shrink-wrapped apart: use one `goto` label (0x1785C0, 0x1CE920).
- (esc23) An else-arm placed after the join and jumping back into it (`je <earlier>`) = an inlined bool helper with several `if (..) return true; return false;` returns (jump threading): 0x28310/0x288A0/0x2A440 IsSessionHost. The helper's `return a == b;` form gives sete instead.
- (esc23) Ending with `if (b) return true; return false;` (setne on AL) vs `return b != 0;` (xor eax + setne) also moves where the other `return true` copies merge (0x2BEE0).
- (esc33) A `return K` the game places at the function end (`jg <end>`) = the else-arm of a wrapping if: `if (!bad) { body } else return K;`; `if (bad) return K;` puts it right after the test (0x12790).
- (esc33) Nested `if (flag) { if (IsGameOwner()) X; } else if (host == local) X;` = the inlined IsSessionHost helper with returns, called as `if ((conn || g) && IsSessionHost(lobby)) X;` (0x1ADF0, 0x8AFF0; call IsGameOwner through a pointer).
- (esc33) A shared handler after a specific test = one goto label in the arm of the last test reaching it (`if (t==4) goto a; if (t==5) { a: A; return; }`, 0x14E780).
- (esc33) IL-identical tails always end up as ONE copy after the last arm in source order (12 forms canonicalise identically); a game that keeps the EARLIER copy and jumps back (0xAFF30, 0x22520, 0x649E0, 0x9F7D0) had source-different copies merged late: don't retry goto/else-if/per-arm variants.
- (esc23) Callee-saved push/pop placement (shrink-wrapping) is still unexplained when the game pushes at entry and our build shrink-wraps (0x7DEE0, 0xB15A0) or the reverse (0xAB750): don't spend retries on if/return shapes for it (ltcg-matching 'Lazy saves').
- Several paths jumping into one `or eax,-1`/`xor eax,eax` block (e.g. a loop guard into another path's fail value) = ONE shared `return -1;` at the function end that those paths fall into (if/else, no ternary, no per-path return); a jcc landing on the wrong `ret` is this (NextList0..6 0x62830).
- Two calls differing in one argument in an if/else (`push 1`/`push 0` diamond) = two full calls in the source; a ternary arg folds into one call.
- Constant registers (esc17): a value used ~5 times across calls (3 dword / 2 byte uses in a call-free stretch) goes into a register; uses are counted per function, across int/enum/pointer/bool types, before identical inline copies are merged; a `cmp reg,K` in the entry block pins it at entry (`switch` labels don't count: 0x19CD10); a constant in EAX at `ret` with no use = a kept return value (`bool Init() {...; return true;}` 0x1B5A80).
- `x > -1` = cmp/jle, `x >= 0` = test/jl; `x <= 9` keeps 9, `x < 10` keeps 10; `!(x < k)` is the NaN-aware form.
- `bool` params passed from compares are pushed without `xor edx,edx`; an int param gets it. `bool` member passed as int: `xor eax,eax; mov al,[x]`.
- A byte param arriving in EBX is `unsigned char`; `cmp r16,0xFFFF` imm16 = unsigned short, imm8 -1 = short.

## Switch
- `switch` (not if-chains) reproduces `dec eax; je` / `sub eax,N; je` chains and fall-through defaults.
- Case blocks are laid out in source order of the case labels: write cases in the order the blocks appear.
- The jump-table range shows which labels were written explicitly (write every label in range, incl. `case 0:` returning the default value).
- Identical case bodies written twice (not shared labels) give a single dword table; shared labels give a byte-index table.
- Every case with its own `return` for status switches; a `default` reading an uninitialised local = missing default.
- (esc22) 1-3 labels = dec/sub chain, 4+ = table; arms with only `break`/`;`/`{}` or grouped with `default` are dropped before lowering, so a table entry that goes to the exit/default = an arm with dead code (`return;`, empty inline call): count arms t over range R, byte-index table iff 3R > 4t+12; a cmp chain = if-chain. Map every table entry before writing labels (0x6EE00, 0x68C50, 0x1B4A0, 0xE6160; ltcg-matching 'Switch lowering').

## Inline vs out-of-line
- Cross-file inlining needs `inline` on the definition (even in a .cpp); `/Ob1` never inlines plain functions across files.
- A header inline that is also called out of line has its COMDAT copy at the head of the first module using it; force it in a harness with `#pragma inline_depth(0)` (stops ALL inlining in that region).
- Inlined many times in one function: `__forceinline` (plain inline stops after ~4 expansions). A static inline used once can become a custom-convention function: `__forceinline`.
- Use the header inline, not its open-coded body (CurrentStateId, ChangeState, FindSlot...): open-coded compares memory differently.
- Partially inlined helper (some sites inline, some call): hand-write the inlined sites, call the plain function elsewhere.
- Wrap a clamp/helper in `static __forceinline` when the game keeps its block separate (the compiler otherwise folds it).
- A helper the game always calls (no inlined copy anywhere) was a plain function: CQuatPos::ToMatrix 0x13E50 is now defined in src/app/app_001.cpp; harnesses link it via harness/<tu>.app001.cpp.
- `CMatrix m; m = f();` reads the rows through the returned EAX; `CMatrix m = f();` reads the local (0x162A30).

- Game calls an `inline` helper out of line where the harness expands it = c2 tightens its inline thresholds with whole-program size (no consumable budget): the game link is -inlT 71 / -inlfcsw 30, a small harness gets +15/+10, so put `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` in the driver (one /d2: per link, both switches quoted together); src stays natural, the final link needs no flag. Old esc9 `-inlT<n>`-only lines are approximations (esc27: 0x106D00 81->22, 0x1A9600 251->213; ltcg-matching "Inliner thresholds").
- A helper expanded in one TU but called from others was a header `inline` (budget cut the other sites): harness gets an `inline` copy + address pin instead of including the plain definition (esc9: 0x158920 FindTrackIndex/GetTrackRegion).

## Loops, arithmetic, floats
- VC unrolls counted `for`/`while` loops x4/x5; `do { } while` stays rolled; `char` counters stop small constant loops unrolling (`int` unrolls).
- Strength reduction bases the pointer on the array read first in the source; index vs pointer-walk changes registers.
- Separate statements stop constant folding/reassociation (`f = x * 1.6f; c = f * s;`); `(1.0f / x) * v` must be parenthesised.
- RNG step: always `CRandom::Int()` (`a = (a<<16) + (a>>16); a += b; b += a;`): the one-expression `+ b` is reassociated (b loaded first); the game loads `movsx [a+2]` first (45 sites, ltcg-matching.md "CRandom step").
- Float abs/floor/atan/min/max are inline-asm helpers (core/maths.h), float->unsigned goes x87 + `_ftol2`, float->int `cvttss2si`.
- `.rdata` floats with no symbol are pooled literals: write the constant. Header `const float`s are per-TU dynamic initialisers (core/hconst/*.h).
- Copy a float parameter to a local before taking its address (else it loses XMM0).
- `memset(v,0,n)` keeps zero stores that `= {0}` loses; 3+ adjacent zero dwords = memset.
- 64-bit globals stored high half first = two 32-bit stores; CgsID by value = two stack dwords (struct `{lo, hi}`), not `__int64`.

## Structs and copies
- `CVec4 c; c = g;` = movaps; `CVec4 c = g;` = four integer moves. `__m128` locals are CSE'd into registers.
- Struct assignment of 40 bytes = `rep movsd`; ten explicit statements = mov pairs.
- `__int64` member in a class introducing a vptr pads the vptr to 8: reach such fields through an accessor.
- A virtual call on a global object is devirtualised unless made through a pointer/base reference (`CLobbyClient *l = &g.m_lobby; l->X()`).
- Re-read members/globals the original reloads (don't cache in a local); hoist into a local what it computes once.

- ltcgfull (esc12): a function the game reaches only through a vtable or callback must stay standard-convention; ltcgfull `/EXPORT`s them. Call a decompiled function by its one real name and signature, not by a stand-in class view. Define globals with real types and escape their addresses like the game (`ltcgfull-gap.md`).
- Data definitions (esc14): a global belongs to the TU that owns its address (`python tools/datadefs.py [--subsystem S] [--apply]`: XCU hull, sole user TU, or link-order neighbours); never define a "global" that sits inside a constructed object (g_raceObj `0x4A71A0`-`0x4D53C0`, the XCU `obj=` containers): it is a member. Under LTCG a defined global behaves like an undefined one unless its address escapes; most game globals escape, so ltcgfull defines the still-missing ones in stand-in TUs and exports them, except `config/data_noescape.csv` (measured). Placeholder names don't reproduce `.bss` order (783/1543 pairs inverted): rename via `bss-order.md` before the final link (`data-definitions.md`).
- Tiny vtable slot bodies (consolidation4): put each on its owner class, the nearest declared class common to every vtable that holds it (`python tools/vtref.py 0x<va> ...` lists the vtables/slots holding an address); one body in many modes' slots = the base (CGameMode). Never on a placeholder `CXxxStubs` struct. Non-virtual + PIN_METHOD while the base slot's signature differs; a real override when it matches and the class's vtable is emitted (CPlayerFlow::Init 0x15560, C_vt_003AAE18::OnMessage 0x21D50). A function's file follows tu_split; a `HEADER_INLINE` marker is exempt (file-split.md §7).
- Vtable slots (esc20): a slot's signature comes from its bodies' `ret N` and return register across every vtable (`build/agent_esc20/slotret.py`-style scan): `xor al,al`/`mov al,1` = bool, `xor eax,eax`/`mov eax,1` after a branchy `return a==x || a==y` / `&&` is ALSO bool (VC7.1 widens; 0x15610, 0x243A0), not int. One ICF'd body in many slots = define it once under one slot (the base default), the other slots stay declared-only. Make slot bodies real `virtual` overrides; the harness keeps them with a qualified direct call (`p->Cls::Vnn()`) or a vtable instance, never PIN_METHOD (that pins a vcall thunk). Shared stand-ins for every mode-class override: `harness/gamemodes/moderules.standins.h` with `HAVE_GAMEOBJ_SLOTS` / `HAVE_GM007_SLOTS` / `HAVE_GM013_SLOTS`.
- One function, two names (esc13): keep a caller-side view class, but make its method a one-line inline forwarder that casts `this` to the defining class (`void Reset() { ((CXInputPad *)this)->Init(); }`; qualify virtuals: `C_vt_X::Init(...)`); a member-less view can be `typedef CReal CView;`. Move the harness stand-in to the real name. Cast a global to one typed local, not twice (0x18910). Overloaded names need full mangled names in `// FUNCTION:` (`?IsNearZero@@YA_NM@Z`).

- No `__asm` / `__declspec(naked)` to force a match. Inline asm is allowed only where the original was hand-written assembly (non-compiler idioms such as `mov reg,0`, an EBP frame in an LTCG function, odd register use; FrustumTest 0x1B23F0), and the annotation must say so. When a declaration is what stops C from matching (wrong return type, parameter order), fix the declaration and every stand-in (p143: Slot6/Slot2 were declared void).
- Hand-asm maths helpers (esc18): the game's x87/MMX/`cmov`/SSE-through-pointer code is Criterion's inline asm (VC 7.1 never emits MMX or cmov; fabsf/sinf/_mm_min_ss/abs differ, boottask 16/16 -> 2/16). Use the core/maths.h, vec4.h, matrix.h helpers; to force one inline write `static __forceinline T F(..) { return Helper(..); }` (0x1BE60), never a copy of its asm. Asm spelled out in a body only under inline_depth(0), marked `// HAND-ASM:` with a portable `#else` (`#if defined(_M_IX86)`). `ltcg-matching.md` "Inline asm: when and how".

## Report
- `build/reports/<task>.txt`: table `va | size | status | attempts | note`, new rules, split corrections, merge items, symbols.csv rows `0x%08X,name,kind,convention,confidence,source,notes`.
- `src/` must never include harness headers (`common/...`, stand-ins). ltcgfull and the final build have no `/I harness`. Use `core/conv.h` for CONV_* macros. A non-static function name+signature must be unique across src/ (`python tools/dupsyms.py`).
