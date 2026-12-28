# Pilot: in-game HUD widgets (hud/aftertouchicon, 004, 006, 007, 014)

A pilot of the parallel decompilation workflow on five HUD translation units. This page records the
results, the matching rules found along the way, the reconstructed layouts and names, and the
friction in the workflow.

## Results

`python tools/progress.py hud`: **3 of 11 functions match** (870 bytes).

| TU | VA | Function | Status |
|---|---|---|---|
| hud/aftertouchicon | `0x4FCA0` | `HudDrawBoostIcon` (sprite draw callback) | NONMATCHING, best effort |
| hud/escapedistance | `0x50200` | `CB3HUDEscapeDistance::Init` | NONMATCHING: first ~40 instructions and the bar setup match; one call's operand order |
| hud/escapedistance | `0x503D0` | `CB3HUDEscapeDistance::Update` | **MATCH** |
| hud/escapedistance | `0x503E0` | `CB3HUDEscapeDistance::Refresh` | NONMATCHING: `FormatNumber` stand-in convention, register allocation |
| hud/buttonprompt | `0x511C0` | `CB3HUDLap::Init` | NONMATCHING: only the base-`Init` stand-in convention differs |
| hud/buttonprompt | `0x51230` | `CB3HUDLap::Update` | NONMATCHING: same structure, register allocation and stand-in conventions |
| hud/laptimer | `0x51650` | `CB3HUDLapTimer::Init` | NONMATCHING: stack packing and one loop's operand order |
| hud/laptimer | `0x51910` | `CB3HUDLapTimer::Update` | **MATCH** |
| hud/laptimer | `0x51970` | `CB3HUDLapTimer::Refresh` | **MATCH** |
| hud/speedo | `0x59850` | `CB3HUDSpeedo::Init` | NONMATCHING: frame 16 bytes larger, operand order |
| hud/speedo | `0x59BD0` | `CB3HUDSpeedo::Update` | NONMATCHING: *only* the `FormatNumber` stand-in convention (one extra `push`) |

Several non-matches are blocked by **stand-in callee conventions**, not by the TU's own code (see
"Friction" below). Fixing the shared stand-ins (`harness/hud/hud_standins.h`) would likely turn
`CB3HUDSpeedo::Update` and `CB3HUDLap::Init` into matches.

## The widget family (classes.md F04 / I10)

All in-game HUD widgets derive from one base, `CB3HUDComponent` (`include/hud/hudwidget.h`). They are
constant-initialised static objects (vptr only), set up by an `Init()` called from the HUD manager
(hud/hudmanager, `0x52Dxx`-`0x533xx`), and driven through three virtuals: slot 0 `Update(float dt)`
(`ret 4`), slot 1 `SetFade(float, bool, int, int)` (`0x4E1B0`, `ret 0x10`), slot 2 (empty, `ret 0xC`).

| Offset | Base field | Evidence |
|---|---|---|
| `+0x04` | `CB3HUDManager *m_owner`; views at `owner+0x14`, stride `0x70`; `owner+0x170` layout mode (2 = small, widgets scale 0.75) | every Init |
| `+0x08` | root sprite node (`0x1C15A0`) | `0x4E19C` |
| `+0x0C` | next widget in the view's list | `0x53E15` |
| `+0x10` / `+0x12` | sprite pool id / pool count | `0x53DE5`, `0x4E127` |
| `+0x14` / `+0x18` | flags / anchor (anchor indexes 9 pivots at `0x3FD410`) | `0x4E110` |
| `+0x1C` | player (char) | `0x4E12E` |

`CB3HUDComponent::Init` (`0x4E100`) is `Init(nPools /*ECX*/, player /*EAX*/, nSprites, nTexts, anchor, flags)`
with `this` and the last four on the stack (`ret 0x14`).

Sprite nodes (`CHudSprite`): `pos +0`, `size +8`, `CVec4 colour +0x10`, per-draw data `+0x20`..`+0x37`
(bar: u/v scale; text: text pointer, 1/size, packed RGB bytes + flags), parent `+0x38`, draw callback
`+0x3C` (`0x48430` bar, `0x4FCA0` boost icon, `0xF6DC0`/`0xF7C20` text, `0x1C1A60` image).

Shared callees (stand-ins in `harness/hud/hud_standins.h`):

| VA | Name (placeholder) | Convention |
|---|---|---|
| `0x1C6850` | `CHudView::AllocSprite(pool, parent)` | this ECX, pool EAX, parent stack, `ret 4` |
| `0x1C68C0` | `CHudView::FreeSprite(pool, spr)` | this stack, pool ECX, sprite EAX, `ret 4` |
| `0xF68E0` | `CHudSprite::SetText(pos, col, col2, height, scale, flags, maxW, pivot, text)` | this + 7 stack (`ret 0x20`), pivot ECX, text EAX |
| `0x1C19A0` | `CHudSprite::SetImage(...)` | this + 5 stack (`ret 0x18`), size ECX, pivot EDI, uv1 EDX |
| `0xF67B0` | `HudMeasureText(text, flags)` | text EAX, flags stack, **caller-pop** |
| `0x1B2EF0` | `FormatNumber(out, value, minDigits, sep)` | out EAX, value ECX, 2 stack, caller-pop |
| `0x53DE0` | `CB3HUDComponent::Register(owner, player, ...)` | this ECX, owner EDX, player EAX, 3 stack |
| `0x53BE0` | `CHudView::GetAlignPos(anchor)` | this stack, return slot EAX, anchor EDX |
| `0x2DDF0` | `CTexDict::Find(name)` | this ESI, name stack, `ret 4` |
| `0x194380` | `CRaceProgress::LapDistance()` | this ECX, ret XMM0 |

Other names and layouts (all placeholders, see the headers): `CRaceState` at `0x73A184` (splits,
racer table `0x73A1A8`, racer objects `0x73A1D0` stride `0x27E0`, progress sub-object at
`racer+0x10D0` — so the lap widget's `0x73B2A0 + i*0x27E0` is `&racer[i].progress`), player cars
`0x667E90` stride `0x4AD0` (speed `+0xBC` m/s), localised strings `[[0x4D532C]+0xC][id]` (ids in
`hudwidget.h`), `g_currentMode = [0x4D5370]` (= `g_game.current`; vslot 6 = lap count).

## Matching rules learned

1. **Callee-pop means member function.** LTCG may move `this` to the stack or any register, but a
   `ret N` stays: `0xF68E0`, `0x1C19A0`, `0x1C68C0`, `0x53BE0` are member functions; free functions
   stay caller-pop (`0xF67B0`, `0x1B2EF0`). A free-function stand-in for `0xF68E0` came out
   caller-pop; making it `CHudSprite::SetText` fixed it.
2. **Plain `inline` header functions can stay out of line once a function has expanded inline
   asm.** In `0x51970` the `CVec2` operators are calls (`0x2DDC0`, `0x2DD80`) while `0x51650` (no asm)
   expands them. Defining the operators inline in the class reproduced both, and also the spill of
   the scale across the calls: an out-of-line COMDAT copy compiled after its caller gives the caller no
   XMM-preservation information. (Consistent with pilot-core's "inlining budget" note.)
3. **MMX `Min`/`Max` needed `__forceinline` in `0x51970`**; with core's plain `inline` the harness
   calls the out-of-line copies. The inlined `Max` there movd's its *first* argument (the 0), the
   reverse of the out-of-line `0x11510`.
4. **Inline-asm helpers spill their pointer arguments only through locals.** `Lerp` (subps/mulps
   run) shows `mov [esp+x],imm; mov esi,[esp+x]`. Naming a reference or pointer parameter in the
   asm lets VC fold a constant address (`mov esi, imm`); copying to pointer locals first
   (`const CVec4 *pb = &b, *pa = &a;`, b first) reproduces the game. Stack-parameter pointers are
   used straight from their home slot (`0xF6A60`).
5. **Arguments are evaluated right to left, and that shows in spill order** (`MaxInt(0, lap)`
   stores `lap` first).
6. **`CVec4` assignment vs copy.** Assignment is `movaps` (user `operator=`), the copy of a returned
   value is four dword moves (implicit copy constructor). Any `operator=` other than plain
   `{ v = o.v; return *this; }` returning a reference — returning by value (as core does) or using
   intrinsics — also gives callers an `and esp,-16` frame (`0x51650`).
7. **Scoped temporaries share stack slots.** Two `{ CVec4 colour = Lerp(...); SetText(...); }`
   blocks give the game's frame; one reused variable or two function-scope variables do not.
8. **Statement order decides xmm/stack allocation even for independent stores** (`pos.x = 0` before
   `pos.y = label.y` was the last fix in `0x51970`).
9. **Header "constants" are non-const `static float`s.** A `const float k = 27.0f;` is folded into
   code (`push 0x41D80000`); the game loads its TU copy (`mov edx,[0x54F884]`), and the TU's
   initialisers are literal copies. `static float` gives both. See `include/hud/screenlayout.h`
   (block H5).
10. **Float reassociation without `/Op`.** VC turns `x / c` into `x * (1/c)` and combines constants
   across a multiply chain: `texScale / 216 * 27` → `* 0.125` (`0x5038F`), and
   `texel * 19 * h / 168` → `(h*texel) * (19/168)`. The game keeps `texel*19` and `*h`, `*(1/168)`
   separate, so the source had `float v = texel * 19.0f;` as its own statement (cf. flags rule 5).
11. **Component product for sprite placement.** `pos = anchor - size * CVec2(1, 0.5)`: the `*1`
    folds away, but the operand temporary is still built and copied, which is the
    `[esp+0x20] → [esp+0x18]` copy pattern at `0x517E0`, `0x50311`, `0x59991`.
12. **SSE min/max helpers are inline asm** (`movss [a]; movss xmm0,[a]; maxss xmm0,[b]; movss [r]`),
    like `Abs` (`0x4FD36`, `0xF6954`).
13. **LTCG register parameters are allocation-driven** (micro tests: the params first needed in a
    register get EAX/ECX/EDX in that order, others stay on the stack, independent of declaration
    order and number of call sites). Which params qualify depends on the *whole body*: in the
    `SetText` stand-in, a `colour` parameter copied to a register-friendly local stole EAX from
    `text`; making the asm helper read the pointer parameter in place fixed it.

## Friction and tool suggestions

- **Stand-in conventions dominate.** Every HUD function calls 5-10 shared callees with custom
  conventions. Writing stand-ins that LTCG gives the *same* convention took far longer than the
  targets themselves, and a stand-in's convention can differ between builds: the identical
  `CB3HUDComponent::Init` stand-in gets `this` on the stack in the hud/escapedistance/007/014 builds but in EBX in
  hud/buttonprompt's. `FormatNumber`'s `out`-in-EAX could not be reproduced at all. Suggestions:
  - a way to **pin a stand-in's convention** (e.g. a `// CONVENTION this=stack eax=a ecx=b` directive
    that makes harness.py emit a naked asm thunk with that convention, if LTCG treats naked
    functions as fixed);
  - verifying stand-ins against their originals (I used temporary `// TARGET` lines in the stand-in
    file; a `--check-standins` mode that does not count them in progress would help);
  - decompiling the hot shared callees (`0xF68E0`, `0x1C6850`, `0x1B2EF0`, `0x4E100`) first, so other
    TUs can link the real code.
- **Initialiser barrier.** The harness has no non-`/GL` dynamic initialiser before the TU, so it
  cannot model the game's "everything after entry 0 stays dynamic". Rule 9 sidestepped it here.
- **Shared scratchpad.** Parallel agents share one scratchpad directory; my `dump.py`/`h.sh` were
  overwritten by another agent. Per-agent subdirectories should be the convention.
- **Missing quick tools** (written in the scratchpad): disassemble a symbol from the last harness
  build with float constants resolved; per-target diff-line counts; run the harness on one TU and
  show one target. `harness.py --dump <sym>` and a diff summary line would cover them.
- Target spans: `func_insns` follows a tail-`jmp` into the next function, so `Update` (`0x51910`) is
  compared together with `Refresh`; harmless, but its result just mirrors Refresh.
- Header ownership: the base class, sprite and race-state types are needed by every HUD TU, and the
  core maths headers arrived mid-pilot; the HUD helpers that remain are listed as merge items.

## Merge items

- `include/hud/screenlayout.h` (block H5) is shared by ~411 TUs; H1-H4 are not defined anywhere yet.
- `include/hud/hudmath.h`: `Lerp`, `MinF`/`MaxF`, the `CVec2` component product → core. `MinInt`/
  `MaxInt` conflict with core `Min`/`Max` (forced inlining, operand order; rule 3).
- `include/hud/racestate.h` (racers, player cars, splits) belongs to the race code.
- `hudwidget.h` declares `g_currentMode`, `g_raceSub`, `g_game.IsShowingReplay()` (`0x17310`),
  which are `g_game` members (`raceobj.h`'s `CStageBase` is really the polymorphic game mode with
  `owner` at `+0x1BC`; `0x4D521C` is `g_game.sub+0xC`). The `current && current->owner == &sub` test
  inlined at `0x511F7` is `CB3Game::Is370`, so that function is probably a header inline.
- Static widget instances (`0x3FD4F8`, `0x3FE648`, `0x3FE410`, `0x3FDD48`, `0x3FEE98`, `0x3FF304`) are
  defined in the drivers as stand-ins; their owner TU (hud/hudmanager or the widget TUs) is undecided.
- Proposed `config/symbols.csv` rows: `0x51910 CB3HUDLapTimer::Update`, `0x51970 CB3HUDLapTimer::Refresh`,
  `0x503D0 CB3HUDEscapeDistance::Update` (matched), plus the callee table above as `guess`.
