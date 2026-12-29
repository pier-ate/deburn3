# How VC 7.1 LTCG chooses calling conventions

How MSVC 7.1 (13.10.3077, XDK 5849) under `/GL` + `/LTCG` decides a function's custom calling
convention, measured by controlled experiment, with recipes to make a harness stand-in (or a target)
get exactly the convention the game shows. Flags throughout: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

- Experiments: `research/phase4/conventions/eNN_*.cpp`, run with `research/phase4/conventions/run.py`.
- Probe tool: `research/phase4/convprobe.py` (see [convprobe](#convprobe)).
- Pin macros: `research/phase4/conventions/conv.h`.
- Reproducible validation: `python research/phase4/conventions/validate.py`.
- Builds go to `build/agent_conv/`.

## The model in one paragraph

LTCG compiles functions **bottom-up** (callees before callers, in a depth-first post-order of the call
graph). When a function is compiled, the register allocator decides where each parameter lives at entry,
and **that is the convention**: a parameter arrives in the register the allocator homes it in at entry,
or stays in its stack slot if the allocator keeps it in memory. Callers are compiled later and simply
adapt. They spill, reload or hold values in callee-saved registers as needed. They also learn exactly
which registers the callee clobbers and exploit it. Callers therefore never influence a callee's
convention. Only three things do:

1. the callee's own IL (its body, and what its own callees take and clobber);
2. whether the function has to keep its declared convention;
3. its declared convention, but only for callee-pop.

Everything below is a consequence of this, and every "unreproducible" convention the pilots hit turned
out to be a body or stand-in difference, not a property of the game's link.

## Rules

### R1. Who gets a custom convention at all

| Situation | Convention | Evidence |
|---|---|---|
| All callers visible to LTCG | custom (allocation-driven) | e01 |
| Address taken (`&f` anywhere, including `pin.h`) | declared, unchanged | `research/phase4/pin_convention.cpp` |
| `dllexport`, virtual, called from non-`/GL` code | declared | `HarnessEntry`; ltcg-matching.md |
| Member of a recursive cycle | **one** function per cycle keeps the plain declared convention; the others get custom ones | e04, e07, e09 |

Cycles in detail. The function compiled first in a cycle must call a cycle member that isn't compiled
yet, so that member's convention is fixed to the declared one: cdecl, arguments pushed right to left.
In a 3-cycle entered from outside at F, F is the one fixed (e09: entering at H or G fixes H or G
instead). The other members still get register conventions.

### R2. Where each parameter goes: register or stack

A parameter is passed **in a register** when its first use wants a register *and* that register is free
from the function entry to that use. Otherwise it stays **on the stack** and the callee loads it when
needed. Concretely, a parameter stays on the stack when:

| Cause | Example (experiment) |
|---|---|
| Its address is taken: `int *p = &x;`, `const int &r = x;`, even an unused local, even in dead code (`if (0) { int *p = &x; }`) | e19 V3/V4, e23 V4, e28. Passing `&x` to an inline helper does *not* pin (e19 V1/V2) |
| It's named in inline asm, even dead asm (`if (0) { __asm mov eax, x }`) | e24 V3 |
| Its first use is a memory operand | `imul eax,[esp+4]` (e25 M_ab), `idiv [esp+4]` (D_ab), `mulss xmm0,[esp+4]` (e32 FR) |
| It's only used at byte/word width | `mov al,[esp+4]` (e27 S_byte), `mov dx,[esp+4]` (S_outp), `short` (e32 B3) |
| It's first used late: after a loop, on one branch only, or in the return value while EAX is busy | e06 B, e13 (conditional use), e25 R_b/S_c |
| It's live across a call and used only **once** after it | e06 C, e26 L1 |
| Its type is `double`, `__int64` or a struct passed by value | e32 D1/DR/Q1/S2/S3/SB |
| Every eligible register is taken | 4th+ simple int (e01) |

An **unused** parameter disappears entirely, with no register and no stack slot (e06 G). A member
function keeps its `ret N` anyway (see R5).

### R3. Which register

**Scratch registers (EAX, ECX, EDX).** For parameters used early and without constraints (plain loads
and stores), registers go in **declaration order**: the first register parameter gets EAX, then ECX,
then EDX. The order in which the body uses them doesn't matter (e01, e25 `U_abc/U_cab/U_cba/U_bca`).
Constraints override the order. A parameter takes the register its first use needs:

- a shift count → ECX (e27 S_shift, e06 F);
- the `this` of a pinned thiscall callee → ECX (e27 S_this);
- the arguments of a pinned `__fastcall` → ECX/EDX (e27 S_fast1/S_fast2);
- a byte use → a byte-addressable register;
- an argument passed straight to a custom-convention callee → that callee's register (render pilot,
  `Draw2DRects` colour → ECX).

If the wanted register is occupied at entry, the parameter goes to the stack (R2). Parameter order is
otherwise irrelevant: all six orders of `WStrNCpy`'s parameters give size=EDX (e18).

**Callee-saved registers (ESI, EDI, EBX; never EBP).** A parameter that is live across a call and
used **two or more times** after it is homed in a callee-saved register (e26 L2, e35). The homes are
handed out in **reverse declaration order**: the last long-lived parameter gets ESI, the one before it
EDI, then EBX (e35: `K1(a)` a=ESI; `K2(a,b)` a=EDI, b=ESI; `K3` a=EBX, b=EDI, c=ESI;
`S::M2(a)` this=EDI, a=ESI). Locals created after the parameters (e.g. a loop variable) take ESI before
them (e31 `F_ab`: n=ESI, a=EBX, b=EDI).

**Direct arrival vs copy.** A parameter arrives *directly* in its callee-saved home only if the
callee **never writes that register**: it then needs no push/pop, and callers rely on the register
still holding the parameter afterwards (e26 L2: no prologue at all). If the callee writes the register
anywhere, the parameter arrives in a scratch register (EAX first) and is copied (`push esi; mov esi,eax`).
Writes that count:

- reuse of the register after the parameter's last use (e29 B, C);
- modifying the parameter itself (pointer walk, e29 D);
- a tail call that must restore it first (0x155330: `mov ecx,ebx; pop ebx; jmp`);
- not a write, but the same effect (esc45_thiseax, e45_thiscopy): the parameter is used by the function and
  also passed to a callee that takes it directly in that register (0x1A6B40 -> Drive 0x1A7910 EDI,
  0x1A5680 -> RefreshTimes 0x1A5790 EDI, 0x1A13F0 -> SetLanesFromData 0x1A2770 ESI). Pure forwarding stays direct.

The game shows both forms: 0x86F70 `mov esi,eax` / `mov ebx,ecx`; 0x110E0 `this`=EDI direct.

**XMM.** Floats and `__m128` follow the same allocation rule in XMM0/XMM1. `D(float a, float b)`
takes a=XMM0, b=XMM1 (e33). `A(a, b) = a*a + b*b` takes a=XMM1 because XMM0 is wanted for the result,
and b on the stack. `double` is always on the stack (e32). Higher registers (XMM2-XMM7) come from the
callee's own allocation around calls and other live floats: see R8.

**Returns.** `float` → XMM0; 8-byte struct → EDX:EAX (e32 RV2); larger struct → hidden slot pointer
in EAX (RV3, RB); `bool` → AL or EAX depending on how callers use it (ltcg-matching case 01).

### R4. There is no "two register" limit

e01 gives EAX, ECX, EDX and then the stack. e26 gives EBX, EDI, ESI at the same time, and e31 `H_zab`
gives EAX+EBX+EDI. In the game, 46 caller-pop and 48 callee-pop functions read all of EAX+ECX+EDX at entry
(`scan_game.py`; this is a heuristic count, and clean examples include 0xFBE60 and 0x1AF250), and net/netmsgpeers's `0xFBCE0` (EAX/ECX/EDX) matches in the harness. When the game passes
the third int on the stack, the cause is in the body (R2), not a limit.

Game-wide tally, from `scan_game.py` over the 4345 function starts in 0x11000-0x1CF05E:

| Register parameters | Count |
|---|---|
| EAX | 1601 |
| ECX | 1543 (includes thiscall/virtual) |
| ESI | 751 |
| EDI | 526 |
| EBX | 403 |
| EDX | 396 |
| at least one XMM | 147 |

### R5. Callee-pop comes only from the declared convention

| Declared | Stack remainder popped by |
|---|---|
| non-static member (thiscall) | callee (`ret N`), also when `this` moved to a register or was dropped as unused |
| `__stdcall`, `__fastcall` | callee (e15 F4: `ret 4`) |
| free / static member / `__cdecl` | caller |
| `__declspec(noreturn)` | nobody: the caller doesn't pop after the call (e30) |

LTCG does **not** infer noreturn from an infinite loop: the caller still pops (e30 V0). So a call with
pushed arguments, no `add esp` and a callee with no `ret` means the declaration says
`__declspec(noreturn)`. Example: 0x214B0 `ShowDiscError`, previously misread as "callee-popped".

Explicit `__cdecl`/`__stdcall`/`__fastcall` keywords change *only* callee-pop. Registers are still
chosen freely (e15: `__fastcall F3` gets EAX/ECX/EDX).

### R6. Callers learn the callee's clobber set

Callers keep values in EAX/ECX/EDX across a call when LTCG knows the callee doesn't touch them. They
also rely on callee-saved parameter registers being preserved. The game does this all the time:
about 5,200 of 21,734 direct calls read ECX/EDX after the call before writing them
(`scan_livescratch.py`). So **a stand-in's clobber set is part of its interface**:

- A stand-in for `0x63670` that didn't call anything let LTCG keep `this` in EDX across it, and that
  changed 0x86F70's convention. Adding one opaque call fixed it (flow/training case).
- Transitively, a stand-in's convention depends on its own callees' conventions and clobbers. That is
  why "the same stand-in gets different conventions in different builds" (R7).

### R7. Things that do **not** change a convention

All of these were tested against a fixed callee body:

- **Callers:** their number (1 to 300 caller functions; e03, e14), their register pressure, values
  already in registers at the call, nested calls in the argument list (e12 W1-W5), and whether they
  pass constants, globals or stack values.
- **Order and placement:** definition order, module order, the callee coming from a `.lib`, call depth
  up to 80 (e13), and program size up to 12,000 functions in 40 modules (e16).
- **Flags:** the callee's or caller's module flags (`/Os /O1 /Ot /Ob0 /Oy- /Og /G7 /GA /Gs /Zi /Z7 /GR
  /GX /Gm /Oi- /Op /Zp4 /J /vd0 /GF- /Gy- /Oa /Ow`; e05, e08) and link options (`/OPT:ICF /OPT:NOREF
  /FIXED:NO /DEBUG`).
- **Names and noise:** symbol names, unrelated functions (e17), and the convention keywords (except
  for callee-pop, R5).

### R7a. Exception: stack-alignment mode reaches down the call chain (esc1)

A function with a dynamically aligned frame (`push ebp; mov ebp,esp; and esp,-16`: a named or
temporary `CVec4`/`__m128` local) puts the functions it calls, directly or through intermediate
callers, into stack-alignment mode: esp must be 8/16-aligned at their calls. When a callee's own pushes
leave the stack misaligned, LTCG fixes the parity by **re-homing a register parameter on the stack**
(`push ebx; mov ebx,[esp+8]`, the caller now pushes it) rather than adding a dead `push ecx`. That is a
convention change caused by a caller two levels up, which R7 says can't happen.

Evidence (`build/agent_esc1/e1/`, callee `TA::Play(const V *pos, float t)` with two nested loop
counters, so two pushes): driver drvB (no aligned frame anywhere) gives pos=EBX directly, no prologue;
drvC/drvD/drvE/drvF (an aligned `__m128` local in HarnessEntry, in the direct caller, in a noinline
wrapper, or dead and unescaped) all give `push ebx; mov ebx,[esp+8]` and `ret 4`. With a single loop
(one push, parity already right, `callee3.cpp`) pos stays in a register under the same aligned driver.
In physics/partdamage the harness's `*out = fx->PartPos(part)` CVec4 temporary in HarnessEntry did this to
`CTrackAudio::Func_14ECB0`'s pos (0x14ECB0, EBX in the game), so 0x12AC70/0x12ACC0/0x12AD10 could not
match; with the PartPos call moved into a noinline helper all three match. The game itself has 58
functions taking a direct EBX parameter from an aligned direct caller (scan `build/agent_esc1/scan_ebx.py`),
e.g. 0x44E10 CScrapeMgr::Alloc (one push before its call: parity already right).

Recipe: keep `CVec4` temporaries/locals out of `HarnessEntry` (wrap those calls in a
`static __declspec(noinline)` helper) unless the original call chain is aligned. To tell, count the
original's pushes before a call: entry esp is 4 mod 8 (12 mod 16); a function in alignment mode is
aligned at its calls. This is probably also the open question below about 0x44EF0/0x44E10.

esc4: the same happens to a **library-shaped** callee two levels down. In the CB3MessageBoxComponent harness the
aligned `CVec2` in HarnessEntry made WStrFormat (0x1B2FF0, the real body) take arg4 from the stack
(`push ebx; mov ebx,[esp+0x1c]`) instead of EBX, so 0xD2A90/0xD2B90 pushed 0 instead of
`xor ebx,ebx`; moving the formatter calls into a noinline helper did **not** help while HarnessEntry
kept the aligned local. Moving the aligned local and its calls into their own noinline helper
(`CallWidget`) and calling both helpers from an unaligned HarnessEntry matched both.

### R7b. The stack-alignment model: who realigns, who pads, who trusts (esc5)

**The pass itself (m50x, 2026-12-25), read from C2.Dll (base 0x10700000).** It explains the numbers of the toy model below. Read from the code, not yet tested on the open cases
(0xB5A40 -> 0xB7E60, 0x8CDB0, 0x85840, 0x4D800, 0x58380). Node = [function symbol + 99h], weight [node + 1Ch], flags [node + 50h].
1. 0x1070CE22, callees first: sum over all callees of (call sites x callee's weight), callees with symbol flags (+20h) & 2040h skipped. A function with an aligned object of its own
   (symbol + 69h & 4000h; a `double` local counts, "m43x") adds 2, any other subtracts 1. The weight is that sum held between 0 and 7.
2. 0x1070CD82, from the roots in list order, a function reached from an UNALIGNED caller, first visit only: a PROVIDER (realigns itself and pads, |= 600h) if its weight is 7 and it has an
   aligned object or at least two different callees with weight > 0 (and symbol flags + 20h & 1100h = 0, + 69h & 200h = 0). Its callees then go by 3, otherwise by 2.
3. 0x1070CF03, a function reached from an ALIGNED caller, also when 2 has seen it: weight >= 1 = ALIGNED ENTRY (|= 800h), its callees by 3; if one of them is an aligned entry and not a
   provider, it PADS (|= 400h). Weight 0: its callees by 2.
4. 0x10775867 / 0x10775090: the frame keeps alignment 8 or 16 only as an aligned entry (no `and esp`) or with an aligned object (realign bit, `and esp`). `__declspec(align(4))` counts as none.
**Tested (m56x):** tools/alignpass.py computes the pass on a link's real call graph and agrees with the compiler for all 37,872 functions of ltcgfull_i25. The graph is the one as written
(inline helpers are nodes); taking a function's address is a call site too; a provider for one caller that is an aligned entry for another gets the ENTRY's frame (0xAA2F0). The open cases
above agree with the game. `--scan` pairs the compiler's kind with the game's frame for every open function: alignment is not what keeps 0x58F80, 0x1AB820, 0xFA840, 0x4A470 open.
So "four W callees" is 4 x 2 - 1 = 7, "two call sites" (esc695) is 3, 2, 1 upwards, and "the first visitor decides" (esc698) holds for providers only.

R7a showed alignment mode reaching down the call graph. esc5 isolated the rules in about 60 toy programs
(`build/agent_esc5/x/*.cpp`, flags as always) and checked them on the game with `tools/alignscan.py`, which
simulates esp in every original function and reports, per call, whether esp is 8-aligned.

**What "aligned" means.** A function's *base* is its entry esp + 4 + its incoming stack-argument bytes. An
aligned function keeps esp 8-aligned *before it pushes the outgoing arguments* of a call (0x877D0: 8 bytes of
args, `push ecx; push esi; push edi`, call 0x87860 with no args: aligned; 0xD4700: 12 bytes of args, four pushes,
then `push ebp` as an argument: aligned).

**W (holds an 8-aligned object).** A local or temporary of a `__declspec(align(8))` type (CVec2) or a `double`,
by value parameter of a union containing a double, **even when the optimiser deletes it** (`{ double d = 0.0;
(void)d; }` emits nothing and still counts: toys on11 DeadD/DeadV). Not W: `__int64` locals/params, structs of
`__int64` (on13, on6), `__m128`/CVec4 (the 16-byte class has its own `and esp,-16` and never feeds the 8-byte
rules: mx_16_16_16_16).

**NEED** = W, or calls a W function *directly*. Depth 1 only: `S -> R -> W-leaf` with R aligned still leaves S
without a pad (on12; also on1 Mid2C/Chain, on2 ChainB). Indirect calls (`g_fp()`), non-LTCG callees
(`*.nogl.cpp`, ng2) and NEED-only callees do not make a caller NEED.

(esc695 refinement of "depth 1 only") The depth depends on the W function's number of call sites on the call graph
AS WRITTEN, before inlining. With ONE call site the W function realigns itself (`and esp,-8`) and makes nobody NEED,
even below a provider. With TWO or more (two calls from one caller suffice) it becomes aligned-entry, and its caller
and every caller above it, transitively up to the provider, become NEED (they pad). Calls through one inline helper
count as one call site. A dead double (CONV_ALIGN_NEED) is not subject to the count: it makes an aligned caller pad
even with one call site. Toys and the 0x1C8C10 proof: ltcg-matching.md "esc695".
(esc696) Alignment decisions also follow the object order of the whole-program link: KeyUpdate 0x1633F0 pads with
its objects in game address order and not reversed (esc674 says the same for harness drivers). ltcg-matching.md "esc696".
(esc697) With one aligned and one unaligned caller in different objects, the callee is aligned-entry only when the
aligned caller's object precedes the unaligned caller's on the link line (0x76010, 0x8A730); the game shows the
opposite order by address: open (ltcg-matching.md "esc697").
(esc698) Resolved: order matters only when the callee is provider-capable (>= 4 W call sites below it); LTCG walks the
call graph preorder from the roots in link order and the first visitor decides (ltcg-matching.md "esc698").

**Aligned entry (AE).** An aligned function keeps esp aligned at its calls to NEED callees (dead `push ecx`
/ `pop ecx`, a non-tail final call such as on1 TailL, or a register parameter re-homed on the stack as in R7a);
calls to non-NEED callees keep whatever parity they have (on1 Mid2P, TailP keeps its tail jmp). A callee is AE
if **at least one** caller aligns for it (on5: one aligned caller and two unaligned ones). An AE W function
lays its aligned local out without `and esp` (`sub esp,0xc`, or an EBP frame without `and`).

**Providers.** Where does alignment start? A function that is not AE (HarnessEntry, a virtual function or
callback, anything whose callers don't align for it) becomes an aligned context only if it counts **at least
four W objects among itself and its distinct direct callees**: then it emits `push ebp; mov ebp,esp; and esp,-8`
(even with no local at all) and aligns for its callees (rk_1..6: 3 W leaves no, 4 yes; th_3: three dead-double
boosters + one leaf; ow_dd/dv/lv: own W + 3 W callees; needonly4: four NEED-only callees: no; rc_same4: four
calls to one leaf: no). With fewer, a not-AE function with a live aligned local realigns for itself only and its
callees get nothing from it (on8 RootQ/LeafQ; the game's 0xB5770 -> 0xB79A0).

**Consequences**:
- `and esp,-8` with no visible local = a provider (count its W callees; 0x165940: four callees, 0x73AE0: three
  W callees + its own deleted temporary) or a W function that is not AE.
- dead `push ecx` / non-tail final call = AE + a NEED callee.
- The harness's HarnessEntry is not special: it is a provider only if it has four W callees, which
  is why the old recipes needed "two aligned callers plus an aligned HarnessEntry".

**Harness recipe** (`harness/common/align.h`, hint in ctxpack's **alignment** line and
`python tools/alignscan.py 0x<va> --hint`):
1. Target pads in the original (`pad=yes` / non-tail call): mark the stand-ins of the callees it pads for
   `ALIGN_NEED()` (a deleted double, no code), and call the target directly from a provider:
   `ALIGN_PROVIDER()` (four distinct W leaves) in HarnessEntry or in a noinline helper.
   0xEDA80 (provider only), 0x42AD0 (both, via a helper).
2. Target is an EBP-without-`and` W function: same, and keep its aligned object a *named* local (a temporary
   still realigns; 0x2EB50).
3. Target has `and esp,-8` and no local: it must be a provider and not AE. Make its W callees W
   (`ALIGN_NEED()` in stand-ins), add `CONV_ALIGN_NEED()` (include/core/conv.h) in a src function whose original
   evidently held a deleted aligned temporary, and do not call it from a provider (`ALIGN_UNTRUSTED_CALL`).
   0x165940 (UpdateReplay 0x165F30 counts only with CONV_ALIGN_NEED: its CVec4 is 16-class), 0x73AE0, 0x722C0
   (frame now right), 0x1A6A0/0x1AD00 (frames now right).
4. A src function the original's callers pad for although it holds nothing visible: `CONV_ALIGN_NEED()` in it
   (0x87860 RefreshButtons: 0x877D0, 0x87600 and 0x87790 pad for it).

**Statistics** (alignscan over the 4365 game functions): 220 functions have a dead `push ecx` pad; 143 of them
directly call a function with a visible 8-aligned frame (EBP frame without `and`, or `and esp`); the rest call
only "plain" functions, i.e. W functions whose aligned locals are ESP-addressed (`sub esp,0xc`) or deleted, which
the scanner can't see. 

**Open** (not reproduced): an untrusted Slot0/virtual with fewer than four W callees and no stack data that still
realigns in the game, then aligns for a single callee which becomes AE (0xB5A40 -> 0xB7E60, 0x8CDB0, 0x85840,
0x4D800, 0x58380). Toys with the same shape (tr_*, cb_*, o2_*, hv_*) always realign the callee instead. Dead
CVec2 objects realign only in functions with stack parameters (ut2 Ud/Ue/Ui/Uj vs Ua/Uf), and 0xB79A0 with
that and an unaligned caller gets the frame right but its stores are scheduled differently.

### R3a. A register value forwarded from two call sites is copied (esc1)

A parameter that is only passed straight into a callee's register arrives directly in that register
(R3: "passed straight to a custom-convention callee") when there is **one** call site. With two call
sites (one per branch), it arrives in ECX/EAX and is copied (`push esi; mov esi,ecx`), whatever the
declaration order (`build/agent_esc1/e2/t4.cpp` V1/V2/V4/V6/V7 copy, V3/V5/V8-V10 with one call don't;
t5.cpp shows the same with int arguments). The game's 0x162EF0 `CCamCtl::Select` has two
identical call tails (movaps in one branch, four integer moves in the other) and `this` directly in
ESI: that is **one** source call after an inlined helper returning `CVec4` by value
(`if (c) { CVec4 r; r.v = a.v; return r; } return b;`), which the compiler tail-duplicates. A scan of
the game (`build/agent_esc1/scan_fwd.py`) finds no function that forwards ESI at two real call sites.

### R7d. A callee-saved parameter's register-vs-stack home follows the caller's alignment context (esc10)

The commonest "convention" NONMATCHING (14 notes in `nmclusters.py --show convention`, more filed under
register allocation): the game passes a parameter directly in EBX (no `push ebx` before its use, smaller `ret N`),
the harness build passes it on the stack and loads it (`push ebx; mov ebx,[esp+N]`, `ret N+4`), or the reverse.
It is R7a again, seen from the callee: **the same callee body flips between the two forms with nothing changed
but the alignment context of the driver function that calls it.** Every one of the reported failures came from a
HarnessEntry holding a CVec2/CVec4 local or temporary (or ALIGN_PROVIDER), i.e. an aligned caller.

Evidence (esc10, same src body, only the driver changed):

| callee | game form | aligned driver caller | unaligned driver caller | result |
|---|---|---|---|---|
| 0x18E2A0 IsRacerIdFree (id) | EBX direct, ret 4 | stack, ret 8 | EBX direct | MATCH (CVec4 `Slot5()` results moved to a helper) |
| 0x101080 RemoveEntry (ring) | EBX direct | stack + push ebx | EBX direct | MATCH (C_vt_003AC6E8: CVec4 temps moved to `AlignedCalls`) |
| 0x100F00 FindAndPrune (ring), 0x103660 Unpack (out1) | EBX direct | stack | EBX direct | convention right, body left |
| 0xFA4E0 SetupMeter (d), 0xF9320 SetupVehicleIcon (id) | EBX direct, ret 0xC / 0x14 | stack, ret 0x10 / 0x18 | EBX direct | convention right, scheduling left |
| 0x18E050 CRacer::Retire (reason) | `push ebx; mov ebx,[esp+8]` | same | EBX direct (lost its MATCH) | MATCH only from the aligned helper |
| 0x1633F0 KeyUpdate (arg) | `push ebx; mov ebx,[esp+0xc]` + `push ecx` pad | stack | EBX direct | MATCH from a helper with a live CVec4 local + ALIGN_PROVIDER, ALIGN_NEED in the 0x173790 stand-in |
| 0x102730 AllPeersReady (p) | stack, loaded into EBP, ret 4 | stack | EBX direct | convention right from the aligned helper, body left |

Read the form off the **original callee**, not its caller: the game's callers of the EBX-direct callees above are
themselves in alignment mode (0x101C90, 0x18E2F0, 0xD2D50 aligned at the call; 0xBCBA0 even realigns to 16), so
"caller aligned in the game" does not predict the form. What predicts it is the callee's own prologue. The full
condition (which aligned callers make which callees re-home; parity of the callee's pushes, R7a) is still open:
0x1633F0 (re-homed) is itself entry-aligned with a pad, 0x18E2A0 (direct) is not, but 0xFA4E0 (direct) must be
aligned for R7c to give its callback 0xFA5F0 an aligned entry.

Recipe:
- Game callee takes the parameter directly in EBX (first use reads EBX, no earlier `push ebx`): call it from a driver
  function with **no** aligned object: no CVec2/CVec4 locals or temporaries (pass globals: `CVec2 g_args[4]`), no
  ALIGN_PROVIDER, not called from such a function. Move CVec4-returning calls into their own
  `static __declspec(noinline)` helper. If the target installs a callback that needs an aligned entry, give that
  callback its entry separately with `ALIGN_TAKE(g_alignTaken = (void *)&Callback)` (render/medalpilesprite, render_007 drivers).
- Game callee starts `push ebx; mov ebx,[esp+N]` (or a stack parameter loaded into a callee-saved register at entry):
  call it from a noinline helper holding an escaping CVec4 local (`CVec4 keep; ...; g_sink = &keep;`), like the
  game's `and esp,-16` callers; add ALIGN_PROVIDER() in that helper and ALIGN_NEED() in the stand-ins of its
  8-aligned callees if it pads (`push ecx`) (cameratuning `CallKeyUpdate`).
- Both kinds can sit in one driver (vehiclemodel: IsRacerIdFree from HarnessEntry, Retire from the CVec4 helper).
  Re-run the whole TU: moving a call between contexts can flip a matched sibling (0x18E050 did).

### R8. Which XMM register a float parameter takes (esc3)

There are no callee-saved XMM registers, but under LTCG every caller knows the **exact XMM clobber set**
of each direct callee (R6 applies to XMM too). A float parameter arrives in whatever register the
callee's own allocator gives it at entry, so XMMn (n >= 1) means XMM0..XMMn-1 were busy somewhere in
its live range:

- **Live across a direct call:** the float takes the lowest XMM register the callee (transitively)
  leaves alone. `L2` writes only XMM0, so `S2(w){L2(); g=w; L2(); g=w;}` takes w=XMM1; `L5` writes
  XMM0-XMM5, so `S5` takes XMM6 (e36). Inline asm counts: a helper doing `xorps xmm0..xmm4` gives
  XMM5 (e37). This is RefreshItem 0xF1160 (width live across 0x1C0F50/0x1C1B20 with XMM4/XMM6
  taken: width=XMM5) and the 0x1B09C0 slab bounds (XMM6/XMM7).
- **Several floats** live across the same call take XMMn, XMMn+1... in **first-use** order, not
  declaration order (e36 S5b, e37 T6/T6r).
- **Other live floats in a leaf:** the same thing without a call. 0x189C40 builds a colour in
  XMM0-XMM2 and takes t=XMM3; 0x159C90 loads dir->w into XMM0 while f is live (f=XMM1); 0x1632E0
  KeyApply (esc1) XMM3.
- **Forwarded untouched:** a float passed straight to a callee that reads XMMn arrives in XMMn if
  nothing on the way writes it (0xEDAF0 takes XMM6 and hands it to 0x1C2790 across 0x1C6850, which
  doesn't touch XMM6; e40). `convprobe` now reports these as `xmm6(fwd 0x1c2790)`.
- **Stack instead:** a float used once after a call (R2), or a float **preceded by 8 or more stack
  dwords** in the declaration (e38: F7 XMM6, F8 stack; V7/V8; M6_1/M7_1 count a stack `this`;
  W10/W11). The limit is position, not count: a float declared first still gets a register after ten
  ints (G10). Ints tolerate one more (L9 register, L10 stack). So 0xEDAF0's float was declared before
  a9/a10, not last.
- **COMDAT callees hide their clobbers:** an `inline __declspec(noinline)` helper called out of line
  makes its callers assume the full standard clobber set (EAX/ECX/EDX/all XMM), although ICF later
  folds it with identical `static`/external copies (e39: A1 float on the stack, B1 pointer moved to
  ESI; A2/A3 keep XMM1, B3 keeps EAX). The same probably holds for header inlines forced out of line
  with `#pragma inline_depth(0)`.

Stand-in recipe (harness/common/xmmparam.h): to take float `w` in XMMn, use it before and after a
call to `XmmBusy<n>()` (a `static` helper that clobbers exactly XMM0..XMMn-1 with inline asm). The asm
must sit in the helper: live inline asm in the stand-in itself puts its parameters on the stack (e41),
while dead asm such as `CONV_STACK_THIS()` is harmless; and the helper must be `static`, not `inline`
(e39). End with the opaque `g_fp()` if the original calls anything, so callers see the full clobbers:

    void RefreshItem(int index, bool selected, float width)   // width = XMM5
    { ...; g_f[0] = width; XmmBusy5(); g_f[1] = width; g_fp(); ... }

Matches from this recipe (esc3): 0xF1F90, 0x1B0C00, 0x1899D0, 0x189940, 0x15A710; XMM fixed but
other differences left in 0xF1FC0, 0x7A1C0, 0xEDA80. Callers also show parameter **declaration**
order through their set-up order (0x15A710: Solve(basis, out, dir, f, g) evaluates g, dir, out; the
0x189C40 callers set EAX before ECX: `from` (ECX) declared first).

### R8b. XMM numbering inside a body: what decides it, and what doesn't (esc11)

esc11 triaged the 32 NONMATCHING notes that `tools/nmclusters.py --show xmm` lists
(build/reports/esc11.txt). Only 7 of them differ in XMM numbering alone. The rest are drafts or
scheduling/convention problems that happen to mention an XMM register. None of the 7 was R8 applied
wrongly: they are leaves, or the float is not a parameter. What was learned:

- **The allocator ranks values by their references, not by declaration order.** A float or CVec4
  variable that is **assigned before a branch and reassigned or used on both sides** is one long web
  with many references, and it takes the lowest free XMM. The same copy made **inside each branch**
  (`CVec4 c; c = on;` at the top of each arm) gives two short webs, and the long-lived source value
  takes XMM0. Declaration order and lexical scope don't matter on their own: a top-level `float c;`
  assigned in each arm gives the same code as the per-arm declaration
  (build/agent_esc11/x1/x1.cpp: `Top` gives c=XMM0/on=XMM1, `Inner` and `TopSplit` give
  on=XMM0/c=XMM1). This matched **0xE1130** `CB3SatNavComponent::MovePrev`, where the notes had tried
  declaration orders, a global reload and a reference. The sibling 0xE11F0 MoveNext uses the global
  directly for the arrow that never changes, and it already matched.
- **Emission order of hoisted loop-invariant loads is not a register choice.** 0x179D0 (dead zone
  vs zero), 0x24A40 (boost size vs rate) and 0x380D0 (0.6666667 vs 1.0) give each constant the same
  XMM register as the game, but load them, and in 0x24A40 store them, in a different order. Things
  that changed nothing: operand order, compare direction, locals for the operands, the PressValue
  body shape, the driver's global definition order, and dropping the tuning globals from the escape
  list. Writing the stores in the sibling order (size first) fixes the order but then gives size
  XMM0. This kind is unsolved: leave it to the permuter.
- **Destroy or copy in a two-address add.** 0x169490 (`duration + now`), 0xC3550 (`dt + value`)
  and 0xEC920 (trim sum) differ only in which operand register the `addss` overwrites, or whether it
  copies first (`movaps xmm1,xmm2; addss xmm1,xmm0`). Writing `now` as a variable or as the
  reloaded `m_startTime` gives the game's register numbers in 0x169490 but turns the add into a
  copy. Unsolved.
- **Constant load placement.** 0xD7730 SetPhase: the game loads 0.5 into XMM2 just before the first
  branch, reusing the `(int)t` temporary, and t arrives in XMM1. Ours loads all three constants at
  entry, so t moves to XMM2. Expression variants changed nothing. Unsolved; this is not R8 (it is a
  leaf).

### R9. Call sites evaluate arguments right to left, register arguments included, `this` last (esc4)

LTCG keeps the front end's evaluation order: the arguments of a call are set up from the **last
declared to the first**, whether they end up pushed or in registers, and the object expression of a
member call (`this`) is evaluated **after** all arguments. Two `lea`s into EAX/EDX/ECX that come out
swapped against the original, with every register right, mean the two parameters are declared in the
other order (the callee's own allocator, not declaration order, picks the registers: R3).

- `Utf8ToUnicode` 0x1B2C60 is `(const char *src, UTF16 *dst, int size)` (dst=EAX, src=EDX): each
  caller checked sets `lea eax,dst` before `lea edx,src` (inside 0x589E0, 0x58A40, 0xD2A90, 0x17A720;
  0x1B2CE0's callers set EAX first too, e.g. 0xC6182/0xC6241). With `(dst, src, size)` they came out the other way. Fixing the shared declaration
  matched hud/hudscore 0x589E0/0x58A40, CB3MessageBoxComponent 0xD2A90/0xD2B90 (with an R7a harness fix),
  score_003 0x17A720 and gamemodes_015 0x2C080. UnicodeToUtf8 was already source-first.
- `FormatStrUnit` 0x17C0A0 is `(str, dst, fmt, unit)` (unit=EAX, str=ECX, like
  `FormatIntUnit(value, dst, fmt, unit)`): the call at 0x17A814 (in 0x17A720) sets EAX (unit) before ECX (str).
- `this` last: 0x1AE27C (call at 0x1AE284) sets `lea edi,list` then `push 0x7397B0`; 0x19B1B0 is
  `CMeshRenderer::RenderList(CMeshGroupList *list)` (this on the stack, list=EDI), not
  `CMeshGroupList::Render(CMeshRenderer *)` (which gave push first, lea after). Matched 0x1AE200;
  0x19B1B0 still matches with `this` on the stack and no CONV_STACK_THIS (it is forwarded once per
  iteration, like RenderGroup 0x1AD050 inside it).

Rule of thumb: when only the order of argument set-up differs, permute the declaration (or move the
object into `this`) before touching the body. The earlier 0x15A710/0x189C40 notes (R8 section) are the
same rule.

### R10. A pointer parameter in EAX in a leaf is often the return value (esc4)

0x1B2DF0 `WStrCpy` takes dst=EAX, src=ECX in the game; declared `void WStrCpy(dst, src)` the
out-of-line copy came out src=EAX, dst=ECX (same body). It returns the end of the copy (0x5A225
writes through the result): declared `UTF16 *WStrCpy(...)` with `return dst;` the walking dst lives in
EAX and the function matches, while the inlined copies (WStrFormat 0x1B2FF0) are unchanged. When a
leaf's pointer parameter sits in EAX against R3's order, try returning it.

### R11. A forced-alignment object in a caller's own body costs every callee below it one scratch-register parameter (esc19)

**Rule.** If a function's *own* source body (before inlining) holds an object of a forced-alignment type (a local
or a temporary of `CVec2` (`__declspec(align(8))`), `CVec4`/`__m128`, `__m64`, or any `__declspec(align(N))`
type, even `align(4)`, even when the optimiser scalarises it away), then every function it calls directly or
transitively (through plain intermediates) can take **at most two parameters in EAX/ECX/EDX**. The parameter that
loses is the one R2/R3 rank lowest (usually the one first used latest), and it goes to the stack: `ret N` grows
by 4 and the callee reloads it (`mov eax,[ebp+8]`). Callee-saved homes (ESI/EDI) are not affected; e43's EBX
re-homing under 16-class callers is probably the same mechanism (untested).

What does **not** trigger it (all e44 toys, `research/phase4/conventions/e44*.cpp`, `research/phase4/conventions/e44x_*.cpp` (t2-t10 = e44x_t2..t10)):
- `double` locals and unions holding a double (8-aligned but not forced): no realign, no restriction (e44b LIVED/UD, t3 TD/TP);
- a provider that realigns without a forced-alignment local (`and esp,-8` from four W callees): the ltcgfull build has
  `ClearRow -> SetRowBars` and `PollExitPrompt -> FeStartScreenBack` keeping three scratch parameters;
- a forced-alignment local that lives in an **inline helper that calls nothing** (t8 IB/IC): the caller still realigns
  (`and esp,-8`), but its callees keep three registers. The pre-pass that applies the limit works on the call graph
  *before* inlining: an inlined helper that holds the object and itself makes the call does restrict (t9, inline,
  `__forceinline` alike);
- flags (`/Oy- /G7 /Ob2 /GS /Ox /Og /Zi /GX /GR /Oa /Ow /Zp* /Op /Oi- /Ob0 /GA /Gs /arch:SSE2`; t6) and the number
  of unrestricted callers (one holder among nine callers is enough, t6, e44c F1). Module order is irrelevant (c_leaf/c_caller).

Typical numbers (e44b, plain leaves `L1..L6(int...)` and members `M0..M4`): unrestricted `L3` = EAX ECX EDX,
`M2` = this+2 in EAX ECX EDX; restricted `L3` = EAX ECX + 1 stack, `M2` = EAX ECX + `ret 4`; `L1`, `L2`, `M1` unchanged.

**In the game.** Direct callees of realigning functions take three scratch parameters far less often than callees of
plain functions (scan `build/agent_esc19/scan3.py`: 45 of 5,419 calls from `and esp,-16` functions, 11 of 1,767 from
`and esp,-8`, 9 of 901 from EBP-frame functions, versus 383 of 8,173 from plain functions), so the game has the rule
too. Its exceptions are the NONMATCHING cluster of esc19: 0x487A0, 0x4B1C0, 0xB6ED0, 0xC7F10, 0x53DE0, 0x3C0D0,
0x12D280, 0x63A80/0x63B00, ... (`build/agent_esc19/scan4.py`).

**Harness and source recipes.**
1. Driver: HarnessEntry (and any driver helper on the path to the target) must not hold a CVec2/CVec4/CMatrix local
   or temporary itself: `g_sc[0] = SinCosVec(a)` (a CVec4 return temporary) or `CVec2 tex(...)` in HarnessEntry limit
   every target. Move them into their own `static __declspec(noinline)` helper that doesn't lead to the target.
2. Source: a caller whose game frame realigns (or is an EBP frame) for a vector it only *stores* (no call uses it)
   wrote that vector inside an inline helper. `AttachToPartner` 0x4D8B0: `CVec2 pos = m_slidePos; pos.y += 150;
   root->pos = pos;` moved into `static inline SetSlideStart(root, from)`; the caller keeps its `and esp,-8`, and
   MoveSprite 0x487A0 gets spr=EAX, from=EDX, to=ECX, `ret 4` as in the game. MATCH 0x487A0, 0x4D8B0, 0x4D940, and
   0x4B1C0 InitGlow (driver recipe 1 only).
2b. (match_m22) The same t8 escape for the 16-byte class, confirmed on the game: C_vt_003AC06C::Show 0x86F70 has
   `and esp,-16; sub esp,0x24`, no 16-byte local, and still calls Func_CB5F0 0xCB5F0 with this=EBX direct. A dead
   CVec4 in Show's body gave the frame but sent CB5F0's this to the stack; the same dead CVec4 inside a static inline
   helper that calls nothing (`FeFaderBegin`, the fader-restart block that 0x782F0, 0x787C0, 0x64BD0 also open with,
   all `and esp,-16`) gave the frame, push ebx, this=ECX copied to EBX and CB5F0's EBX (130 -> 23 diff lines; the
   rest is index scheduling). Show's three rectangle CVec2 locals also had to become plain float pairs: as forced
   8-aligned locals in the caller's own body they alone re-home CB5F0's this. Macro: `CONV_ALIGN16_OBJ()`.
   Stand-ins for the game's `and esp,-16` callees (Start 0xB9C30, SetupRect 0x1C18A0, CB5F0) are 16-class (an
   aligned float[4] local) without ALIGN_NEED; making callees 16-class does not by itself realign the caller.
3. Not solved: callers that pass the vectors' **addresses** to the target (AddTallyRow 0xB6D00 / Rebuild 0xB8690
   -> Setup 0xB6ED0; 0x1834E0 -> 0x3C0D0). The holder must make the call, so an inline helper restricts too (tried in
   widgets/crashtallysprites, reverted). In the game those callers have EBP frames without `and` and keep the callee's three
   registers, so their vectors are probably of a type that is 8-aligned but not forced (a union with a double does
   both in toys: t10), or the rule has a condition not found yet. See Open questions.

### Why the pilots' symptoms happened

| Reported symptom | Actual cause | Fix |
|---|---|---|
| "The game passes at most two int args in registers; the harness uses EDX for the third" (`WStrNCpy`, `WStrNCat`, `IntToWStr`, `Utf8ToUnicode`, 0x32D80) | In the original the third parameter was address-taken (or otherwise memory-homed, R2). The body is identical either way | `CONV_STACK(size)`: `WStrNCpy`/`WStrNCat` now **match**. e19 V3/V4 reproduce 0x1B2E20's entry `mov edx,[esp+4]; push esi; mov si,[ecx]` byte for byte |
| "`out` in EAX in the game, on the stack for the stand-in" (FormatNumber = 0x1B2EF0) | The stand-in used `out` late (after the digit loop, R2) | A stand-in that uses `out` and `value` first: 0x59BD0 **matches** |
| "Same stand-in, different conventions in different TU builds" / "`this` in EBX in one build, on the stack in another" (CB3HUDComponent::Init) | The stand-in's allocation depends on its callees and on which uses can be memory operands, and those differ per build | Pin every stack parameter and `this`: SAME in hud/escapedistance/006/007/014 |
| "`this` on the stack in the game, EAX in the harness" (0x146E0, 0x155420, 0x1552E0, CLoadQueue::Load) | `this` memory-homed in the original, most likely by inline asm or code naming it | `CONV_STACK_THIS()`: all SAME |
| "ESI/EDX swapped" / "`this` in EDX instead of ESI" | A stand-in callee clobbers less than the real one (R6), so LTCG keeps the value in a scratch register | Give stand-ins an opaque call |
| "Callee-popped stack args" for ShowDiscError | It never returns (R5) | `__declspec(noreturn)` |
| `ret 4` with no `this` (0x61FC0) | The original is a member with unused `this`, or `__stdcall`. A cdecl free function can never be callee-pop | `__stdcall` (or a member) |

## Recipes

### Reading the original

Run `python research/phase4/convprobe.py xbe 0x<va> --callers 3 --dis x` and read:

- `regs[...]`: argument registers;
- `stack[+4,...]`: stack arguments;
- `ret N`: callee-pop;
- the call sites, which give the value-to-register mapping. The last push is `[esp+4]`.

Then decide per parameter, using the table below.

### Stand-in recipes (the body is free; only the interface must match)

Write the stand-in in this order, then check with `convprobe match ... --target 0x<va>=<symbol>`:

1. **Declaration.** Callee-pop: a member function (or `__stdcall`). Caller-pop: a free or static
   function. No `ret`: `__declspec(noreturn)`, with an infinite loop in the body.
2. **Stack parameters.** Put `CONV_STACK(p)` on *every* parameter the original takes on the stack, and
   `CONV_STACK_THIS()` if `this` is on the stack. Use `CONV_STACK_ASM(r)` for reference parameters.
   Pin all of them, not just the one that moved, so other builds can't move them back.
3. **Scratch-register parameters (EAX/ECX/EDX).** Use them **first**, before any call, in declaration
   order: first declared → EAX, then ECX, then EDX. For a register out of order, make the first use
   demand it. To give `p` ECX, pass it as `this` to a pinned method (or as a shift count). For EDX,
   make it the second argument of a pinned `__fastcall` function.
4. **Callee-saved parameters (ESI/EDI/EBX).** Use the parameter at least twice *after* an opaque call
   and never write the register again. Reverse declaration order decides which register: the last such
   parameter → ESI, the one before → EDI, then EBX.
5. **Scratch arrival copied to callee-saved** (the original starts `mov ebx,ecx` / `mov esi,eax`). Do
   as in step 4, but make the callee write that register later: reuse it in a loop after the
   parameter's last use, or end with a tail call.
6. **Clobbers.** If the original calls anything, include an opaque call
   (`static void (*volatile g_fp)(); ... g_fp();`). That clobbers EAX/ECX/EDX and preserves
   callee-saved registers, like a real call. Otherwise mirror the original's register use.
7. **Distinct bodies.** ICF folds identical stand-ins, so give each one its own globals.

| Original (from convprobe) | Stand-in shape |
|---|---|
| `this`=stack, `ret 4` | member; `CONV_STACK_THIS();` |
| `this` + id on stack, arg=EDI, `ret 0xC` (0x146E0) | member; `CONV_STACK_THIS(); CONV_STACK(id);` and the real body (`arg` used after calls) |
| `regs[eax ecx]`, 2 stack args, caller-pop (0x1B2EF0) | free; pin the last two; `g_a = out; g_b = value; g_fp(); g_c = p3; g_d = p4;` |
| `this`=ECX, int=EAX, 3 stack args, callee-pop, copies to EBX/ESI (0x86F70) | member; pin the three; body uses `this`/int after an opaque call, then a loop that reuses EBX/ESI |
| `this`=ESI, 2 stack args, `ret 8` (0x1B33A0) | member; pin both; opaque call; `this` used twice and to the very end |
| stack args, no `ret`, caller doesn't pop (0x214B0) | `__declspec(noreturn)` declaration; pins; `for (;;) g_fp();` |
| only `push`ed args, `ret N`, no `this` (0x61FC0) | `__stdcall` or a member with unused `this`; pins |
| all standard (`push`, `this`=ECX) | `PIN_FUNC` / `PIN_METHOD` (address taken), plus an opaque call |
| lone `this` (or any pointer) in **EBX** direct (0x17CBB0, 0x111680, 0x10DD20) | use it once after an opaque call and twice after a loop, **never inside the loop**; the loop holds two int locals (pointer + counter, `*p = n`, not a byte store) that take ESI/EDI. e42 A5/A6/E2. Only from a caller chain with **no 16-class object** (CVec4/`__m128`, even dead): such a caller re-homes the EBX parameter on the stack (e43 P0-P8); 8-class (double/CVec2) is harmless. Matched 0x1A3970, 0x10DCA0 |
| EBX `this` + EAX + ECX + stack (0x10DD20) | the EBX recipe, plus the scratch parameters used first in declaration order and the stack ones pinned. 0x10DCA0 MATCH |
| parameter in **ESI** direct | lone parameter used twice after an opaque call, ESI never written (e26 L6, e42 B1) |
| parameter in **EDI** direct | as ESI, plus one loop local that takes ESI (e42 B2), or a later-declared long-lived parameter that takes ESI (e42 B3) |
| `this`=**EDX**, index=ECX (0xE41A0/0xE4340) | first statement `FSink(index, (int)this)` where `FSink` is an address-taken `__fastcall` (e42 C1/C2). If both are used again later they move to ESI/EDI and are copied (e42 C3) |
| **EAX** for a non-first parameter | pin the earlier ones (`CONV_STACK`) or give them their own register by first use; then the parameter used first gets EAX (e42 D2). A shift count or fastcall-ECX first use alone is **not** enough: the next parameter went to the stack (e42 D1/D3) |
| CIL library callees (d3d8ltcg, xgraphicsltcg) | no stand-in: link the real library. `// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xmv.lib xboxkrnl.lib /FORCE:UNRESOLVED` in the driver (the FORCE covers XMemAlloc/XMemFree/sprintf/_vsnprintf). 0x1C8DA0, 0x1C9200, 0x1C8E20 MATCH (esc15) |

### Target recipes (the body must match)

- If the convention differs but the body is identical, the original memory-homed a parameter. Add
  `CONV_STACK(p)` (or `CONV_STACK_THIS()`): it emits no code. In the original this was probably debug
  code or a macro that takes the address, which the compiler sees even after the code is removed.
- **Swapped callee-saved homes between a register and a stack parameter** (the "tie" below): the register
  parameters' position in the declaration is free (only the stack ones' relative order is fixed by the callers'
  pushes), and R3's reverse-declaration order decides the homes. 0x10DCA0 (esc15): `(zeroA, zeroB, table, car,
  slot)` gave table=ESI and zeroA on the stack; `(table, car, slot, zeroB, zeroA)` gives zeroA=ESI, zeroB=EDI,
  table loaded from the stack into EBP, as in the game: MATCH (with `CONV_STACK(car)`).
- If the convention differs *and* registers inside the body differ, fix the body first.
  `Utf8ToUnicode`, `IntToWStr`'s `dst` and `CLoadQueue::Cancel` all differ in internal allocation too,
  and the entry follows the allocation.
- Check the stand-ins first (`--target` lines). A target can't match while a callee's convention or
  clobber set is wrong.
- Proposed home for the macros: `include/core/conv.h` (usable from `src/`), plus a note in
  `DECOMP_WORKFLOW.md`. They're in `research/phase4/conventions/conv.h` until someone who owns
  `include/` moves them.

```cpp
#define CONV_STACK(x)      { const void *conv_pin_##x = (const void *)&(x); (void)conv_pin_##x; }
#define CONV_STACK_THIS()  if (0) { __asm mov eax, this }
#define CONV_STACK_ASM(x)  if (0) { __asm mov eax, x }
```

## convprobe

`research/phase4/convprobe.py` reads a convention off machine code. It reports:

- `regs[...]`: registers read before written, with pushes of popped callee-saved registers excluded and
  registers forwarded to direct callees included;
- `xmm[...]`;
- `stack[+4,...]`: stack slots read above the return address;
- `ret N`.

It follows jump tables and treats `lea r,[r]` / `mov r,r` padding as no-ops.

```sh
# the original: convention, 3 call sites with their argument set-up, disassembly
python research/phase4/convprobe.py xbe 0x146E0 --callers 3 --dis x

# a scratch build: conventions of chosen symbols, the original next to it
python research/phase4/convprobe.py build my.cpp --sym WStrNCpy --target 0x1b2e20=WStrNCpy --callers 2

# harness.py's comparison (into build/agent_conv/match/), with per-target conventions and stand-in checks
python research/phase4/convprobe.py match src/gamemodes/gamemodes_002.cpp \
    harness/gamemodes/gamemodes_002.drv.cpp harness/gamemodes/gamemodes_002.statemachine.cpp \
    --target 0x146e0=?SetState --target 0x61fc0=SetupFrontEnd
```

`match` prints `MATCH`/`differs` per target. For each differing target it prints
`conv orig`/`conv build`, and for each `--target` a `[check] SAME|DIFF` line comparing a stand-in with
the original it replaces.

Limits:

- `maybe[ecx]` is a prologue `push ecx` (a stack reservation or a spill);
- stack offsets after calls through unknown pointers can be off, so `[check]` compares only the
  argument area;
- a function with no `ret` shows `no ret (noreturn?)`.

Helpers in `research/phase4/conventions/`:

| Script | Does |
|---|---|
| `run.py` | Builds experiment files (`-D`, per-file flags `file.cpp@/Os`) and prints conventions |
| `scan_game.py` | Tallies the whole game |
| `nested.py` | Finds stack arguments pushed before a nested call |
| `scan_livescratch.py` | Counts scratch values kept live across calls |
| `validate.py` | Runs the validations below |

## Validation

`python research/phase4/conventions/validate.py` copies the current `src/` and `harness/` files, runs
the match, applies the recipe as scripted edits, and matches again. Results on 2026-10-02:

| Case | Recipe | Before → after |
|---|---|---|
| `string/wstring` 0x1B2E20 `WStrNCpy` | `CONV_STACK(size)` in the target | differs → **MATCH** |
| `string/wstring` 0x1B2EA0 `WStrNCat` | `CONV_STACK(size)` | differs → **MATCH** (TU 2/7 → 4/7) |
| `hud/speedo` 0x59BD0 `CB3HUDSpeedo::Update` | FormatNumber stand-in: out/value first, two pins, opaque call | differs → **MATCH**; stand-in DIFF → SAME |
| `gamemodes_002` 0x23BD0 `ReturnToFrontEnd` | SetState `CONV_STACK_THIS(); CONV_STACK(id);`, SetupFrontEnd `__stdcall` | differs → **MATCH** (TU 3/3); both stand-ins SAME |
| `hud/buttonprompt` 0x511C0 `CB3HUDLap::Init` | CB3HUDComponent::Init: `this` + 4 stack ints pinned | stand-in DIFF → SAME in hud/escapedistance/006/007/014. The target still differs in the scheduling of the `Find` set-up, a non-convention difference |
| `core/loadqueue` | Load `CONV_STACK_THIS()`; `__declspec(noreturn) ShowDiscError` (header shadowed in the case dir); Open: pins + `this` used after calls and to the end | Load: convention now SAME (remaining: `push edi` placement). Update: `this` now EDI like the game, first half matches. Open stand-in SAME |
| `flow/training` stand-ins 0x146E0/0x155420/0x1552E0/0x86F70 | stack pins; `Reset` stand-in clobbers; Show reuses EBX/ESI | all four DIFF → SAME. Targets still differ in their own bodies (tail duplication, allocation) |
| `flags_loops` 0x4E300 `SetHidden` | `CONV_STACK(hide)` | bool now on the stack, `ret 4` as in the game; `this` EDX vs EDI is body allocation (the game's loop keeps `i` in EBP) |

Score: 4 targets newly match, and 10 stand-ins move from DIFF to SAME. Everything that still differs
is a body or allocation difference, not an unexplained convention.

## Open questions

- **Container constructors take `this` in a callee-saved register in the game** (0x134F80 ESI,
  0x15790, 0x1A9930, 0xFC3D0). The out-of-line sub-constructor (0x134FE0, a leaf touching only
  EAX/ECX) leaves EDX intact, and the harness exploits that (`this`=EDX, tail-jump initialiser). The
  game doesn't, although it exploits scratch preservation elsewhere (R6). One hypothesis: the
  `.CRT$XCU` initialisers and constructors are compiled in an order where the sub-constructor's clobber
  set isn't known yet. Untested.
- **Callers that ignore a callee's small clobber set (p69_rend, 2026-10-04).** `CopyViewBlock` 0x3FE10 (render/viewrender.cpp)
  is a leaf of member-wise copies that never writes EAX, and its body matches. Compiled in the same program, LTCG
  keeps the caller 0x405F0's pointer in EAX across the call (R6), but the game keeps it in EBP as if the callee
  clobbered EAX. Both match only when the caller sees an opaque stand-in. This is the same pattern as the container
  constructors above. Hypothesis: in the original link the callee's clobber set wasn't known when its callers were
  compiled (compilation order, or a module boundary such as a different library). Check with tools/ltcgfull.py.
- **A tie between homes:** in `FindSound` (0x1C9E50) the game homes stack-arriving `flags` in EDI and
  register-arriving `id` in EBX. The harness swaps them, and body orderings don't change that. The
  reverse-declaration rule of R3 predicts the game's version, so stack-arriving parameters are probably
  allocated in a different pass.
- `CLoadQueue::CLoadQueue` (`this` EDX in the game, EAX in the harness) and `IntToWStr`'s `dst` (EAX in
  the game, stack in the harness) look like body-shape differences. Not resolved.
- **A caller's body can change an already-matching callee's convention.** In wave 3 (render, sparks),
  rewriting one statement in `CScrapeEmitter::AddPoint` (0x44EF0) moved `CScrapeMgr::Alloc`'s (0x44E10)
  `type` parameter from EBX to the stack. That contradicts the purely bottom-up model above (R1/R3): either
  the caller's register pressure at the call site feeds back into the callee's homing, or the rewrite
  changed whether Alloc was considered for inlining first. Untested; see docs/research/wave3-render.md.
  Practical rule until resolved: re-run the whole TU's harness after editing any caller.
  Probable cause (esc1, R7a): AddPoint has an aligned frame, so Alloc is in stack-alignment mode and a
  rewrite that changes Alloc's push parity makes LTCG re-home `type` on the stack.
- **0x1633F0 KeyUpdate** (esc1): in the game `arg` is loaded from the stack into EBX and the local
  `idx` still gets a fresh slot (`push ecx`). In the harness `arg` arrives directly in EBX; with aligned
  callers (as in the game) it moves to the stack but `idx` is packed into its slot. Not resolved.
- ~~`d3d8ltcg.lib` callees take the resource in ECX in the game; linking the real library should reproduce
  this.~~ **Confirmed (esc15):** with `// HARNESS-LINK: d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED` the harness
  passes the resource in ECX (0x351B50/0x34C970) and 0x34FA80 takes its parent in EDI, as in the game. Unfixup
  0x1C8DA0, CMovieFrame::Create 0x1C9200 and Fixup 0x1C8E20 match; CXmvMovie::Open 0x1C92C0 now gets `this` in
  EDI like the game. Linking the real xmv.lib (plain code) also beats the stand-ins (Update keeps its MATCH).
- **16-class callers re-home EBX parameters (esc15, e43_ebxaligned.cpp).** A callee whose parameter would
  arrive directly in EBX gets it on the stack instead (`push ebx; mov ebx,[esp+N]`, one more `ret` slot) when its
  caller holds a 16-byte-aligned object (`__m128`/CVec4, live or dead), whether or not the callee is NEED, has its
  own `and esp,-16`, or is called in a loop (P0-P8). ESI/EDI parameters are not affected (P4), and an 8-class
  caller (double) leaves EBX alone. Yet the game has 0x18BF70 (16-class, CVec4 colour locals) calling 0x17CBB0
  with `this` in EBX directly: the full condition is still open.
- **Callers passing forced-alignment vectors by address keep a callee's three scratch registers in the game (esc19, R11).**
  0xB6D00/0xB8690/0xB8730 build three CVec2 (`size, pivot, anchor` at ebp-8/-0x10/-0x18) and pass their addresses to
  Setup 0xB6ED0 (this=EAX, size=ECX, pivot=EDX, anchor=ESI); with our `__declspec(align(8))` CVec2 any such caller
  limits Setup to two scratch parameters, and putting the vectors into an inline helper doesn't help because the
  helper makes the call (t9). Candidates: a second, non-forced 8-aligned 2D vector type in the front end (union with a
  double: t10 keeps three registers), or a condition in the pre-pass not found yet. Also 0x1834E0 -> 0x3C0D0, 0xC8F10 -> 0xC7F10.

## Experiments index (`research/phase4/conventions/`)

| File | Question |
|---|---|
| e01_argcount | How many ints go in registers (3, EAX/ECX/EDX) |
| e02/e03_ncpy_callers | WStrNCpy alone; caller populations |
| e04_order, e07_cycle, e09_cycle3 | Definition order, recursion, which cycle member stays standard |
| e05_callee/e05_caller | Per-module flags |
| e06_body | Body shapes: late use, use across a call, pressure, shift, unused |
| e08_32d80, e11, e12_nested | 0x32D80 reproduced; type and nested-call variants |
| e13_deep, e14_many, e16 (gen_big.py) | Depth, 300 callers, 12,000-function program |
| e15_keywords | `__cdecl`/`__stdcall`/`__fastcall` on internal functions |
| e17_u2u | Irrelevant perturbations |
| e18_perm | Parameter order |
| e19_ref, e20_natural, e23_noop, e28_pinforms | What pins a parameter to the stack |
| e21_this, e22_thisstack, e24_deadasm | Getting `this` onto the stack |
| e25_order, e27_sinks | Register choice by first use (shift, pinned thiscall/fastcall, memset/memcpy, partial width) |
| e26_saved, e29_copy, e31_tiebreak, e35_savedorder | Callee-saved homes, order, direct vs copied |
| e30_noreturn | Callee-pop and noreturn |
| e32_types, e33_floats, e34_pins | float/double/bool/char/short/__int64/struct/`__m128`; pins on each kind |
| e36_xmmclobber, e37_xmmbusy | R8: XMM register of a float = lowest one the callees leave alone; XmmBusyN recipe |
| e38_xmmposition, e40_xmmforward | R8: a float after 8+ stack dwords stays on the stack; forwarded floats |
| e39_inlineclobber | R8: an out-of-line `inline` (COMDAT) callee gets the standard clobber set |
| e41_xmmasm | R8: live inline asm in a function sends its parameters to the stack; dead asm doesn't |
| e42_forcereg (esc15) | Forcing a stand-in parameter into EBX / ESI / EDI / EDX / EAX (recipes table) |
| e43_ebxaligned (esc15) | A 16-class caller (CVec4/`__m128`, even dead) re-homes its callees' EBX parameters on the stack; 8-class does not |
| e45_thiscopy (esc45_thiseax) | A used param passed to a callee that takes it directly in ESI/EDI/EBX arrives in EAX and is copied there; pure forwarding stays direct |
| e44_latethis, e44b_parity, e44c_who (esc19) | R11: a forced-alignment object in a caller's own body limits all callees below it to two scratch-register parameters; inlined holders that call nothing don't |
