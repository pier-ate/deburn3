rwaH: the ten open functions of RenderWare Audio's core
=======================================================
Result: 10 of 10 match. All 37 files of src/renderware/audio/core/ are complete (rwmatch.py: every function; rwlink.py --list: complete).
One function (0x1FAE90) needs an ONLY-MATCHING form.

va       | size | status | attempts  | note
0x1F73C0 | 92   | MATCH  | 6 rounds  | rwalistener.c ListenerSetUp: cross product in two steps, macro RwaV3dCrossProduct (2 pairs of brackets / 1 around the difference / 2)
0x1F7440 | 92   | MATCH  | (same)    | rwalistener.c ListenerSetAt: same macro
0x1F7AF0 | 194  | MATCH  | (same)    | rwaphyslistener.c PhysListenerConstruct: same macro
0x1F80B0 | 92   | MATCH  | (same)    | rwaphyslistener.c setter: same macro
0x1F8130 | 92   | MATCH  | (same)    | rwaphyslistener.c setter: same macro
0x1F7840 | 368  | MATCH  | 2 rounds  | rwalistenmgr.c ListenerTransform: RenderWare's own RwV3dDotProductMacro for our RwaV3dDotProduct (5 more bracket steps per product move the
         |      |        |           | end of the scheduler's second region)
0x1FFE00 | 127  | MATCH  | 2 rounds  | rwalength.c: *length = RwV3dDotProductMacro(v, v);
0x1FE590 | 139  | MATCH  | 5 rounds  | rwaheap.c _rwaHeapPageAlloc: a result variable (it wants eax, so `place` goes to ecx); cur->next and size + sizeof(RwaHeapEntry) written out
         |      |        |           | each time instead of the locals `next` and `needed`; entry->next before entry->prev
0x1FE900 | 291  | MATCH  | 1 round   | rwafreelist.c RwaFreeListAlloc: RenderWare Graphics' own _rwFreeListAllocReal (bamemory.c, 0x1E0A10) line by line; the two invented inline
         |      |        |           | functions are gone
0x1FAE90 | 259  | MATCH  | 23 rounds | rwawave.c RwaWaveConvert: ONLY-MATCHING `if (size > offset)` with two equal branches (the stores into lastWave and lastPosition) in front of the
         |      |        |           | call of write. It leaves no code and does not change behaviour. `offset` is a variable of its own, set in both arms of the format test.
Also changed and still matching: 0x1F71B0, 0x1F7BC0, 0x1F79B0 (they use the new macros).

Proof
- rwlink.py --check for each of the seven files: "the image is the original's" (rwalistener, rwalistenmgr, rwaphyslistener, rwalength, rwaheap, rwafreelist, rwawave).
- rwlink.py for all 126 complete files together (state of the tree at the end of this batch): 0 bytes differ, SHA-1 2b25b18c...
- rwmatch.py, whole tree: 1,363 of 1,376 functions. The other 13 are marked NONMATCHING and stand in files of other batches (rwaconvert 5, rwafilestream 2, rwastreameng 2,
  rwamixer, rwastreamparse, rwawavequeue, p2dep 1 each). No function fails without a mark, so the header changes cost nothing.

New rules (docs/research/renderware-matching.md, "Rules from the last open functions of audio's core (rwaH)")
1. A pair of brackets around a float operation is also a step for the scheduler: one cycle later for what waits for it, and one of the 81 steps of a region.
2. Use RenderWare's own vector macros in audio code, and change all macros of a function together.
3. The audio library has a cross product of its own, in two steps. Put all functions that share a macro into one template.
4. A result variable (`T *r = NULL; .. return r;`) keeps the other long-lived values out of eax.
5. A name can cost a register: try the value written out each time as well.
6. Look for the function's twin in the graphics half first.
7. A value that has a register of its own but only one use had another use: a test with equal branches that hold stores. The scratch ring behind it gives it away.
8. A call's result stored in a parameter's place is that parameter, not a new local.
In the same document: rwaA's paragraph on the dot product and its list of open functions are corrected, and "The loop" names the new switches.

Shared headers changed
- include/renderware/audio/rwabase.h: RwaV3dCrossProduct is new, RwaV3dCrossProductLocals is gone (only the two listener files used it).
- include/renderware/audio/rwalistener.h: RwaV3dDotProduct is gone; its uses are RwV3dDotProductMacro now.

Tools changed
- rwtrace.py: --sched (with --region, --edges, --pair, --what), --operands, --ranks (every value before the first register is given, also those that --colour never shows),
  --slots (which stack objects live together). Tests: tools/test_rwtrace.py, 7, all pass.
- rwbatch.py: several functions in one template (score = sum), --all, flags from the template's RWMATCH-FLAGS line, `}}}}` closes two groups.
  New tests: tools/test_rwbatch.py, 3, all pass.

For others
- rw3b (bacamera.c): the double brackets of RwV3dDotProductMacro are confirmed by four audio functions (0x1F7840, 0x1F79B0, 0x1F7BC0, 0x1FFE00). The two-step cross product does
  not help 0x1D7D90 or 0x1D8A80 (128 variants, build/agent_rwaH/camcross.py).
- Owner of balight.c / rwavoice.c: one obstacle keeps balight.c out of the joint link. `__real@3fc90fdb` stands at 0x36D6B8 for it and at 0x36EABC for audio/xbox/rwavoice.c.
  Not looked into.

Split or map corrections: none. New symbols: none.
New files: tools/test_rwbatch.py. Scratch: build/agent_rwaH/.

Not checked / open
- What 0x1FAE90 really tested in front of the two stores. `size != offset`, `size == offset`, `size > offset` and `offset < size` all give the game's code, and so do
  `!size || !offset` and an inlined function that returns the comparison. So the choice is arbitrary. By rwaA's note nobody reads the two statics.
  After the coordinator's "go on" I looked once more for an ordinary spelling (44 forms, build/agent_rwaH/conv24.c): an unused maximum or minimum, an unused result of an inlined
  test, a loop that runs once. All of them are folded away and leave the 7 rows. Every form that matches writes the two stores twice.
- Rule 8's reason is read from the compiler's conflict lists for this one function only.
- Rule 4 rests on 0x1FE590 alone. The same form did not help 0x1FAE90: every early exit there returns NULL, and the variable is folded away.
