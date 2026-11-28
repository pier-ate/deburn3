# `.text` region map: what every byte is

This page accounts for all of `.text` (`0x011000`–`0x2CC200`) in the USA `default.xbe` (SHA1 `2b25b18c…5d5c`).
It records which code is LTCG output (game, RenderWare and two third-party blocks), which comes from prebuilt XDK
libraries (down to the object file), and why some library code doesn't match the XDK 5849 `.lib` files.
The machine-readable version is **`build/map/text_regions.csv`**: 393 contiguous rows with no gaps or overlaps,
and columns `start_va,end_va,kind,library,object,confidence,evidence`.

It refines the "alignment tell" table in `game-architecture.md`. The headline corrections:

1. **The packed "island" at `0x6CDA8`–`0x6D41E` isn't an island.** The packed "functions" there are Ghidra
   fragments of one ordinary LTCG function, `0x6CC60`. There's no hand-written assembly or non-`/GL` file in
   the game range. Every packed function Ghidra reports between `0x11000` and `0x1CF05E` is a fragment.
2. **The "library" range `0x20F9AE`–`0x257580` holds 100 KB of LTCG code that is neither game code nor an XDK
   library:**
   - an **EA online-networking SDK** (DirtySock family; 94 KB, `0x210710`–`0x2276E9`);
   - a 4.6 KB **XHV voice wrapper** (`0x241FE0`–`0x243215`);
   - 1.3 KB of **RenderWare** that the linker placed after the CRT (`0x24D5A0`–`0x24DAD2`).
3. **The alignment tell holds both ways, with exceptions:**
   - LTCG code compiled for size is **packed**. `xgraphicsltcg.lib` (`XGRAPHCL`) code sits at `0x1CF05E` and
     in the `XGRPH` section.
   - Non-LTCG library code is **aligned** when its COFF section asks for 16-byte alignment: MASM objects in
     `libcmt`/`xapilib`, and the Intel-compiled codec objects in `xvoice`.
   - About 1 in 16 packed functions is 16-aligned by chance.
4. **Library code is almost fully matched (98–100 %).** The "unmatched xvoice" was mostly a `libmatch.py`
   limitation, not a QFE difference. The real QFE delta in `.text` is about 410 bytes in `xvoice`'s
   `localtalker.obj`.


> **Caveat (from [`ltcg-data-layout.md`](ltcg-data-layout.md)):** in an LTCG link, *all* LTCG code goes before every
> non-LTCG input in `.text`, and LTCG data after all non-LTCG data, whatever the command-line order. `/O2` without
> `/GL` also gives 16-byte `int3` alignment. Blocks interleaved with libraries in input order (RenderWare, the EA SDK,
> the voice wrapper, the RenderWare straggler) are therefore most likely non-`/GL` `/O2` code. Only `xgraphicsltcg`,
> which sits directly after the game code with register arguments, fits LTCG.

## Method

Inputs were the following:
- the Ghidra export `build/map/{functions,calls,datarefs}.csv`;
- `tools/libmatch.py` run over every release `.lib` in `sdk/xdk5849/XDK/xbox/lib`;
- a second matcher that fixes the deduplication bug described below;
- COFF section flags (alignment, COMDAT) read from each library member;
- disassembly with capstone.

The scratch scripts are in `build/agent_islands/` (untracked):

| Script | Job |
|---|---|
| `scan.py`, `verify_frag.py` | alignment runs, and the check that each packed function is a branch target of its aligned parent |
| `libmatch2.py` | matcher without name deduplication |
| `merge.py` | combines hit sets, preferring libraries the XBE actually links |
| `objinfo.py` | reads section alignment and COMDAT flags |
| `gen.py` | writes the CSV |

Artifacts excluded throughout:
- Ghidra `caseD_*` and `switchD_*` labels;
- `__break` labels (single `int3` bytes in padding, e.g. `0x60ED7`–`0x60F5F` and `0x200024`);
- mid-function splits;
- `jmp` thunks, which are classified separately.

## Region table

Sizes are in bytes. "Fns" is the Ghidra function count after removing artifacts. "Aligned" is how many of them
start on a 16-byte boundary.

| Start | End | Size | Kind | Contents | Fns / aligned | Evidence |
|---|---|---|---|---|---|---|
| `0x011000` | `0x1CF05E` | 1,826,910 | game | Criterion game code (LTCG) | 4,193 / 4,166 | `int3`-padded, 16-aligned, register conventions. The 27 packed entries are all fragments (see below). The first function, `0x11000`, is the compiler's *vector constructor iterator* (`??_H`), which `xvoice` also calls. |
| `0x1CF05E` | `0x1CF537` | 1,241 | lib | `xgraphicsltcg.lib` (`XGRAPHCL`) `xgmath.obj` | 9 / 0 | `XGVec3LengthSq` `0x1CF083`, `WithinEpsilon` `0x1CF0B3` and `XGMatrixMultiply` `0x1CF153` are byte-identical to `xgraphics.lib`. The other 6 have register arguments (LTCG regeneration). Packed, so size-optimised LTCG. |
| `0x1CF537` | `0x1D6AE1` | 30,122 | lib | `xapilib.lib`, about 50 objects (`xcalcsig` … `xapidlla`) | 194 / 15 | 99.8 % libmatch. Kernel import stubs are interleaved (`0x1CF95C`, `0x1CFF7A`). The two `dsound` adjustor thunks at `0x1D6AD1` (`wavexmo.obj`, `mcpapu.obj`) are shown in this range. |
| `0x1D6AE1` | `0x1D7012` | 1,329 | lib | `dsound.lib` `float.obj` (`prvAdaptTrigToSubframeConfig_XDS`, `prvInverseQuantizeLowRate_XDS`) | 2 / 0 | 100 % |
| `0x1D7012` | `0x1D7036` | 36 | lib | `xboxkrnl.lib` import stubs | 6 | `jmp [0x36B7C0…]`: XcSHAUpdate/Init/Final, ExQueryNonVolatileSetting, XcHMAC, DbgPrint |
| `0x1D7040` | `0x20F9AE` | 231,790 | rw | RenderWare 3.6 (`RW36Active`) core, plugins, toolkits and Xbox driver | 1,156 / 1,156 | No packed functions. The sub-block about `0x209FF0`–`0x20D0AB` drives DirectSound (91 calls into `DSOUND`, loads `d:\data\dsstdfx.bin`) and is called from game (e.g. `0x20A1B0`, `0x20BC00`–`0x20C2D0`). It's an audio layer of unknown authorship, also `/GL`. |
| `0x20F9AE` | `0x210710` | 3,426 | lib | `xonlines.lib` `xnet.obj` (`XNetGetEthernetLinkStatus`) and `xcontent.obj` (`Xcs*`/`Xcsp*` content signatures) | 19 / 0 | 99.8 % |
| `0x210710` | `0x2276E9` | 94,169 | lib (third-party, non-/GL: ea1) | **EA online SDK, DirtySock family** | 433 / 433 | See "LTCG code in the library range"; ea1 proved it non-/GL `/O2 /Ob1 /G6` (ltcg-matching.md "ea1: the EA online SDK is non-/GL code"). |

> **Correction:** the blocks called "LTCG" in this section (EA SDK, voice wrapper, RenderWare straggler) are most likely
> `/O2` code *without* `/GL`. Alignment comes from `/O2` either way, register-argument calls happen for `static` functions
> without `/GL` too, and LTCG code is always placed before all non-LTCG code. See `ltcg-data-layout.md` and `game-architecture.md`.
| `0x2276E9` | `0x241FE0` | 108,791 | lib | `xvoice.lib` part 1: speech codecs (`nci*`, `nelly*`, `*sc.obj`), voice fonts (`vfnt*`), Intel IPP 2001-08-07 FFT/DSP (`ps*.obj`) | 239 / 196 | 98.8 % after the fix (85.8 % with `libmatch.py`). Aligned because these sections are `ALIGN_16`. |
| `0x241FE0` | `0x243215` | 4,661 | unknown (LTCG) | XHV voice wrapper (title-side `ITitleXHVEngine`) | 43 / 43 | See "LTCG code in the library range". |
| `0x243215` | `0x24D2D7` | 41,154 | lib / asm | `libcmt.lib` (`sprintf` … `validate`), plus `libc.lib` `hooks.obj` (`terminate`, `0x24D1CF`) and `libcpmt` `xmbtowc` | 306 / 39 | 99.1 %. The aligned entries are mostly `ALIGN_16` sections: MASM objects (`memcpy`, `strlen`, `lldiv`, `chkstk`, `87*` …) and qsort's COMDATs. The rest are `ALIGN_4` sections, chance alignment or fragments (section 1). |
| `0x24D2D7` | `0x24D564` | 653 | lib / asm | `xapilib.lib` `cancelio.obj`, `muldiv.obj` (MASM, align 16), `process.obj` | 6 / 2 | 98.5 % |
| `0x24D564` | `0x24D594` | 48 | lib | `xboxkrnl.lib` import stubs | 8 | XcBlockCryptCBC, XcKeyTable, XcDESKeyParity, XcRC4Crypt, XcRC4Key, XcModExp, XcVerifyPKCS1Signature, RtlUnwind |
| `0x24D5A0` | `0x24DAD2` | 1,330 | rw (non-`/GL`, see correction) | RenderWare, placed out of line | 10 / 10 | Called only from RenderWare (see "LTCG code in the library range") |
| `0x24DAD2` | `0x257470` | 39,326 | lib | `xvoice.lib` part 2: XHV engine (`xhvengine`, `localtalker`, `remotetalker`, `networkqueue` …) and the WMA-voice decoder (`wms*`) | 282 / 12 | 98.7 %. The about 410 unmatched bytes are QFE 4 changes. |
| `0x257470` | `0x25757B` | 267 | asm | `libcmt.lib` `llshr.obj` (`__allshr`), `87ctran.obj`, `acos.obj` | 3 / 2 | 98 % |
| `0x257580` | `0x2CC1FD` | 478,333 | init | `.CRT$XCU` dynamic initialisers (13,959 entries at `0x3B2390`–`0x3BFDAC`) | 13,956 / 13,956 | Every one 16-aligned. The last one (`0x2CC1F0`) is missing from the Ghidra export. |
| `0x2CC1FD` | `0x2CC200` | 3 | — | zero fill | | |

Ranges not listed are `int3` padding: `0x1D7036`–`0x1D7040`, `0x24D594`–`0x24D5A0` and `0x25757B`–`0x257580`.

**Link-order picture.** Each LTCG block's `.data` falls in the same order as its code:
- the EA block uses `0x3C5DA0`–`0x3C5EB0` and `0x41CE74`–`0x41D15C`;
- `xvoice` part 1 follows;
- then the voice wrapper (`0x3C60C0`, `0x41D28C`–`0x41D298`);
- then the CRT (`0x3C64B0`…);
- then `xvoice` part 2 (`0x3C7060`, `0x420630`…).

So `.text` order follows input order, roughly:
1. game `.obj` files (LTCG);
2. `xgraphicsltcg`, `xapilib`, a little `dsound`, and `xboxkrnl` stubs;
3. RenderWare (LTCG);
4. `xonlines`;
5. the EA SDK (LTCG);
6. `xvoice`, part 1;
7. the voice wrapper (LTCG);
8. `libcmt`;
9. `xapilib` stragglers and `xboxkrnl` stubs;
10. a RenderWare straggler (LTCG);
11. `xvoice`, part 2;
12. `libcmt` stragglers;
13. initialisers.

The stragglers are what you'd expect from the linker's second library pass, when it resolves symbols that
earlier members referenced.

## 1. Functions whose alignment contradicts their region

### Packed functions in game code (`0x11000`–`0x1CF05E`): all fragments

Ghidra reports 27 non-artifact functions in this range that don't start on a 16-byte boundary. All are pieces of
an aligned parent. No `int3` precedes any of them, every one has 0 callers, and they fall into three groups.

- **Branch targets after the parent's `ret`** (cold or epilogue blocks: shared `mov eax,obj; call; pop edi; pop
  esi; …; ret N` tails). Each is the target of a `jcc`/`jmp`, or of a jump-table entry, inside the parent
  (verified with `verify_frag.py`):
  - `0x66852`, `0x672E4`, `0x67795`, `0x69562`, `0x695DE`, `0x69746`, `0x6CB7F`;
  - `0x6CDA8`, `0x6CDBB`, `0x6CDF6`, `0x6CE09`;
  - `0x93AAF`, `0x93ACB`, `0x93F00`¹, `0x93F1D`;
  - `0x9888B`, `0x988A7`, `0xA7686`, `0xA9369`, `0xA9385`, `0xB0125`, `0xB0141`.

  ¹ `0x93F00` is aligned only by chance. It's the tail of `0x93B60`.
- **Shrink-wrapped early exits.** The parent tests a flag and returns before its prologue, and Ghidra splits at
  the prologue:
  - `0x2D88D` (parent `0x2D880`: `je 0x2D88D; mov al,1; ret`);
  - `0xA3C5D` (parent `0xA3C40`, `jne 0xA3C5D`);
  - `0x168C9A` (parent `0x168BF0`).
- **Fall-through splits** in the middle of an instruction stream: `0x1476A` (parent `0x14760`), `0x1A13A` (`0x1A130`)
  and `0xC7AFA` (`0xC7AF0`). Each parent is `mov al,[global]; push ebx; xor ebx,ebx; cmp al,bl` and runs straight
  into the "function".

Fix these in Ghidra by merging each fragment into its parent. They aren't separate matching units.

### Packed functions in RenderWare (`0x1D7040`–`0x20F9AE`)

There are none. The only non-aligned entries are `__break` labels on `int3` padding (`0x200024`, `0x20002B`,
`0x2000AA`, `0x2000FF`, `0x20061B`).

### Aligned functions in library ranges

| Range | Aligned | Breakdown |
|---|---|---|
| XAPI area `0x1CF05E`–`0x1D7040` | 15 | 12 chance-aligned `xapilib` COMDATs (section alignment 1, no padding before them, e.g. `0x1CF610`, `0x1CFA80`, `0x1D13D0`, `0x1D18B0`). `0x1D6060` is a fragment inside `RtlFreeHeap`. `0x1CFF80` is `XGetAVPack` (8 bytes). `0x1D68C0` is `@RtlFindFirstSetRightMember@4` (`bsf eax,ecx; ret`) from MASM `bitmapa.obj`: its section is `ALIGN_16`, which is why `int3` padding precedes it. `0x1D7030` is a `DbgPrint` import stub. |
| `xonlines` `0x20F9AE`–`0x210710` | 0 | — |
| EA SDK, voice wrapper, RenderWare straggler | 486 | Genuine LTCG (see "LTCG code in the library range") |
| `xvoice` part 1 | 196 | 177 start a COMDAT whose section is `ALIGN_16`. `xvoice.lib` has 653 such COMDATs and 104 non-COMDAT `ALIGN_16` sections, in the speech-codec objects, the Fonix recogniser objects (`FNXSDet`, `Graph2Phon` …) and IPP's assembler members (`ps*as.obj`). 18 more are fragments of matched functions. |
| `libcmt` and `xapilib` straggler `0x243215`–`0x24D5A0` | 41 | 22 `ALIGN_16` (MASM: `memcpy` `0x2442A0`, `lldiv` `0x2445E0`, `strlen` `0x245B00`, `strcmp`, `strcat`, `chkstk` `0x244C10`, `MulDiv` `0x24D3D0`, `__CallSettingFrame` `0x24D210`, and qsort's `_shortsort` `0x243450`, which is an `ALIGN_16` COMDAT). 4 are `ALIGN_4` (e.g. `__ftol2` `0x244DF0`). 11 are chance-aligned. 4 are fragments. |
| `xvoice` part 2 and `libcmt` | 14 | 12 chance-aligned COMDATs, `__allshr` `0x257470` (`ALIGN_16`), and `__CIacos` `0x2574B0` (`ALIGN_4`) |

**Rule of thumb, refined.** A function preceded by `int3` padding that has no library match is LTCG.
A library-matched function can be aligned whenever its COFF section's `IMAGE_SCN_ALIGN_*` says so; check the
object rather than the address. And LTCG code isn't always aligned: `/O1`-style code stays packed. See the
`XGRPH` section (29 of 32 functions packed) and `xgmath` at `0x1CF05E`, compared with the `D3D` section
(`d3d8ltcg`, 191 of 222 aligned).

## 2. The "island" at `0x6CDA8`–`0x6D41E`

**Verdict: Ghidra fragmentation of normal LTCG game code.** It isn't MASM, it isn't a non-`/GL` file, and it
isn't a library object; no library has a hit anywhere in `0x6CC00`–`0x6D500`.

- **What's there.** `0x6CC60` is a single 0x415-byte function, followed by its jump tables at `0x6D078`–`0x6D0F4`
  and then `int3` padding up to `0x6D100`.
  - `0x6CDA8`, `0x6CDBB`, `0x6CDF6` and `0x6CE09` are targets of the `je` instructions at `0x6CD8C`, `0x6CD89`,
    `0x6CDDA` and `0x6CDD7`. Each is a `mov eax,obj; call; pop edi; pop esi; pop ebx; mov esp,ebp; pop ebp; ret 10h`
    tail.
  - `caseD_1a` at `0x6D41E` is a switch case inside the next aligned function, `0x6D360`.
  - The prologue `push ebp; mov ebp,esp; and esp,-8` is VC 7.1's aligned-stack frame, which is normal in this
    game.
- **What it does.** `0x6CC60` is a virtual method: `__thiscall`, 4 stack arguments, `ret 10h`. It is slot 1 of the
  vtable at `0x3AC150`.
  - The object is embedded at `+0x178` in a large global at `0x567170`. That global is built by `0x64230` (one
    constructor that stores about 55 vtable pointers, `0x3AC0F0`–`0x3AC1F0`, into sub-objects), called from the dynamic
    initialiser `0x26B320`. This looks like the front-end's collection of page or screen objects.
  - **Message 3 (reset):** clears the state at `+0xF4`, flags and three strings at `+0x24`, `+0x44` and `+0x64`.
    It then picks two RGB triplets from a 12-entry colour table at `0x3AC204`–`0x3AC232`, indexed by global
    `0x45B9BC`, and stores them at `+0xE4` and `+0xE7`. Finally it calls `0x8DCA0` with `0x564284`.
  - **Message 5:** sub-commands 1–0x22, through jump tables `0x6D078`/`0x6D094`, step a 0–3 state machine at
    `+0xF4`. Depending on the state it calls helpers on the global objects `0x564350`, `0x564284` and `0x564438`
    (`0x8F080`, `0x90C50`, `0x8E8D0`, `0x90EB0`, `0x8EEC0`, `0x91F10`, `0x92140`, `0x90FC0`). One path copies the
    strings at `+0x24` and `+0x44` into globals `0x5677B8` and `0x5677EA`, then posts a hashed event
    (`0xF8506BD2`/`0x94414018`) to `0x567170` through `0x146E0`.
- **Callers.** There are no direct calls; it's reached through the vtable.

## 3. LTCG code in the library range (`0x1CF05E`–`0x257580`)

### `0x210710`–`0x2276E9`: EA online SDK (DirtySock family), 94 KB

- **Shape:** 433 functions, all 16-aligned with `int3` padding, and not one `libmatch` hit against any XDK library.
- **Calls in:** 681 from game code.
- **Calls out:** the CRT (144), game (104: 42 to `0x1B9070` and 49 to `0x1B9050`, which allocate and free through the
  function pointers at `0x7593D4`/`0x7593D8`, the title-supplied memory hooks DirtySock requires
  (`DirtyMemAlloc`/`DirtyMemFree`); 13 to the getter `0x1B35F0`), `XONLINE` (52) and `XNET` (48) sections, `XPP` (3), RenderWare (14), and the voice wrapper's `0x243210`
  (22 calls; a 5-byte `jmp GetTickCount` that serves as the SDK's tick source).
- **Strings:**
  - `"BuddyApi: Doing %s Action"`;
  - ProtoSSL-style root certificates: `"Electronic Arts, Inc."`, `"Redwood City"`, `"California"`,
    `"OTG3 Certificate Authority"`;
  - lobby and buddy protocol tags: `GAMERTAG`, `PERS`, `SESS`, `ROOM`, `CHAN`, `RSRC`, `PRES`, `SUBJ`;
  - `"EA::CrossGame"`, `"%s-%s-%08x"`, `"RC4+MD5-V2"`, `"ru paranoid?"`, `"hello world"`;
  - an IP mask list, `"10.40.0.0 255.255.0.0 45410000,159.153.224.0 255.255.240.0 45410000"`.
- **Consequence for the build:** this is a `/GL` third-party static library. It has to be treated like
  RenderWare: extracted from the XBE, or decompiled. It can't be relinked from the XDK. In the CSV it is
  `kind=lib` with the library named explicitly as non-XDK.

### `0x241FE0`–`0x243215`: XHV voice wrapper, 4.6 KB

- **Shape:** 40 LTCG functions, plus 3 8-byte stubs and the `GetTickCount` jump.
- **Calls in:** game, 33 call sites (`0x2423E0`–`0x242770`).
- **Calls out:** into `xvoice` (`XHVEngineCreate@8` `0x24E265`, `XHVEngine_SetCallbackInterface`,
  `RegisterLocalTalker`, `UnregisterLocalTalker`, `SetProcessingMode`, `Release`), `XNET` (11) and RenderWare (6).
- **Vtable** at `0x373FF8`: `{0x242030, 0x241FE0, 0x2427C0, 0x2427D0, 0x2427C0, 0x2427E0}`. That is a 6-slot
  `ITitleXHVEngine` callback implementation; the last 4 slots are 8-byte "return 0" stubs.
  - `libmatch.py` "matches" those stubs to `xonlines` symbols only because the bytes coincide.
- **Data:** its globals (`0x3C60C0`, `0x41D28C`) sit between the `xvoice` and CRT data, so it's a separate `/GL`
  object linked after `xvoice` part 1.
- **Undecided:** whether it is Criterion code in a separate library or EA's voice module.

### `0x24D5A0`–`0x24DAD2`: RenderWare, placed out of line, 1.3 KB

- **Shape:** 10 LTCG functions.
- **Calls in:** only RenderWare: `0x1ED1E9`, `0x1ED999`, `0x1EDBE9`, `0x1F0F99`, `0x1F11D9` into `0x24D5A0`;
  `0x20E0E5` into `0x24D910`; `0x20E355` into `0x24DAA0`.
- **`0x24D5A0`:** walks a registry list (`+0x10` head; entry id at `+8`, next at `+0x30`), stores three callbacks at
  `+0xC`/`+0x10`/`+0x14`, and returns the entry's offset. That is `_rwPluginRegistryAddPluginStream`. Its callers
  pass registry `0x3C0DC0`, i.e. the `Rw*RegisterPluginStream` wrappers.
- **The rest:** bit-array helpers (`0x24D7E0`) and stream code that uses globals `0x4205E0`–`0x4205E8`.
- **Data:** shares `.data` `0x3C0848` with RenderWare.

### Not LTCG, despite `/GL`-style calling conventions: `0x1CF05E`–`0x1CF537`

The XBE's library table lists `XGRAPHCL`. `xgraphics.lib` is tagged `XGRAPHC`, so `XGRAPHCL` is the LTCG
variant, `xgraphicsltcg.lib`.

Its `xgmath.obj` functions sit packed between game code and XAPI:
- three are byte-identical to the non-LTCG build;
- the six unmatched ones take `this`/results in ECX/EAX/EBX, e.g. `0x1CF05E`: `fdiv [ebp+8]; fmul [ecx+8]; …;
  fstp [eax]`.

They're called from game code (`0x3C57F` → `0x1CF251`, `0x40BB1` → `0x1CF351`, `0x4054D` → `0x1CF3E4`;
`XGMatrixMultiply` has 13 game callers). The link should take them from `xgraphicsltcg.lib`. They're the reason
the tell needs the `/O1` caveat.

## 4. Unmatched library code

The baseline is `tools/libmatch.py --min 8` over every release library. The improved matcher adds hits from
`libmatch2.py --min 6` (no name deduplication, anchor ≥ 4). Byte percentages exclude `int3` padding.

| Region | Bytes | `libmatch.py` | Improved | Unmatched after fix | Why |
|---|---|---|---|---|---|
| `xgraphicsltcg` `xgmath` | 1,241 | 28.2 % | 28.2 % | 885 B | LTCG regeneration (custom conventions), not a version difference |
| `xapilib` | 30,122 | 99.6 % | 99.8 % | 46 B | stubs below threshold: `XPhysicalFree`/`GetSystemTimeAsFileTime` import stubs, `XGetAVPack` (8 B), `GetTickCount` (8 B), `0x1D4076` (6 B), `RtlFindFirstSetRightMember` (4 B) |
| `dsound` `float.obj` | 1,329 | 100 % | 100 % | 0 | — |
| `xonlines` (QFE 7) | 3,426 | 99.8 % | 99.8 % | 5 B | a 5-byte tail `jmp` |
| `xvoice` part 1 (QFE 4) | 108,791 | **85.8 %** | 98.8 % | 13 B | the 14 KB gap was a matcher bug, not a QFE |
| `libcmt` | 41,154 | 96.3 % | 99.1 % | 181 B | fully relocated stubs with no anchor (see below) |
| `xapilib` straggler | 653 | 98.5 % | 98.5 % | 0 | — |
| `xvoice` part 2 (QFE 4) | 39,326 | 98.5 % | 98.7 % | 486 B | about 410 B of real QFE 4 changes, plus tiny stubs |
| `libcmt` straggler | 267 | 98.1 % | 98.1 % | 0 | — |
| Kernel import stubs | 84 | 0 % | 0 % | 84 B | linker-generated, not object code |

What each cause covers:

1. **`libmatch.py` deduplicates by section name across the whole library** (`if name in seen_names: continue`),
   and names unnamed sections `".text#N"`. Two things are lost:
   - Statics that share a name across members. `xvoice` has 136 such names: IPP builds every routine twice, as
     `psffts.obj`/`psfftd.obj`, `psdfts.obj`/`psdftd.obj` and so on, and only the first gets tried. So
     `_crFFTinv_norm_8` (`0x22F8C8`, 752 B), `_createTabTwd_L2` (`0x234FF4`), `_cFftFwd_BlkStep` (`0x235AD4`)
     and others match with **zero byte differences** once deduplication is by body.
   - Every MASM object whose code is `.text#1` (`strchr.obj`, `87tran.obj` …) collides with the first such
     object.

   That accounts for about 14 KB of `xvoice` and about 1.1 KB of `libcmt`. **`tools/libmatch.py` should
   deduplicate on `(member, name)` or on the masked body.**
2. **No usable anchor.** Bodies that are almost all relocations have a longest fixed run under 4–6 bytes:
   - `__lockexit` `0x246DA9` (`push 8; call _lock; pop ecx; ret`);
   - `__cfltcvt_init` `0x244DA4`;
   - the x87 intrinsic stubs `mov edx,tbl; jmp disp` at `0x244E68`–`0x244E97`;
   - `__CxxSetUnhandledExceptionFilter` `0x24D2A2`.

   So are linker or ICF `jmp` stubs (`0x24DFE6`, `0x24DFFA`, `0x24E132`, `0x24E308`: `e9 rel32` COM forwarders in
   `xvoice`). Position identifies them; they need no extra work.
3. **QFE differences.** The XBE was linked with XVOICE **QFE 4** (flags `0x4004`) and XONLINES **QFE 7**
   (`0x2007`); our XDK libraries are QFE 1 (`0x4001`/`0x2001`).
   - **`xonlines` QFE 7:** no visible change in `.text`. Any changes would be in the `XONLINE`/`XNET` sections,
     which match at 91.6 % and 94.5 %.
   - **`xvoice` QFE 4:** in `.text` the change is confined to `localtalker.obj`, where `CMicrophoneProxy` grew:
     - `CLocalTalker::InitializeInactiveMode` at `0x24FA0E` allocates `0x94` bytes instead of `0x58`;
     - the `CMicrophoneProxy` constructor at `0x24F678` now builds an array through
       `vector constructor iterator` (`0x11000`);
     - `0x24F6F1` and `0x24F2D3` also changed (the latter is the shutdown path).

     That's about 410 bytes. The other 98.7 % of `xvoice` is identical to QFE 1.

   **Matching consequence:** `xvoice.lib` from XDK 5849 QFE 1 won't reproduce `localtalker.obj`. Either find the
   QFE 4 library, or link a patched object or extracted bytes for those four functions.
4. **Unknown libraries.** Inside the library ranges there are none: every packed byte is attributed. The EA SDK,
   the voice wrapper and the RenderWare straggler are the only non-XDK code there, and they're LTCG.

### COMDAT folding with the game

- `xvoice` calls `0x11000`, which is the game's copy of the compiler's `??_H` *vector constructor iterator*.
  `xvoice`'s own COMDAT copy was discarded, so `0x11000` is the first function in `.text`.
- `xvoice` and the EA SDK call `0x2276E9` (`??_I`, *vector destructor iterator*). That one is packed and comes
  from a library object.

A rebuild has to keep the same COMDAT selection order: game objects before libraries.

## Open questions

- Who wrote the DirectSound layer at about `0x209FF0`–`0x20D0AB` inside the RenderWare block? Candidates are
  Criterion's own audio code and a RenderWare audio toolkit. The game calls it directly, and it uses
  `dsstdfx.bin`.
- Is the voice wrapper (`0x241FE0`) game code or part of the EA SDK? The answer decides whether it gets
  decompiled or extracted.
- The source of the QFE 4 `xvoice.lib` and the QFE 7 `xonlines.lib`. `xonlines` changes would show up in the
  `XONLINE`/`XNET` sections, not `.text`.
