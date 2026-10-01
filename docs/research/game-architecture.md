# Burnout 3: Takedown, code architecture notes

What is known about how the game's code is organised. Addresses are virtual addresses in the USA
`default.xbe` (SHA1 `2b25b18c…5d5c`). Identified symbols go in `config/symbols.csv`, which is the
machine-readable source of truth. This page explains the bigger picture.

## Build

- **Project:** `C:\work\B3\CG1Code\GameProjects\VisualStudio.NET\Burnout3\XboxExternal\Burnout3_External.exe`.
  "CG1Code" is presumably Criterion's shared codebase; "External" is presumably the retail
  configuration, as opposed to an internal or debug one.
- **Built** 2004-07-29 19:24 UTC; certified 2004-08-06.
- **Compiler:** VC 7.1 with `/GL` + `/LTCG` over the game **and RenderWare**; see `ltcg-matching.md`.
- **RenderWare:** 3.6, built from Criterion's own Perforce branch `//RenderWare/RW36Active/rwsdk/...`
  (67 file version strings survive).
- **Symbols:** none, and no RTTI. Code is C++ (methods with `this`) without exceptions.

## Memory map (`.text`)

Coarse picture; to be refined in Phase 2.

| Range | Contents (current belief) | Evidence |
|---|---|---|
| `0x11000`–`~0x1DA000` | game code (LTCG) | custom conventions throughout; game objects |
| `~0x1DB000`–`?` | RenderWare core (LTCG) | `RwEngineInit` at `0x1DB200`, `RwEngineOpen` at `0x1DD490` |
| `0x1CF843`… | XAPI functions (save signatures) | called from the save code at `0x185F0` |
| entry `0x1D2807` | XAPI or CRT startup | XBE entry point |
| `0x2442A0` | CRT `memcpy` | sp00nznet notes; jump-table arms are not separate functions |

## RenderWare source files present

There are 67 RenderWare `rcsid` strings (`@@(#)$Id: //RenderWare/RW36Active/rwsdk/<path>.c#<rev> $`) in
`.rdata`:
- 63 are contiguous at `0x36C397`–`0x36DB47`, near the start of `.rdata` and right after the kernel
  thunk table at `0x36B7C0`. They come in roughly link order: Xbox driver and core files first, then
  `src/pipe/p2`, then `world/` and the Xbox world pipelines.
- 4 binary-stream files (`batkbin`, `babinfrm`, `babincam`, `babintex`) are separate, at `0x374CE5`.

Covered: core (`src/`, `src/plcore`), the p2 pipeline, `world/`, and the Xbox driver
(`driver/xbox/*`, `os/xbox/osintf.c`, `world/pipe/p2/xbox/*`). No plugin (`rp*`) or toolkit (`rt*`)
files carry an rcsid string. Whether plugins like RpSkin and RpHAnim are linked has to be established
from code.

Puzzle: RenderWare's *code* starts late in `.text` (`RwEngineInit` at `0x1DB200`), but its *data* comes
first in `.rdata`. The order of LTCG data output may not follow code order; to be checked with
function→data cross-references from Ghidra.

## Global objects

Many systems are single global objects whose methods get `this` as a constant in a register
(`mov eax, 0x4A71A0 / call`).

| Address | What | Notes |
|---|---|---|
| `0x4D6170` | graphics manager | `Construct` at `0x3C8A0`: sets 640×480, then opens RenderWare via `0x3D690` (`this` in ESI) |
| `0x4A71A0` | race or game-state object (size > `0x2E220`) | methods `0x172D0`–`0x17390`; fields at `+0x2E1D0`…`+0x2E21C` (state machine: `mode == 5` → `state = 6`) |
| `0x4A4B90` | another manager; first byte is a flag tested by `0x172D0` | passed in ESI to `0x13EB0` during startup |
| `0x3FA604`… | array of 16-byte lock/claim records (`busy`, `owner`, `?`, `value`) | `TryAcquire` at `0x18BB0`; owner id global at `0x3FA644` |

## Startup sequence (`0x15C47` onward)

1. `0x11030`.
2. Graphics manager construct (`0x3C8A0` with `this` = `0x4D6170`), which calls `RwEngineInit(NULL, 1, 0x4000)`,
   `0x1DD310(0)`, `0x1ED200()` (game texture plugin attach?), then `RwEngineOpen`.
3. `0x13EB0` with ESI = `0x4A4B90`.

Boot media (from sp00nznet's runtime trace): `ovid\englis30.xmv` → `cri_rw30.xmv` → `Titles30.xmv` →
`tracks\_femain.rws` + `_FEMain.xmv` (the "Press START" screen).

## Save data

- **Layout:** the save object holds slots of `0xEA00` bytes starting at `+0x1C`. Each slot is:
  - `+0x0000`: version word, which must be `0x10`;
  - `+0x0000`–`+0xE80F`: `0x3A04` ints, summed by `0x185C0` (4 at a time);
  - `+0xE810`: the stored checksum;
  - `+0xE9EC`: a 20-byte XAPI signature over the first `0xE9EC` bytes.
- **Validator** `0x18510`: returns 2 when the version, checksum or signature is bad, and 1 or 0
  depending on a comparison with the object's first field.
- **Signature check** `0x185F0`: `XCalculateSignatureBegin` / `Update` / `End` (`0x1CF843`, `0x1CF857`,
  `0x1CF8A5`), then a 20-byte compare.

## Maths library

- **SSE vector type** (16-byte, `__m128`): `operator*(const CVec4&, float)` at `0x11610` (float in XMM0,
  result through EAX). There are also 64-byte matrix copies (`0x11AF0`, four `movaps`) and a vector
  copy (`0x116A0`).
- **MMX integer min/max helpers** at `0x114E0` and `0x11510`, built from `pcmpgtd`/`pand`/`pandn`/`por`
  and called 26 and 80 times.
- Lots of SSE overall (about 79k `movss`).

## Tuning data

`.rdata` holds a large set of readable tuning-parameter names, for example "Crash Escape Radius",
"Aftertouch Takedown BP" and "Burnout Lap Boost value (Boost units)". It also references
`../export/ValueDB/Sound/Crash.cfg`, which suggests a ValueDB parameter system. Useful for naming
the code that reads these values.
