# Data layout under LTCG (MSVC 7.1 `/GL` + `/LTCG`, XDK 5849)

Where the XDK 5849 toolchain (CL 13.10.3077, Link 7.10.3077) puts **data** when a program is built with
`/GL` and linked with `/LTCG`: `.rdata`, `.data`, `.bss`, string literals, float literals, vtables, jump
tables and C++ dynamic initialisers. It complements "Function layout under LTCG" in
[`ltcg-matching.md`](ltcg-matching.md). The rules were derived from controlled experiments and then checked
against Burnout 3's XBE.

Short version: under LTCG the data layout is **not** "object order, then definition order" the way it is
in a normal build. LTCG emits data in **three phases**, with different ordering rules:

1. **non-LTCG contributions first** (in data sections only);
2. **a walk of the `/GL` modules' symbol tables** in link order, each module in *reverse* order of
   symbol creation;
3. **code generation** (bottom-up over the call graph), which emits float literals and some statics.

Most of it is still deterministic and reproducible from source. The only place where order depends on
something we don't control directly is `.bss`, which is ordered by a hash of the variable *names*.

## Experiments

Sources: `research/phase1/dataorder2/` in the git tag `decomp-archive`. Runner: `run.py` there.

```sh
python research/phase1/dataorder2/run.py                       # all 51 experiments, /GL and plain
python research/phase1/dataorder2/run.py strord_s3:gl --sections .rdata
python research/phase1/dataorder2/run.py --list
```

How the runner works:
- Each experiment is compiled with `/O2 /Ob1 /G6 /GF /Gy /arch:SSE`, with `/GL` added in `gl` mode.
- It links `/DLL /NOENTRY /NODEFAULTLIB /OPT:REF`, plus `/LTCG` in `gl` mode.
- A non-`/GL` `support.c` supplies `_fltused` and an `atexit` stub.
- Build output goes to `build/agent_dataorder/<exp>/<mode>/`. A full run's output is saved in
  `build/agent_dataorder/all.txt`.

The runner reads the map file and the PE, then prints every symbol and every unlabelled byte run in each
section. Each function line also lists what that function references.

**LTCG map files list no static symbols**, so statics are identified in three ways:
- marker values (`0xA1`, `0xB2` …) for initialised data;
- distinct sizes (k ints) for zero-initialised data;
- exported "probe" functions, `void *probe_x() { return &x; }`, which compile to `mov eax, imm32; ret`.

Each rule below names the experiments that show it. "gl" means `/GL` + `/LTCG`; "plain" means the same
sources without `/GL`.

## 1. LTCG vs non-LTCG contributions

| Rule | Evidence |
|---|---|
| **`.text`: all LTCG code comes first**, then non-LTCG code. This holds even when a non-`/GL` object or library is first on the command line. LTCG code is in `/GL`-module order: objects, then `/GL` library members in resolution order. Non-LTCG code follows in normal input order. | `libs`, `libs_xfirst`, `libs_ngfirst`, `libs_xfirst_nogy` |
| **`.rdata`, `.data` and `.bss`: all non-LTCG data comes first** (non-`/GL` objects in command-line order, then library members in resolution order), and **LTCG data comes after**. In plain builds, everything is in input order. | same; also `vars` (`__fltused` from `support.obj` moves to `.data+0` in gl) |
| A COMDAT literal (`??_C@…`, `__real@…`) that both a `/GL` and a non-`/GL` object define is **taken from the LTCG output**. It lands in the LTCG area even when the non-`/GL` object is linked first. | `shared_xfirst`, `shared_afirst` |
| **Alignment is not an LTCG tell.** `/O2` code is padded to 16 bytes with `int3` with or without `/GL`. `/O1` code is packed, also with or without `/GL`. | `libs:nogl`, `align_o1` |

## 2. `.data` (initialised writable data)

(p9x) There is more than one block: objects with a constructor LTCG runs itself follow the plain ones, and `= 0` has a block of its own in .bss. The
whole list with the game's addresses: final-link.md "p9x: how far our own data is from the game's order".

| Rule | Evidence |
|---|---|
| All `/GL` modules' `.data` forms **one block**: modules in link order, then **definition order** within each. File-statics are interleaved at their definition position. Reference order doesn't matter. | `vars`, `vars_rev`, `mix`, `libs` |
| Unreferenced globals and file-statics are **kept**: `/OPT:REF` can't drop non-COMDAT data, and LTCG doesn't drop it either. | `vars` (`a_unused_i`, `#a_unused_si`) |
| **Initialised function-local statics** are separate items emitted during the symbol walk (§4). They go at the walk position: before the block if the walk meets them first, otherwise after it. In `vars` that gives `a5 [a b c main] b5 c5`; with reversed link order, `[main c b a] c5 b5 a5`. | `vars`, `vars_rev` |

## 3. `.bss` (zero-initialised data)

| Rule | Evidence |
|---|---|
| Module blocks follow link order. **Within a module, the order is a function of the names only.** It doesn't depend on definition order, size or reference order, and it's identical with and without `/GL`. It isn't alphabetical: `zp_1, zp_7, zp_5, zp_6, zp_4, zp_3, zp_2, zp_8`. | `bss`, `bss_p` = `bss_prev` (same names, definitions reversed) and `bss_pren` (sizes swapped between names, order follows the names) |
| In gl builds, **explicitly zero-initialised** variables (`int x[7] = {0};`, `int x = 0;`) leave their module's block. They come after *all* modules' blocks, in module order. In plain builds they stay in the module's `.bss`. | `vars` (`a_zinit`, `b_zinit`, `c_zinit`), `bss` (`zs_c11`) |
| Zero-initialised **function-local statics** come last, in **code-generation order** (§5): `c, b, a` for link order `a, b, c`. In plain builds they sit at the end of their module's `.bss`. | `vars` (`lsz[5]` at `.data+168/17c/190`) |
| Globals whose initialiser stays **dynamic** are zero in the image and live in `.bss`. Their order is the name-hash order, not initialiser order. | `xcu`, `xcu5_edyn_opaque` (`e_g1` is promoted and stays in `.data`; `e_dyn` and `e_g2` go to `.bss`) |

The name order is a hash. Candidates that **don't** fit the 26 single-letter names `a`…`z` (observed order
`y d w k x m j n z r t i b v s u h c o e a l q p f g`):
- `h*m+c` and `h*m^c` for m < 300 with four seeds;
- rotate or shift–xor;
- CRC32, Adler, ELF, djb2, sdbm and FNV.

Each was tried modulo every table size from 2 to 4096, on plain, decorated and upper-case names. The
64-name permutation `v00`…`v63` from `bss_big` is recorded in the runner output for a future attempt.

## 4. `.rdata` from the symbol walk: strings, const data, vtables

This model reproduces every `.rdata` layout in the experiments exactly:

> For each `/GL` module in link order, walk its symbols in **reverse order of creation**. Creation order is
> textual order. A variable counts as created at the *end* of its definition, after any string literals
> inside its initialiser.
> - **String literal** not emitted yet: emit it here. The module owns it.
> - **Vtable** (`??_7`) not emitted yet: emit it. Vtables come out at the *start* of the module's group,
>   because the front end creates them at the end of the translation unit.
> - **First const (`.rdata`) data definition** met anywhere in the program: emit the **global const
>   block** here. That's every module's non-COMDAT const data, in link order then **forward definition
>   order**.
> - **First `.data` definition**: emit the global `.data` block (§2). **Initialised local static**: emit it
>   individually.
>
> Floats, zero-initialised local statics and constant tables built during code generation come later (§5).

Evidence for the pieces:

| Observation | Evidence |
|---|---|
| Strings inside one module come out in **reverse textual order**: `S3 S2 S1`. Call order doesn't matter, and neither does which function references them. | `strord_s1`, `strord_s1callrev`, `strord_s5` (a reused literal stays at its *first* occurrence) |
| Module groups follow **link order**: `a…`, `b…`, `c…`, `main`. | `strings`, `strings_rev` |
| A literal shared by several modules is **owned by the first module in link order that contains it textually**. That includes a module where it appears only in a **dead** (unreferenced, `/OPT:REF`-removed) function. | `strings` (`SHARED_ABC` is owned by `a`; in `strings_rev` by `c`), `own` (`DEAD_SHARED` is owned by `a`, whose only use is dead) |
| A literal inside a header `inline` function belongs to the module only if that module **uses** the function. Merely including the header doesn't count. Inside the module it sits at the header's textual position. | `own` (`HDR_OWN` is owned by `b`, not `a`), `strings` (`HDR_INLINE_STR` comes last in `a`'s group) |
| The const data of *all* modules is one contiguous block in forward definition order. It's placed at the reverse-walk position of the **last-defined const in the first module that has any**: `S3 [K1 K2] S2 S1` when `K2` is defined between `f2` and `f3`; `[K1 K2 K3] S3 S2 S1` when `K3` comes last. | `strord_s3`, `strord_c1`–`c6`, `mix` (`A_str [a_k a_tab b_k b_tab c_k c_tab] A_tab1 A_tab0 B_str …`), `consts` |
| A const variable's position is its **definition**, not an earlier `extern` declaration and not its first use. | `strord_s4` (`K1` is declared at the top and defined at the end, so the block comes first), `strord_c2` |
| A literal used only inside a const initialiser comes *after* that variable in the walk, so it follows the block. | `strord_c7` (`… S1 [Kp] SD`), `consts` (`[a b main blocks] a_struct_name1 a_struct_name0`) |
| A `const char a[] = "…"` array is const data, so it goes in the block, not with the literals. | `strings` (`A_char_array` sits inside the block, between `A_f1_first` and `A_const_ptr`) |
| `const` objects with internal linkage that are **never referenced** are dropped by the compiler. Unreferenced `extern const` objects are kept. Scalars used by value are folded and never emitted. A `const char *const p = "lit"` is folded too, but still counts as the block trigger. | `consts` (`a_unused_k` dropped, `a_unused_ek` kept, `a_scalar` and `H_SCALAR` absent), `strings` (`a_cptr`) |
| **Header consts are duplicated per module.** Each including module that uses an array like `H_TABLE` gets its own copy in the block, and `/OPT:ICF` never folds them. | `consts`, `consts_icf` |
| Vtables are COMDATs owned by the **first module (link order) that emits them**, which is any module that constructs the class. They come out first in that module's group: `??_7HdrCls ??_7ACls A_lit A_in_f [block] ??_7KeyCls B_lit B_in_f`. | `vtables`, `vtables_rev` |
| `/GF` changes nothing. Literals are COMDAT `??_C@` either way, because `/O2` implies `/GF`. | `strings_nogf` |
| In plain builds the order is different: per object, data first, then literals and floats interleaved in emission order. None of the reversal happens. | all `:nogl` runs |

## 5. Code-generation order: float literals and other late items

| Rule | Evidence |
|---|---|
| **`__real@` literals form one pool after all walk items** (after every module's strings). There's one pool for the whole program, not one per module. | `mix` (`… M_str 3.25 2.25 1.25 4.25`), `strord_s6`, `libs` |
| The pool is in **code-generation order**. A literal is emitted when the first function that uses it is compiled, and that function's module "owns" it in the map. Within one function the order is reverse order of appearance (`x*9.0f+0.75f` gives `0.75, 9.0`). | `floats`, `floats_rev`, `floats_callrev` |
| **Code generation is bottom-up.** Callees are compiled before callers, and independent functions are taken in **reverse layout order** (last module first, last function first). Call order inside callers doesn't matter. For the chain main → `a_f` → `c_f` → `b_f` (plus leaf `a_leaf`), the pool order is `b_f, a_leaf, c_f, a_f, main`. This fits "repeated passes over the functions in reverse layout order, skipping any function whose callees aren't compiled yet". | `fchain`, `fchain_rev`, `floats` (leaves in order `c_g c_f b_g b_f a_d a_g a_f`, then `main`) |
| Zero-initialised function-local statics are allocated in the same order (§3). | `vars` |
| Dynamic initialiser functions (§7) are compiled after ordinary functions, in `.CRT$XCU` order. Their literals end up late in the pool. | `xcu` (pool `1.0, 44.7, 67.06, 5.0` follows the initialiser order) |

This is the order LTCG needs in order to give callees custom calling conventions before their callers are
compiled (see `ltcg-matching.md`).

## 6. Jump tables

| Rule | Evidence |
|---|---|
| Switch jump tables, and the byte index table of a sparse switch, live **in `.text`, right after the function's code**, inside the function's span. They never go to `.rdata`, with or without `/GL`. | `switch` (the `refs:` of `sw_dense`/`sw_sparse` are `.text`-internal pointers) |

## 7. Dynamic initialisers (`.CRT$XCU`)

| Rule | Evidence |
|---|---|
| Initialiser functions (`_$E<n>`) go to section **`.text$yc`**, and `atexit` destructor thunks to **`.text$yd`**. Both sort after `.text`, so they always end up at the **end of the code**, after all LTCG and non-LTCG code. | `xcu` map: `.text`, `.text$yc`, `.text$yd` |
| `.CRT$XCU` entries follow **module link order**, then **definition order** within a module (header-constant copies come at the header's position). `.text$yc` code is in the same order. | `xcu`, `xcu_rev` |
| `/GL` changes *which* initialisers are dynamic. Without `/GL`, the front end folds float expressions such as `50.0f * 0.44704f` into static data. With `/GL`, every such global (including each module's copy of a header `const float`) gets an initialiser, and **the back end then promotes them to static data, in `.CRT$XCU` order, until it meets the first initialiser that calls code LTCG can't see** (a non-`/GL` function, or `atexit` as registered by any global with a destructor). Everything after that point stays dynamic, typically as "`movss xmm0,[k]; movss [g],xmm0; ret`", where k is a pool literal or another module's already-static copy. A dynamic initialiser that only calls `/GL` code (`ext_value`) doesn't stop promotion. | `xcu5` (no barrier: everything static, no `.CRT$XCU`), `xcu5_edyn` (a pure `/GL` call: everything else is still promoted), `xcu5_edyn_opaque` (non-`/GL` call in module 3: modules 1–2 static, everything after dynamic), `xcu`/`xcu_rev` (the first module's constructor + `atexit` is the barrier) |
| Promoted globals stay in `.data`. Dynamic ones are zero, so they move to `.bss` and take its name-hash order (§3). | `xcu5_edyn_opaque` |

## 8. `/OPT:REF`, `/OPT:ICF` and data

| Rule | Evidence |
|---|---|
| **Data is never folded.** Identical const arrays in different modules stay separate with `/OPT:ICF`. Only COMDAT literals are merged, and that's by name. | `consts_icf` |
| **VC 7.1 `/OPT:REF` already implies ICF for functions.** `HdrCls::g` and `KeyCls::g`, and `call_hdr` and `call_key`, fold with plain `/OPT:REF`; `/OPT:NOICF` unfolds them. A folded pair can sit at either original position. | `vtables` vs `vtables_noicf` |
| Unreferenced functions are removed, but their literals still decide ownership (§4). | `strings`, `own` |

## 9. Functions vs data in one file

Reference order doesn't pull data earlier. Position comes only from where a data item is *defined* (or,
for literals, first written), applied in the reverse walk:
- `strord_c1` and `strord_c2` give the same layout whether `f1` or `f3` uses `K1`;
- `strord_s1callrev` and `floats_callrev` show that call order doesn't matter;
- `vars` shows `.data` in definition order even though the function uses the variables in reverse.

Floats are the exception: they follow code-generation order (§5).

## Checks against Burnout 3 (`orig/default.xbe`)

| Prediction | What the original shows |
|---|---|
| `.rdata` = IAT, then non-LTCG data (XDK libraries, CRT and anything not built with `/GL`), then game data, then the float pool. | Library, RenderWare and CRT references dominate `.rdata` up to about `0x383000`. Game references start at `0x383000` and fill the rest of `.rdata`. |
| Game strings are module groups in link order, each in **reverse** textual order. Plotted against their referencing code, they make a falling sawtooth. | Of 896 consecutive pairs of game-referenced strings, taken in code order, **778 step down** and 118 up. Within one function, **706 step down** and 32 up (for example `Camchange`…`Camchange5` at `0x3AC6B4` going down to `0x3AC684`). |
| One global const block of all game modules, inside the string region. | A ~180 KB mostly binary, game-referenced region at about `0x383000`–`0x3AA000`, followed by the dense literal region (about `0x3AA000`–`0x3B1684`). The few "strings" inside the binary region (`LOADING`, `Data\LoadScrn.bin`, a 9-byte-stride `TButton` table at `0x397414`) fit `const char[]` arrays, which belong to the block. The exact boundary isn't pinned down yet. |
| The float pool comes after the last string, in code-generation order, so the **last LTCG functions in layout come first** and initialiser-only constants come late. | The pool starts at **`0x3B1684`**, right after the last game literal `"unknown"` at `0x3B167C`, and runs to the end of `.rdata` (`0x3B2354`). The first entries (`0.5`, `1.0`, `1e-5` at `0x3B1684`…`0x3B16A0`) are referenced by `xgraphicsltcg` code at `0x1CF0BD`…`0x1CF500`, which is the last LTCG code in `.text`. The 150 constants referenced only by initialisers start at `0x3B1E3C` and mostly increase in initialiser order (115 steps up, 34 down). |
| Shared literals used by non-LTCG code resolve to the LTCG copy. | Pool entries `0x3B1684`… are referenced from `DSOUND` (`0x2F7C42`) and `D3D` (`0x34C58A`) code. |
| `.data` starts with the `.CRT$X*` tables (merged into `.data` by the CRT). Library initialiser groups (`.CRT$XCA`…`XCT`) sort before `.CRT$XCU`. | `0x3B2360` holds `0` (`__xc_a`), `0x2484E4`/`0x249FC5` (CRT), then `DSOUND` (`0x2F770E`…) and `XPP` (`0x369E53`…) initialisers, and the game's `.CRT$XCU` from **`0x3B2390`** (the first entry is `0x257580`). |
| Initialisers sit at the end of `.text` (`.text$yc`), followed by `.text$yd` thunks. | Initialisers run `0x257580`–`0x2CC1F0`. The single `.text$yd` thunk is at **`0x2CC1F0`**, the `atexit` target registered by entry 0. `.text` ends at `0x2CC200`. |
| Entry 0 is a constructor that calls `atexit`, so **nothing after it is promoted**. That's why 13,959 initialisers survive, 8,378 of them "float = constant". | Entry 0 (`0x257580`) constructs `0x4A71A0` and calls `atexit(0x2CC1F0)`. Its destinations (`0x4D53C0`…) are in `.bss`, and they aren't monotonic in table order (name-hash order). |

### What this means for the game's other code (a correction)

The rules in §1 say that every LTCG function is placed before all non-LTCG code in `.text`, and that
LTCG data comes after all non-LTCG data. In the original:
- game code (`0x11000`–`0x1CF05E`) is followed directly by `xgraphicsltcg`, which is genuine LTCG with
  register arguments. Together they form the LTCG code block;
- after that come XAPI, **RenderWare**, Xbox Live, the **EA DirtySock SDK**, `xvoice`, the **XHV voice
  wrapper** and the CRT. They're interleaved in library-resolution order (stragglers included), and their
  data sits **before** the game's data, in the same interleaved order (see
  [`text-regions.md`](text-regions.md)).

That is exactly how **non-`/GL`** inputs are placed. `/GL` ones would have been pulled into the LTCG code
block, with their data after all non-LTCG data. Their 16-byte `int3` alignment proves only `/O2` (see
`libs:nogl`). It also fits two other observations:
- RenderWare's API uses only standard calling conventions;
- RenderWare's data comes first in `.rdata` although its code comes late (the puzzle in
  `game-architecture.md`).

So **RenderWare, the EA SDK and the voice wrapper were most likely compiled `/O2` *without* `/GL`**.
They're ordinary objects or libraries that can be relinked as plain COFF. Any register-argument function
claimed in those ranges should be re-checked against this.

## Practical consequences for the matching build

- **Link order controls almost everything.** Order of game objects gives `.text`, the `.CRT$XCU` table,
  `.data`, the const block and the literal groups. The float pool order follows from the call graph once
  the code is right.
- **Literal order inside a module is reverse textual.** Write a file's functions in their original order
  (which `.text` gives us), and each function's literals in source order. The reverse layout then
  reproduces itself. Literals that appear in an earlier module, even in dead code, must appear there too,
  or ownership moves.
- **Const data is global.** Every module's const arrays sit in one block, in link and definition order.
  The block's position depends on where the first const-owning module defines its *last* const. The
  block contains each module's copy of header const arrays.
- **`.bss` order needs the right names.** Within a module it's set by a hash of the names, which aren't
  in the binary. Until the hash is known, pick names (or test renames in the harness) that reproduce the
  observed order. Dynamically initialised globals are in `.bss` too.
- **Initialiser semantics matter.** Keep the original's constructor-with-destructor global as the first
  initialiser, so that no later float constant is promoted to `.data`.
- **Library data placement isn't ours to control.** Non-LTCG libraries' data all comes before ours, in
  resolution order.

## Open questions

- The `.bss` name hash (§3). The data needed to brute-force it is in `bss`/`bss_big`.
- The exact code-generation scheduling for recursion and cycles. Is it passes over reverse layout order,
  or depth-ordered? Both fit `fchain`.
- Ordering *within* the explicit-zero `.bss` group, and of several local statics in one function.
- Data from `/GL` **library** members inside the walk: the `libs` tests put them after objects, as for
  code. Not tested with literals shared between a `/GL` library and objects.
- Whether `#pragma data_seg`/`const_seg` or `__declspec(allocate)` items (used by the XDK's own sections)
  take part in the walk.
- The exact extent of the game's const block in the original (`~0x383000`–`0x3AA000`), and which
  module's last const placed it.
- Initialisers seem to be compiled after ordinary functions, but in the original some ordinary-code
  constants are interleaved with initialiser-only ones from `0x3B1E3C` on. Are they deferred functions
  compiled in the same late pass?
