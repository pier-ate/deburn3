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
  - (q32x) `/TESTSERVICE:PROD` writes 0 as the certificate's online service (`+0x1D4`), as the retail file has; the default is `PART`, `GSRV` is the third.
- **The debug path** (q32x) is the full path of the `/IN` file, also when a relative one is given; its file name stands a second time in UTF-16. Behind the
  library list come the UTF-16 name, the path and the logo, each at a multiple of 4, so six header fields follow from the path's length.
- **`.XTLID` needs the map** (q32x): `/MAP:` or `<name>.map` beside the `/IN` file. Its first line must hold the PE file's name, else the section is missing
  without a warning. Rows of one address stand in the map's order.
- **`pe_base`** (q32x) is 0x11000 less the size of the PE file's headers (`SizeOfHeaders`), `pe_size_image` its `SizeOfImage`, with the parts imagebld drops.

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

### Facts from the library links (q20x, 2026-12-26)

- **`xnetp.obj` is another version too.** Every function of ours is in the XBE unchanged, and one more: 0x33BDD4, eleven bytes, `mov ecx, [g_pXn 0x41CC8C]; jmp 0x33F13A`
  (into ip.obj), called by logon.obj at 0x31F98F. So eleven object files differ from our XDK's: xvoice localtalker and ten of xonlines (logon, presence, messaging, storul,
  msasn1, kerberos, ip, ipqos, sockudp, xnetp).
- **`.XTLID`** is a list of (API number, address): the high half of the number is the library (1 xapilib, 3 xonlines, 4 xonlines' network part, 7 and 8 voice, 0xB dsound).
  imagebld makes it from the functions in `default.map` and goes by the LIBRARY'S NAME there: a patched copy linked as `b3_xonlines.lib` has no rows.
- **Merge directives.** xapilib carries `/merge:.CRT=.data`, `.XAPI=.data`, `.XID=.XPP`, `.XPP*=XPP`; xmv, dsound, wmadec and xnet merge their `_RD`, `_RW`, `_URW` parts into the
  code section, so a constant of ip.obj (0x34BFF8) stands behind the code of XNET, not with ip's code. COFF section names above eight characters (`DSOUND_RD`, `.XPPRDATA`) are in
  the string table (`/3587`).
- **Twins in dsound.lib and xvoice.lib.** Many API functions are equal byte for byte except for the call: `IDirectSoundBuffer_SetVolume` / `_SetMixBinVolumes` (0x2F5658 is the
  second), `XHVEngine_RegisterRemoteTalker` / `_UnregisterRemoteTalker` (0x24E020 is the second), `SubmitIncomingVoicePacket` / `SetMixBinMapping` 0x24E060 / `SetPlaybackPriority`
  0x24E084. A name from the bytes alone is a guess there; `tools/libplace.py` follows the calls.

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

## Audio formats on the disc (PC port agent 5, 2026-11-24)

Measured on the USA disc with build/agent_port5/asfinfo.py and awdinfo.py (scratch tools); the port's readers
are port/audio/wma.cpp and, the game's own, src/renderware/audio/core/rwawavedictread.c (docs/research/pc-port.md "Audio").
- **XACT wave banks (`.xwb`)**, version 3 (`WBND`, version 3): header `{magic, version, 5 x (offset, length)}`
  = bank data at 0x28 (0x28 bytes: flags, entry count, 16-byte name, entry stride 0x18, ..., alignment 0x800),
  the entry table at 0x50, (no names), the wave data at 0x800. Entry (0x18 bytes): `{flags/duration, format,
  offset, length, loop start, loop length}`; format bits = tag (2 bits; 0 PCM, 1 Xbox ADPCM, 2 WMA), channels
  (3 bits), sample rate (26 bits), bits per sample (top bit). Every bank on the disc is tag 2: each entry is a
  complete **ASF file with WMA version 2 audio** (format tag 0x161). `_EATrax0/1.xwb` (22 + 21 songs): 44.1 kHz
  stereo, 160 kbit/s, 7468-byte ASF packets, block align 7431, one payload per packet (`82 00 00 08 5D ..`);
  `ovid\movie.xwb` (34 movie soundtracks), `E_DJGEN.xwb` / `E_DJUS.xwb` (DJ speech, 48 kHz stereo) the same codec.
  The game does not use XACT to play them: `CAudioStream` (src/cg1/audio/audiostream.cpp) reads the bank header
  and entry table itself, streams the entry through a 256 KB ring and decodes it with the XDK's
  `WmaCreateInMemoryDecoderEx` (WMADEC section) onto a DirectSound stream (16-bit PCM, 32 packets of 8 KB).
- **RenderWare Audio wave dictionaries (`sound\*.awd`)**: chunk 0x809; header `{id, swap flag, dictionary size
  (0x1000/0x2000), root offset 0x2C, 0, wave data size, UUID}`; the dictionary is a pointer-relocated object graph
  (root, list nodes `{prev, next, wave}`, waves of 0x58 bytes with a source and a target format and a data
  offset), then the wave data. `fe.awd` (51 waves), `generic.awd` (45), `crash.awd`: **16-bit mono PCM** at 32 /
  24 / 22.05 kHz (not ADPCM: the sizes are not multiples of 36). Codec indices map through the table at 0x3C1584.
- **RenderWare Audio streams (`.rws`)** (PC port agent 9, 2026-11-24; reader src/renderware/audio/stream/,
  scratch parser build/agent_port9/rwsinfo.py): chunk 0x80D (the stream) holding chunk 0x80E (header) and chunk
  0x80F (data, at 0x800 in every file); each chunk = `{id, size, library version 0x1C020009}`. Header (offsets
  from its start, file 0x18): +0x20 segment count, +0x28 layer count, +0x50 the stream name (16 bytes); from
  +0x60: per segment 0x20 bytes (+0x18 data size, +0x1C data offset), per segment and layer the usable bytes
  (u32), segment UUIDs, segment names (16 bytes each, "Segment0"); per layer 0x28 bytes (+0x20 the layer's bytes
  per interleave block = 0x10000, +0x24 its offset in the block); per layer 0x30 bytes of format (+0x00 sample
  rate, +0x08 usable bytes, +0x0C bits, +0x0D channels, +0x1C codec UUID); layer UUIDs; layer names. The data
  interleaves the layers in 0x10000-byte blocks. **Every stream on the disc is 16-bit little-endian PCM**
  (codec UUID D01BD217-3587-4EED-B9D9-B8E86EA9B995), stereo, one segment: `tracks\_femain.rws` (title music,
  44.1 kHz, one layer, 44.2 s, looped), `tracks\crash1..20.rws` (32 kHz, two layers of 30.0 s: `aGenCrash0n`
  the normal mix and `zSloCrash0n` the slow-motion mix, played on two voices the game fades between),
  `Tracks\<region>\<track>\CRASH1/2.RWS` (the same two-layer form) and `CRASH3.RWS` (one layer, 32 kHz, 137 s:
  the Crash-mode music). `MUSIC.RWS` in the track folders is a 124-byte dummy wave dictionary ("_rdummy sound
  bank"). Checked by decoding: little-endian samples have a difference/level ratio of 0.17-0.81, byte-swapped
  ones 1.41 (white noise).
- **RenderWare Audio stream API** (0x1F9050..0x1F9710; the engine 0x200200..0x202610 runs a graph of RW Audio
  objects on the game's thread, once a frame, under the semaphore 0x76411C): the API posts commands into a block at stream+0x15C
  (+0 flags: 4 open, 8 request, 0x10 layer levels, 0x20 volume, 0x40 loop, 0x80 play state; +4 the requested
  play state, +8 the file descriptor, +0xC the request, +0x10 volume, +0x14 loop, +0x18.. layer levels). The
  state the game reads (RwStreamGetState = stream+0x234, computed by 0x200540 / 0x2004B0 / 0x200340): 9 idle
  (engine stage 6), 2 opening (stages 2-4), and with a file open (stage 5): requested stop (1) -> 3 (8 while
  stopping), requested prepare (3) -> 5 (4 while buffering), requested play (2) -> 6, 3 again once every voice
  played out (7 = a voice starved). Query blocks: RwStreamQuery `{segment, mode (3 = by index; 1 / 2 by name /
  UUID), out length, unit (1 = seconds as a float, 2 = sample frames), out layer count}`, RwStreamGetInfo
  `{out segment, mode, out position, unit}`, RwStreamSetPosition `{segment, mode, start position, unit}`,
  RwStreamGetVoice `{out voice, layer, 0}`, RwStreamSetVoiceLevel `{layer (-1 all), level}`; Rw1F9350's
  descriptor (12 dwords) has the file name at +0 and 1 (= by name) at +4. Rw20C280 returns a voice's +0xA4 (its
  wave), Rw1FA7D0 converts bytes of a wave format to sample frames.
- **XMV movies (`.xmv`)** (PC port agent 9; reader port/audio/ffmpeg/b3xmv.c): 109 files (`ovid\*.xmv` boot,
  credits, unlock and crash-heading movies, `tracks\_FEMain.xmv` the front-end background, `tracks\*.xmv` track
  previews), all version 4, **WMV2 video** (FFmpeg's wmv2 decoder decodes them cleanly: 640x480 boot movies, 640x352 the
  rest, 30 fps with gaps where frames repeat) and **no audio tracks** (the boot movies'
  soundtracks are `ovid\movie.xwb` entries). Layout: file header `{next packet size, this packet size, largest
  packet, "xobX", version, width, height, duration ms, u16 audio tracks, u16 pad, 12 bytes per audio track}`;
  each packet `{u32 next packet size (0 = last), u32 video header (bits 0-22 video bytes incl. 4 per audio
  track, 23-30 frame count, 31 = a 4-byte WMV2 configuration first), u32, u32 per audio track (bits 0-22
  bytes)}`, the video data, the audio data; each frame `{u32: bits 0-16 size / 4 - 1, bits 17-31 ms since the
  previous frame}` then the WMV2 bitstream stored as little-endian 32-bit words. The configuration bits (0 mspel,
  1 loop filter, 2 abt, 3 j-type, 4 top-left mv, 5 per-mb rl, 6-8 slices) are WMV2's extradata fields
  (bits 15..10, 9..7 big-endian). Decoder flags (XDK xmv.h): 1 XMVFLAG_UNSYNCHRONIZED_PLAYBACK, 2
  XMVFLAG_FULL_LOOP, 4 XMVFLAG_SYNC_ON_NEXT_VBLANK; CXmvMovie passes movie flag 2 -> 1 and movie flag 1 -> 2
  (`_FEMain.xmv`: loop, synchronised), and frames go into a D3DFMT_LIN_A8R8G8B8 texture surface.
- **Xbox ADPCM** (WAVE_FORMAT_XBOX_ADPCM 0x69): 36 bytes per channel per block (int16 first sample, step index,
  reserved byte, 32 bytes of nibbles interleaved per channel in 4-byte groups, low nibble first), 64 samples per
  channel: the header sample, then 63 nibbles (the last nibble is unused).

## DirectSound mix levels and the DSP effects image (PC port agent 10, 2026-11-25)

From the XDK 5849 headers (`DSound.h`) and its help (`XDK/doc/XboxSDK.chm`, decompiled with `hh -decompile` into
build/agent_port10/chm: "Audio Levels" best-practices chapter 7, SetHeadroom, SetMixBinHeadroom, "Setting
Individual Mixbin Destinations", "The Surround Experience"), and the game's RenderWare Audio device code
(build/decomp_rw/unassigned.c 0x20A540, 0x20BEB0, 0x20CA50, 0x20D0F0). The port's model: pc-port.md "Audio: the
Xbox mix".
- **Level equation**: true volume (mB) = mix-bin volume + 3D volume + SetVolume - voice headroom, then the mix
  bin's own headroom. **Voice headroom** (SetHeadroom, mB, 0..10000): default 600 for 2D buffers / streams
  (`DSBHEADROOM_DEFAULT_2D`), 0 for 3D and submix voices; "the HRTF processing applies the equivalent of 6-dB
  attenuation", so 2D and 3D voices balance. **Mix-bin headroom** (IDirectSound::SetMixBinHeadroom, in bits,
  0..7): default 1 (-6 dB) on every bin. So a full-scale voice peaks at -12 dBFS by default; the XDK recommends
  -12 dBFS peaks and -22..-26 dB RMS for dialogue. Volumes below -64 dB (`DSBVOLUME_HW_MIN`) are silent.
- **Mix bins** (`DSMIXBIN_*`): 0 FL, 1 FR, 2 centre, 3 LFE, 4 BL, 5 BR, 6..9 the 3D (crosstalk) bins, 10 the I3DL2
  send, 11..30 FX sends 0..19, 31 submix; a voice uses at most 8; a stereo voice's channels alternate over its bin
  list (left, right, left, ..). Default for mono / stereo: FL + FR.
- **Stereo downmix** (the MCP's own): the LFE is discarded; rear channels are "mixed with the front speakers at
  reduced volume" (stereo) or merged into a mono surround (Dolby Surround).
- **3D voices with `DSBCAPS_MUTE3DATMAXDISTANCE`**: RenderWare creates every 3D hardware voice with flags
  `CTRL3D | MUTE3DATMAXDISTANCE` (0x20010, 0x20BEB0: `-(is3D) & 0x20010` unless the handle is 2D, flag 0x1000000),
  so the original **does cull 3D sources at their max distance** (muted there and beyond). This game's voices all have that flag
  0x1000000: RenderWare computes their distance, pan and Doppler itself (0x1F7BC0, 0x20B8F0) and the rolloff is 0 there.
- **RenderWare's device** (0x20A540): DirectSoundCreate, DirectSoundUseLightHRTF, DownloadEffectsImage (0x20A3F0,
  with DSEFFECTIMAGELOC {I3DL2 index, crosstalk index} from the descriptor), the 2D / 3D voice headrooms as -mB of
  descriptor floats (+0x38 / +0x34; Burnout 3 passes 0.5 / 1.0 = 602 / 0 mB), SetDopplerFactor 1, the default
  I3DL2 listener (room -10000: silent) when +0x1C is set, then SetEffectData on the send effects listed in the
  descriptor's {effect, mix bin} pairs (+0x40..): offset 0x1C (B0) = +1.0 for the pairs at +0x40..+0x60, -1.0 for
  +0x68..+0x88, offsets 0x20..0x2C = 0. Voice handles (0x20CA50): flag 0x400000 = own headroom -mB(descriptor
  +0x10), 0x1000000 = 2D, 0x68000 = the streaming kinds (0x20000 without 0x8000 = a `DSBCAPS_FXIN` buffer reading
  GP mix bin descriptor +0x08). The per-frame update (0x20D0F0): SetVolume(mB(listener gain x 3D gain x gain x
  0.999369 + 0.00063)), 2D pan as linear mix-bin volumes (L = 1 - pan for pan > 0, R = 1 + pan for pan < 0), the
  path levels on non-speaker bins, RenderWare bin -> DS bin through the table at 0x3C3D88 (RW 1..6 = FL, FR, BL,
  BR, C, LFE; 7 = I3DL2; 8.. = FX sends 0..), and for stereo / mono speakers 2D voices' rear bins fold onto the
  front (4 -> 0, 5 -> 1). RwDspPushParam 0x20A1B0 is SetEffectData(effect = +0, offset = +4, data, size, deferred);
  AudioSetI3DL2Listener 0x20A200 copies the 12-dword DSI3DL2LISTENER to device +0x34 for the next commit.
- **Effects image format** (dsstdfx.bin, B3XboxFx.bin; parser build/agent_port10/fximage.py): code and state
  blocks from 0x818, then `{effect count, total scratch, count x DSEFFECTMAP {code offset, code size, state offset,
  state size, Y offset, Y size, scratch offset, scratch size}}` and a trailer. The code is not plain DSP56300
  words (the image and the XDK's `bin/*.scr` hold the same bytes, a few relocated); the states are 24-bit values
  in dwords: +0 scratch base, +4 scratch size, +8 Y base, +0xC Y size, +0x10 output mode (2 = mix, 0 = overwrite:
  FX_MIXOUTPUT), +0x14.. inputs, outputs, parameters. DSP addresses: VP mix bin n = 0x1400 + 0x20 n, GP mix bin n
  = 0xC00 + 0x20 n, others GP temporaries. The XDK's `Source/DSound/dsp/ini/*state.ini` name the parameters
  (iir2: B0 B1 B2 A1 A2, stored halved: y = 2 (B0 x + ..)).
- **B3XboxFx.bin** (24,332 bytes, 22 effects): 0 splitter (zeroes temporaries), 1 / 2 Criterion's engine filter
  (code 0x214, state 0x5C; in VP bin 0x11 / 0x12, out GP bin 0x11 / 0x12), 3 rate converter (FX send 15 -> temp),
  4..14 IIR2 sends: 4..8 read FX bins 0x19, 0xD, 0xE, 0xF, 0x10, 9..13 read 0x13..0x17, into FL, FR, BL, BR, FC;
  14 reads 0x18 into the LFE with coefficients that make it exactly unity (B0 0.5, B1 -0.645, B2 0.276, A1 0.645,
  A2 -0.276, halved), 15 splitter (temp -> centre), 16 the I3DL2 reverb (reverb24k.scr; input VP bin 11 = FX
  send 0, outputs FL FR BL BR + temporaries), 17 crosstalk (VP 3D bins -> FL FR BL BR), 18..21 rate converters
  (FX sends 16..19 -> GP bins, the headset voices). The I3DL2 index is 0x10 and the crosstalk index 0x11, as the
  game's descriptor says.

