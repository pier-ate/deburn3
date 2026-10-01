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
| `D3D` | `d3d8ltcg.lib` | n/a | LTCG intermediate code; only comparable after a real `/LTCG` link |
| `DOLBY` | ? | 0.7% | not yet identified (DSP image?) |

So the stock libraries can be relinked as-is. For the hotfixed Live and voice libraries, each object
that contains a changed function has to be extracted from the XBE as a blob, because a COFF object is
linked as a unit.

### QFE differences, measured (text-regions research)

After rematching (with libmatch's dedupe-by-name bug fixed), xapilib, xonlines, xvoice and libcmt code
is 98–100% matched. The only real `.text` change from QFEs is about 410 bytes in xvoice QFE4's
`localtalker.obj`: an allocated object grew from `0x58` to `0x94` bytes, which changes four functions.
xonlines QFE7 shows no `.text` change; its differences are in the XONLINE, XNET and XON_RD sections.
