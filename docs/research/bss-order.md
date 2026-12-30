# `.bss` order inside a module (MSVC 7.1, `/GL` + `/LTCG`)

This answers the open question in [`ltcg-data-layout.md`](ltcg-data-layout.md) §3: what orders a
module's `.bss` block? Short answer: **the C/C++ front end's identifier hash, reduced to 1024 buckets**.
Zero-initialised globals walk that table one way. Dynamically initialised globals (the game's `.CRT$XCU`
header-constant copies) walk it the other way, with a twist that involves the initialiser's own
compiler-generated name.

The reference implementation is `tools/bsspredict.py`; the experiments are in the git tag `decomp-archive`, `research/phase1/bsshash/`.

## 1. The hash

It is in `C1xx.Dll` (and the same code is in `C1.Dll`), at e.g. `0x10425E59`. The identifier-table
lookup is at `0x10441716`.

```python
def ident_hash(name):                 # undecorated identifier, bytes as signed chars
    h = 0xB170A1BF
    for each full 4-byte little-endian dword d of name:  h = ((h + d) * 0x401) mod 2**32;  h ^= h >> 6
    for each remaining byte c (movsx, signed):            h = ((h + c) * 0x401) mod 2**32;  h ^= h >> 6
    return (h * 0x19660D + 0x3C6EF35F) mod 2**32
key16  = (h ^ (h >> 16)) & 0xFFFF     # stored in the identifier record (+8)
bucket = key16 & 0x3FF                # 1024 buckets
```

(The front end's own identifier table uses `h & 0xFFF` with `key16` as the check value. The `.bss`
ordering uses `key16 & 0x3FF`.)

The hash input is the **plain identifier**: no decoration, type, scope, namespace or class. `int x`,
`char x[4]`, `double x` and `N::x` all hash as `x`. This is why the old candidate list failed:
it was a Jenkins one-at-a-time variant with a non-standard seed and a dword-at-a-time loop.

**Except static data members of a class** (corrected 2026-12-30, this said `C::x` hashes as `x`): there the input is the whole
decorated name, `?mpHUDTexture@CB3HUDComponent@@0PAVCGtTexture@@A`, so class, type, `class` or `struct` and private or public
count. Evidence: `final-link.md` "pb3".

## 2. Zero-initialised globals and statics (exact)

> Sort by `bucket(name)` **ascending**. Within a bucket, the **most recently inserted name comes
> first**. Insertion is the variable's **first declaration** in the TU, and an earlier `extern`
> declaration counts.

- This holds for non-`/GL` objects and for `/GL` + `/LTCG` links alike. Each module's block is
  separate, and blocks follow link order.
- Globals and file statics share the table. Function-local zero statics go elsewhere (see
  `ltcg-data-layout.md`).
- The order doesn't depend on size, type, uses, references, the rest of the set, or how big the TU
  is (tested with `xtl.h` plus 20,000 extra declarations).
- **Identifiers seen in other roles don't count as insertion.** That covers struct members,
  parameters, locals, macros, `#if 0` text and strings. Later uses, re-declarations and taking the
  address don't count either (`exp_insert.py`, `exp_touch.py`).

Evidence:
- `objbss.py` compiles and reads the COFF `.bss` symbols.
- The earlier `a..z` and `v00..v63` permutations from `dataorder2` are reproduced exactly.
- `validate.py`: 30/30 random sets of 50, 400 and 1,500 names, with mixed case, digits, `_` and
  lengths 1–31 (so including many collisions), are predicted exactly.
- Collision behaviour: 672 two-letter names defined forwards and backwards (`exp_collide.py`,
  `groups.py`) gave 502 buckets of up to 4 names. These buckets are exactly the `key16 & 0x3FF`
  classes. That is how the hash was confirmed after it was found in `C1xx`.
- `ltcg_check.py`: a real `/GL` + `/LTCG` link of two modules with 702 names each, 100 of them
  declared `extern` early in another order. All 1,404 positions are predicted exactly.
- `exp_big_tu.py`: 600 names in a TU with `xtl.h` included are predicted exactly.

## 3. Dynamically initialised globals under LTCG (exact in experiments)

These are globals whose `.CRT$XCU` initialiser survives LTCG promotion. In practice that means every
dynamic initialiser after the first one that calls code LTCG can't see (`ltcg-data-layout.md` §7). This
is the case for all of the game's header-constant copies.

> Number each module's initialisers in definition order. Initialiser *k* is the compiler-generated pair
> `$E<m>` (function) / **`$S<n>`** (its `.CRT$XCU` slot). One counter runs per module: each initialiser
> takes two numbers, and one more if it registers a destructor with `atexit` (`$E3`, dtor `$E4`,
> `$S5`). With nothing else consuming numbers, `n = 2k`.
>
> `eff(v) = min(bucket(name), bucket("$S<n>"))`. The order is **`eff` descending**. (q29x) Ties: whichever symbol
> decides `eff` (the name or `$S<n>`) went into the table first comes first. A name goes in at its first
> declaration, an early `extern` included; `$S<n>` at the definition. ("By `k` ascending" is the case without
> early declarations.) An aggregate whose initialiser list start-up code computes (`Pod2 x = { f(), 1.0f };`)
> stands behind all scalars and constructor objects of its file, in the same order among its kind. 100 random
> programs of three files, 277 objects each, are predicted exactly (final-link.md "q29x").

One way to read this: the walk goes down the 1024 buckets, and a variable is emitted when the walk has
reached both its own bucket and its `$S` slot's bucket.

- In one module, the **zero-initialised part comes first** (§2, ascending), and the dynamic part follows
  it (`exp_mixed.py`, 3/3).
- Const and non-const make no difference, and nor does internal or external linkage. Unrelated
  modules and functions don't change the order either (`exp_x3.py`, the extra-module test).
- A `const float` with a pure literal initialiser (`= 640.0f`, `= 610.0f*1.0f`) is folded. It gets no
  initialiser and **consumes no number**. One that reads another `const float` (`= L0 - 30.0f`) is
  dynamic and takes a number (`exp_numbering.py`).
- `xtl.h` and `math.h` consume no numbers.

Evidence:
- 161/161 recorded orders are predicted exactly. These include every permutation of several
  4-name sets and 65 random 6-name sets, with identical and with distinct initialisers.
- 10/10 fresh random sets of 5–60 names are predicted exactly (`validate_dyn.py`).
- Tie tests are in `ltcgx.py`, `exp_x6.py` and the tie runs.
- Probe functions (`&x` exported) **perturb** this order, so these runs read the destinations from the
  `.CRT$XCU` initialisers instead.

## 4. Check against the original XBE

`orig_check.py`, `orig_fit*.py`, `orig_offset.py`, `orig_pair2.py`, `orig_all.py` (they need
`build/agent_xcu/entries2.pkl`):

- **The order is not a function of the names alone.** Header constants that sit in the same TUs in
  the same order still change relative order between include profiles. H5 has 3 distinct internal
  permutations: 372, 38 and 1 TUs. H2 vs H4 flips in segs 25, 26, 155, 465 and 471. No name-only model
  fits even segs 2 and 45 together. The §3 model explains this, because moving H5 two slots later
  changes every `$S` threshold.
- **With `n = 2k + 22`, segs 2 and 45 are jointly consistent.** Seg 2 has profile `H1 H2 H3 H5 H4` and
  seg 45 has `H1 H2 H3 H4 H5`. It is the *only* one of 41×41 offset pairs `(c1, c2) ∈ {0,2,…,80}²` that
  works. At the single offset 22, **498 of 526** TUs fit together, with one set of shared buckets for
  the 45 header constants.
- So a typical game TU has about **11 dynamic initialisers (22 numbers) before H1** that don't appear
  in `.CRT$XCU`. **Solved by p7x (2026-12-26, [header-constants.md](header-constants.md)):** they are constant vectors
  with constructors, which LTCG turns into data; each still takes two numbers. 8 stand before H1 (0 X Y Z and X Y Z W)
  and 3 between H2 and H3 (X Y Z), so H1 and H2 have offset 16 and only the later constants 22. With that, one set of
  names gives the order in all 524 files (`python tools/hdrconsts.py check`), the misfits of the next point included:
  they have another order of the headers.
- The 28 TUs that don't fit include the `H2 H1` profiles. **Segs 25 and 465 fit with offset 16**
  (three fewer hidden initialisers). Segs 89, 304, 155, 471 and others don't fit pairwise with seg 2
  or 7 at any offset ≤ 80.
  - Those TUs have TU-local or multi-store entries, so my accounting of their slots (or of locals
    defined between headers) may be wrong.
  - Treat the original-binary side as **strong support, not proof**.
- (Superseded: the intervals below count 22 numbers in front of H1 and H2 too; the right ones are in header-constants.md
  "The names decide the order in .bss".)
  With offset 22, the fit gives these intervals for `bucket(name)` (`orig_all.py`). The upper bound
  1023 means the name is above its `$S` bucket, so it isn't constrained from above. Any candidate name
  for a constant must hash into its interval:

```
H1.0 300-305  H2.0 130-209  H2.1 309-378  H3.0 404-507  H4.0 212+  H4.1 396-499
H5.0 388-507  H5.1 397-500  H5.2 388-497  H5.3 128-206  H5.4 0-88  H5.5 95-123  H5.6 2-90
H5.7 401-504  H5.8 387-496  H5.9 387-506  H5.10 395-498
H6.0 391-410  H6.1 126+  H6.2 213-261  H6.3 398-501  H6.4 400-503  H6.5 301+  H6.6 215-263
H6.7 402-505  H6.8 390-409  H6.9 387-399  H6.10 125-146  H6.11 129+  H6.12 94-122  H6.13 400-503
H6.14 127-205  H6.15 394-413  H6.16 393-412  H6.17 125+  H6.18 399-502  H6.19 388-400  H6.20 3-91
H6.21 214-262  H6.22 216+  H6.23 302+  H6.24 389+  H6.25 128-206  H7.0 301-307  H7.1 392-411
```

(`Hb.i` is the i-th constant of block Hb in `.CRT$XCU` order, as in `config/xcu/xcu_blocks.csv`.)

## 5. Using it when writing game source

Use `tools/bsspredict.py`:
- `bss_order(names)` gives the zero-initialised order.
- `dyn_order(names, s_numbers | offset)` gives the dynamic order.
- `module_order(...)` gives a whole block.
- From the command line: `python tools/bsspredict.py a b c` or `python tools/bsspredict.py --dyn --offset 22 n1 n2 …`.

**Zero-initialised globals:**
- Only the names matter, plus definition order for bucket collisions.
- Renaming a variable moves it to `bucket(new name)`.
- To swap two colliding names, swap their first declarations.

**Dynamic globals (header constants and other `.CRT$XCU` stores):**
- The order depends on the names, on each initialiser's position *k* in the module, and on how many
  numbers were consumed before it.
- So header include order, extra hidden initialisers and TU-local initialisers placed *before* a
  constant all change the layout.
- Initialisers defined after a variable never move it.
- Match one TU per profile first. Identical profiles then follow, but only if the number of
  initialisers before the headers is also the same. The offset-16 TUs show that it isn't always.

**Can names be recovered?** Not uniquely.
- The layout only exposes `bucket(name)`, 10 bits.
- For dynamic globals that are delayed to their `$S` bucket, it doesn't even give that: the name is
  then only known to be above the threshold.
- What it gives is a **filter**: a candidate naming scheme (`SCREEN_WIDTH`, `kScreenW`, …) can be
  checked against the intervals above. A scheme that puts all 45 constants in their intervals is
  strong evidence, since a random name passes one interval with probability of about 10%.
- In the other direction, a source name that reproduces the layout can be found by brute force:
  search identifier variants until `bucket()` falls in the needed range.

## Files

- `objbss.py`: compile declarations and read the COFF `.bss` order.
- `predict.py`: the reference implementation.
- `validate.py`, `validate_dyn.py`, `ltcg_check.py`: predictive checks.
- `exp_*.py`: single-question experiments (collisions, insertion, numbering, mixing).
- `findhash.py`, `findloops.py`: capstone scans of `C1xx.Dll` and `C2.Dll`. The `C2` symbol table
  uses `id & 0x3FF` at `0x108807B8`, and a second hash `h = (h<<9) ^ ((h>>14)&0x3FE00) ^ c`,
  `% 16001`, at `0x107D925E`. The second hash doesn't affect `.bss` order.
- `orig_*.py`: the original-binary analysis.
- `data6*.jsonl`: recorded LTCG orders.
