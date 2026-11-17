# w6c: frontend/widgets (TallyStartRow 0xB5D80, backup CB3GlobeComponent::Func_C5B20 0xC5B20)

Harness: `src/frontend/widgets/widgets_002.cpp` + `harness/frontend/widgets/widgets_002.{drv,r2d6,tally}.cpp`;
`src/frontend/widgets/C_vt_003AB530.cpp` + its `harness/frontend/widgets/C_vt_003AB530.*.cpp`.
tools/tuscore before/after: widgets_002 15/20 -> 15/20, 0 changed, 0 lost; C_vt_003AB530 3/5 -> 3/5, 1 changed (better), 0 lost.

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0xB5D80 TallyStartRow | 2928 | NONMATCHING | 340 -> 340 | no source change kept (all variants tried are listed below) |
| 0xC5B20 CB3GlobeComponent::Func_C5B20 | 2919 | NONMATCHING | 567 -> 316 | three source changes, below |

## 0xC5B20 (567 -> 316)

The draft's structure was right (689 vs 690 insns); three local source forms were wrong.

1. **`textScale` through a CVec2 temp (479 -> 343).** The game's `FeCountText` tail stores the two quotients into
   stack slots, reloads them as integers and stores both into the sprite (`movss [esp+0x20],xmm1; mov eax,[esp+0x20];
   movss [esp+0x24],xmm0; mov ecx,[esp+0x24]; ...; mov [esi+0x30],eax; mov [esi+0x34],ecx`). Ours wrote the members
   (`spr->textScale.x = ..; .y = ..`) straight from XMM. Form that matches: `CVec2 scale(0.8f / spr->size.x, scaleY /
   spr->size.y); spr->textScale = *(CFeTextScale *)&scale;` (the same cast textpanel.h uses; `CFeTextScale` has no
   CVec2 assignment). It repeats in all four count texts (0x66D, 0x72C, 0x9E6, 0xA94 gained their missing dword stores).
2. **The count-text destination is formed after `sprintf` (343 -> 316).** `FeCountText(.., unsigned short *dst, ..)` with
   `&FLD(unsigned short, 0x90)` evaluated `lea edi,[ebx+0x90]` before the sprintf call (a by-value argument of the inline
   is evaluated at the call site); the game's `lea edi,[ebx+0x90]` is after sprintf, just before `push 6`. The helper now
   takes `(CB3GlobeComponent *self, int dstOff, ..)` and forms `dst` after the sprintf.
3. **Vehicle region test as "out of region" with the not-in arm first (567 -> 479).** `VehicleOutOfRegion` (`bool out = true;
   if (name[6] == 'U') out = false;` per case) used as `if (VehicleOutOfRegion(..)) { if (level == 3) m88++; } else
   { m7c++; if (level == 3) { m70++; m88++; } }`. Equivalent to the earlier `if (in) .. else if` form but it moved the
   switch's case blocks to the game's order (`cmp [name+6],0x55; ..`). `if (!VehicleInRegion())` gives the same code; the
   body of the helper must keep the `if (c == X) flag = ..` arm form (a `return name[6] == 'U'` form made `sete; test; jne`
   and cost 8).

Left (316): frame 0x58 vs 0x48, which makes 53 stack-slot rows. Ours has an 8-byte slot between the event key buffer
(`[esp+0x28]`, both) and the vehicle name buffer (game `[esp+0x38]`, ours `[esp+0x40]`); the game's uv rect of block 1
lives at [esp+0x10..0x20) (sharing the loop-phase `profile`/`i` slots), ours at 0x20. Tried: `profile` in its own block
scope (no change), `CFeUVRect uv = kUvSel[0]` initialised (566, worse). The vehicle in-region block is inline in ours and
out of line after the uv switch in the game (the game's cases 1/2 share the `je IN` of case 2: `cmp 'E'; jmp ..`);
`in` helper orientation does not move it (two orientations compile identically). Probably the original duplicates the
count statements per `case` and the compiler cross-jumps them (untried, ugly). The `mov edx,[g_hudFontTextDraw]` load
sits before `mov esi,[ebx+0x3c]` in the game (three of the four count texts).

## 0xB5D80 (340, unchanged)

Diff analysis (score is mostly cascade: 96 operand rows are jump displacements; 945 vs 946 insns). Real causes, none fixed:

| game offset | block | difference | tried |
|---|---|---|---|
| +0x2d7..+0x323 | case 6 loop | game keeps `i` in ESI and a zero in EBX (`cmp esi,ebx`, `cmp ecx,ebx`), `imul eax,eax,0x27e0` + `[eax+0x73b924]`; ours strength-reduces to a pointer IV in ESI (`add esi,0x27e0`, loop test on it) with i in EBX and the zero in EDX (one more insn) | do/while vs for, `unsigned i`, function-scope `i`, `racerPool[0] + i * sizeof(CRacer)` (all 335-340); `CONV_EXPOSE(i)` kills the reduction (insn count 945, score 297) but puts `i` in a stack slot and the zero in ESI: not kept |
| +0x46, +0x938, +0xabf... | FeTallySetMode argument set-up | game order of the independent loads (g_textBank, layer, [tb+0xc], strings[], pushes) differs per case: case 0 text first, case 7 text last, case 14 text first, case 19/20 text first; ours is the reverse for 0, 7, 19 and equal for 20 | `text` as a local (case 0): same code |
| +0x925.. case 17 | `mode`/`text` homes | game: text in EBX, mode in the param slot `[ebp+8]` (`mov [ebp+8],2`), default arm loads text from `[ebp-0x10]` (the home shared with case 5's textL); ours: mode in EBX, text spilled to a slot | function-scope `text` shared by cases 5/17/18 (341, text goes to `[ebp-0x10]` as in the game but mode keeps EBX); writing `extra` directly instead of a `mode` copy (448-457: `extra` becomes a register variable, `mov edi,[ebp+8]` in the prologue, frame 0x20) |
| +0xcf (case 4/5 Alloc) | reload of the spilled `parent` | game `mov edx,[ebp+8]; mov eax,[esi+4]; mov ecx,[esi]; push edx`; ours `mov eax,[ebp+8]; mov ecx,[esi]; push eax; mov eax,[esi+4]` | not tried |

## Behaviour fixes
None.

## New matching rules (for the rules owners)
- (w6c, 0xC5B20) A `CVec2`-valued member store the game does through two stack slots (`movss [esp+k],x; mov eax,[esp+k]` ... `mov [spr+0x30],eax`)
  is `CVec2 t(a, b); member = t;` (a named temp, then a struct copy), not two member stores. Seen four times in one function.
- (w6c, 0xC5B20) An inlined helper's by-value pointer argument (`&FLD(T, off)`) is evaluated at the call site, before the helper's
  first call; if the game forms the address after the helper's first call, pass the base and the offset and form the pointer
  inside the helper after that call (`lea edi,[ebx+0x90]` moved behind sprintf).
- (w6c, 0xC5B20) A bool region test inlined as `switch(region){case n: if (c == X) in = true;}` and used as `if (in) A else B`: flipping
  the helper's sense (`out`) and the arms (`if (out) B else A`) changed the case-block order (567 -> 479 together with the layout);
  `return c == 'U'` arms instead of the flag cost +8. Block layout (in-block inline vs out of line) did not change with any
  orientation; it needs another source form.
- (w6c, 0xB5D80) `CONV_EXPOSE(i)` on a loop counter whose `racerPool[i]` access the game leaves as `imul` removes the pointer IV,
  but ours then keeps `i` in memory (the game: ESI) and moves the function's zero register; a different lever is still needed
  for "imul kept, i in a register" (not found in 6 variants).

Suggested RULES.md line: `(w6c) member/CVec2 stores the game routes through two stack slots = a named CVec2 temp then a struct copy (0xC5B20 FeCountText textScale, 479 -> 343); pass base+offset into an inline when the game forms the address after its first call`.

## Merge items
- None for headers (the `CFeTextScale` cast is the existing textpanel.h pattern). `include/frontend/feicons.h` could give CFeTextScale a CVec2 assignment/conversion to drop the cast.
- config/symbols.csv: no new rows.

## Files changed
- src/frontend/widgets/C_vt_003AB530.cpp (FeCountText signature/body and its 4 call sites, VehicleOutOfRegion, the vehicle loop arms, FUNCTION note).
- src/frontend/widgets/widgets_002.cpp: no net change (all trials reverted).
- docs/research/batches/w6c.md. Scratch: build/agent_w6c/ (disposable).

## Follow-ups
- 0xC5B20 (316): find the 8-byte extra slot (frame 0x58 -> 0x48 would remove ~53 stack-slot rows and shift the rest); try per-case duplicated count statements for the out-of-line in-block; align the uv rect with the `profile`/`i` slots.
- 0xB5D80 (340): the only structural lever left is the case 6 loop (zero in EBX, `imul`); then re-measure, since the 96 operand rows are displacements that follow the instruction count.
