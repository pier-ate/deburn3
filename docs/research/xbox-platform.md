# Xbox platform notes (XDK 5849, XBE format, toolchain)

General notes for anyone working with original Xbox executables. Specifics of Burnout 3 are in
`game-architecture.md`.

## Disc image

A Redump-style full dump (7.8 GB) contains a video partition followed by the game's XDVDFS partition at
byte offset `0x18300000`. The XDVDFS volume descriptor is at partition offset `0x10000`: the magic
`MICROSOFT*XBOX*MEDIA`, then the root directory sector (u32) and its size (u32).

Directory entries form a binary tree of records:
- left child (u16) and right child (u16), measured in 4-byte units;
- start sector (u32) and size (u32);
- attributes (u8; `0x10` = directory);
- name length (u8), then the name.

`tools/xdvdfs.py` lists and extracts files.

Discs often carry `dashupdate.xbe` and `update.xbe`. These are Microsoft dashboard updaters, not game code.

## XBE header (as built by imagebld 1.00.5849.1)

- **Layout:** image header `0x184` bytes; certificate right after it (size `0x1EC`); section headers
  56 bytes each; library-version records 16 bytes each. The Microsoft logo bitmap is `0x2B2` bytes and
  identical in every title built with this version.
- **Entry point and kernel thunk address** are stored XOR'd:

  | | Entry key | Kernel-thunk key |
  |---|---|---|
  | retail | `0xA8FC57AB` | `0x5B6D40B6` |
  | debug | `0x94859D4B` | `0xEFB1F152` |

  `imagebld` writes debug keys. Microsoft's certification re-signing switches them to retail keys,
  writes the certificate timestamp and tail (online service ID, security flags, extra key), and adds the
  RSA signature.
- **Library version records:** each library's `flags` u16 holds a QFE number (low 13 bits) and an
  approval level (bits 13–14). Hotfix builds show up here. For example, Burnout 3's `XONLINES` is `0x2007`
  (QFE 7) while stock 5849 is `0x2001`. Records come from `.XBLD` sections in each library's objects.
- **imagebld options:**
  - `/LIMITMEM` sets init flag bit 2 (`0x4`); bit 0 (mount utility drive) is on by default.
  - The `/TEST*` options fill the certificate: title ID, name, region, ratings, media types, version,
    LAN key, signature key.
  - `/TITLEIMAGE` and `/DEFAULTSAVEIMAGE` take XPR0 files and become the `$$XTIMAGE` and `$$XSIMAGE`
    sections.

## Toolchain (XDK 5849, December 2003)

- **Tools:**
  - `xbox/bin/vc71/CL.Exe`: compiler 13.10.3077, the same build as Visual Studio .NET 2003 RTM.
  - `Link.Exe`: 7.10.3077.
  - `xbox/bin/imagebld.exe`: 1.00.5849.1.
- **The PE must be linked with `/SUBSYSTEM:XBOX`**, or imagebld rejects it (IM1012).
- **Sample project defaults** (`Release_LTCG|Xbox`):
  - Compiler: `/Ob1 /G6 /GF /Gy /arch:SSE /GL` with `RuntimeLibrary=4` (single-threaded CRT).
  - Linker: `/FIXED:NO /OPT:REF /OPT:ICF /LTCG`.
  - Libraries: `d3d8ltcg.lib` and `xgraphicsltcg.lib`.
- **Register conventions without LTCG.** VC7.1 gives a file's own `static` functions custom register
  conventions even without `/GL` (decompdecomp's LTCG detector measured 1 of 16 functions, 6%, in a non-LTCG
  XDK test program; an LTCG game had 48%). Only LTCG gives them to functions called across files. So an
  EAX/ESI/EDI/EBX parameter in non-LTCG code (RenderWare, the CRT, XDK libraries) is not evidence of LTCG by
  itself; a cross-file caller loading the register is (decompdecomp `src/decompnet/forks/convention.py`,
  `detect`, `THRESHOLD = 0.15`).
- **Unpacking the XDK without installing it:** `XDKSetup5849.exe` is a PE wrapper around a CAB, which
  7-Zip extracts. The wrapper reports a checksum error because its digital signatures were stripped;
  the CAB itself tests clean.

## Library sections

XDK libraries put their code in named sections, which imagebld keeps as separate XBE sections:
`XMV`, `DSOUND`, `WMADEC`, `XONLINE`, `XNET`, `D3D`, `XGRPH`, `XPP`, `DOLBY` and `XON_RD`.
The C runtime and LTCG'd code go into `.text`.

## Which XDK library code can be relinked from the stock libraries

`tools/libmatch.py` searches the XBE for each COFF section from the libraries, treating relocated
fields as wildcards. With `--data`, initialised data sections are included too.

| XBE section | Comes from | Matched by stock 5849 libs | Notes |
|---|---|---|---|
| `XMV` | `xmv.lib` (`XMV`, `XMV_RD`, `XMV_RW`, `XMV_URW` merged) | 100% | |
| `WMADEC` | `dsound.lib` | 99.9% | |
| `XPP` | `xapilib.lib` (USB peripheral drivers) | 99.5% | |
| `DSOUND` | `dsound.lib` | 99.3% | remainder: stubs under 8 bytes |
| `XNET` | `xonlines.lib` | 95.1% | QFE 7 vs QFE 1 |
| `XONLINE` | `xonlines.lib` | 91.6% | about 10.6 KB of changed functions |
| `XON_RD` | `xonlines.lib` | 74.6% | QFE |
| `D3D` | `d3d8ltcg.lib` | n/a | LTCG intermediate code; named by `tools/cilmatch.py` (below), not byte-matchable |
| `XGRPH` | `xgraphicsltcg.lib` (swizzler.obj, header.obj) | n/a | also CIL; named by `tools/cilmatch.py` |
| `DOLBY` | ? | 0.7% | not yet identified (DSP image?) |

So the stock libraries can be relinked as-is. For the hotfixed Live and voice libraries, each object
that contains a changed function has to be extracted from the XBE as a blob, because a COFF object is
linked as a unit.

Short DSOUND functions libmatch cannot place still carry their names in `dsound.lib`'s symbol table. Example
(esc238, address from takedawn/xboxrecomp's interrupt notes): 0x2F8CA1 is
`DirectSound::CMcpxAPU::ApuInterruptDpcRoutine` (`?ApuInterruptDpcRoutine@CMcpxAPU@DirectSound@@CGXPAU_KDPC@@PAX11@Z`,
mcpapu.obj), the 12-byte static DPC routine `mov ecx,[esp+8]` (DeferredContext = the CMcpxAPU) / `call 0x2F8C05`
(`ServiceApuInterruptDpc`) / `ret 0x10`. Per takedawn (only the DPC routine checked here), the APU interrupt path is 0x2F8DE5 -> 0x2F8CC8 -> 0x2F8644
(`HandleIdleVoice`, voice done); the DPC path 0x2F8CA1 -> 0x2F8C05 -> 0x2F8531 (`ServiceVoiceInterrupt`).

### QFE differences, measured (text-regions research)

After rematching (with libmatch's dedupe-by-name bug fixed), xapilib, xonlines, xvoice and libcmt code
is 98–100% matched. The only real `.text` change from QFEs is about 410 bytes in xvoice QFE4's
`localtalker.obj`: an allocated object grew from `0x58` to `0x94` bytes, which changes four functions.
xonlines QFE7 shows no `.text` change; its differences are in the XONLINE, XNET and XON_RD sections.

## Naming the CIL library sections (D3D, XGRPH): tools/cilmatch.py (esc16)

`d3d8ltcg.lib` and `xgraphicsltcg.lib` hold compiler IR, so there are no bytes to search for. The method
is to make the code exist first, then match fuzzily:

1. **Build.** The archive's first linker member lists every public symbol, C++ internals included
   (`?BlockOnTime@D3D@@YGXKK@Z`, `?LazySetState@D3D@@YGXXZ`, ...). Link a DLL with `/LTCG /DLL /NOENTRY
   /NODEFAULTLIB /FORCE:UNRESOLVED /OPT:NOICF` and one `/INCLUDE:` per symbol, with no object files.
   d3d8ltcg gives 734 functions. xgraphicsltcg needs two workarounds: the HLSL-compiler members want a
   PCH that isn't shipped (`C1083 ... pchxbox.pch`), so select members with `--members`; and
   `swizzler.obj` makes LINK crash with `LNK1000 Internal error during BuildImage` unless `libcmt.lib` is
   on the line to resolve `__SEH_prolog`/`__SEH_epilog`. The non-LTCG `xgraphics.lib` crashes the same way.
2. **Match.** Disassemble each function on both sides. Normalise each instruction: mask registers, drop
   branch targets, keep immediates and struct displacements below 0x10000, keep the memory access width
   (that is what separates `XGInternalSwizzler<E/G/K/_J>`), and mask absolute addresses. The score is
   0.45 x SequenceMatcher(tokens) + 0.25 x SequenceMatcher(mnemonics) + 0.30 x constant-multiset Jaccard,
   plus a bonus or penalty for callee agreement, assigned greedily one to one over 4 iterations.
3. **Order.** **The XBE keeps each library object's functions contiguous, in the same relative order as
   the forced-all DLL** (verified over all 246 D3D starts: resource, d3dbase, pshader, vshader, surface,
   buffer, drawprim, present, texture, pusher, ..., enum). Confident matches become anchors. Between two
   anchors, the XBE functions are aligned (monotone DP) to the unclaimed DLL functions of the same object.
   If the counts are equal they are paired in order: this names wrappers whose inlining differs, for
   example the `SetRenderState_MultiSample*` setters, which the game build doesn't inline but the
   forced-all build does.
4. **Hand checks.** These are in `config/cil/d3d_overrides.csv`. The render-state setters were confirmed
   through `D3D__RenderState` (base **0x35FB58**: `[152]`=0x35FDB8 MultiSampleAntiAlias, `[140]`=0x35FD88
   BackFillMode). `D3D__pDevice` is 0x35FB48.

Results (`build/d3dnames.csv`): **D3D 245 of 246 starts named (235 high, 9 medium, 1 low; the remaining
start is a jump table), XGRPH 32 of 32 (31 high, 1 medium).** 101 names agree with the XbSymbolDatabase
names in the Ghidra export. They disagree on one: 0x350EC0 is `D3D::SwapFirstFlip`, not
"D3D_VBlankHandler" (that name came from sp00nznet). Corrections to older guesses in symbols.csv:
0x351B50 is `D3D::BlockOnResource` (not D3DResource_BlockUntilNotBusy, which is 0x34CA00); 0x351490 is
`D3D::SetFence` (not KickOff, which is 0x351A30 `CDevice::KickOff`); 0x358FB0 is `D3D::LazySetState`;
0x352290 is `PixelJar::FindSurfaceWithinTexture`; 0x34FA80 is `D3D::CreateSurfaceOfTexture`; 0x3568C5 is
`CMiniport::DestroyTile`; and 0x360A7F is `XGRAPHICS::EncodeFormat`.

What game source must call (with `// HARNESS-LINK: d3d8ltcg.lib ...`, RULES 17). Internal `D3D::`
functions are never called by name. They show up in game code because LTCG inlined a d3d8 API into the
game function:
- 0x358FB0 `D3D::LazySetState`: inlined `D3DDevice_Begin()`. Begin never exists out of line in the XBE.
  See DrawSkids 0x3BA10 and 0x367C0.
- 0x351490 `D3D::SetFence`: inlined `D3DDevice_End()` (0x350320 when it's out of line) or
  `D3DDevice_InsertFence()`.
- 0x3518E0 `D3D::MakeRequestedSpace`: the push-buffer-full slow path of any inlined push writer
  (`D3DDevice_Begin`, `SetVertexData2f/4f/Color`, the `SetRenderState_*`/`SetTextureState_*` setters,
  `D3DDevice_MakeSpace`).
- 0x351770 `D3D::BlockOnTime`: inlined `D3DDevice_SetTile` (0x3D500), `D3DVertexBuffer_Lock` (0x3BFB0),
  `D3DDevice_BlockOnFence` or `D3DDevice_BlockUntilIdle`.

