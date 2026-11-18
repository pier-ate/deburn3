# f4c: finishing round on 7 byte-heavy near misses (render / physics / traffic)

1 MATCH (749 bytes), 2 better, 0 lost. 7 assigned, 7 attempted. No shared header changed. Harness MATCH is
per-function evidence only; ltcgfull was not run (brief).

| va | size | before -> after | status | attempts | note |
|----|------|-----------------|--------|----------|------|
| 0x129D00 | 749 | 20 -> 0 | MATCH | 16 forms | physics/physics_002.cpp CPartFx::Func_129D00. The two rotation stores copy their rows through `CVec4::operator=` (TU-local `__forceinline CopyMatrixRows(dst, src)`), not through `CMatrix::operator=`'s `.v =` stores. |
| 0x32DC0 | 880 | 20 -> 8 | NONMATCHING | 50 forms | render/render_006.cpp SetupFlareA. ProjY fixed: `r.z = 1.0f / r.z; g_flareProjY = r.y * r.z;` (ProjX keeps `(1.0f / r.z) * r.x`). Left: one moved `movaps xmm4,[a]`. |
| 0x17F7E0 | 802 | 16 -> 16 | NONMATCHING | 20 forms | render/render_006.cpp CoronaFxDraw. Slot swap of operator-'s result and its copy, plus an EAX/ECX scratch rotation; every form gives the same code or 85. |
| 0x4D310 | 1261 | 16 -> 16 | NONMATCHING | 4 forms | render/C_vt_003AB368.cpp MessagesUpdate. Reversed reload order after Play; nothing new moved it (20+ forms before this round). |
| 0x183BD0 | 726 | 12 -> 12 | NONMATCHING | 4 forms | physics/corona.cpp FxHitContact. Only the two `push 0` / `add edx,0x30` swaps are left. The real 0x150480 body in the harness takes `this` in ESI (146), so the stand-in stays. |
| 0x40CF0 | 636 | 9 -> 9 | NONMATCHING | 7 forms | render/water.cpp SetCubeFaceView. `.v =` against `CVec4::operator=` on the join block: 9, 14 or 19. |
| 0x125100 | 626 | 13 -> 13 | NONMATCHING | 1 form | traffic/C_vt_003B1188.cpp. A `__forceinline` wrapper (store + call) with the compare as its argument: same code. Reverted. |

Side effect in physics_002.cpp: 0x12A210 CPartFx::Func_12A210 353 -> 337 (its five row copies through the new
`PF_VROWS` macro). 0x12A8B0 is worse with that form (205 -> 399), so it keeps `PF_ROWS`.

## What worked

### Row copies through CVec4::operator= (0x129D00, 20 -> MATCH)

The game stores a returned matrix as `movaps [ecx+edi],xmm0`, `movaps [ecx+edi+0x10],xmm0`, `add ecx,edi`,
`movaps [ecx+0x20],xmm0`, `movaps [ecx+0x30],xmm0` (0x129E5B; second site 0x129EC1 with
`lea ecx,[ecx+ebx+0xc40]` after two stores). With `CMatrix::operator=` (rows as `row[k].v = o.row[k].v`) or the
`PF_ROWS` macro (`d_[k].v = s_[k].v`), VC forms the destination pointer after the first store. With the rows
assigned as CVec4 objects (`dst->row[k] = src.row[k]`, `CVec4::operator=` returns by value) it forms the pointer
after the second store, as the game does.

- The destination must be evaluated after the source call: `CopyMatrixRows(dst, Func_129640(..))` does that
  (arguments right to left). A `const CMatrix &rot = Func_129640(..)` or a by-value `CMatrix rot` local before
  the copies scores 91: the pose pointer is then loaded before the call.
- Not general: in the same TU 0x12A210 improves (353 -> 337) and 0x12A8B0 gets worse (205 -> 399).

### A reciprocal stored in the vector, not kept as a temp (0x32DC0, 20 -> 8)

Game: `movaps xmm2,xmm0; mulss xmm2,[r.x]` for ProjX, then `movss xmm2,[r.y]; mulss xmm2,xmm0` for ProjY
(0x32ED5, 0x32EE6). Every pure-expression form (`r.y * (1.0f / r.z)`, operands swapped, `r.y / r.z`) and every
named `inv` local gives `mulss xmm0,[r.y]` or hoists the `r.x` load. Writing the reciprocal back into the
vector between the two (`r.z = 1.0f / r.z; g_flareProjY = r.y * r.z;`) keeps the reciprocal's register and loads
r.y into its own. The store itself is removed by the compiler (r is dead afterwards; the game reuses r's slot for
the `up` vector).

## What did not work (so nobody repeats it)

- 0x32DC0, the `movaps xmm4,[a]` position (game: first instruction of the block, before the size*2 and 128.0
  loads): SunA before SizeX gives a, 128, size (27); a CVec4 copy or assignment of `*a` before SizeX, `=` then
  `*=`, a `sun` temp, `size *= 2.0f`, `2.0f * size`, a 128 local, a reference: all 8 or worse. None of the flare
  globals (0x45D16C, 0x4D9220, 0x4D9300, 0x4D9408, 0x4D940C) has its address taken in the XBE (2-4 plain
  references each), so it is not an alias barrier.
- 0x17F7E0: (a) the copy passed to Update as a named dir, initialised dir, const dir, bound reference or the
  argument temporary, in its own block or at function level: all 16 with the same slots (game r 0x40, copy 0x50);
  without the env copy 85. (b) The car pointer as a local, pointer-to-pointer, array index or through a shared
  racer-offset local: same code (ours `mov ecx,[eax+car]`, game `mov eax,[eax+car]`).
- 0x4D310: `colour.w` written directly 119; while loop with a `next` local 124; if/else instead of `continue` 16.
- 0x183BD0: real 0x150480 body pasted into harness/physics/corona.p407.cpp, alone and with two extra callers
  (plain frame with a variable flag, variable `this`): the callee takes `this` in ESI, 146. Stand-in with
  `__asm mov al, flag` instead of CONV_STACK, stand-in reading `pos->x` instead of forwarding pos, pos and t as
  locals in HitCarSound: all 12.
- 0x40CF0: seven mixes of `.v =` and CVec4 assignment for p, m.row[3] and the world rows: none below 9.

## New rule (proposed RULES.md line)

- (f4) Third finishing round (7 functions scoring 9-20): 1 MATCH, 0 lost. A matrix stored row by row through
  `CVec4::operator=` (`dst->row[k] = src.row[k]`) keeps the destination's base+index address for two stores
  before VC forms the pointer; `.v =` stores (CMatrix::operator=, PF_ROWS) form it after one (0x129D00 20 ->
  MATCH; per function: 0x12A210 better, 0x12A8B0 worse). A reciprocal written back into its vector
  (`r.z = 1.0f / r.z; y = r.y * r.z`) is not folded like a temp or a named local (0x32DC0 20 -> 8).

## Helper calls added or removed (for the full-link check)

- Added: `static __forceinline CopyMatrixRows(CMatrix *, const CMatrix &)` in src/physics/physics_002.cpp, two
  call sites in 0x129D00. It is forced inline and TU-local, so it adds no out-of-line symbol. It calls
  `CVec4::operator=` (0x116A0, header inline) four times per site where the old code called
  `CMatrix::operator=` (0x11AF0): 0x129D00 no longer references CMatrix::operator= at those two sites. In the
  harness build both expand inline.
- Added: macro `PF_VROWS` (same CVec4 assignments) at five sites in 0x12A210; same remark.
- Nothing else: the wrapper tried in 0x125100 and the harness experiment in corona.p407.cpp were reverted.

## Merge items

- include/core/matrix.h `CMatrix::operator=` (0x11AF0): lead only, not changed. 0x129D00 matches when the rows
  go through `CVec4::operator=`. Writing the header operator that way would make the plain
  `*(CMatrix *)dst = Func_129640(..)` match, but it changes every matrix assignment in the tree and 0x12A8B0
  shows the form can cost 190 points. Needs a full progress.py before/after; do not apply blind.
- No symbols.csv rows.

## Files changed

- src/physics/physics_002.cpp: CopyMatrixRows, PF_VROWS, 0x129D00 body and annotation, 0x12A210 row copies.
- src/render/render_006.cpp: 0x32DC0 ProjY statements and note; 0x17F7E0 note.
- src/render/C_vt_003AB368.cpp, src/render/water.cpp, src/physics/corona.cpp, src/traffic/C_vt_003B1188.cpp:
  notes only.
- harness/physics/corona.p407.cpp: one comment on the 0x150480 stand-in (code unchanged).

## Checks

- Per TU `progress.py <tu>` + `tuscore.py --cmp` against the saved before-scores (build/agent_f4c/*_before.json):
  water 13/20, C_vt_003AB368 14/27, C_vt_003B1188 19/28, render_006 5/11, corona 23/54, physics_002 41 -> 42 of
  58; 0 lost in all six.
- gate.py --all-src: the 5 errors are older ones in other lines (corona.cpp:122, water.cpp:937-943,
  audio/C_vt_003AD188.cpp:675), none from this batch.
- Not run: full progress.py, ltcgfull, permuter (brief).

## Follow-ups

- Run ltcgfull for 0x129D00 (helper change above) and 0x12A210.
- Sweep for other NONMATCHING functions whose only rows are an `add r,r` / `lea` one store early or late in a
  four-row matrix copy; try the CVec4-assignment copy on them per function.
- 0x183BD0 needs 0x150480 with `this` in EAX in the corona harness; the real body does not get there with three
  callers. The audio_015 harness does (its own callers), so the deciding caller is one of those.
- Scratch left in build/agent_f4c/ (gen.py makes a variants file from substitution lists; refs.py lists the
  references to an address in the XBE).
