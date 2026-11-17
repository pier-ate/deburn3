# w5d: RenderBloom 0x3E520 in the whole-program link (render/water.cpp)

Result: RenderBloom stays NONMATCHING in the full link, 1211 -> 969 (1412 insns, game 1320). One shared fix landed
(a native pin for `D3D::MakeRequestedSpace`), the other causes are found but not fixed. ltcgfull (libraries) 3373 before
and after, 0 status changes, harness untouched (3452 matched, tuscore 0 lost on entitymgr; water.cpp unchanged).

## What differs in the full link (baseline: build/w4_ltcgfull_libs.json, 3373)

Four independent causes, in order of effect. The harness MATCH hides all of them because its stand-ins decide the
convention and the inlining.

1. **D3D::MakeRequestedSpace 0x3518E0 got a custom convention (first size in EAX) in ltcgfull; the game keeps stdcall,
   both sizes pushed, ret 8** (107 call sites, every inline Begin / SetVertexData2f expansion calls it; only CIL and game
   code call it, no native reference, no pointer anywhere in the XBE, so the reason it stays stdcall in the game is not
   established). Every game function that expands it differed. Fix: config/ltcgfull_native_pins.cpp (a native C++
   object, no /GL, takes the function's address, as nativerefs.obj does for the C names) linked by tools/ltcgfull.py.
   The declaration must return `volatile unsigned long *` (decoration `PCK`): with `unsigned long *` the reference names
   another symbol and nothing is pinned (first two attempts scored 1211 unchanged). Per-function scores (tuscore on the
   run before/after, 0 status changes, 3373 both): RenderBloom 1211 -> 969, CompositeView 0x3DA90 1204 -> 1028,
   DrawLightTrails 0x367C0 651 -> 461, DrawSkids 0x3BA10 292 -> 226, RenderLobbyCube 0x3FEE0 177 -> 167, CreateShape
   0x3BFB0 25 -> 19; render_004 unchanged.
2. **D3DDevice_End is inlined 3 times (the real body: SetFence call), the game calls 0x350320 at all three sites**
   (and at CompositeView 0x3E3FA; those 4 are the game's only calls, every other function inlines it). That is the +92
   instructions (1412 vs 1320). A `__declspec(noinline)` redeclaration in water.cpp does nothing (the lib body decides).
   A global `/d2:-inlT<=52` link makes End a call (score 547, 1325 insns) but costs 200+ matches elsewhere (T52 3051,
   T56 3117, T60 3181 of 4250): so it is a per-site inliner decision (esc27: site score vs -inlT, caller size), not a
   program threshold. Not solved.
3. **SetRenderTargetFast 0x34CEF0: the game passes the surface on the stack and NULL z-stencil in EBX (ret 4); ours
   pushes both.** Cause found with `ebxhunt.py path 0x3E520 debug__entitymgr.obj --ltcgfull`: 0x1AE6F0
   EntityMgrSetLobbyCursor (a NONMATCHING draft in src/debug/entitymgr.cpp) is aligned in ours by its `CVec4 zero`
   (R11/esc57: EBX taken from everything below), and calls RenderBloom directly. Wrapping that call in a
   `static __forceinline` helper (esc568) gives SetRenderTargetFast the game's EBX param (sublink of all objects,
   confirmed; removing RenderBloom's own CONV_ALIGN16_OBJ alone did nothing). But with it RenderBloom's own score got
   WORSE (969 -> 1236: EBX now holds the zero constant, esi keeps gm, the game reloads gm from [ebp+8] and keeps
   esi = 0, edi = 1, eax = 4 shared); with End still inlined the diff is dominated by (2). Full run: 0 status changes.
   Reverted (not a proven gain); re-apply together with a fix for (2).
4. **RwXb state-cache globals (g_rwXb*, 0x75D2A0 / 0x75DE20 ...) are undefined externs in ltcgfull**: they show as
   `[eax*4 + 0x10000000]` (dllcmp masks them) and the chains load-then-test where the game does `cmp [m], 0`; the
   game's early register roles (edi = 1, esi = 0, ebx = stage count) differ from the first chain on. Not isolated from
   (3): the game's EBX param changes those roles (first diff row `mov edi,1` vs `mov ebx,1` before the change).
   Candidate: define the RwXb globals in an ltcgfull stand-in with the escape the game has (native code references
   them) and re-test after (2) and (3).

## Merge item test: shared d3d.standins.cpp Begin store order
I flipped it (push pointer before stateFlags) and saved tuscore baselines for the 13 TUs that include it, but the
turn limit hit before running progress.py/tuscore --cmp. Reverted: not proven. water.d3d.cpp keeps its own copy.

## Files changed (kept)
- tools/ltcgfull.py: links config/ltcgfull_native_pins.cpp when present (`B3_LTCGFULL_NATIVE_PINS=0` turns it off);
  `$B3_LTCGFULL_LINKFLAGS` passes extra linker flags (experiments, e.g. `/d2:-inlT52`).
- config/ltcgfull_native_pins.cpp (new).
Reverted: src/debug/entitymgr.cpp wrapper, harness/render/d3d.standins.cpp store order.
No src or harness behaviour change.

## Matching rules / notes for the rules owners
- A C++-decorated library function (`?Name@NS@@YG...@Z`) can be pinned from a native C++ object; the signature must
  reproduce the decoration exactly (return `volatile unsigned long *` = `PCK`), and the array of addresses needs
  `extern` before its `const` definition (internal linkage otherwise). The unpinned symptom: an inline D3D expansion
  calls a lib-internal helper with a size in EAX where the game pushes two stack arguments.
- A harness MATCH with a stand-in convention (SetRenderTargetFast EBX) says nothing about the real lib function's
  convention in the full link: check the callee's prologue (`push ebx; mov ebx,[esp+0xc]` = both on the stack).
- Whole-program `/d2:-inlT` is not a lever for a single function: -inlT 52..62 moves matches 3373 -> 3051..3181.

## Follow-ups
1. Find why End is a call in the game's water.cpp functions (4 sites) and inlined elsewhere (per-site score; compare the
   sites' counts/costs, e.g. whether the game's source wraps each pass in a helper that makes the caller larger).
2. Re-apply the 0x1AE6F0 LobbyBloom wrapper after (1); expected: SetRenderTargetFast EBX like the game.
3. Define the g_rwXb* globals as escaping stand-ins in ltcgfull (unresolved today), then re-diff.
4. Run the Begin store-order test across the 13 TUs (render2d_006, entitymgr, graphicsmgr, render_004/009/012/014/015/
   018/020/023, skids): edit harness/render/d3d.standins.cpp, progress.py per TU, tuscore --cmp.
5. Why the game keeps MakeRequestedSpace stdcall (no native reference found) is open; the pin is an emulation.
