# C++ classes recovered from vtables

The game has no RTTI and no exception handling. Its polymorphic classes can still be recovered from
three sources: the vtables in `.rdata`, the code that installs them, and the virtual call sites. This page
explains the method, the results, and the traps. It also covers what the results tell us about the
boundaries between source files.

- **Machine-readable output:**
  - `config/vtables.csv` has one row per vtable: its class id, constructor sites, size estimate, code
    range and notes;
  - `build/map/vtable_slots.csv` has every slot as `vtable_va, slot, func_va`.
- **Scratch scripts:** `build/agent_vtables/` (untracked). The pipeline is described in §1, so it can be
  rebuilt if they are lost.
- **Related:** `subsystems.md` (subsystem map, game modes, ValueDB) and `xcu-segmentation.md` (TU
  order from `.CRT$XCU`).

## Headline facts

| Fact | Evidence |
|---|---|
| **298 vtables, 1,855 slots, 738 distinct target functions.** All of them sit in one block of `.rdata`, `0x3A9044`–`0x3B1268`. | §2 |
| **No vtable belongs to RenderWare.** RenderWare is C. It uses function-pointer structs in `.data`, not vtables. | every candidate run in the RenderWare part of `.rdata` (`0x374368`…, `0x38FFBC`, `0x39668C`) turned out to be UTF-16 text such as `0x00200020` |
| **No `_purecall` in any game vtable.** Abstract-base vtables were never emitted. | `_purecall` is `0x24335F` (calls the handler, then `_amsg_exit(0x19)`). It appears only in DSOUND vtables at `0x36C270`. |
| **No scalar or vector deleting destructors, and no virtual destructors.** | No slot function has the `test byte ptr [esp+4],1 / call operator delete` shape. |
| **No polymorphic object is heap-allocated.** Every one is a member of one of 7 global "container" objects, or a statically initialised `.data` object (37 vtables). | Every vtable store is in the 10 functions of §3, and 9 dynamic initialisers reach them. No allocator call precedes a vtable store. |
| **Only one inheritance chain is visible through constructor stores:** `0x3B1188` → 4 derived classes. Every other base-class vtable store was removed by dead-store elimination after the constructors were inlined. Inheritance has to be inferred from shared slot functions. | §4 |
| **Virtual calls always use `this` in ECX** (`mov eax,[obj]; mov ecx,obj; call [eax+N]`). Of 2,286 `call [reg+N]` sites in game code, 1,874 have this shape. | §5 |

## 1. Method

### 1.1 Function starts (don't trust the Ghidra list blindly)

`build/map/functions.csv` is good but not good enough for vtable work:
- **Missing functions.** Some functions are reached only through a vtable, for example `0x28950` and
  `0x284E0`. Their absence cuts vtable runs short, so `subsystems.md` §4 reports a "2-slot prefix" for
  `0x3AA240`/`0x3A9EA0`. Those are ordinary 65-slot vtables whose slots 1 and 2 are functions Ghidra missed.
- **False functions.** For example `0x60400` starts in the middle of an instruction of `0x603A0`, because a data
  dword equals `0x60400`. It also split the constructor `0x603A0` in two.
- **Functions split at loop heads.** For example `0x1A9B60` inside `0x1A99F0`.

The fix is to rebuild function starts for the aligned (LTCG) regions: game `0x11000`–`0x1CF05E`,
RenderWare `0x1D7030`–`0x20F9AE` and dynamic initialisers `0x257580`–`0x2CC200`. A start is either:
- a 16-byte-aligned address preceded by `int3` padding; or
- an aligned Ghidra start that is a direct call target.

Aligned Ghidra starts referenced from `.rdata`/`.data` are added if the preceding code ends at that address with
`ret`/`jmp`, or if they are preceded by a switch-table dword. Switch tables embedded after a function body
(`jmp [reg*4+tbl]`, `movzx r,[reg+tbl]`) cut that function's disassembly short.

This gives 5,703 starts (Ghidra has 5,393). 402 are new, and 92 junk Ghidra starts are dropped.

### 1.2 Vtable candidates and boundaries

1. **Runs.** Find runs of consecutive dwords in `.rdata` (`0x36B7C0`–`0x3B2354`) that each point to a
   function start.
2. **Starts.** A vtable start is any address that is:
   - the immediate of a `mov dword ptr [mem], imm32` or a `mov reg, imm32`, where `[imm]` is a function
     start (the second form is stored later, `mov [eax+0x370],ecx`); or
   - pointed to by a dword in `.data`, for statically initialised objects (§3.2).
3. **Splitting.** Adjacent vtables have **no gap**. For example `0x3A9384`+`0x3A9398`+`0x3A939C`, or the
   tightly packed 1-slot vtables `0x3AC100`–`0x3AC184`. A run is cut at every start. A vtable ends at
   the next start or at the first non-function dword.
4. **Exclusions.**
   - UTF-16 text such as `0x00200020`, which happens to be a function start in RenderWare.
   - Four runs read with an index or as data: `0x3A7ADC`, `0x3A7B18`, `0x3A7B80` and `0x3A7BCC`, for
     example `mov ecx,[eax*4+0x3A7ADC]`. They are function-pointer tables, not vtables, and are not in
     the CSV.
5. **Result.** Only 4 unreferenced run fragments are left over, all of them those function tables.
   **Every one of the 298 vtables is referenced**: 261 from code and 37 only from `.data`.

   Isolated 1-slot vtables (not in any run of 2 or more) exist too, for example `0x3AC200`. They are
   found by step 2, not by the run scan.

### 1.3 Register dataflow (the "interpreter")

Most of what follows comes from a small abstract interpreter (`build/agent_vtables/interp.py`) run over
each function. It tracks:
- register values, as a constant, *entry register + offset*, *stack argument + offset*, *load from
  memory*, or an opaque token;
- the stack offset;
- states at forward branches, merged at the join points, plus invalidation of loop-carried registers at
  loop heads.

Constants are propagated into callees, including tail `jmp`s, when every direct caller agrees. That is how
`this = 0x4A71A0` reaches the stores inside `0x15790`. The interpreter yields:
- **vtable stores**, resolved to *absolute address* or *`this`-relative offset*;
- **object addresses**, found by resolving `this`-relative stores back through up to 6 call levels of
  callers. 317 (address, vtable) pairs are known.
- **virtual call sites**, together with the object expression the vptr was loaded from.

The interpreter is linear, so it can't follow induction variables in loops. Arrays built in loops
(`0x1A99F0`, `0xFC3D0`, the `0x15900` call loop) were expanded by hand from the disassembly. They are
listed in `ARRAYS` in `gen.py`.

### 1.4 Grouping

- **Families.** Two vtables are joined (union-find) when they hold the same *non-trivial* function at the
  same slot. Trivial means 3 instructions or fewer and 10 bytes or fewer; trivial functions are excluded
  because ICF merges them across unrelated classes (§6). This gives 10 families.
- **Interfaces.** These are groups with an identical *argument-bytes signature*: the `ret N` of every
  slot, followed through tail jumps. An override must pop the same number of bytes as the method it
  overrides. Families sharing no code can still be shown to implement the same interface this way. This
  gives 21 interfaces, `I01`–`I21`.

## 2. Counts

| Slots | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 14 | 53 | 65 | 67 | 68 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| vtables | 77 | 129 | 22 | 9 | 15 | 10 | 3 | 9 | 1 | 5 | 1 | 1 | 5 | 9 | 2 |

- 206 of the 298 vtables have 1 or 2 slots. These are the "behaviour object" interfaces: states, menu
  handlers, screens and widgets.
- Slot targets: 738 distinct functions. 131 are shared by more than one vtable, and 41 of those are trivial
  ICF-folded stubs.
- Two slot targets lie in the **RenderWare** range: `0x1E8760` (`mov eax,1; ret`, used 15 times) and
  `0x1F30D0` (`mov eax,4; ret`). ICF folded a game virtual with an identical RenderWare function.

## 3. Where the objects live: container globals

Every vtable is installed by one of these 10 functions, or by static `.data` initialisation. The counts are distinct vtables per installer; `0x3A9AEC` is installed by three of them.

| Container global | Constructor (`this` reg) | Called from | Vtables installed | Contents |
|---|---|---|---|---|
| `0x4A71A0` game object (`g_game`) | `0x15790` (esi) | dynamic initialiser `0x257580` | 27 | <ul><li>16 game-mode objects at `+0x2D9A0`…`+0x2DF44` (F01)</li><li>8 task/state objects (I05)</li><li>`CValueDB` at `+0x83F0`</li><li>4× `CPad` at `+0x7104`</li><li>`0x3A9AEC` at `+0x2D2C0`</li></ul> |
| ↳ 2 × `0xC50` at `0x4A71A0+0x28980` (one per player) | `0x15900` (ecx; called in a 2-iteration loop from `0x157D8`) | `0x15790` | 23 (37 stores) | <ul><li>root vtable `0x3AA0E0` (F03)</li><li>11 I01 states (one of them, `0x3AAE18`, is shared with a static group)</li><li>10 I04 5-slot objects</li><li>4× `0x3A9AEC`</li></ul> |
| `0x54FF30` | `0x603A0` (eax) | `0x269510` (`mov eax,..; jmp`) | 46 | root `0x3AB4F0`, 44 2-slot I11 objects (frontend widgets per `subsystems.md`) and `0x3A9AEC` |
| `0x559390` | `0x63B80` (eax) | `0x26AED0` | 91 (99 stores) | root `0x3ABFEC`; 2-slot I13 objects and a few 4-slot ones (frontend screens; EA account and Xbox Live strings) |
| `0x567170` | `0x64230` (eax) | `0x26B320` | 58 | root `0x3AC188` (F03 state-machine owner) and 57 I01 1-slot states (menu flow) |
| `0x572980` | `0xFC3D0` (ebx) | `0x2B7CD0` | 3 | `0x3AC7CC` at `+0x92A8`, `0x3AC6F8` (53 slots) at `+0x937C`, 8× `0x3AC6E8` at `+0x9A60` stride `0x4DB0` (online) |
| `0x40E120` | `0x134F80` (esi) → `0x134FE0` (eax = this+0x10) | `0x2BB180` | 4 | 2× `CVehicleAudio`, 5× `CVehicleAudioAI` (stride `0x168`), `0x3AD148`, 5× `0x3AD190` (stride `0xD0`) |
| `0x60EA00` | `0x1A9930` (esi) → `0x1A99F0` (ebx = this+0x3C910) | `0x2CB2E0` | 11 | the entity hierarchy (§4.1) and its controllers (F10) |
| static `.data` | none (the image holds the vptr) | n/a | 37 | <ul><li>F03/I01 state groups at `0x3F9A30`/`0x3F9BA0`</li><li>file-system device objects `0x3AAD58`/`0x3AAD84` (5 each, stride `0x160`/`0x38`)</li><li>I10 behaviour objects in two sets at `0x3FD4A0`–`0x3FE4B8` and `0x3FE5F0`–`0x3FF338`</li><li>sound manager at `0x40B310` (`0x3AD174`)</li></ul> |

Consequences:
- **Only about 10 of the ~14k dynamic initialisers construct objects.** The constructor calls in
  `.CRT$XCU` are exactly these: `0x15790`, `0x4D990`, `0x603A0`, `0x63B80`, `0x64230`, `0xFC3D0`,
  `0x134F80` and `0x1A9930`.
  - `0x4D990` takes stack arguments and installs no vtable.
  - The only `atexit` registration is `0x2CC1F0` (from `0x257580`). It destroys the non-polymorphic member
    at `g_game+0x2D0CC` through `0x1C9600`.
- **A container's own class can be polymorphic.** `0x603A0`, `0x63B80` and `0x64230` store a vtable at
  `[this+0]` before storing the members' vtables. The container *is* an object of that class.
- **Constructors are almost entirely inlined.** Under LTCG a member's constructor is just a
  `mov [this+off], vtable` (plus field initialisation) inside the container's constructor.
  - `ctor_vas` in the CSV therefore lists the *installing* function, which is usually the container
    constructor and not a per-class constructor.
  - Only `0x15900` (per-player object) and `0x1A99F0`/`0x134FE0` are out-of-line sub-object constructors.
- **Vector constructor iterator.** `0x11000(ptr, elemSize, count, ctor)` is the
  `` `eh vector constructor iterator' ``. `0x1A99F0` uses it with element constructor `0x1A9C40` to
  build sub-arrays inside the entity objects, with sizes `0x8`/`0x10`/`0x20`/`0x40`/`0xC0`.

### 3.1 Static `.data` objects

37 vtables are referenced only from initialised `.data`. MSVC wrote the vptr straight into the image:
- the constructor was trivially inlinable;
- the object has static storage duration;
- no dynamic initialiser was needed.

Examples:
- `0x3AAD58` at `0x3F9070` + n·`0x160`. The stride matches `imul eax,eax,0x160` in its sibling method
  `0x1B3E00`.
- The I10 objects come in two identical sets, which suggests per-player copies.

When decompiling, these must stay **constant-initialised globals**. If they become dynamically
initialised, the `.CRT$XCU` table changes.

## 4. Inheritance and families

### 4.1 Tree

Explicit edges come from successive stores to the same `[reg]` with no change to `reg` in between. All
other edges are inferred from shared non-trivial slot functions (marked *implied*: the base vtable was
never emitted).

```
(no common root class; no RTTI)

V292 C_vt_003B1188  entity base (6 slots, methods 0x122D00-0x125BF0)          [explicit, 0x1A99F0]
 ├─ V291 C_vt_003B1160  10 slots, 2 x 0x4AD0 @ 0x60EA00+0x59490   (player car?) [explicit]
 ├─ V298 C_vt_003B1240  10 slots, 5 x 0x1580 @ +0x62A30                       [explicit]
 ├─ V290 C_vt_003B1138  10 slots, 5 x 0x1560 @ +0x695B0  (shares 6 slots w/ V298) [explicit]
 └─ V295 C_vt_003B11EC   6 slots, 64 x 0x2430 @ +0x70090 (traffic pool)       [explicit]
implied base B_F08  (slot2 0x109E10, slot5 0x1A98C0)
 ├─ V288 C_vt_003B1108   6 slots, 64 x 0x4E0
 └─ V289 C_vt_003B1120   6 slots, 32 x 0x780
   (F08 and F09 share interface shape 4/0/8/0/0/0: probably one root entity interface)

implied base B_F10 (controllers/drivers; slots 3,5,6 = 0x18E010/0x18DFD0/0x18E000 shared)
 ├─ V293 CB3PlayerCar  10 slots, 2 x @ 0x60EA00+0x12B7D0 (+0x27E0)  (per player)
 ├─ V296 CB3AICar  10 slots, 5 x 0x2470                          (per opponent)
 └─ V294 C_vt_003B11C8   9 slots, 5 x 0x1AB0

implied base B_F01 "game-mode rules" (65-68 slots; defaults 0x155D0-0x15740 and 0x22040-0x2C140)
 ├─ group A (slot0 0x25FC0, about 17 shared slots): V004 3A9170, V011 3A93E8, V020 3A9650, V033 3A9C40, V047 3AA130
 ├─ group B (slot0 0x26CA0/0x24750):
 │    V022 3A9770 ~ V040 3A9FB8 (20 shared), V035 3A9D50, V002 3A9048,
 │    V025 3A99A8 ~ V030 3A9B18 (68 slots, 20 shared)
 └─ group C (slot0 0x27D40/0x2B5C0, 65 slots): V005 3A9280 ~ V038 3A9EA0 (16 shared), V017 3A9528, V048 3AA240, V024 3A98A0

implied base B_F03 "state-machine owner" (slots 1-5 = 0x1B41F0/0x15570/0x1B4230/0x1B42B0/0x1B42E0)
 ├─ V044 C_vt_003AA0E0  per-player object (slot0 0x15560 = jmp 0x1B4170, the base Init)
 ├─ V058 C_vt_003AAE00  static 0x3F9A30
 ├─ V063 C_vt_003AAE28  static 0x3F9BA0
 └─ V254 C_vt_003AC188  g_obj_567170 (slot0 0x64470 clears +0x968, then jmp 0x1B4170; adds slot 6)

implied base B_F02 "task" (slot5 0x1A8B0: this->[+0x1B8]->vfunc[9]; slot6 0x1A8D0)
 └─ V008 3A939C, V027 3A9ACC, (V036 3A9E5C shares only slot5)
    same I05 8-slot interface without shared code: V018 3A962C, V023 3A987C, V045 3AA0F8, V037 3A9E7C;
    V003 3A9154 (7 slots) looks like the same interface (slot4 also reads [this+0x1BC])

implied base B_F04 (slot1 0x4E1B0 shared by all 14; slot2 = ret 0xC): I10 objects V067-V084
small families: F05 {3ABDF4, 3ABF34}, F06 {3ABE94, 3AC064}, F07 {3ABEA4, 3ABF04, 3ABF84, 3ABFC4}
```

### 4.2 How the explicit edge looks

`0x1A99F0`, one loop iteration:

```
lea  esi,[ebx+0x2CCA0] ; mov edi,5               ; 5 elements
mov  dword ptr [esi],0x3B1188                     ; base vptr  (base ctor inlined)
call 0x11000 x4                                   ; base members: vector-ctor-iterator
mov  dword ptr [esi],0x3B1138                     ; derived vptr (derived ctor body)
add  esi,0x1560 ; dec edi ; jne ...               ; element size = sizeof(derived)
```

The base store survived only because the vector-constructor calls sit between the two stores. In every
other constructor the base store was dead and removed. Consequences:
- **Expect base classes that exist in the source but have no vtable in the binary.**
- A decompiled class hierarchy is only correct if those base stores are again eliminated. Under the
  same LTCG settings they should be, but check this with the harness.

### 4.3 Interfaces (argument-bytes signatures)

| Id | Members | Slots | Arg bytes per slot | Who |
|---|---|---|---|---|
| I01 | 76 | 1 | 16 | **state / message handler**: `OnMessage(msg, a, b, c)`. Bodies are `mov eax,[esp+4]; sub eax,3; je …`. Children of the F03 owners. |
| I13 | 78 | 2 | 0/0 | screens in `g_obj_559390` |
| I11 | 45 | 2 | 4/0 | widgets in `g_obj_54FF30` |
| I10 | 18 | 3 | 4/16/12 | static behaviour objects (F04) |
| I04 | 10 | 5 | 0/0/4/4/8 | per-player 5-slot objects from `0x15900` (slot0 often `0x15B160` = `mov byte [ecx+4],0`; methods `0x159750`–`0x160080`) |
| I02/I03/I06 | 9/5/2 | 67/65/68 | first 18 slots take no arguments | game modes (F01) |
| I05 | 7 | 8 | all 0 | tasks (F02 and others) |
| I07 | 3 | 6 | 12/0/0/8/8/8 | F03 owners |
| I19/I20 | 3/3 | 6/10 | 4/0/8/0/0/0(/4/0/4/0) | entities (F08, F09) |
| I21 | 2 | 10 | 0/0/0/4/0/4/0/0/4/0 | F10 controllers |
| I12/I14/I15/I08/I09/I16/I17/I18 | 2–4 | | | see the CSV `notes` |

**Why the I01/F03 pairing is a state machine.** F03's slot 0 (`0x1B4170`, reached through `0x15560`):
- stores its arguments;
- walks a table of 16-byte records `{u64 key ≠ 0, child offset, …}`;
- for each child at `this+offset`, calls `child->vtbl[0](0, this->[+8], 0, 0)`, which is message 0.

Slot 2 (`0x15570`) sends message 4 to the child pointed to by `+4` (the current one).

## 5. Virtual call sites

- **2,286** `call/jmp dword ptr [reg+N]` sites in game code.
- **1,874** are vtable-shaped: the vptr was loaded from `[X+0]` and ECX = X at the call.
- The other 412 are function-pointer fields, stack-passed objects, or cases the interpreter loses.

**284** sites are attributed to specific vtables, and **all 284 fall inside the slot count of their
vtables**, which is a consistency check on the vtable boundaries:

| How attributed | Sites |
|---|---|
| object at a known absolute address (for example `mov eax,[0x57BCFC]; mov ecx,0x57BCFC`: 108 calls into `0x3AC6F8`) | 193 |
| self-call from a method of the same vtable (`this` = ECX unchanged) | 58 |
| `this`/argument-relative, resolved through callers to a known object | 33 |

The rest of the vtable-shaped calls go through object pointers loaded from memory. They can be narrowed by
**matching (slot, pushed bytes) against the interfaces' argument-bytes signatures**: 1,821 of the 1,874
match at least one vtable. The largest group is about 1,150 calls to slots 0–3 with one argument each.
Only `CValueDB` (`0x3A9FA4`: Notify, Remove, Apply, IsFileEnabled; `subsystems.md` §5) has 4 slots
that all pop 4 bytes, so these are probably the inlined `RegisterFloat`/`Register` sequences.

Slot offsets of `0x100` and above (up to `+0x10C`) exist only in the 65–68-slot game-mode family. Offsets
`0x90`/`0x94` on `[[0x4A71A0+0x2E1D0]+0x1B8]` (for example in `0x17310`) hit slots 36/37 of the mode
classes, which return small per-class constants.

## 6. Pitfalls

1. **ICF-folded trivial virtuals are shared across unrelated vtables.** Never infer a relationship from
   these:

   | Function | Body | Vtables using it |
   |---|---|---|
   | `0x23C10` | `xor al,al; ret` | 211 slots |
   | `0x20CD0` | `ret` | 166 slots (also called from RenderWare; `game-architecture.md`) |
   | `0x249B0` | `ret 4` | 119 |
   | `0x24B90` | `xor eax,eax; ret` | 76 |
   | `0x24BA0` | `ret 8` | 52 |
   | `0x29800` | `mov al,1; ret` | 33 |
   | `0x17740`, `0x15600`, `0x271E0`, `0x1E8760`, `0x1F30D0`… | `mov eax,k; ret` (type-id style getters) | 8–21 each |
   | `0x4E2F0` | `ret 0xC` | 17 |
   | `0x242D0` | `mov eax,[esp+4]; ret 4` | 15 |
   | `0x155A0` | `fld [0x3B168C]; ret` | 15 |

   - In source, each is a separate inline virtual, for example `virtual bool IsX() { return false; }`.
   - The folded copy's address (`0x1E8760`/`0x1F30D0` are in **RenderWare**) only tells you which
     identical body the linker kept first.
   - For matching, ICF has to reproduce the same choice, so link order matters.
2. **Distinct vtables with nearly identical slot lists.** For example `0x3A9384` and `0x3A93D0` (5 slots
   each) differ only in slots 2 and 4. Don't merge classes by comparing slot prefixes alone; the vtable
   address is the class.
3. **No gaps between vtables** (§1.2). `0x3A9044` is a 1-slot vtable immediately followed by the 67-slot
   `0x3A9048`. A pure run-based scan merges them.
4. **Ghidra's function list** (§1.1). Missing vtable-only functions shorten runs, and false starts split
   constructors.
5. **Nested members.** When an embedded member has its own polymorphic members, gaps between installed
   offsets are *not* object sizes:
   - `0x3A9154` at `+0x2D0F0` contains `0x3A9AEC` at its own `+0x1D0`;
   - `0x3AA0C4` at `+0x920` contains `0x3A9AEC` at `+0x10`.

   The CSV flags these ("next member … lies inside this object").
6. **Vtable `.rdata` order follows the *installing* TU, not the methods' TU.** In vtable address order,
   the installing constructors run `0x15790` → statics → `0x603A0` → `0x63B80` → `0x64230` → `0xFC3D0`
   → `0x134F80` → `0x1A99F0`, which is monotonic. But `0x3AAD58`'s methods are at `0x1B3630` (file-system
   code at the end of the game block), while its vtable sits among early ones. So a vtable is emitted with
   the first TU that references it, which is where the (inlined) constructor or static object is.
7. **The ctor/dtor distinction is moot here.** No vtable store is in a destructor: there are no virtual
   destructors and the only `atexit` destructor touches a non-polymorphic member. `dtor_va` is blank
   throughout the CSV.

## 7. Size estimates

`size_estimate` in the CSV is one of:
- **exact** (16 classes): an array stride from a construction loop, unrolled stores, or the
  vector-constructor size. For example:
  - `0x3B11EC` = `0x2430`;
  - `CPad` = `0x120`;
  - `CVehicleAudioAI` = `0x168`;
  - `0x3AA0E0` = `0xC50`.
- **`lo-hi`:**
  - `lo` is the furthest `[ecx+k]` access (plus its width) in any of the class's slot functions, with
    `this` = ECX at entry;
  - `hi` is the distance to the next polymorphic member installed by the same constructor.
- **`>=lo`:** no upper bound, or the upper bound was invalid (nested member, or the class is the
  container itself).

Lower bounds are weak. Methods often pass `this` to non-virtual helpers in other registers (EAX/ESI), and
those accesses are not counted. Large objects (game modes `0x44`–`0x124`; `CValueDB` at least `0xE530`, with
the `vdb.xml` image inline) are better sized from their constructor's field writes. That is a next step.

## 8. Source-file boundaries

LTCG keeps functions in object order and definition order (`ltcg-matching.md`), so class code ranges are
file evidence.

- **Inline virtuals land next to the inlined constructor.**
  - The tiny default virtuals of the game-mode classes (`0x15500`–`0x15740`: `mov eax,k; ret`,
    `mov al,[ecx+0x11E]; ret`, …) sit immediately before `0x15790`, the constructor that installs those
    vtables.
  - `0x1A98C0`/`0x1A98D0` (entity slot 5) sit immediately before `0x1A9930`.
  - `0x64470`/`0x64480` (`0x3AC188` slots) sit right after `0x64230`.

  So the TU containing `0x15790` (the game-object file) is the one that includes the mode headers and
  instantiates their vtables. Header-defined virtuals are emitted there, in reference order.
- **One class per file in the frontend.** The two methods of each I11 widget class (`0x3AB478`…) are
  adjacent, and successive classes are `0x1000`–`0x5000` apart: `0xB5A40`, `0xB89E0`, `0xBA6A0`,
  `0xBB320`, … `0xF1410`. That points to one `.cpp` per widget, with its non-virtual helpers between.
  The same holds for the I13 screens (`0x6FDA0`–`0xB4930`). The 57 menu-flow I01 states of `0x64230` pack
  more densely (`0x64580`–`0x6F900`), often less than `0x100` apart, so several states share a file.
- **Game modes.** Per-class unique overrides run from `0x243D0` to `0x2C020`, in this order:
  `0x3A9B18`, `0x3A9048`, `0x3A9D50`, `0x3A99A8`, `0x3A9170`, `0x3A9280`, `0x3A9EA0`, `0x3AA240`,
  `0x3A9528`, `0x3A98A0`.
  - The 62 F01 methods shared by 2 or more modes are *interleaved* with those unique overrides across
    `0x23C20`–`0x2BFE0`, apart from 5 tiny ones at `0x155D0`–`0x156F0`. For example group A's shared
    `0x25FC0`–`0x26050` sits just before group A's unique `0x268A0`.
  - That fits one file per intermediate base, each followed by its derived modes, rather than one
    base-class file up front.
  - `0x21D60`–`0x23B00` is *not* mode code: it holds the static F03/I01 state objects (`0x3AADEC`…`0x3AAE48`).
- **Engine services at the end of the game block** use reusable classes:
  - `CValueDB` `0x1AEFD0`–`0x1AF180`;
  - the file-system device `0x1B3630`–`0x1B40E0`;
  - F03 base `0x1B4170`–`0x1B42E0`;
  - `CPad` `0x1B5180`–`0x1B5780`;
  - online client `0x1B6220`–`0x1BC900`;
  - `0x3A9AEC` `0x1C8720`–`0x1C8850`.

  Each is a tight, self-contained range: good candidates for the first library-style source files
  (CG1Code modules).
- **Vehicle audio** (`0x1356E0`–`0x14A4E0`) and the **entity hierarchy** (`0x1049A0`–`0x125BF0`, with the
  derived-class blocks in the order `0x3B1240`, `0x3B1108`, `0x3B1138`, `0x3B1120`, `0x3B1160`,
  `0x3B11EC`, `0x3B1188`-base) give similar per-class blocks.

## 9. Named classes (evidence)

All other classes keep `C_vt_<vtable>` placeholders. `notes` holds role hints, marked as hints.

| Name | Vtable | Evidence |
|---|---|---|
| `CVehicleAudio` | `0x3AD130` | methods reference ValueDB group `VehicleAudio` and `../Export/ValueDB/VehicleAudio/%s.cfg`, plus the turbo/dump-valve keys; 2 instances in `0x40E120` |
| `CVehicleAudioAI` | `0x3AD15C` | `VehicleAudioAI` and `../Export/ValueDB/VehicleAudioAI/%s.cfg`, `sound\generic.awd`; 5 instances with stride `0x168` |
| `CValueDB` (descriptive) | `0x3A9FA4` | the tuning registry of `subsystems.md` §5 at `g_game+0x83F0`; slots Remove/Apply/IsFileEnabled (CRC `0x1AF250` + binary search) |
| `CPad` (descriptive) | `0x3A9B04` | exactly 4 instances (controller ports) with stride `0x120`; slot 2 `0x1B5650` calls the XPP/XInput library (`0x363CF9`) |

Strong role hints, not names: `0x3AC6F8` EA lobby client (protocol tags `NAME`/`PASS`/`GTAG`/`KICK`…;
53 virtuals), `0x3AC6E8` network endpoint (`%d.%d.%d.%d`), `0x3AD174` DSP effects (`Sound/DSP/B3XboxFx.bin`),
`0x3A9E7C` the front-end loader task (`Data/Frontend.txd`, `Data/stagehed.bin`), `0x3AC034` the language
text loader (`Data/Global??.bin`), `0x3AAD58` the file-system device.

## 10. Next steps

- Size the large classes from their constructors' field initialisation, especially the game modes and
  the entities.
- Map the 16 mode vtables to event types. Slot 10 returns a per-class id (`1`–`0xF`), and `0x5F4A0`
  selects modes by object address (`subsystems.md` §4).
- Attribute more of the 1,590 unresolved vtable-shaped calls. That needs field-type propagation, for
  example pointers stored into `[g_game+0x2E1D0]`.
- Write harness cases for one inlined container constructor, for example `0x134FE0`: 7 stores, 2 classes,
  `this` in EAX. That would confirm that the base-vtable stores disappear with our flags.

<!-- renameclasses: keep -->
## 11. Renamed to the PS2 prototype names (esc233, 2026-10-18)

55 classes, 9 globals and the unique-identifier methods below were renamed tree-wide to the class names of the
PS2 prototype build (src/, include/, harness/, config/symbols.csv, config/vtables.csv notes, config/tu_split.csv
evidence, the smoke goldens, tools/xemurun.py anchors and the docs outside `docs/research/batches/`). Batch reports
and `config/waves/` keep the old names: use this table to read them. File names and include paths did not change
(for example `include/hud/hudwidget.h`, `src/frontend/widgets/C_vt_003AB4E0.cpp`, `src/ai/C_vt_003B1204.cpp`).

- Evidence: `build/rename/class_map.csv` (one row per name: evidence, conflicts, counts; section `rename` was
  applied, section `review` was not), built from takedawn (MIT; `docs/research/takedawn.md`,
  `build/takedawn/candidate_names.csv`), our PS2 symbol correlation (`docs/research/ps2-map.md`,
  `build/ps2/*.csv`: the prototype's vtable slot counts and function names), Nahelam's SLES list (evidence only,
  cited by name), and the user's answers in `docs/research/frontend-widgets-questions.md`.
- Mechanics: `tools/renameclasses.py` driven by `config/class_renames.csv` (whole-word, MSVC-decorated forms
  `PAU<name>@@`/`PAV<name>@@`/`??0<name>@@`/`??_7<name>@@`, path tokens and `#include` lines untouched).
  Harness stand-ins that were already called `g_game` / `g_world` became `g_gameStub` / `g_worldStub`.
- The free functions `EntityMgr_*` keep their names (smoke-test milestones); `CFeNodeView` is a different struct
  and was not renamed; `g_race2E1F0`-style address-suffixed placeholders are different identifiers.

| Old | New | Vtable | Confidence |
|---|---|---|---|
| `CRaceObj` | `CB3Game` | (none; global `0x4A71A0`) | high |
| `CHud` | `CB3HUDManager` | (none; `0x54F900`) | high |
| `CHudPlayer` | `CB3HUD` | (none; 2 x 0x70 in `CB3HUDManager`) | high |
| `CHudWidget` | `CB3HUDComponent` | shared base of `0x3AB2FC`..`0x3AB3C8` | high |
| `CBoostBarWidget` | `CB3HUDBoostBar` | `0x3AB368` | high |
| `CTimerWidget` | `CB3HUDTimer` | `0x3AB320` | high |
| `CAwardsWidget` | `CB3HUDTakedowns` | `0x3AB344` | high |
| `CLapWidget` | `CB3HUDLapTimer` | `0x3AB3A4` | high |
| `CBarWidget` | `CB3HUDScore` | `0x3AB380` | high |
| `CStrikeIcon` | `CB3HUDPrimaryMessageHandler` | | medium |
| `CStrikeWidget` | `CB3HUDPrimaryMessage` | `0x3AB38C` | medium |
| `CHudWidget3AB32C` | `CB3HUDCrashCombo` | `0x3AB32C` | medium |
| `CCrashBreakerWidget` | `CB3HUDCrashStyle` | `0x3AB308` | medium |
| `CCountdownWidget` | `CB3HUDCrashTimer` | `0x3AB350` | medium |
| `CDistanceWidget` | `CB3HUDEscapeDistance` | `0x3AB314` | medium |
| `CButtonWidget` | `CB3HUDLap` | `0x3AB35C` | medium |
| `CPositionWidget` | `CB3HUDPos` | `0x3AB3B0` | medium |
| `CHudWidget3AB3C8` | `CB3HUDScoreList` | `0x3AB3C8` | medium |
| `CSpeedWidget` | `CB3HUDSpeedo` | `0x3AB3BC` | medium |
| `CTrafficWorld` | `CB3TrafficSystem` | (none; `0x6137E0`) | high |
| `CTrafficDriver` | `CB3TrafficVehicle` | | high |
| `CEntityMgr` | `CB3World` | (none; `0x60EA00`) | high |
| `CWorldEnv` | `CB3GameData` | (none; `0x734FC0`) | high |
| `CCoronaFx` | `CB3EffectsManager` | (none; `0x5A9A00`) | high |
| `COnlineScreen3ABF34` | `CB3OnlineLobbyPage` | `0x3ABF34` | high |
| `C_vt_003B1204` | `CB3AICar` | `0x3B1204` | high |
| `C_vt_003B11A0` | `CB3PlayerCar` | `0x3B11A0` | high |
| `CRaceTask` | `CB3OnePlayerStage` | `0x3A9ACC` | high |
| `CNetRaceTask` | `CB3OnlineStage` | `0x3A9E5C` | high |
| `CSplitRaceTask` | `CB3TwoPlayerSplitScreenStage` | `0x3A939C` | high |
| `CFeLoader` | `CB3FrontEnd` | `0x3A9E7C` | high |
| `CGameMode` | `CB3GameMode` | base of the 16 mode vtables | medium |
| `CEATrax` | `CB3EATraxDisplay` | (none; `0x45BAD0`) | medium |
| `CFeNode` | `CGt2dFrame` | | high |
| `CFeNodeOwner` | `CGt2dScene` | | medium |
| `CNetPlayerVt` | `CB3NetworkPlayer` | `0x3AC6E8` | medium |
| `C_vt_003AB4D0` | `CB3SatNavComponent` | `0x3AB4D0` | medium |
| `C_vt_003AB500` | `CB3PostEventComponent` | `0x3AB500` | medium |
| `C_vt_003AB530` | `CB3GlobeComponent` | `0x3AB530` | high |
| `C_vt_003AB538` | `CB3MessageBoxComponent` | `0x3AB538` | high |
| `C_vt_003AB5A8` | `CB3OnScreenKeyboardComponent` | `0x3AB5A8` | high |
| `C_vt_003AB4C8` | `CB3VOptionsSelectComponent` | `0x3AB4C8` | high |
| `C_vt_003AB5D0` | `CB3PromptsComponent` | `0x3AB5D0` | high |
| `C_vt_003AB560` | `CB3BuddyDisplayComponent` | `0x3AB560` | high |
| `C_vt_003AB4E8` | `CB3CarViewComponent` | `0x3AB4E8` | high |
| `C_vt_003AB490` | `CB3HeadingComponent` | `0x3AB490` | high |
| `C_vt_003AB4F0` | `CB3BackgroundComponent` | `0x3AB4F0` | high |
| `C_vt_003AB480` | `CB3EventSummaryComponent` | `0x3AB480` | medium |
| `C_vt_003AB4C0` | `CB3HelpBarComponent` | `0x3AB4C0` | high |
| `C_vt_003AB4E0` | `CB3CarouselComponent` | `0x3AB4E0` | high |
| `C_vt_003AB558` | `CB3VSelectComponent` | `0x3AB558` | high |
| `C_vt_003AB4A8` | `CB3TableComponent` | `0x3AB4A8` | medium |
| `C_vt_003AB588` | `CB3ScrollVSelectComponent` | `0x3AB588` | medium |
| `C_vt_003AB540` | `CB3ChatDisplayComponent` | `0x3AB540` | high |
| `C_vt_003AB5B8` | `CB3ConnectionAnimationComponent` | `0x3AB5B8` | medium |

Globals: `g_race` / `g_raceObj` -> `g_game` (`0x4A71A0`), `g_hud` -> `g_hudManager` (`0x54F900`), `g_trafficWorld`
-> `g_trafficSystem` (`0x6137E0`), `g_entityMgr` -> `g_world` (`0x60EA00`), `g_worldEnv` -> `g_gameData`
(`0x734FC0`), `g_eaTrax` -> `g_eaTraxDisplay` (`0x45BAD0`), `g_fx` -> `g_effectsManager` (`0x5A9A00`),
`g_feLoader` -> `g_frontEnd` (`0x4D4008`).

Methods (unique identifiers only): `CRaceObj::FrameStep` -> `CB3Game::Update` (`0x165F0`), `UpdateFrameFlags` ->
`UpdatePreSimulation` (`0x16EF0`), `CHudPlayer::AnchorPos` -> `CB3HUD::GetAlignPos` (`0x53BE0`), `SetFade` ->
`UpdateTransition` (HUD slot 1), `SetPoolLayers` -> `AdjustScalingForSplitScreen` (`0x4E360`), `UpdateGlow` ->
`MessagesUpdate`, `ReactToRacers` / `DodgeAhead` / `DodgeBehind` -> `DoTrafficBehaviour` /
`ApplyNiceSameWayBehaviour` / `ApplyNiceOncomingBehaviour`, `CEntityMgr::Func_1A9C50` / `Func_1AA720` ->
`CB3World::Construct` / `Update`, the `COnlineScreen3ABF34` set `Func_9ED10` `Func_A1250` `Func_A1560` `Func_A16E0`
`Func_A1870` `Func_A3C40` `SetRowValue` `VehicleClass` -> `HandleError` `UpdateBuddyBanningMode` `UpdateLaunchGame`
`UpdateLatency` `UpdateConfirmLeave` `CheckCarClassLimit` `SetPlayerHeadsetStatus` `GetCarClass`,
`CFeNode::ApplyClip` -> `CGt2dFrame::Sync`, the free function `SetModelOut` (`0x18CB60`) -> `SetAIControlled`.
The "qualified edit only" method rows of `class_map.csv` (Init/Prepare, Refresh, Slot1, Slot2, Start/Stop/Reset,
Setup, Render, Shutdown, AddChild/AddChildAt, SetRowLabel/SetRowIcon) and every `review` row (CLetterboxWidget,
CMessageWidget, C_vt_003B11C8, C_vt_003AB478, C_vt_003AB590, C_vt_003AB5A0, CRaceProgress, CAIPlanner,
SFxCrashCarEx, the AI lane/spline structs, CLobbyClient, CGraphicsManager, CWorldStream, CModeCOnline, CTaskLink,
CHudCar) were not applied.
<!-- /renameclasses: keep -->
