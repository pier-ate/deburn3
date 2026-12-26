# Segmenting the `.CRT$XCU` initialiser table into translation units

The C++ dynamic-initialiser table encodes the game's **link order (TU order)** and each TU's **header
include set**. This page explains how it was split into TUs, what the recurring header blocks are, and how
the segments map onto game code in `.text`. Background: `game-architecture.md`, section "Dynamic
initialisers (`.CRT$XCU`)".

Outputs:
- `build/map/xcu_segments.csv`: one row per segment (candidate TU). Columns: `segment_index`,
  `first_entry_index`, `last_entry_index`, `first_va` (VA of the first initialiser function), `n_entries`,
  `header_blocks`, `dest_min`, `dest_max`, `notes`.
- `build/map/xcu_blocks.csv`: the header blocks H1–H7, with canonical fingerprint ids, values, pool
  addresses and meaning.
- Analysis scripts (untracked scratch): `build/agent_xcu/{decode,canon,final_seg,produce,textmap}.py`.
  The method below is enough to rebuild them.

## The table

- `.CRT$XCU` covers `0x3B2390`–`0x3BFDAC`: 13,959 dwords. The **only null is the last entry**, index
  13958 at `0x3BFDA8`.
- The targets are `0x257580`–`0x2CC1D0`, 32-byte spaced (16-aligned) and in table order. Entry *i* is at
  roughly `0x257580 + 0x20*i`, a little more for longer ones. The atexit destructor stub
  `0x2CC1F0` follows the last initialiser.

| Kind | Count | Shape |
|---|---|---|
| constant copy | 8,353 | `movss xmm0,[k]; movss [g],xmm0; ret`. Here `k` is either a pooled `.rdata` literal or **another initialiser's destination** (a TU-local copy). |
| expression | 5,523 | `movss xmm0,[a]; op xmm0,[b]…; movss [g],xmm0`, plus `xorps`/zero stores |
| multi-store | 74 | several stores from one function: TU-local arrays and structs, usually in `.data` (`0x3FCxxx`–`0x41Axxx`) |
| constructor | 8 | 5 `call`-style, 3 tail-call `mov eax,obj; jmp ctor` (see below) |
| null | 1 | terminator |

## Method

### 1. Fingerprints (destination masked)

Each target was disassembled with capstone up to `ret`/`jmp`. Each instruction became `mnemonic + operands`:
- an absolute memory operand that is *written* became `[D]`;
- a read absolute operand kept its address, because `.rdata` literals are pooled program-wide;
- immediates that look like addresses in `mov`/`push` were masked.

That gives 6,495 distinct raw fingerprints.

The raw fingerprints are too specific, because expressions read the **TU's own copies** of other
constants. For example, entry 13 is `movss xmm0,[0x4D53F8]; subss xmm0,[0x3A7964]`, and `0x4D53F8` is entry
11's destination. So every source address that is another entry's destination is replaced, recursively,
by that entry's canonical fingerprint. That leaves **546 canonical fingerprints**, called "cids". These
references are always backwards and at most about 80 entries apart, and **none crosses a final segment
boundary** (0 violations). That makes them a free validation of the segmentation.

### 2. Destination layout: the key observation

Within a TU, the destination globals form a **dense, contiguous block** of `.bss`, and successive TUs'
blocks follow each other in memory in table order. Inside a block the order is a permutation of definition
order. It is not random, though: TUs with the same include profile get the **same permutation**.
- Seg 2 (entries 7–23, `0x4D53D8`–`0x4D5418`) and seg 3 (entries 24–40, `0x4D541C`–`0x4D545C`) have
  identical relative offsets `1C,28,18,0,20,8,30,2C,40,34,3C,4,38,14,10,24,C`.
- The order is probably by decorated name or symbol hash, decided at LTCG code generation.

This is why destinations are "not monotonic" globally, even though TU blocks are:
- the minimum `.bss` destination per segment rises in **522 of 525** steps;
- the minimum initialised-`.data` destination (multi-store objects, `0x3FCD30`–`0x41A450`) rises in
  **28 of 29**. That is a second, parallel stream that is also in TU order.

A first cut came from local separability: a cut between *i* and *i+1* if, within ±48 entries, every
destination on the left is below (or above) every destination on the right, ignoring far outliers. That
gave 635 cuts.

### 3. Prelude-restart rule (final segmentation)

The dense segments showed that **every TU starts with the same "prelude"**: cid 5 (`[0x3B191C]`), cid 6
(`[0x3B2108]`) and cid 7 (`[0x3B210C]`).

The final rule starts a new TU at entry *i* when *i* is a prelude cid (5, 6 or 7) and the current
segment either already contains a non-prelude entry or already contains that cid. Two refinements:
- **The `[6,7] | [5,6,7,…]` pattern.** A `[6,7]`-only TU is followed by a TU that starts `5,6,7`, and a
  clean dense destination boundary falls between them. Examples: entries 41–42 | 43–45, 12500–12501,
  12889–12890. These are split. The order `6,7,5,8,…` inside *one* dense TU also occurs (entries 271,
  288, 3878, 7057, 12462, 13467), so the split is applied only when the destinations confirm it.
- **Trailing entries stay with the TU before them.** TU-local initialisers and constructors come *after*
  the TU's header constants, because header definitions precede the TU's own. So they belong to the TU
  before the next prelude. Example: entry 955 (multi-store into `0x418330`) ends the TU 933–955.

The cut points from the separability pass (step 2) were not used directly. Most of the disagreements are
spurious cuts caused by multi-store or `.data` entries, or by TUs whose block straddles a large foreign
object (see "split clusters").

### 4. Header blocks

Grouping recurring cids by *the set of TUs they occur in* gives a few clean groups, each a header or a
group of headers that is always included together. Their order inside a TU gives the block sequence.
Tiling every TU with these blocks (longest first, exact contiguous match) covers **every** recurring
header constant. No partial or "dropped-member" occurrences were needed, so the compiler emits each
header constant's initialiser in every including TU, used or not.

| Block | Len | TUs | Values (pool address) | Likely meaning |
|---|---|---|---|---|
| **H1** | 1 | 523 | `2.3283064e-10` = 1/2³² (`0x3B191C`) | uint32 → [0,1) random scale; lowest-level maths/random header |
| **H2** | 2 | 505 | `98.4985`, `123.7237` (`0x3B2108`, `0x3B210C`) | 2952 and 3708 frames at 29.97 per second, in seconds (p7x; first taken for speeds) |
| **H3** | 1 | 453 | `22.352` (`0x3B2110`) = **50 mph in m/s** | vehicle/units header |
| **H4** | 2 | 427 (+ ~10 split variants) | `5.0`, `0.001` (`0x3B1694`, `0x3B16D0`) | two headers: 1/0.2 and 1/1000 (p7x) |
| **H5** | 11 | 411 | `640`, `480`, `W−30`=610, `H−22`=458, `36`, `27`, copy(27), `36`, `H·0.125`=60, `H·0.875`=420, `H−H·0.875`=60 | **screen layout**: 640×480, title-safe margins 36/27 (5.625%), 1/8 letterbox bands |
| **H6** | 26 | 216 | own 640/480 copy, 320/240, `W−30`, `H−22`, `(W−30)−30`, 2.5, 2.5, `W+16`, `H+16`, `/16`, 1/16, `W/16/64`, `H/16/32`, `W/16`=40, `H/16`=30, 64, 32, `H−64`, `H−64−32`, `H/16−4`, 4, … | **HUD/front-end layout on a 16-px grid** (40×30 cells, 64×32 elements) |
| **H7** | 2 | 87 | `0.35`, `0.2333` (7/30) (`0x39B2B0`, `0x3B2114`) | always together with H6; a front-end/HUD sub-header |

Constant `36.0` (`0x3B1CA8`), the most common fingerprint (823), appears twice in H5 (cid 0). It is not a
header of its own.

**Include profiles** (block sequence → number of TUs):

| Profile | TUs |
|---|---|
| `H1 H2 H3 H5 H4` | 153 |
| `H1 H2 H3 H5 H4 H6` | 126 |
| `H1 H2 H3 H5 H4 H6 H7` | 86 |
| `H1 H2` | 49 |
| `H1 H2 H3 H4 H5` | 33 (H4 included before H5) |
| `H1 H2 H3 H4` / `H1 H2 H3` / `H1` | 21 / 21 / 21 |
| `H1 H2 H3 H5` | 5 |
| `H2 H1 …` variants | 6 |
| `H2` | 3 |
| `H1 H2 H3 H4 H5 H6` | 2 |
| none | 2 (seg 0, constructor only; seg 527, the null terminator) |

H1, H2, H3, H4 and H5 are **separate headers**, because their relative order varies between TUs
(`H2 H1`, `H4 H5` vs `H5 H4`, and `5,6,7,10,8,11`). H6 is always after H4. These look like a common
"types/maths/units" header chain that almost every game `.cpp` includes, plus a screen-layout header and
a HUD-layout header.

**(p7x, 2026-12-26)** The start-up table shows only headers with derived constants. With the constants in .rdata and the vectors in .data there
are 22 pieces, and 56 more files without start-up code: [header-constants.md](header-constants.md), `config/xcu/header_profiles.csv` (which replaces
the profiles above), and the headers themselves in `include/core/consts/`.

TU-local initialisers (cids unique to one TU, or recurring values in an unusual position): **808 entries
in 138 TUs**. The largest are:
- seg 301 (151 entries, 106 local, `0x2AE500`);
- seg 84 (71 entries, 54 local, `0x264880`): a tuning table with many `0.0` stores and literals
  `0x3B21A4`…`0x3B2210`;
- seg 305 (82 entries, 39 local).

## Results

- **528 segments**. Excluding the null terminator, that is **527 TUs that have dynamic initialisers**:
  - seg 0, the constructor-only TU;
  - 526 TUs that contain header blocks.
- This is a *lower bound* on the game's C++ `.cpp` count, because a TU that includes none of these headers
  and has no dynamic initialiser is invisible here.
- Game `.text` has 3,766 functions, so that is about 7 functions per TU.
- Median segment size: 18 entries; the largest has 151.
- Validation:
  - 0 cross-segment intra-table references;
  - 451 of 528 segments have a perfectly dense destination hull (`(max−min)/4+1 == n`);
  - the rest contain multi-store entries, or **split clusters**: 42 TUs whose destinations fall into two
    regions. For example, entries 956–974 store into both `0x4D9414…` and `0x549230…`, around a
    `0x6FE04`-byte gap. The TU's block straddles a large object such as an array. The notes column lists
    the clusters.

### Constructors (real global objects)

`this` is passed in ESI, EBX or EAX (LTCG custom conventions). The callee VAs rise with segment index,
which is a direct link-order ↔ `.text`-order anchor:

| Seg | Entry | Init fn | Object | Ctor | Notes |
|---|---|---|---|---|---|
| 0 | 0 | `0x257580` | `0x4A71A0` (ESI) | `0x15790` | race/game-state object; `atexit(0x2CC1F0)`, which destroys member `0x4D426C` (= +`0x2D0CC`) via `0x1C9600`. The ctor stores vtable pointers (`0x3A9B04`, `0x3A9FA4`, …), so the game uses virtual functions. **This is the first TU in link order, and it includes none of the float headers.** |
| 93 | 1578 | `0x266790` | `0x54F800` (stack args) | `0x4D990` | built from a temporary of 32.0/… floats |
| 109 | 1932 | `0x269510` | `0x54FF30` (EAX) | `0x603A0` (tail jmp) | |
| 113 | 2087 | `0x26AED0` | `0x559390` (EAX) | `0x63B80` (tail jmp) | |
| 115 | 2122 | `0x26B320` | `0x567170` (EAX) | `0x64230` (tail jmp) | |
| 337 | 11623 | `0x2B7CD0` | `0x572980` (EBX) | `0xFC3D0` | |
| 370 | 12043 | `0x2BB180` | `0x40E120` (ESI) | `0x134F80` | object in initialised `.data` |
| 498 | 13837 | `0x2CB2E0` | `0x60EA00` (ESI) | `0x1A9930` | |

The constructed object sits right next to that TU's constant block. For example, `0x54FF30` is at the end
of seg 109's cluster `0x54FEE0`–`0x54FF30`. This supports the claim that `.bss` is laid out per TU.

## Mapping TUs onto `.text` (stretch goal)

For each segment, the functions outside the XCU range that reference any address inside its destination
hull were collected from `build/map/datarefs.csv`, and the densest cluster (gap ≤ `0x3000`) was taken.
Most header constants are constant-folded by LTCG, so only **153 segments** have references. The cluster
starts then follow segment order closely: **129 of 153 lie on one longest increasing subsequence**.

The outliers are segments whose globals are read program-wide (seg 52, 84, 96 and 112, with 59–266
referencing functions) and the tail group (below). The notes column marks them `[out of link order]`.
Together with the constructor anchors this confirms that **table order = link order = `.text` order of
the game's TUs**.

Selected anchors (segment: main referencing cluster):

```
51:2df00-2ea40   58:32ca0-35740   74:43350-43570   85:4b4d0-4fa10   99:54d90-56b30  101:58ad0-58f80
115:636d0-74c60  221:85f70-86e70  245:9fc20-a30d0 254:ae320-af380 270:b9620-ba6a0  284:c9870-ca8f0
301:d6670-e1f10  305:e9da0-ec920  313:f1320-f1410 314:f2010-f2220 345:102ca0-103950 357:116080-116cb0
365:12c530-12eba0 450:16d420-170100 465:17ee00-181900 517:1c6020-1c7ec0
```

Coarse map:

| Segments | Table entries | `.text` (approx.) | Character |
|---|---|---|---|
| 0 | 0 | from `0x11000` (ctor `0x15790`) | game/race object TU, first in link order |
| 1–107 | 1–1843 | `~0x15000`–`~0x5C400` | core/game TUs, mostly `H1 H2 H3 H5 H4` |
| 108–313 | 1844–11266 | `~0x5C400`–`~0xF1500` | **202 of the 216 H6 (HUD-layout) TUs**: front-end/HUD/UI code |
| 314–497 | 11267–13819 | `~0xF2000`–`~0x1A9000` | gameplay/back-end TUs again without H6 |
| 498–527 | 13820–13957 | `~0x1A9000`–`~0x1CEFC0` | last TUs, many tiny (`H1`, `H1 H2`) |

To get a TU's code range, interpolate between neighbouring anchored segments. Unanchored TUs fall between
the anchors around them.

## Confidence and caveats

- **High:** that TU boundaries exist where the prelude restarts. The evidence is the dense destination
  blocks, the zero cross-TU references, and the identical layout permutations for identical profiles.
  The count of **≈527** is solid to within a few percent.
- **Medium: the tail.** Entries 13936–13957 are 20 bare-H1 segments (a single `1/2³²` store each), and
  their destinations are consecutive *in ascending table order* (`0x752F44`–`0x752F74` and
  `0x754778`–`0x754798`). Functions `0x1C7710`/`0x1C7960`/`0x1C7EC0` access the region as arrays
  (`lea edx,[eax+0x752F60]`, stride 24). These could be one or a few TUs with several same-valued globals
  rather than 20 TUs, so the TU count could drop to about 508. Ascending order argues for separate TUs,
  since layout inside one TU is permuted. Flagged in the notes.
- **Medium: the header meanings.** H5 and H6 (screen and HUD layout) are clear from the arithmetic. The H2
  values are unidentified.
- **Not covered:** TUs without dynamic initialisers (C files, RenderWare, and `.cpp` files that include
  none of these headers) are invisible to this method.

## Use for matching

- Each TU's `.cpp` must include the H1–H7 headers in the order shown in `header_blocks`, and define its
  TU-local `const float`s in table order. The initialiser order and the `.CRT$XCU` contents then come out
  right by construction.
- `.bss` layout inside a TU follows the compiler's symbol order, not definition order. To reproduce it,
  the **names** of the header constants have to be right (the permutation is a fingerprint of them). The
  identical permutation per profile is a test oracle: once one TU's layout matches, all TUs with that
  profile match.
- For reproducing the ordering of `.text`, `.data` and `.bss`, the link order is the segment order.
