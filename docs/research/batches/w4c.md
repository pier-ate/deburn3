# w4c: vehicle/playercarrumble 0x11AEF0 (main), 0x123FD0 (backup)

Harness scores (tools/tuscore.py --cmp against the start): 0x11AEF0 392 -> 253, 0x123FD0 1080 -> 1064 (score in
the harness build, which differs slightly from the 1086 in the brief), 0 MATCH lost, 0 gained (37/56 score 0 before and after).
Neither function matches. Checked `python tools/progress.py playercarrumble` compiles clean after the last edit.

## 0x11AEF0 (3302 bytes, harness 722 insns): what the draft already had and what was wrong

The draft (ddc body) was structurally right; the remaining ~390 was ~12 distinct causes plus register noise.

Block map (game -> source), unchanged blocks omitted:
| game block | source | status |
|---|---|---|
| prologue: `mov eax,[g_session]`, mode -> [esp+0x68], flags test | `mode`, `if (!(flags & 5))` | match |
| acc setup (matrix, zero vectors, box), type byte cleared `and byte [esp+0x15c],0` | `acc.type = 0` | fixed (was a word store) |
| loop 1 over the +0x200 list | `for i < *head` calling 0x11AC30 | shape matches; game loads the head pointer after the `cmp eax,esi`, ours hoists it (scheduling) |
| loop 2 over the car's extra triangles (surface 0x20 in a stack slot, `before` spilled) | `surf` + CONV_EXPOSE, `before` | fixed except `mov word` vs `mov dword` for the 0x20 store |
| force `c0 * mass * -1000` | `MvpAdd(f, c0 * m * -1000.0f)` | differs: game stores both float temps (slots 0x10/0x0c) before either multiply |
| flat arm: `1/count`, `dir.y = 0`, Normalise (call 0x11640, EAX = &dir) | `dir.Normalise()` | fixed: ours expanded this one inline |
| `pt = sumFlat; pt.y = ...; TransformPoint` (store `[edi+0x164]` after the push) | `CarAt<float>(c,0x164) = ...` | fixed (was `[esi+4]` through the `pt` reference) |
| pen / a / b / row products / Normalise n / push-out | | register + temp-slot noise (a's Dot temp: game 0x0c -> copy to 0x10, ours writes 0x10 directly) |
| vel4 scaling arms, speed-loss, friction, crash test, S25 | | match except `vel4.w` operand order and AL/CL for the crash bool |
| stack slot order of rec/point/imp/pv | | game rec 0x30, point 0x40, imp 0x50, pv 0x70; ours point 0x30, pv 0x40, rec 0x50, imp 0x70 (declaration order of imp/pv/rec changes nothing or makes it worse: 255 -> 347) |

Structural changes kept (392 -> 253):
1. `dir.Normalise()` out of line: per-statement `#pragma inline_depth(0)` / `#pragma inline_depth()` around only that call (392 -> 330).
   (The game calls 0x11640 at all four Normalise sites; ours expanded the first.)
2. Convention pin: the Normalise change flipped `this` from ECX to EAX (the first-use rule of ltcg-conventions.md R3: the `mov edi,eax` was
   scheduled before the g_session load), which cost 0x11C490 its MATCH through its call site. Fixed in the driver with
   `PIN_METHOD(CVehicle, Func_11AEF0, PFN_i)` (harness/vehicle/playercarrumble.drv.cpp): this=ECX as at both game callers
   (0x11C490, 0x11D460); 330 -> 321, 0x11C490 back at 0. See merge item 1.
3. `pt.y` written as `CarAt<float>(c, 0x164) = ...` (game `movss [edi+0x164]`): 321 -> 313.
4. `CContactAccum::surface` is an anonymous union with a `type:8, flags:8` bit-field view; `acc.type = 0` gives the game's `and byte [esp+0x15c],0`
   (the old 393 attempt of esc442 hoisted the 0x200 load; with the other changes in place it is neutral: 313 -> 314).
5. `CONV_EXPOSE(surf)` for the loop-2 surface (stack slot as in the game) and the test written `acc.countFlat > before` (game `cmp ecx,[before]; jle`):
   314 -> 255 (the biggest single step; the game's `cmp countFlat,[esp+0x10]` direction).
6. `before` declared after `surf` (permuter hint): 255 -> 253.

No behaviour fix was needed: every change is a spelling of the same values. The dead `w *= k` multiply order change did not move anything.

Tried and dropped: stack-slot order by declaring rec/imp/pv in the game's order (347 / 255); `MvpAdd(row2*b, row0*a)` (281) and named product locals (273)
for the a/b product order; `vel4.w = k * vel4.w` / `*=` / `w * k` (same); moving `mode` into the if block or `zero` to the top (no change);
`CONV_STACK_ASM(surf)` via `mov ax, surf` (312; plain CONV_STACK_ASM does not compile: operand size); `bool` for surf; Normalise pragma over the whole 1/count..Normalise span (339).
A 480 s permuter (6 workers) reached 239 only with an extra `CVec4 c0 = acc.nHi` copy (not kept) and the two moves above.

Left (253): see the table: `mov word [esp+0xc],0x20` (ours dword), the force temps, a/b temp slots, stack slot order of rec/point/imp/pv (~25 `lea` rows),
head-pointer load placement and which register holds the shared zero (ESI in the game), crash bool register.

## 0x123FD0 (4390 bytes, harness 938 insns): 1080 -> 1064

Found the cause of the known "+0x40 biased loop pointer" (ltcg-matching.md "esc637"): the compiler picks the wheel loop's induction pointer from
the address expressions the body uses most/first; ours chose `W + 0x60` (the `y0`/`y1` references through W), the game `nrm` = W + 0x20
(`lea edi,[ebx+0x840]`, fields `[edi+0x40]`, `[edi]`). Addressing y0/y1 as `(char *)&nrm + 0x40/0x44` moved ours to `W + 0xB2`
(`lea [esi+0x8d2]`), score 1080 -> 1064; routing every W[0xB2..0xB4]/+0x74 access through a `char *N = (char *)&nrm` got 1078 (reverted),
so the bias follows the mix of accesses, not one definition. Not solved: the game's pointer is exactly nrm.

Bigger structure left (not reached in this budget): the game keeps `doImp` as a byte stack local [esp+0x1b] (`mov byte [esp+0x1b],0 / cmp al,3 / jne / mov byte [..],1`),
`this` in EBX, the wheel pointer in EDI, the part object in ESI and three spilled IV copies; ours keeps doImp in BL (this -> ESI, wheel pointer spilled to [esp+0x1c]),
frame 0x314 vs 0x2e4. `bool doImp` 1094, `bool doImp` + CONV_EXPOSE 1089, both worse than `int` (1064).

## Merge items
1. harness/vehicle/playercarrumble.drv.cpp now pins CVehicle::Func_11AEF0 (`PIN_METHOD`). This is a harness-only declaration of the game's this=ECX;
   the body is real. In the full link the convention follows the body: check with `tools/fullgap.py` / `convroots.py` that 0x11AEF0 still gets this=ECX
   (the body ordering that flipped it is `mov edi,eax` scheduled before the g_session load; if it flips there, the cure is the same ordering lever, not the pin).
2. No shared headers touched.
3. Rule candidate (one line for RULES.md, if the coordinator agrees): "a per-statement `#pragma inline_depth(0)` around ONE header-inline call the game keeps out of
   line (0x11AEF0's first Normalise) can flip a function's `this` register through the first-use rule; pin the method in the driver and re-check its callers' MATCHes."
   Second: "a biased loop pointer follows which address expression the body uses first/most: re-spell the two hottest field accesses from the intended base (0x123FD0: y0/y1 from nrm, 1080 -> 1064)".

## Files changed
- src/vehicle/playercarrumble.cpp (annotations of both functions updated; CContactAccum union; Func_11AEF0; Func_123FD0 y0/y1)
- harness/vehicle/playercarrumble.drv.cpp (pin)
- docs/research/batches/w4c.md (this report)

## Follow-ups
- 0x11AEF0 (253): the stack-slot order (rec/point/imp/pv) and the two float temps of the -1000 force are the largest rows; a slot-order search (tools/namesearch.py style) over declaration order/scope of those four locals, plus a 5-minute permuter from the current source (not the old one: the permuter's best.cpp in build/permuter/vehicle__playercarrumble__0x11aef0 was cut from a source without the three kept changes).
- 0x123FD0: doImp byte slot and this=EBX; try making `doImp` a `char` member of a small struct (address taken) to get the byte slot without the bool lowering.
- Scratch: build/agent_w4c_*.{txt,sh,json} (mine) can be deleted.
