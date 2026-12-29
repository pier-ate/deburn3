# MVP link: the first XBE built from `src/` (2026-10-06)

`python tools/mvplink.py` builds `build/mvp/default.xbe` from the decompiled game source, without `/FORCE`.
It is **not** byte-identical and not expected to be; it is the base the boot-and-fix loop iterates on. The
census that led here is `mvp-link-census.md`.

First result: 494 objects, 0 compile failures; final link `rc=0`, 0 unresolved, 0 duplicates; imagebld `rc=0`;
`default.xbe` 6,037,504 bytes (image size 0x605000; the original is 0x768200). Link time is about 30 s per pass
with `--relink`, about 2.5 min with the compile.

## How it works

1. **Compile** every `src/**/*.cpp` with the game flags (`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`), through
   `ltcgfull.compile_one` with its output directory redirected to `build/mvp/obj`. Files whose name starts with
   `_` are skipped: they are scratch variants that the permuter or agents drop into `src/`, for example
   `src/frontend/flow/_variant_15884_*.cpp`, which duplicated `OnMessage` definitions (LNK2005).
2. **Extract the code that has neither source nor a library** as relocatable COFF blobs, using the method of
   `tools/delink.py` (relocation sites zeroed, relocations against `_f_<va>` / `_d_<va>`). Regions come from
   `config/text_regions.csv`:
   - RenderWare `0x1D7036`–`0x20F9AE` and `0x24D594`–`0x24DAD2`;
   - the EA online SDK `0x210710`–`0x2276E9`;
   - the XHV voice wrapper `0x241FE0`–`0x243215`;
   - the whole original `.rdata` (minus the IAT) and `.data`, as two data blobs. These carry RenderWare's and
     EA's data, the game's vtables and the initialised tables.

   Each blob starts at its original address modulo 16 (code) or 32 (data), so `movaps` alignment survives.
   Blob symbols are defined on demand: every relocation target, plus every address that an alias needs.
   Rules applied to the original relocations (`build/map/relocs.csv`):
   - pointers into the `.CRT$XCU` initialiser bodies `0x25757B`–`0x2CC200` are zeroed. There are 13,962; the
     copy of the table is inert data, and our own initialisers run through the real CRT (`___xc_a`..`___xc_z`).
   - low-confidence relocations whose target is outside the blobs keep their raw bytes (5,389). Most are integers
     that look like addresses, such as the D3D render-state values `0x40005`, `0x30411` in RenderWare code, or
     `0x2D2D2D` ("---").
   - data dwords that point into an XDK section and aren't a known symbol start keep their raw bytes (17).
   - candidates that are data by context keep their raw bytes: vertex-shader microcode (round 36), and
     `Blobs.non_pointer_sites` (round 39). The latter covers packed 16-bit pairs, push-buffer words, bitrates,
     text, hashes and the embedded font textures. Text-shaped entries of pointer tables are relocated
     (`Blobs.text_rejected_pointers`). `blobs/kept_raw.csv` lists the kept sites; check a link with
     `tools/mvpdatadiff.py`.
   - references into D3D's state globals become relocations against the real library symbols with an in-place
     addend (163). See `LIB_DATA` in the tool. The table, with evidence:

     | Original VA | Size | Symbol | Evidence |
     |---|---|---|---|
     | `0x35FB48` | 4 | `D3D__pDevice` | `D3DDevice_BeginPush` `0x351C20` |
     | `0x35FB50` | 4 | `D3D__DirtyFlags` | read-OR-write in `D3DDevice_SetTextureStageStateNotInline` `0x355610` |
     | `0x35FB58` | 166×4 | `D3D__RenderState` | xbox-platform.md |
     | `0x35D498` | 4×32×4 | `D3D__TextureState` | `[ecx*4+0x35D498]` in `0x355610` |
3. **Link** the src objects, the blobs, `mvp_support.obj` (`MvpTrap`) and the XDK libraries the original lists
   (`xapilib libcmt libcpmt d3d8ltcg xgraphicsltcg dsound xmv xonlines xvoice xboxkrnl`). Flags:
   `/SUBSYSTEM:XBOX /NODEFAULTLIB /ENTRY:mainCRTStartup /LTCG /OPT:REF /FIXED:NO`. The entry point is the real
   `xapi0.obj` `mainCRTStartup`, which calls our `_main` (`0x156400`, `src/assets/main.cpp`). TLS
   (`__tls_used`) and the `.XBLD$V` library records come from the libraries.
   - Pass 1 adds `/FORCE:UNRESOLVED`, only to collect the unresolved list and a map. The map gives
     decompiled VA → decorated symbol, through `harness.find_targets` + `ltcgfull._pick`.
   - Pass 1 also uses `/OPT:NOREF`. With `/OPT:REF`, LTCG drops the decompiled functions that nothing in src
     calls, and they can't become alias targets.
   - Every unresolved symbol is then closed, in this order:
     1. **Alias** (`/ALTERNATENAME:<sym>=<target>`):
        - `blob-func`: a game declaration's address lies in an extracted region; the alias goes to
          `_f_<va>`.
        - `blob-data`: a data symbol's address is in `.rdata`/`.data`; the alias goes to `_d_<va>`, so the global
          carries the **original initialised bytes**.
        - `libhits`: the address is a library function. Names come from `build/d3dnames.csv`, then Ghidra's
          XbSymbolDatabase names in `build/map/functions.csv` resolved to the linked libraries' public symbols,
          then unambiguous `build/map/libhits.csv` byte matches, plus `MANUAL_LIB_NAMES` for six CRT entries
          found by disassembly (`_malloc` `0x24419D`, `_atoi` `0x243A41`, `_feof` `0x245642`, `__CIpow`
          `0x244E9C`, `_strchr` `0x243AD0`, `_strcat` `0x245C30`).
        - `src`: a blob points at a decompiled function.
        - `src-other-name`: a declared name whose address is a decompiled function defined under another name
          ("one function, two names").
        - `lib-data`: `g_pD3DDevice` → `_D3D__pDevice`.

        Addresses come from `config/symbols.csv`, from `// 0x...` comments on declarations (free functions and
        class members in `include/` and `src/`; data through `datadefs.data_address_map`, plus `extern`
        declarations inside a `LIB_DATA` range), and from the `C_vt_<va>` names of
        vtables.
     2. Otherwise a **trap stub** (functions), which goes to `traps.csv`.
     3. Otherwise **zero-filled storage** (data), which goes to `data_zero.csv`. Each symbol gets 16 KB, because
        the sizes are unknown.
   - The final pass runs without `/FORCE`. An alias whose target doesn't exist (for example the IPP FFT
     routines inside xvoice) becomes a trap in the next pass.
4. **imagebld** runs with the original certificate fields (`blobrelink.imagebld_args`, minus the `.XTLID`
   insert: imagebld generates it). imagebld writes **debug XOR keys** (entry `^0x94859D4B`, kernel thunk
   `^0xEFB1F152`). The tool also writes `default.retail.xbe` with the original's retail keys (`0xA8FC57AB` /
   `0x5B6D40B6`). `xbe_finalize.py` is not applied: the body differs, so the original signature can't apply.
   Neither file has a valid RSA signature.

Trap stub: `push offset "<decorated name>"; call _MvpTrap; int3`. `MvpTrap` sends `MVP trap: <name>` through
`OutputDebugStringA` and then runs `__debugbreak()` in a loop. The debugger output names the missing function
directly. `traps.csv` maps id → symbol → original VA, and records whether the reference came from `src` or from a
blob (`code`, `rdata`, `data`).

## What is stubbed (first run)

| | Count | Notes |
|---|---|---|
| Aliases | 2,393 | blob-data 1,638, libhits 299, blob-func 235, src 213, src-other-name 7, lib-data 1 |
| Traps, referenced from src | 558 | 239 have a known VA (undecompiled game functions), 319 have no address (names with no symbols.csv row or address comment: two-name cases, stand-in names, unwritten virtual slots) |
| Traps, referenced from blobs | 621 | 591 from `.rdata`: vtable/table slots of undecompiled game functions. 15 from extracted code: game functions `0x1D4C0`, `0x24B90`, `0x175A00`, `0x1B35F0`, `0x1B9050`, `0x1B9070`; xvoice internals `0x24DFE6`–`0x24E308`; XONLINE `0x31AB0B`; XNET `0x339511`; and `0x20000`, a false code relocation. The rest are stale library-data copies. |
| Zero-filled data | 54 | 36 game globals with no known address. RenderWare Xbox-driver globals `g_rwXbStageState`, `g_rwXbRenderStateList`, … (C names, no address). D3D-section data `0x35BE90`–`0x35BEB0` (used by the EA SDK; not D3D's public globals), XPP `0x362C60`/`0x362CE8`, `.data1` `0x773794`. |

## Known blockers and risks (runtime; the link itself is clean)

1. **Traps:** every call into a missing function stops the game with its name. This is the main
   iteration list.
2. **RenderWare globals that src names without an address** (`g_rwXb*`, `rwcore.h`) are zero-filled
   *separately* from the RenderWare blob's own copy, so game code and RenderWare see different state. Fix: find
   their VAs and add `// 0x...` comments or symbols.csv rows; the next run aliases them into the blob.
3. **Two copies of game globals that src defines.** Our definition is used by src. The original copy inside the
   `.data` blob is used by blob code and blob data (RenderWare/EA callbacks, tables that point at it). This only
   matters where blob code or data refers to game globals. It disappears when the data blobs are replaced by real
   data definitions (track 2).
4. **Calling conventions across the alias boundary.** A src function reached only from a blob (a table slot) or
   through a two-name alias is invisible to LTCG as address-taken, so it may get a custom register convention.
   The virtual methods checked use standard `thiscall` (`?OnMessage@C_vt_003AC10C` reads `[ebp+8]`, `this` in
   ECX), but this is not proven for every callback. Remedy if it bites: `/EXPORT` those symbols, as
   `ltcgfull.export_names` does.
5. **5,389 low-confidence data relocations keep their raw bytes.** Any that are real pointers still hold
   original-layout addresses.
6. Library data copies inside the `.data` blob (D3D/DSOUND/XNET tables) are stale duplicates. They are harmless
   unless something outside the libraries reads them; `D3D__*` state is already redirected.
7. **No valid signature.** This is not a blocker in xemu: the Complex 4627 BIOS doesn't check signatures, and
   `default.retail.xbe` loads (see below). `default.xbe` is debug-keyed, so a retail kernel would decode it to a
   wrong entry point.

## Boot in xemu (mvp_boot, 2026-10-06)

The command is `python tools/xemurun.py build/mvp/default.retail.xbe --timeout 100 --skip-traps`. It patches
the XISO with `tools/xisopatch.py`, runs xemu under its GDB stub and kills xemu afterwards
(docs/research/emulator.md).

- **The XBE loads.** The kernel accepts it, maps it and reaches `mainCRTStartup` about 1.5 s after power-on.
- The CRT runs the src static initialisers, and **`_main` is reached**.
- The first trap is in an initialiser: `??0CUVRect@@QAE@ABUCVec2@@00@Z`, from `_$E13` in vehicle/raceposition. The
  constructor is declared in `include/hud/hudwidget.h` but has no body and no address. MakeUVRect `0x4D990`
  takes its arguments in a different order, so it is not an alias.
- In `main`, `CB3Game::Init` (0x15A60, decompiled) runs. It hits the traps `CStatusTable::V00` (no VA),
  `CGraphicsManager::Construct` 0x3C8A0, `CNetSession::Func_FC420` 0xFC420, `CB3World::Construct` 0x1A9C50
  and `CFeFade::Func_63050` (no VA). With `--skip-traps` they are skipped.
- **The first crash** is a #PF writing to `0x140`, in `InitPoolView2D` (0x1C17F0). The backtrace is
  `InitSpriteView` (0x1C6660) ← `CB3Game::Init` ← `main`. Cause: a semantic bug in the decompiled
  `InitSpriteView` (`src/cg1/render2d/batch2d.cpp`). It passes `rest + nodeBytes` as the root address.
  The original passes `poolEnd + nodeBytes`: at 0x1C66B0 the `[esp+0x20]` read follows the callee-pops call
  to `CPool::Init` 0x1BEF30, so it addresses the slot that 0x1C6692 filled with `poolEnd` (`[esp+0x28]` before
  the call), not the `rest` spill. This is a decompiled-code fix; it was not made here.

Tooling fixes made during the boot work (all in `tools/mvplink.py`):
- **Pass 1 links with `/OPT:NOREF`.** LTCG had dropped decompiled functions that nothing in src references
  directly, for example vtable slots that only the `.rdata` blob reaches, and two-name declarations. They were
  missing from the pass-1 map, so `src_va` did not know them, and every reference to them became a trap.
  - With NOREF: traps 1,229 → 708 (blob-referenced 621 → 163), `src` aliases 213 → 672, `src-other-name`
    16 → 70.
  - The final pass still uses `/OPT:REF`.
- **Class-member address comments are read.** `decl_function_addresses` reads lines such as
  `    void Init();   // 0x00015A60` inside `struct X { ... }` as `X::Init`; there are 2,061 of them. On their own
  they turned 9 traps into `src-other-name` aliases, for example `CGameObjStartup::Init` → `CB3Game::Init`.
  The rest give their traps a VA.
- **`LIB_DATA` gains the D3D push-buffer globals.** `main` writes 0x360A00 = 0x200000 and 0x3609FC = 0x80000.
  This is `Direct3D_SetPushBufferSize(PushBufferSize, KickOffSize)` inlined, and the targets are
  `D3D::CDevice::m_PushBufferSize` / `m_PushSegmentSize` (`?m_PushBufferSize@CDevice@D3D@@2KA`,
  `?m_PushSegmentSize@CDevice@D3D@@2KA`).
  - These were zero-filled game storage before, so D3D would have ignored main's sizes.
  - mvplink now maps `extern` declarations with an address comment inside a `LIB_DATA` range
    (`g_heapSize360A00`, `g_heapSize3609FC` in `src/assets/main.cpp`).

## Iterating

- **Replace a trap with a real body:** write the function in `src/`. The next `mvplink.py` run sees the symbol
  defined, and the trap disappears from `traps.csv`. For a trap listed with a VA but referenced under a
  different name, add the address comment or symbols.csv row instead; the tool then aliases it.
- **Replace zero data:** give the declaration an address comment (alias into the original bytes), or define it
  in `src/` (track 2).
- **More library data or names:** extend `LIB_DATA` / `MANUAL_LIB_NAMES` in the tool.
- `--relink` skips the compile. `--zero-data` disables the blob-data aliasing, to test the src data definitions
  alone.

## Facts learned on the way

- `/ALTERNATENAME:a=b` resolves `a` to `b` for LTCG objects too, both functions and data. The tool also emits
  `/INCLUDE:b` for library targets, so that a library member is pulled even when nothing else references it. This
  is a precaution: it was not measured separately. Library names must be **public** symbols of the archive (the tool
  reads each `.lib`'s first linker member). Byte matches against internal routines (xvoice's IPP `_cFFT_2`,
  `_rFFT_2`, ...) fail as aliases.
- With `/SUBSYSTEM:XBOX` the section alignment limit is 32. A COFF section that asks for 64 fails with
  `LNK1164: section alignment (64) greater than /ALIGN value`.
- The linker prints unresolved C++ symbols as `"demangled" (decorated)`. Parse the parenthesised name.
- imagebld writes debug XOR keys by default (see above).

## Boot loop (mvp_loop, 2026-10-07)

The boot now gets through `CB3Game::Init` and most of `LoadStep`: Global.txd, the text banks, the vehicle and
track lists, PrgData.bin, the profile and the records all load. It stops in `CSoundMgr::Start`, where the RW
audio code calls `SetI3DL2Source` on a voice that has no I3DL2 settings. The full log is
`build/reports/mvp_loop.txt`.

Facts learned:
- **Hull globals must stay in the blob.** `g_game` (0x4A71A0) contains about 105 other declared globals, for
  example `g_loadQueue` at +0x7C3C and `g_fileDevice` at +0x7BFC. If src defines `g_game`, those names alias to
  the blob copies instead, which are separate storage, and loading stalls. mvplink compiles with `/DB3_MVP`, and
  `gameobj.cpp` only declares `g_game` under it. `g_screenMgr` is probably another hull.
- **Some low-confidence data relocations are real pointers.** `relocs.py` marks pointers that no code
  references as low confidence. That includes the vtable pointers of statically initialised `.data` objects,
  for example `g_saveFlow` 0x3F9BA0 → 0x3AAE44. mvplink now relocates the ones that are 4-aligned, point into
  `.rdata`/`.data` and are not text-shaped (`plausible_data_ptr`).
- **xemurun's `--skip-traps` stack accounting:**
  - The pop size for member functions comes from the decoration: access letter, cv letter, then convention
    (static members have no cv letter). Before the fix, every skipped virtual (`UAE`) trap left 16 bytes on the
    stack.
  - For `_f_<va>` traps the pop size comes from the original's first `ret N`.
- **Placeholder names resolve to their address:** `Func_<hex>`, `g_<x><HEX6>` and `vtbl_<hex>`. Declarations
  inside `extern "C" {` blocks are read as well.

## Round 5 (mvp_loop5, 2026-10-07): first visible pixels

- **Src-defined globals with dynamic initialisers.** datadefs emits plain `.bss` definitions (`float g_feBackgroundWidth;`)
  for globals whose original value came from a dropped `.CRT$XCU` body (0x2A2340: `movss xmm0,[0x3B1F00]`
  (640.0); `movss [0x56FD58],xmm0`). `xcu_overlay` only patches the `.data` blob copies, so these stayed 0.
  - Symptom: the full-screen movie quad had width 0 (all x = 0 in the DrawVerticesUP vertices), so the screen was black.
  - Fix: `xcu_src_init_obj()` generates `mvp_xcusrc.obj`, an initialiser in `.CRT$XCY` (after the src XCU
    entries, before `___xc_z`) that stores the xcu_snapshot values into the src-defined storage (53 globals,
    90 dwords). Address-like values are skipped.
  - Two traps, both hit:
    - Bound each store by **our** symbol's size (the gap to the next public symbol in our map). The
      original's gap to the next known global covers undeclared neighbours. Without the bound, the stores
      spilled into other src globals and broke CStateMachine::Init.
    - The `.CRT$XCY` section must carry the CRT's `.CRT$XC*` flags (`Coff.DATA`). With `RDATA` the linker
      put it outside `___xc_a..___xc_z`, so it never ran.
  - The faithful src fix is to write the initialisers (`float g_feBackgroundWidth = <640 constant>;`) in the owning TUs.
    That is a merge item for datadefs.
- **g_menuFlow is a hull** (0x567170). g_netEventSink (0x567174) is its `m_current`, and g_netEventArg
  (0x567178) is its `m_context`.
  - With a src-defined g_menuFlow, every `g_netEventSink->OnEvent(...)` read a never-set blob copy. So the
    front end never received the per-frame message 4 (gameobj.cpp), and never received the screen-result
    message 5 (CFeObject::Func_636D0 0x63929).
  - Under B3_MVP, menuflow.cpp now only declares g_menuFlow and constructs it in place. It also guards
    g_netEventArg, g_fe_567820 and g_fe_567822.

## Boot loop round 6 (mvp_loop6, 2026-10-07): Criterion movie, intro FMV, title screen

The build now plays the EA GAMES movie, the Criterion movie and the 60 s intro FMV, and shows the title screen with
its background movie, frame and "Press START to continue" (build/xemurun/055349_173.png). Facts learned:
- **Func_60570 (0x60570) registers the front-end widgets.** It was a skipped trap, so every widget had layer 0 and
  `g_feWidgets` (0x557A58) was empty. CFeFade::Reset (0x63670) then released no widget, and the fader's black
  full-screen rect from Open(3) leaked in layer 0 after the movie 1 Close. It was drawn after the movie quad of every
  later movie: every later screen was black. A run of `node -> next` dumps of the layer-0 used list found it
  (original: only the camera node; ours: camera, then the black SetupRect node).
- **Src-defined globals must keep the original alignment mod 16.** `g_widgetMgr` (0x54FF30) landed 8 mod 16 when
  src-defined; the widget Inits store CVec4 members with `movaps` (#GP in CB3ConnectionAnimationComponent::Init). `__declspec(align(16))`
  on the definition had no effect under /LTCG here. It is now a B3_MVP blob hull (placement-new, like g_menuFlow).
- **mvplink bit-op heuristic vs jump tables.** `bitop_imm_sites` decoded the jump table at 0x2080D0 as
  `and byte ptr cs:[eax], 0` and kept its first entry raw; the RW-audio update (0x207F70) jumped to 0x20802E in
  our layout (#PF at the title screen). Jump-table sites are now skipped, and the imm32 must not start the instruction.
- **XNet start-up stall.** Our build waits about 45 s in CXnNic::NicInit (XnInit from XNetStartup, called by the
  DirtySock socket create 0x214CD0 with the same arguments as the original); the original passes in under a second.
  Not solved; it delays every run (the title screen appears at ~135 s instead of ~80 s).

## Boot loop round 7 (mvp_loop7, 2026-10-07): clean title screen, START accepted

The title screen now looks like the original's (ours: build/xemurun/063113_206.png; original: 062841_89.png): the
two italic top lines, the copyright line, the logo, the banner, the blue arc and the grid. Pressing START (xemurun
`--keys`) starts the transition to SELECT OPTION. That screen's content is missing (traps, below). Facts learned:
- **Wrong callees that passed as MATCH.** Draw2DTextA, CFeSprite::SetImage and DrawHelpBox called or stored the
  wrong function. The harness masks addresses, so it can't see this (ltcg-matching.md "Callee identity"). New
  check: `tools/mvpcallcheck.py`.
- **Multi-line declarations lost their address.** `decl_function_addresses` read only one-line declarations.
  `void Draw2DPoly(...,
 const CVec2 *uvs);   // 0x001C7710` became a trap (it is now joined across lines).
  Draw2DPoly and Draw2DTexturedStrip are one function: the alias is src-other-name.
- **src-defined .bss globals and the snapshot initialiser.** xcu_src_init_obj now also takes non-zero snapshot
  bytes of src-defined .bss globals that xcu_store_sites does not list. Before _main only the XCU bodies write
  .bss. No change in this build (53 globals / 91 dwords before and after); it is a safety net.
- **Drafts (B3_MVP only):** FeTitleBackDraw 0xC7FF0 (the title backdrop: banner strip, two gradient lines, the arc
  texture g_carSlots+0x650 as a 4+3 point strip) and CB3HelpBarComponent::Slot0 0xCA8F0 (the help box per-frame
  update).
- **After START** the popup screen traps: CB3MessageBoxComponent::Func_D0890 0xD0890 (0x4DF, popup text, from
  CPopupView::Start), CFeSpriteDef::SetupFlagBox 0xF24A0 (0xD0, sets the draw callback 0xF2570, 0x435), Slot0 of
  CB3PromptsComponent 0xD5180 (0x934, per frame) and FeTextDrawA 0xF7C20 (0x84B, per frame). The "Change"/"Confirm"
  help bar is drawn at the top edge, and the old title's EA line stays on screen.

## Boot loop round 10 (mvp_loop10, 2026-10-07): main menu complete, SINGLE EVENT reached
- The main menu now matches the original (items, selection bar with its arrows, scrolling help line, Change /
  Select bar) and navigates with the d-pad: CB3VSelectComponent::Setup 0xF0EA0 and Slot0 0xF1410, SetHelp 0xCA090
  (the old #if 0 body under B3_MVP), FeHelpLayoutLine 0xC9B00.
- **Trap skip = infinite loop.** DrawHelpBox (0xC9990) loops until FeHelpLayoutLine has advanced past the box;
  the skipped trap returned 0 and the game hung in the menu (run r7). A trap in a loop condition is not a no-op.
- **src statics with a dynamic initialiser.** `s_helpScale` 0x407300 is (0, 1/28) in the image but (1/608, 1/28)
  after .CRT$XCU in the original (xcu_snapshot.bin). Our static had x = 0, so the help text never advanced (a
  second hang, run r8). The xcu overlay only covers globals it can name; check the snapshot for statics.
- Draw callbacks written: DrawTextSpriteCb 0xF8B90 (+ its strip builder 0xF86A0; the red gradient titles) and
  DrawFeTextSprite 0xF9CE0 (the box sprite: fill, drop shadow, bevelled edges). Both were per-frame traps.
- Then SINGLE EVENT / SELECT MODE renders like the original (C_vt_003ABE1C::Slot0 0x76740); RACE leads to the
  event set-up screen C_vt_003ABF1C::Start 0x8C920 and the car pick state C_vt_003AC1B8::OnMessage 0x66490.

## Round 11 (mvp_loop11, 2026-10-07): two copies of one object

- **Interior globals.** `g_feLobbyCursor` (0x55609E) is `g_widgetMgr.m_w60C0.m_slotB` (g_widgetMgr 0x54FF30
  + 0x616E). `src/frontend/widgetmgr.cpp` also defined it as its own `signed char` (a datadefs definition), so
  the car-show code that writes the widget's field (Init/Open set it to -1) and the code that reads
  `g_feLobbyCursor` (FeLobbyCursorHasVariants 0xBDF90, EntityMgrSetLobbyCursor's caller FeLoaderSlot3 0x14D20)
  used different bytes. The reader saw 0 instead of -1, indexed show car 0 (no model yet) and faulted on
  `[model+0x60]` (r3, `cr2=0x60` at FeLobbyCursorHasVariants+0x21).
  - Fix (B3_MVP only): `carpictures.h` defines `g_feLobbyCursor` as `*(signed char *)((char *)&g_widgetMgr + 0x616E)`;
    the separate definition is compiled out. The faithful fix is to use the member everywhere (merge item).
  - The same happens when a declaration at an interior address is aliased to the `.data` blob (blob-data alias).
    `mvplink.interior_aliases()` writes `build/mvp/interior_aliases.csv` (symbol, original VA, container,
    offset) after every link. Sizes come from the gap to the next symbol of our map, so small globals are
    over-estimated (g_fovMin, g_reverbRoomApplied): read the list as candidates. Big containers (g_widgetMgr,
    g_game, g_screenMgr) had no other entries in round 11.
  - Superseded in round 42: `interior_pairs()` sizes containers with `sizeof`, and `redirect_interiors()` fixes
    the real rows in the link itself.

## Round 12 (mvp_loop12, 2026-10-07): car selectable, event start, race loading screen
- The profile unlock passes (Profile_1C340/1D4C0/1DBB0 = 0x1C340/0x1D4C0/0x1DBB0) were traps: every car showed locked.
  Writing them exposed a NONMATCHING-draft bug in CB3Game::LoadStep (0x15F10): `Relocate(p)` relocated
  Data/PrgData.bin (the vehicle database, g_vehicleDb = g_game+0x2AE48) against `this` instead of the file's own
  address, so db->groups pointed into g_game (found with `--watch 0x83dde804`: CRelocSet::Relocate wrote 0x36a160).
- Blob vtable slots for close/stop were traps that skip-traps could not get past: 0x71F10 (C_vt_003AC044 slot 1),
  0x14D80 (CB3FrontEnd slot 4, the front end's Stop). The latter left the hint movie streaming and the guest died with
  KeBugCheck 0x7F (double fault) 0.3 s after the transition with no #PF report; bracketing with `--arm-after` +
  `--break` on the main-loop calls showed every main-thread call returning, which points at another thread.
- Furthest point: RACE -> car pick (cars unlocked) -> A -> "RACE TRAINING" first-time hint -> race loading screen
  ("HAVE YOU DRIVEN..."). The loader polls traps: CAudioGame1150::Func_14B600 (0xEAE bytes), EntityMgr_LoadTraffic
  0x1A13F0 (0x9F3), EntityMgr_LoadRaceFlow 0x167220 (0x1B9), in that order (with `--trap-ret NAME=1` for each).

## Round 13 (mvp_loop13, 2026-10-07): race load steps, entity list, car physics set-up
- The race loader now gets past the camera-clip step (EntityMgr_LoadRaceFlow 0x167220, a KfsLoadStep driver for
  Data\Intro.kfs / Data\After.kfs into the CLock 0x3F9D14 block at 0x47A134), loads the player car's model and its
  vehicle sound bank, and reaches the track-collision queries. Still skipped with `--trap-ret ...=1`: the audio bank step
  CAudioGame1150::Func_14B600 (0xEAE) and the traffic load EntityMgr_LoadTraffic 0x1A13F0 (0x8F8).
- **EntityMgr_StartRace 0x1AACB0 fills the live entity list** (+0x12B79C count, +0x12B7A8 pointers). While it was a trap the
  list stayed empty, so no car was ever loaded or updated; writing it exposed the car-load chain (CB3PlayerCar slot 0).
- **src-other-name aliases with a different signature are call-convention bugs.** `Func_1318F0Part(fx, m, parts)` (stdcall)
  was aliased to `SCarPartFx::Func_1318F0(def, damage)` (thiscall); the car model load faulted in PartProbeExtents
  (cr2 0x1068). Fixed at the call site under B3_MVP. A signature-diff list of all 79 such aliases is in the round-13 report.
- **Boot traps that set pointers:** Func_122500 (car body first-time set-up, sets car+0x200 = &g_rumbleHead) was a skipped
  boot trap; the first write-through in 0x109270 at race load faulted. Found with `--watch 0x67EC90` on the original.
- xemurun: cdecl (`YA`/member `A`) traps pop 0 regardless of their parameter types (function-pointer parameters stopped
  the skip with "stopped at trap", WalkQuantMeshSphere 0x1B2940).

## Round 15 (mvp_loop15, 2026-10-08): menus to the race, race frame loop, LOAD PROFILE fixed
- **Route:** `build/agent_mvploop15/r1.keys` (NEW PROFILE route on the pinned HDD: intro A presses at LoadMovie
  +1.5..+7.5 s only, so none spill past the title; title +6 START, +18 down 0.15 s, +24 A = NEW PROFILE) reaches the
  main menu at ~126 s every time; SINGLE EVENT keys then start the race load (r2-r5).
- **LOAD PROFILE loop (14b open bug):** a draft bug, not a save-flow bug. 0x68980's result-0x30 arm indexes a byte table
  (0x68C44, states 1..8 = `0 1 2 0 0 2 2 0`) into a 3-entry jump table (0x68C38: none, delete, none); only state 2
  restarts the load. The 14b draft read states 2/6/7. The device-poll state C_vt_003AADFC (0x21D60) sends NOTIFY 0
  every frame while the device is idle (the original does too), which became 0x30 in state 6 after LoadGame.
  With the fix the screen shows "Load successful / CONTINUE" (build/xemurun/231738_162.png).
- Save flows, for the record: g_saveFlow 0x3F9BA0 states (table 0x3850A8, offsets from the machine): +0x18 Reset
  C_vt_003AAE44, +0x30 Load AAE40, +0x50 Saving AAE24, +0x68 Delete AAE20 (0x22B30), +0x88 Idle AAE1C.
  g_saveFlowMaster 0x3F9A30 (table 0x384F68): +0x18 idle AAE18, +0x30 device poll AADFC (0x21D60), +0x50 find saves
  AADF8 (0x21EB0), +0x70 slot writer AADF4 (0x22040), +0x90 slot reader AADF0 (0x222C0), +0xB0 AADEC (0x22520).
- **Zero-filled data with a known address.** `g_engineLayerCfg` (0x3EC108) had its address only in the comment above
  the declaration, so mvplink zero-filled it; CEngineLayers::Load looked up sound id 0 in the generic bank and the
  first race frame faulted in UpdateLayerGroup (`[null+8]`). datadefs reads header externs only as
  `// 0x00XXXXXX` on the declaration line, one declarator per line. Fixing 17 such declarations took zero-data
  48 -> 31.
- `CSpriteLayer::CreateNode` (no VA) is CGt2dFrame::AddChildAt 0x1C15A0 under a second name; a B3_MVP forwarder in
  hudcomponent.cpp replaces the trap (CB3HUDComponent::Init got a null root: #PF in SetFade).
- Furthest point: the race frame loop (CB3Game::Update: AI, car physics, entity updates, HUD) runs for ~13 s
  behind the "HAVE YOU DRIVEN..." loading screen, then faults in AILaneLength because CAIPlanner::UpdateTarget
  (0x175B10, 0x579 bytes) is a skipped trap.

## Round 16 (mvp_loop16, 2026-10-08): zero-fill report, race runs without faults
- **Address parser.** datadefs now reads any hex form on the declaration line (`0x3EC108`, `0x003EC108`) and
  multi-declarator lines with one address per declarator (`extern const char a[], b[], c[];  // 0x405AA0,
  0x4A3080, 0x405AA8`). An address only in the comment above is still not read (too ambiguous); the report
  prints it as a hint.
- **Zero-fill report** (`build/mvp/data_zero_report.txt`, printed by every mvplink):
  - A: unresolved externs that are zero-filled, with the declaration and any address near it;
  - B: globals that src *defines* without an initialiser while the original's .data has bytes there (drafts
    with `// TODO: initialised data` such as `CVec4 g_unitX;`, the CHullVec axes, g_skidLift, the car-arrow
    UVs). mvplink copies the original bytes in from a generated .CRT$XCY initialiser (`mvp_srcdata.obj`;
    original relocation sites become DIR32 relocations). A scalar's decoration limits the copy to its size, so
    the original's neighbours never land in our padding.
  - Map VAs are the PE's, not the XBE's (imagebld rebases), so read our bytes from `default.exe`.
- Zero-data 31 -> 14: g_blurSlotTable 0x4D6C90 (ResetBlurSlotTable's EAX at 0x2F2CF), g_netClock32 0x4D6B2C
  (0xFD41B), g_onlineMessages 0x3EB0D0, g_buddyLocales 0x3A78F0, g_feTextBox{Pos,Size,Align} (0xABDEB pushes),
  the seven RW Xbox state-cache arrays in rwcore.h. Left: g_d3dDirtyFlags/g_d3dVSConstShadow (D3D library data
  0x35D6A8/0x3609D8 with no library symbol yet), g_trafficLights (only the dropped `this` of QueueCars:
  harmless), 11 `_d_` references from the EA online SDK / XHV blobs into XDK sections (online only).
- **CAIPlanner::UpdateTarget 0x175B10** (CB3AITarget::Update) drafted for the MVP with the segment re-sync
  simplified (UpdateCurrentSegment 0x176290 is ~0x700 bytes and not drafted). The AILaneLength #PF is gone:
  the race frame loop ran from 337 s to the 540 s timeout (r1).
- **The loading screen** ("HAVE YOU PLAYED..." / "HAVE YOU DRIVEN...") stays because the race mode's per-frame
  state machine 0x26D30 (slot 2 of 0x3A9048/0x3A9770/0x3A9FB8, the tail of 0x3A9D50's V02, called by
  CB3OnePlayerStage::Update) was a trap: the mode never left its intro state 1, whose armed frame sets the menu flow to
  the in-race state 0x94413E497BA7576B and g_752D30. 0x26D30 is C_vt_003A99A8::V02 0x25050 without the
  car-part / V67 / AI-driver steps (same music jump table: old mode 4 is the special arm).
- Forwarders for second names of decompiled functions: CHudSprite::SetImage -> CFeSprite::SetImage 0x1C19A0,
  HudFlush -> Set2DMode 0x1C82E0, CHudView::Render -> CSpriteView::Render 0x1C67D0 (in eatrax.cpp: CFont clash),
  CGearbox::SelectGear = Select 0x121B50 returning the gear. CHudSprite::SetText 0xF68E0 is not decompiled.

## Round 17 (mvp_loop17, 2026-10-09): the race's 3D frame, off-screen target and composite
- **Why the loading picture stayed:** presents were fine (r3: RwCameraShowRaster and D3DDevice_Swap hit every race frame), but
  the race's 3D frame was a trap. CB3OnePlayerStage::Render -> CB3World::BeginFrame -> **EntityMgr_Prepare 0x1AE340** (per view:
  env set-up, 0x3FA20, RenderWater(view+1), PushRenderTarget(1), ReflectView, SetViewTransforms, restore target, Clear(z|stencil,
  colour too when g_loadingFrameDrawn 0x4D6B30), stream/cars/corona/lights/tags, blur, RwCameraEndUpdate, RestoreBackBuffer).
  Its draft was behind B3_ENTITYMGR_PREPARE_BODY with address-named stand-ins, so the MVP linked a trap.
- **The scene is drawn off-screen.** 0x3FA20 ends with SetRenderTarget(g_graphicsManager+0x890, [+0x868]); the scene goes there,
  and **0x3DA90** (at the end of Prepare, gm in EAX) restores the back buffer and draws one QUADLIST quad sampling +0x890
  (stage 0, 640x480 linear) and +0x8D8 (stage 1, 160x120) through the shaders at +0x494/+0x4A4, pixel constant 0 =
  (0,0,0,min(view+4 / 2, 1)), with RW's stage/render-state caches. Without it the back buffers keep the last FE image.
- MVP drafts in src/world/entitymgr.cpp (B3_MVP): Prepare with the real callee names, RenderRaceCars 0x1AAF00 (0x314F0 cull
  inlined), the 1P composite, SetVSConstant4/1 forwarders to d3d8ltcg's fastcall D3DDevice_SetVertexShaderConstant4/1.
  The presented frame is now our 3D view, but a static streaked grey image (build/xemurun/010821_647.png): the env set-up
  0x1891F0, lit stream 0x1AD7A0, CLightVolume::SetType 0x393C0 and the composite draft are the suspects.
- FlushFlareC (0x33740) jumped into data from RwXbDrawWithState -> RwXbFlushRenderStates on its first call (r1); left out.

## Round 18 (mvp_loop18, 2026-10-09): the track's lit stream, sky gradient and water
- **The "streaks" were the sky dome**, not the composite. 0x3DA90's 1P quad matches the original (runtime viewport
  gm+0x9B0/0x9B4/0x9B8 = 0/0/16, 640x480). A debug colour clear to purple every frame (`B3_MVP_DEBUG_CLEAR` in the
  Prepare draft, off by default) showed the streaks drawn live on a dome. The dome samples the sky-gradient effect
  target that **0x1891F0** renders each frame (PushEffectTarget, 64x32 2D picture from g_sunTexA 0x45BC10). As a trap
  it left that target holding stale FE memory, so the sky showed the FE picture magnified.
- The track was never drawn: **0x1AD7A0** (block cull, light chains, near mesh groups, water 0x1AD120) and
  **CLightVolume::SetType 0x393C0** (shaders/constants of every stream batch, jump table 0x39D34) were traps. Both are
  drafted, plus water 0x1AD120 and the chain half of 0x1ADD60.
- Result: a recognisable lakeside view (sky, mountains, lake with reflections; build/xemurun/020434_680.png). The light
  chains (DrawLightChainA 0x1AD510: the road and part of the dome) still draw nothing visible, though their section
  data is valid. The view is static, because the car's update (0x117870 -> 0x11BE50 physics step, ~0x5000 bytes of
  callees) traps.
- The original clears colour only on the first race frame (g_loadingFrameDrawn 0x4D6B30, also named g_feClearedFlag
  and g_feView4D6B30 in src). Any area the sky dome does not cover shows stale memory.

## Round 20 (mvp_loop20, 2026-10-09): the camera follows the car, the start countdown runs
- **Why the view was static:** EntityMgr_ResetPlayerFlow **0x1674B0** (CPlayerFlow's race start, called per flow by the
  entity manager at 0x1AA640) was a skipped trap. It points the eight camera-shot requests at the player's racer (AcquireSlot
  0x160690), wires m_states[0..19] (+0x2A0), starts the camera context at flow+0x250, makes it **g_viewCamera.m_target**
  (0x4D6268; player 2: 0x4D6308) and sets flow+0xC44 = 1. Without it CPlayerFlow::Tick 0x167940 returned at once and
  CViewCamera::Update 0x1C8A60 kept rendering the front end's car-show target. Draft in src/race/playerflow.cpp (B3_MVP). Run r1:
  frames 5-15 s apart differ (pngstat means 104.2 / 89.2 / 107.7) while the car drives through a junction.
- **ScoreUpdate 0x1935F0** (CB3Score::Update) is drafted in src/score/score.cpp (B3_MVP) and replaces round 19's stand-in:
  progress state +0x27C (0 grid, 1 rolling, 2 racing), start time +0x280 against g_worldTime 0x60EA20, race time +0xC,
  racer+0x179C 0 -> 1 with 0x1204C0 / CAIPlanner::Reset, GO -> g_playerFlows[racer+0x27D0].Notify(0x11, 0), HUD start
  states, laps, gates, boost bar, position/oncoming/drift/takedown scoring, air-time tracker, crash-breaker end. Five
  undecompiled detectors (0x194A80, 0x194EE0, 0x195490, 0x1959A0, 0x196940) are left out. r2: state 2 from 4.5 s.
- PlaceAt 0x162A90 (camera near-clip push, `#if 0` because a real definition costs Place 0x162A30's match) is compiled
  under B3_MVP only.
- Still trapping in the race flow: **0x168380** (0x653 bytes), the in-race flow state's OnMessage (rdata slot 0x3A9BD8),
  hit every frame from CPlayerFlow::Tick (message 4). It picks the camera sub-states (0x168360, Func_167CE0, 0x15B690);
  the view sits at road level, probably because of it.
- Tools: `mvplink.py --out DIR` (parallel links), xemurun `--arm-at` is safe under trap skipping (emulator.md), and a
  `--break`/`--arm-after` name that is not an exact map symbol is an error.

## Round 21 (mvp_loop21, 2026-10-09): full-speed runs, the in-race flow state
- `xemurun --silence-traps 20` (default) patches a trap stub hit 20 times into a native `mov eax,v; ret pop`: the race
  now runs at 0.96x real time under the stub (was ~0.06x). Use `--no-key-shots` with it (emulator.md).
- 0x168380, the OnMessage of the in-race flow state (vtable **0x3A9398**, not 0x3A9BD8 as round 20 guessed), is an MVP
  draft in src/race/incamerastate.cpp: enter picks sub-state 2/5 (Flow_PickSubState) unless it comes back from the crash
  state; update runs the post-takedown camera timeline (after 1.5 s: chase Setup + sub-state 1); notifies 7/8/9/A/B
  are view toggle, look back, takedown camera (9/0xB come from SModeSlot::Activate 0x27920, not from the race start).
- At full speed the player car is in free fall from the race start (speed +~20 m/s per s, +Y growing); the flow then
  sits in a crash camera (sub-state 0x12 of C_vt_003A94F4). Physics (round 22), not the camera flow.

## Round 25 (mvp_loop25, 2026-10-09): cars drawn, traffic update runs

- **Cars were invisible because DrawModelAtLod `0x303D0` did not exist.** DrawModel `0x18DE00` (vehiclemodel.cpp)
  called it for every car; the declaration had no address comment, so the trap had `va=?` and was silenced after 20
  hits. A B3_MVP draft at the end of `src/render/carmeshdraw.cpp` (all callees were already in src) draws the player
  car and the rivals, correctly depth-tested (build/agent_mvploop25 r1/r3). Lesson: for an invisible object, look up
  the draw function's callees in the run's trap list before suspecting data or render states.
- The draft forces the body draw's CULLMODE to 0 (`B3_MVP_CAR_CULL_WORKAROUND`, same winding issue as render/trackmesh's
  workaround) and omits the detached-part pool walk (0x71E690, 64 x 0x4E0, g_maskB bits: crash debris).
- Open: the player car draws near-black while rivals are bright; the original shows it bright red (gallery shot
  mvploop25 o2). Check SampleLight into car+0x6C and the blur constant c = 1 - block+0x370 * 0.6.
- Traffic: `TrafficUpdate_1A20F0` and the lane-car advance `0x19F1C0` are drafted (`src/world/trafficsystem.cpp`,
  B3_MVP), and SpawnOnLink `0x1A2B20` (an `#if 0` NONMATCHING body) is compiled for B3_MVP. No fault. Spawning now
  stops at the CB3TrafficVehicle::Setup trap `0x1A7210`, so no driver goes live. Still to draft for visible, moving
  traffic: Setup `0x1A7210`, the driver update `0x1A6B40` (+ `0x1A7600`, `0x1A7910`), `0x1A8640`, and the traffic
  render `0x1A4710` (`Mvp_RenderTraffic_1A4710`, called from EntityMgr_Prepare).

## Round 24 (mvp_loop24, 2026-10-09): no winding flip, camera equals the original
- **The light-chain "winding flip" is gone; B3_MVP_CULL_WORKAROUND is removed** (src/render/trackmesh.cpp; the
  `#ifdef` block stays, undefined). With culling on, the road, lane markings, shops and dome draw through the intro
  and the chase (build/agent_mvploop24 r2/r6; gallery shots mvploop24). At DrawLightChainA, our D3D's own state
  equals the original's: `D3D__RenderState[146]` FRONTFACE 0x901, `[147]` CULLMODE 0x900, and viewport gm+0x600 =
  {0,0,640,480,0,1}. The original's D3D state is at 0x35FB58 + 4*state (0x35FDA0/0x35FDA4); ours is
  `_D3D__RenderState`. The XDK's SetRenderState_CullMode 0x354A60 emits cull face = (cull != frontface) ? BACK :
  FRONT, and FrontFace 0x354AE0 re-runs it, so the order of the two calls does not matter. Round 19r measured the
  "flip" while the view still used the front end's car-show target (fixed in round 20). Re-test the car-body
  `B3_MVP_CAR_CULL_WORKAROUND` (round 25) the same way: it may be stale too.
- **The chase camera is where the original's is.** g_viewCamera.m_target (0x4D6268, +0x20 quat/pos) relative to the
  car (entity list 0x60EA00+0x12B7A8, [0]+0x40): the original sits +1.53 m up and 5.10 m behind, and ours is the same
  (o2/r3). In both builds the render eye (decoded from the gm+0x500 view at DrawLightChainA, eye = -t*R^T) is exactly
  m_target's position (o4/r5). Each race picks its intro shot itself (o2, o4 and round 22's o7 all differ), so intro
  framings can't be compared 1:1. The view looked "at road level" because of the low intro shot and no car on screen.
- Still open: a black, screen-aligned rectangle at the top right where the sky dome is missing; its size changes with
  the view (sky-dome sections in unloaded stream blocks? round 19r r7: near[0] blocks 3-8 null). After RT the car fell
  through the world in r3 (~375 s), which looks like a regression since round 22 r7.
- Tooling: **re-resolve every --dump address after each link.** A relink after one TU's edit moved the data by -0x40
  (`_D3D__RenderState`, `g_graphicsManager`). Two of my dumps read the wrong fields because they used the previous
  build's map. build/agent_mvploop24/va.py resolves names through xemurun's own Symbols class. At
  CViewCamera::Update, gm+0x500 holds a 2D matrix; dump the view block at a 3D draw (DrawLightChainA).

## Round 27 (mvp_loop27, 2026-10-09): body contact; the sky hole narrowed down
- **The car fell through the world because it drove through walls.** This was not a regression: no physics source
  changed after round 22. The round-19 stand-in for CVehicle::Func_11AEF0 (body contact) always reported no contact.
  Round 24 r3's car kept a straight line through a barrier at (5010,1740), where the original (round 24 o2, same
  start) turns along the road; ours then left the collision mesh and fell. `0x11AEF0` is now an MVP draft from the
  disassembly (src/vehicle/playercarphysics.cpp, B3_MVP):
  - it clips every contact triangle (+0x200), plus the car's own list +0x1590 (count +0x3A50) while racer+0x1920 == 0,
    against the body box with AddContactTriangle 0x11AC30;
  - flat hits give kind 1 (+0x198): point +0x160 at 1/3 of the box height, horizontal normal +0x170, push-out +0x130 by
    1.5x the smallest box overlap, speed loss when |dir . fwd| > 0.707, scrape friction +0x194 applied through +0x110
    or ApplyForceCapped 0x1206D0, and the crash test into 0x10DCA0;
  - wall-only hits give kind 2, with the impulse of 0x106720 stored in +0x194.

  r1: the car deflects where the original does, scrapes fences and guardrails and stays on the ground for 100 s of RT
  (gallery: mvploop27).
- **The "black rectangle" is a sky-dome wedge that is not drawn** (a purple per-frame debug clear shows through it;
  its left edge is a dome meridian). None of these explain it (each matches the original, or the change did not
  help):
  - the stream block table and visibility flags at DrawLightChainA (equal to the original's dword for dword; blocks
    3-8 are null in the original too);
  - the frustum gm+0x680 (consistent with the view in both builds when tested as RW planes, n.p - d);
  - FrustumTest 0x1B23F0;
  - the 0x1AD7A0 and 0x1ADD60 chain loops;
  - the scissor;
  - the composite's stage-1 source;
  - SetType kind 2.

  Next: count LightDraw calls per frame by chain (j, b) against the original at the grid. Note that SetType's kinds 1
  and 7 are separate jump-table targets in the original (0x394A8, 0x393E7), but the draft handles them as one case.
- `B3_MVP_NO_QUARTER_COPY` (Mvp_ViewComposite): the composite's stage 1 samples the full scene. The quarter-size
  blurred copy gm+0x8D8 comes from 0x3E520, which is still a trap (0x14F6 bytes of inline push-buffer code), so it
  was never rendered.

## Round 28 (mvp_loop28, 2026-10-09): the sky dome is complete
- **The missing sky wedge was half of the effect dome, not a stream light chain.** The sky dome is drawn by
  CEnvironment::DrawEffect 0x188E10 -> DrawEffectStrip 0x32580 (mode 1). It issues one LightDraw(5, 0x540,
  g_effectDrawArg) over the 33x8-vertex dome VB, centred on gm+0x660 and scaled by gm+0x670 - 1000. It draws after
  the stream with z-test on and z-write off, so the mountains stay in front of it.
  - BuildEffectDome 0x32020 (src/render/skydome.cpp) built all 1344 indices but copied only 0x540 bytes (672
    indices). 0x540 is the index count. The original copies 0x2A0 dwords = 0xA80 bytes (`rep movsd` at 0x323B6).
  - So rings 16-31 (half the dome, fixed in world space) drew from stale index memory. That is why the hole's edge
    was a meridian and its size followed the view.
  - Fixed to `sizeof(idx)`. This is a decomp correctness fix, not an MVP hack. Harness unchanged: render_004 3/5,
    2421 total.
  - r1: the round-27 grid view shows the full sky (gallery: mvploop28).
- SetType 0x393C0 kinds 1 and 7 (lead b) are already right in the draft. The two differ only in the pixel shader
  (+0x408/+0x40C) and kind 1's RS 0x3D = 4 (flags & 0x10).
- Rule: a memcpy size taken from the disassembly is a byte count. `rep movsd` with ecx = N copies 4N bytes.
- Still open: a thin black horizontal band across the far scenery while driving (round 24 (c)).

## Round 26 (mvp_loop26, 2026-10-09): environment cube, player car still chrome

- **`0x3FA20` is the environment cube render**, not a camera set-up. When `0x73A190|0x73A194` (CRaceState
  +0x0C/+0x10, non-zero in races) it saves the view block, renders six 128x128 faces of the probe at gm+0x9D0
  from racer+0x12B810 (+0.5 y) with the stream's cube pass `0x1ADA40`, the sky strips and the flare, then restores.
  The car body shader reflects that cube on stage 1 (`g_blurStageTex` 0x4D6C00 = gm+0xA90). Our MVP kept only the
  final SetRenderTarget, so the cube stayed black and the in-race player car read near-black. Both are now drafted
  under B3_MVP (`Mvp_SetupViewCamera_3FA20` in `src/render/viewrender.cpp`, `Mvp_RenderStreamCube_1ADA40` in
  `src/world/entitymgr.cpp`; the old path is kept under `B3_MVP_NO_ENV_CUBE`).
- Result: the car reflects the town but is **chrome** in the race behind view, while it is red with its livery in
  the pre-race flyby. Breakpoint dumps show every CPU-side input of the player-car draw matches the original (SH
  light, block fields, palette, tilt, LOD, pass byte, tune table, view block, DrawPart part records and the state
  textures). The reflection weight comes from GPU state the car path does not set; see build/reports/mvp_loop.txt
  ROUND 26 "next steps".
- `B3_MVP_CAR_CULL_WORKAROUND` is off: the original 0x900/0x901 culling is correct for cars, as round 24 found for
  the road.
- gm+0x660 (SetupModelBlur's vertex constant 0x6C) is the eye position, not a colour.

## Round 31 (mvp_loop31, 2026-10-09): the water band is the mask pass over depth-less scenery (open)

- **The depth state is not the cause.** At the water mask break (SetBlurPassStates `0x39D60`) these equal the
  original's:
  - render states 57..84 and 143..148 (ZFUNC LESSEQUAL, ZWRITE 1, ZENABLE 1, no stencil, CULL 0x900);
  - the bound target gm+0x890 and the depth device+0x68;
  - the viewport 0..640x0..480, z 0..1;
  - the projection (gm+0x540 == device+0xCA0, near 0.5, far ~10000).
- **What the mask pass is.** Its vertex shader (microcode `0x3EA338`, decoded by hand) writes `oPos.z = c100.x`.
  SetBlurPassStates puts 2^24 there, the far end of the D24 range. So with LESSEQUAL and ZWRITE 0 the mask only
  colours pixels whose depth is still at the clear value: water shows through holes in the depth buffer. The surface
  pass (SetTrailPassStates, VS `0x3EA4D0`) writes the real z (dp4 c0x72, then the c-38/c-37 viewport transform).
- **Pass test.** r5 used a TEMP purple clear every frame and switched the mask draws off in alternate windows.
  - Mask off: the near guard rail and the ground are intact, with no band and no purple.
  - Mask on: a white band over the rail (gallery: mvploop31).
  - The band also survives with the reflected groups off and with the surface pass off (r2b).
  So the scenery under the band, drawn earlier in `0x1AD7A0`, left no depth at those pixels.
- Next, ours vs the original:
  - the D3D ZWRITE (+0x100) at the first DrawLightChainA of a frame (suspect: RW's deferred render-state mirror
    out of sync with D3D, which drops a later `RwXbSetRenderState(0x40, 1)`);
  - the SetType `0x393C0` flags (bit 10 = no z write) seen per frame before the mask;
  - whether the original draws these objects after the water.
- Rules:
  - A water band over near scenery means that scenery left no depth.
  - A pass test needs a per-frame purple clear.
  - Log the mode windows with `--macro-then-break` plus `--dump`, not with `--sample`.

## Round 30 (mvp_loop30, 2026-10-09): the player car is red again

- **The chrome car body was a decomp bug in DrawPart `0x31AB0`, not race-only GPU state.** In the arm for parts
  with `mask & 0x300 == 0`, the original stores the paint/reflection weight with `movss [esp+0x30]` at `0x31C48`.
  The SetPixelShader argument push is still on the stack at that point (`add esp, 4` comes at `0x31C7E`), so the
  slot is esp+0x2C. That is `e.w`, the alpha of pixel-shader constant c14 (`0xE`, the environment colour
  g_environment+0x60). The weight is tune c[palette index] (0.1/0.35/0.7), or 0.5 when part f14 is set.
  Our source wrote it to a dead local (`g.x`), so c14.a was stack garbage. That garbage depended on the frame: by
  chance the car was red in the flyby, but chrome in the race (black before round 26's env cube).
- Fixed in `src/render/carmeshdraw.cpp` (`e.w = x`). Harness: no drift (2421). r1 shows the race car red with its
  xenier livery and a mild reflection, like the original (gallery: mvploop30).
- Rule: in an `and esp` frame, re-base each `[esp+N]` by the pushes still live at that instruction before naming
  the local.

## Round 29 (mvp_loop29, 2026-10-09): the black horizon band is the far lake
- **The black band is distant water.** Its reflection texture was never rendered, and it draws over nearer scenery.
  - How it was found: a purple per-frame clear left the band black, so something draws it black. A TEMP build then
    switched one pass off at a time, cycling every 300 frames (r3). The band disappeared only with the stream water
    `0x1AD120` off. StreamB, EntityMgr_RenderStream, fx, the dome and the near groups were each ruled out.
  - The water mask pass (SetBlurPassStates `0x39D60`) samples `m_blurTextures[1]` (gm+0x870, 128x128 R5G6B5) on
    stage 0 in screen space. That texture is only rendered in EntityMgr_Prepare. PushRenderTarget(1) `0x3C810` binds
    its surface (gm+0x87C+4). ReflectView then mirrors the view, and CEnvironment::DrawEffectsAndFlare `0x189040`
    draws the mirrored sky into the texture with DrawEffectStrip(6); mode 5 draws nothing. 0x189040 was `#if 0` (a
    trap), so the texture stayed black.
  - Fix: `src/world/environment.cpp` compiles DrawEffectsAndFlare under `#ifdef B3_MVP`. It stays out of the
    harness, where it regresses DrawEffect. The draft was checked against the disassembly. No drift (2421).
  - r5: the strip now reflects the sky (gallery: mvploop29).
- **Still open (the user's diagnosis): the far water draws ON TOP of nearer scenery** (fence posts, a sign pole;
  r5 645.png). The original's lakes are z-correct (o1 384.png). The z-buffer doesn't hide the water, so suspect the
  depth state during the water pass:
  - ZENABLE, ZFUNC or ZWRITEENABLE left wrong;
  - the bound depth surface (round 26's env-cube pass `Mvp_SetupViewCamera_3FA20` switches targets: does it restore
    the depth-stencil?);
  - the viewport's z range, or the VS z-scale constant c100.x = 2^24.

  Our 0x1AD120 draft and the water call in 0x1AD7A0 equal the disassembly.
- Next test (r6's command, which lost its xemu at boot): break at SetBlurPassStates `0x39D60` in both builds and dump
  these, ours vs the original:
  - D3D__RenderState [57] ZFUNC +0xE4, [64] ZWRITE +0x100, [143] ZENABLE / [144] STENCIL +0x23C. The original's array
    is at 0x35FB58; ours is `_D3D__RenderState`.
  - The device's bound target and depth: `*D3D__pDevice@0x1A04:2`, original 0x35FB48.
  - gm+0x600 (viewport).
- The "big fire sprites after a crash" (round 28's 617.png) are the out-of-bounds glowing border wall, which renders
  correctly. Not a bug; don't chase it.

## Round 32 (mvp_loop32, 2026-10-09): traffic drives and is drawn
- **No traffic driver ever went live in the race_start.keys event because its spawn path is RunLink `0x1A6070`.**
  That was a trap. Traffic spawns in one of two ways:
  - through `CRoadNode::StepLink` `0x1A5910` when g_trafficSystem+0x363B8 or +0x363B7 is set (round 25's path);
  - otherwise through UpdateRacerSection -> StepLaneSpan -> RunLink.
- MVP drafts under `#ifdef B3_MVP` in `src/traffic/trafficvehicle.cpp`, all checked against the disassembly:
  - RunLink;
  - CB3TrafficVehicle::Setup `0x1A7210`;
  - the driver update `0x1A6B40`;
  - place-on-lane `0x1A7600` (the trailer follow `0x1A8220` is omitted);
  - the drive step `0x1A7910`;
  - a reduced traffic render `Mvp_RenderTraffic_1A4710` `0x1A4710`. It keeps LOD, frustum, sort, SampleLight and
    DrawModelAtLod with the shared block g_trafficSystem+0x363C0. It omits the block-visibility table, wheel
    spin/steer (the wheels sit at their rest matrices), the car lights `0x187C70` and the traffic-light glows.
- **Measuring traffic: count the bits of the active-driver bitmap** g_trafficSystem+0x362E0 (original `0x649AC0`) at
  TrafficUpdate. Rivals can't be told from traffic by a glance at a screenshot.
  - The original has 9-11 drivers 25-32 s into the race.
  - Ours had 0 before this round and has 3-13 after it.
  - In r10, a driver's wheel-spin angle +0x128 integrates ~12 m/s along its lane.
  - Gallery (mvploop32): r6 376.png shows a civilian station wagon on the opposite carriageway; o2 90.png is the
    original for comparison.
- A new path brought a latent fault to life. With traffic near, CAmbientSlot::UpdateSlot `0x146FA0` divided by zero
  (#DE):
  - the horn range SndI(0x1CC)-SndI(0x1C4) is 0 while CVehicleAudioSet::Init `0x137F50` traps;
  - the fix is the B3_MVP guard `SND_MOD` in src/audio/trafficaudio.cpp (the harness build keeps the plain `%`).
- No drift (2421). Still undrafted: post `0x1A8640` (only when driver +0x10C is set) and the trailer follow
  `0x1A8220`.

## Round 33 (mvp_loop33, 2026-10-09): the slow black boot was a breakpoint artefact
- **Symptom:** 30-60 s of black screen before the first intro movie. The original shows a LOADING screen, then the
  EA movie at ~6 s.
- **Measured:** first-movie anchor (screen 0x559390+0x37F8) at 59.3 s in ours (r1) vs 5.8 s in the original (o1).
  - Traps were not the cause: under 20 trap hits in the window, and the hot one (RenderLoadingFrame) is silenced
    after 20.
  - EIP samples: 25 of 30 sat in KeStallExecutionProcessor (0x800153A0), called from NicInit -> kernel
    PhyInitialize. The route is LoadStep case 10 -> CNetSession::Func_FC5D0(1) -> CXNetLink::Connect 0x1B5EE0 ->
    NetConnStartup 0x2151D0 -> XNetStartup/XnInit.
  - The PhyInitialize call took 44-67 s in ours and 1.1 s in the original, with the same code, arguments, stall
    scale and iteration count.
  - Ruled out, each by one run: the APU (a build without the sound start was just as slow) and the GPU (PFIFO idle,
    no NV2A interrupt pending).
- **Cause: xemurun.** With `--map` (our runs only), it set a bp on HalReturnToFirmware 0x80015299. That is on
  KeStall's page, and QEMU translates every block on a page with a breakpoint one instruction at a time.
  - Fixed in tools/xemurun.py (`HOT_KERNEL_EXPORTS`, `--no-kernel-bps`; docs/research/emulator.md "Breakpoints
    slow every block on their page").
  - Now: PhyInitialize 1.2 s, first movie at 8.4 s (r11). The game was never slow on its own.
- **The missing loading screen:** RenderLoadingFrame 0x2F650 (0x984 bytes, stdcall ret 4) was a trap. It is now
  drafted under `#ifdef B3_MVP` at the end of `src/render/carmeshdraw.cpp`, from the disassembly.
  - What it draws: Clear, a pad poll, RenderWater(0) to open the view, "LOADING", a 160x15 bar at (240,420) with
    an outline and two gradient fill strips, and two gradient rules at y 205/260. Then Flush2D/HudEndBatch, and
    RwCameraEndUpdate on g_currentView+0x58. The fill creeps by 0.01 per frame up to 0.75.
  - r6 shows the same screen as the original (gallery: mvploop33). No drift: 2421 matched.
- **Worth re-testing:** the "audio slightly too slow" known issue below was heard in xemurun runs with the same
  bp. Page 0x80015000 holds more HAL code than KeStall. Compare the audio with the fixed xemurun before chasing
  the audio code.

## Round 34 (mvp_loop34, 2026-10-09): cursor-verified menu navigation in the race macro

- The main-menu `down` of tools/macros/race_start.keys was timed, and under host load it was sometimes lost or
  counted twice (MULTIPLAYER).
- It is now a cursor step: xemurun halts the guest, reads the menu's own cursor, and taps until it reads the
  target twice.
  - The cursor is the word at main-menu screen +0x14: original 0x5593A4, ours `?g_screenMgr@@3VCScreenMgr@@A+0x14`
    (0x454264 in mvp_33).
  - Same layout in both builds: Func_78160 0x78160 reads it.
- Verified on the original 3/3 (r2 r5 r7, plus an overshoot test r3 corrected with two `up`) and on ours 2/2 (r4 r8).
- Form and evidence: emulator.md "Cursor steps". The timed file is kept as tools/macros/race_start_timed.keys.

## Round 37 (mvp_loop37, 2026-10-09): the washed-out race frame was the composite adding the scene to itself

- **Symptom.** The race frame was much lighter and flatter than the original's: trees, rock, road and grass lost their
  darkness and the car paint looked pinkish.
- **Cause.** The view composite `0x3DA90` (Mvp_ViewComposite, src/world/entitymgr.cpp) uses pixel shader gm+0x4A4 =
  D3DPIXELSHADERDEF `0x3E9EA8`. Decoded, it is `r0 = (t0 + t1 * c0.a) x2`:
  - the scene target gm+0x890 holds the frame at half intensity, and the composite doubles it;
  - t1 is the bloom texture gm+0x8D8, weighted by c0.a = min(view+4 / 2, 1);
  - view+4 (`0x4D6394`) is 1.0 in the original's race (o1, 2456 hits), so c0.a = 0.5.

  Round 27's `B3_MVP_NO_QUARTER_COPY` put the scene itself on stage 1, because the bloom pass `0x3E520` was a trap.
  Our frame was therefore 1.5 times the original's base brightness.
- **What `0x3E520` is: the bloom, not a "water view".** Each of its three screen passes is one triangle, written as
  inline push-buffer SET_VERTEX_DATA2F (attr 9-12 = t0-t3, attr 0 = position):
  1. gm+0x890 -> +0x8A8 (320x240), PS `0x3EA068`: four taps, each minus the threshold c1 = 0.75, summed. This is a
     bright pass.
  2. -> +0x8C0 (160x120), PS `0x3EA158`: a vertical 4-tap blur weighted 0.18/0.42/0.42/0.18.
  3. -> +0x8D8, VS +0x490 / PS `0x3EA248`: a horizontal 3-tap blur weighted 0.4. Unless arg 3 (g_game+0x295C6 +
     player*0xC50) is set, it blends over the last frame's bloom with ONE + CONSTANTALPHA, where alpha = view+8 * 244.
- **Fix.**
  - `0x3E520` is drafted under B3_MVP as `Mvp_RenderWaterView_3E520` at the end of src/render/graphicsmgr.cpp.
    It is a misnomer; the entitymgr.cpp declaration keeps the name.
  - The composite takes the original's path again (stage 1 = +0x8D8, 160x120 texcoords).
  - The `B3_MVP_NO_QUARTER_COPY` fallback, still available, now weights stage 1 by zero.
  - r1 (fallback) and r2 (bloom) show the original's contrast: shaded road, dark rock, a red car (gallery: mvploop37;
    the grill store r2 268.png vs the original's o1 113.png). No drift (2421).
- **Rules.**
  - A D3DPIXELSHADERDEF can be decoded from .data: build/agent_mvploop37/psdec2.py.
  - An inline push-buffer draw (`mov [eax], 0x8188x` after D3D_MakeRequestedSpace) is collapsed to
    Begin/SetVertexData2f lines by condense.py + pb.py in the same directory.
  - Xbox D3DPT 5 is TRIANGLELIST.
- **Still different from the original.** The sky shows streaky cirrus where the original has cumulus. Street props
  (lamp posts, parking signs, banners) and the big near trees at the gantry are missing.

## Round 36 (mvp_loop36, 2026-10-09): the water band was a relocated shader instruction (fixed)

- **Cause: mvplink rewrote words of vertex-shader microcode as if they were pointers.** relocs.py rates every
  .data dword whose value falls inside the image as a DIR32 candidate. NV2A microcode words often do.
  - 0x3EA370 is instruction 3 of the water mask VS `0x3EA338`: `mov oPos.z, c100.x`, word 0x002C8000. That value
    lies in the .CRT$XCU range, so mvplink zeroed the slot (`dropped_init`). The instruction became a NOP, the mask
    drew at z = 0, and with LESSEQUAL it passed over every scenery pixel inside the water polygon.
  - Also corrupted: 0x3E7F00/0x3E7F10 (VS 0x3E7D58, gm+0x3D0) and 0x3E81C8/0x3E81D8 (VS 0x3E7F60, gm+0x3D4), both
    0x00400000 rated high. The `promoted_low` rule relocated 0x3E7F88/98/A8 (0x0054EA00..) and 0x3E9A30
    (0x006C1400, VS 0x3E99B8, gm+0x444).
- **Fix: `tools/mvplink.py` `Blobs.vs_microcode_sites`.** It finds every program in .rdata/.data: a header
  `0x2078 | count << 16`, then `count` 16-byte instructions with a zero first dword. All 145 relocation sites inside
  these programs keep their raw bytes (stat `kept_vs_microcode`). All 28 programs now equal the original's bytes.
  The harness is untouched (2421).
- **How it was found.** Each of these was equal in both builds at the mask, so none is the cause:
  - the D3D device (D3D__Device, the viewport z scale 16777215);
  - the per-frame order of SetRenderTarget, Clear and SetViewport;
  - the surface Data/Format of the depth buffer, the frame target, the reflection texture and the probe.
  - Forcing ZWRITE in SetType changed nothing (r1).
  - Comparing the shader data byte for byte (build/agent_mvploop36/cmpva.py) then found the zeroed word.
- r5: the lake shows behind the hill and the water tower and is hidden by the terrain. The fence rails and the
  grass are intact (gallery: mvploop36).
- Rules:
  - In the MVP link, a render bug that survives every state comparison may be in the data, not the code. Compare
    the blob's .data with the original's for the resource involved (shaders, tables).
  - Vertex-shader microcode is never a pointer.
  - To find the device in a D3D snapshot diff, align on `D3D__Device`. The original's globals are laid out
    differently (its D3D__RenderState sits 0xA0 further from the device than ours).

## Round 35 (mvp_loop35, 2026-10-09): the in-race HUD
- **Symptom:** no HUD in the race (no POS, LAP, mph, boost bar), while menus and the LOADING screen drew 2D fine.
- **The render chain was never the problem.** CB3OnePlayerStage::Render 0x1A6A0 -> CB3HUDManager::Render 0x536C0 -> CSpriteView::Render
  0x1C67D0 ran every frame. g_hudManager's views, pool records (modes, used lists) and sprite callbacks had the same shape
  as the original's (dumps at CB3HUDManager::Render #600 in both builds).
- **Cause: every HUD sprite had colour (0,0,0,0).** The HUD palette is not six globals. 0x54FA00..0x54FA5F lies
  inside g_hudManager (0x54F900, sizeof 0x17C): CB3HUDManager::Construct 0x526C0 writes it at this+0xF0..+0x160, and the widgets
  read the same bytes by absolute address. Our src had separate definitions (hud/hudmanager datadefs: g_hudBarColour
  +0x100, g_hudTextColour +0x110, g_hudColourHi +0x120, g_hudWhite +0x130, g_hudColourMid +0x140, g_hudColourLo
  +0x150). Construct filled g_hudManager's copy, the widgets read the zeroed separate ones. mvplink had flagged it in
  `interior_aliases.csv` ("src:g_hudBarColour,0x54fa00,g_hudManager,0x100"): that list is worth reading whenever
  something stays zero.
  - Fix (MVP): `include/hud/hudwidget.h` maps the six names to g_hudManager+offset under `#ifdef B3_MVP` (the
    g_feLobbyCursor pattern); hudmanager.cpp `#undef`s them before its datadefs. (Round 42 replaced these macros
    with mvplink's `redirect_interiors`.) **MERGE ITEM:** make them CB3HUDManager
    members (CB3HUDManager::pad150 is wrong: players[2] overlaps the palette. Likely layout: 2 players (Construct's loop runs
    to 2) = 0xE0, a byte at +0xE0 (cleared by Setup), the palette +0xF0..+0x16F, then layoutMode +0x170).
- **Text:** the HUD's upright text draws through FeTextDrawB 0xF6DC0 (SetText with flags & 0x10 clear), a trap.
  Drafted with its layout helper BuildFeTextRects 0xF6B40 under B3_MVP in src/frontend/render/textsprites.cpp: the
  FeTextDrawA passes (shadow 2, outline 1, flat 8, vertical / horizontal(4) gradient, glow +0x17) drawn as glyph
  rectangles through Draw2DRects 0x1C7430; the gradient draws each glyph as a 4-point strip (0x1C7960).
- **Boost bar:** CB3HUDBoostBar::Animate 0x4C390 (0xD9C bytes) and BoostFlameFrame 0x488A0 were traps; with
  Animate trapped the bar length m_500[1] = (boost count + 1) / 4 stayed 0. A reduced Animate (length, fill,
  shade/glow levels, flame sprite slide; no particle bursts/spawns) and BoostFlameFrame are drafted under B3_MVP
  in src/render/hudboostbar.cpp.
- **Pitfall:** a 2D draw's colour must be 16-byte aligned. Draw2DRects packs it with movaps, so a `C2DColour`
  stack local (4-byte aligned) faulted with #GP in Pack2DColour (r7). Use a CVec4 local and cast.
- **Result:** r8 (gallery mvploop35) shows POS 3/6, LAP 1/3, the speedometer and the boost bar track, as the
  original at the same point (o2 170.png). No SCORE panel in either build there: it appears with the first
  score.
- **Not drawn yet (traps):** boost flames BoostFlameDrawA 0x4A740 / BoostFlameEdge 0x48C00 / sides 0x496E0,
  0x49AD0, 0x4A470; DrawBoostGlow 0x4B4D0 (boost pop-up messages); PromptDrawA 0x5AC20; DrawRaceMessages 0x1A1E0;
  StepBarWidget 0x57040 (the SCORE widget's state step, CB3HUDScore); CSfxPlayer::PlayAward 0x1407B0.
  Takedown pop-ups ("SLAM!") are not checked: the race_start route makes no takedown.

## Round 39 (mvp_loop39, 2026-10-10): auditing the carried-over data

- **Tool: `tools/mvpdatadiff.py --link build/mvp_NN`.** It compares every dword of the `.rdata`/`.data` blobs in
  the original with our linked `default.exe`, through the map (a blob's `_d_<va>` symbol gives its displacement).
  It reads the relocations in each blob `.obj` and puts every difference in one class:
  - a: relocated correctly.
  - b: zeroed.
  - c: relocated, but the original value isn't a plausible pointer by context (VS program, float run, NV2A method
    words, misaligned target).
  - d: anything else.
  - x: values and pointers from the `.CRT$XCU` snapshot.
  - e: a `relocs.csv` candidate into game data that was kept raw. These are pointers we may have failed to
    relocate, which a value diff can't see.

  Read our values from `default.exe`, not `default.xbe`: imagebld lays the sections out again, and the map's VAs
  are the PE's.
- **Result, before → after.**

  | Class | Before | After |
  |---|---|---|
  | a | 4536 | 4578 |
  | b | 13961 | 13958 (only the `.CRT$XCU` table) |
  | c | 100 | 11 (all reviewed real pointers) |
  | d | 0 | 0 |
  | e | 759 | 741 |
- **Not pointers, but rewritten.** 95 dwords; `Blobs.non_pointer_sites` now keeps them raw and lists them in
  `blobs/kept_raw.csv`. The rules and evidence are in its docstring.
  - **Packed 16-bit pairs.** RW tables `0x374368..` and `0x3C20C0..` (`0x00200020` became a pointer into RW
    function `0x200020`) and shorts at `0x37E05C`. Three were zeroed because the value fell in `.CRT$XCU`:
    `0x3753B4`, `0x37E420`, `0x3C2104`.
  - **An NV2A push-buffer word.** `0x3A8294` = `0x00040310` had been relocated to BuildTexProjMatrix.
  - **A bitrate.** `0x3A03D4` = 5,000,000.
  - **Hash pairs.** `0x39E0F0` and `0x3A06C0`.
  - **Language-code text.** `0x392C94..`.
  - **24 DXT texel words of the three font texture dictionaries of `g_fontSlots` `0x3E7B98`.** These are
    `0x3C9BB8`, `0x3DA2B8` and `0x3E3A98`, covered by `KEEP_RAW_RANGES`.
- **Pointers left raw.** `plausible_data_ptr` rejects values whose three low bytes are printable. A `.data` address
  `0x3Cxxxx` has `'<'` as its third byte, so a pointer with two printable low bytes looked like text. Examples:
  RW's table `0x3C5C18` (`0x003C4E70` "pN<") and `0x3C49B8` → `0x3C4948`. `Blobs.text_rejected_pointers` now
  relocates 45 of them, when either:
  - the target is within 0x400 of the site; or
  - no adjacent dword is text and a dword within ±2 is pointer-shaped.
- A race run (r1) is fine to 120 s with the HUD drawn. Nothing changed visibly.
- Rules:
  - Run `mvpdatadiff.py` after every change to mvplink's keep or relocate rules. Class c should hold only reviewed
    pointers, b only the `.CRT$XCU` table, and d nothing.
  - relocs.py's data candidates fail in both directions. Decide from the neighbours: a dword between same-shaped
    integers is an integer, and a dword between pointers is a pointer.
- Open:
  - relocs.py scans aligned dwords only, so unaligned pointer fields are never relocated (RW `0x3C5C6A` =
    `0x003C5C68`).
  - The library rdata copies (DSOUND vtables `0x36C0F0`, WMA records `0x375F08`) are inert. libhits names several
    `??_G` destructors as one there.

## Round 38 (mvp_loop38, 2026-10-10): street furniture and near trees are instanced scenery

- **Symptom.** Compared with the original at the same spots, the race frame had no lamp posts, traffic lights,
  NO PARKING/VALET signs, banners, bollards, newsboxes or big near trees.
- **Cause.** None of these is a model, a trap or an unloaded stream block. They are the stream's *instanced*
  scenery, which the second stream pass `0x1ADD60` draws after its light chains. Our draft of `0x1ADD60` stopped after
  the chains (round 18).
- **The data.**
  - `g_streamIndex+0x38` holds 0x70-byte instance types (count: short `+0x34`). Each type has:
    - a box (`+0x00` max, `+0x10` min);
    - an embedded vertex buffer `+0x20` (draw args `+0x2C`/`+0x30`) and a far-LOD buffer `+0x34`;
    - materials `+0x5C`/`+0x5E` (index into `g_streamIndex+8`, 0x28 bytes each);
    - flags `+0x62` (1: has a far LOD; 4: spins at `+0x6C` rev/s);
    - near/far distances `+0x64`/`+0x68`.
  - Each block of stream row 2 (`stream+0x10C`, 17 pointers) points at `{ char counts[types]; float (*mats[types])[16]; }`.
    That is one 4x4 world matrix per instance, whose w column is a per-instance colour (PS c2).
- **The draws.**
  - For each type, gated by `gm+0x59`, `0x1ADD60`:
    - calls `CLightVolume::Setup` `0x3A740` (rangeMode = flags & 1);
    - walks the visible blocks, forward when the material has flag `0x10`, else from 16 down to 0;
    - sets up and walks the far LOD the same way (rangeMode 2, material `+0x5E`).
  - The instance draw is `0x3A840` (stdcall lv,count,mats,all; ret 0x10), per instance:
    - an eye range test (`gm+0x660`);
    - a half-space test against `gm+0x690` unless `all`;
    - VS raw `0x70` = the `gm+0x5C0` rows dotted with the matrix;
    - `LightDraw(6, …)`.
  - `0x3AAD0` (AL=count, ECX=mats; ret 8) takes over for spinning (`lv+0xC0`) or type-9 volumes:
    - a spin-matrix premultiply;
    - a box frustum test (`0x1B23F0`);
    - VS `0x70` = transpose(W × `gm+0x580`);
    - for type 9, VS raw `0x64..0x66` = the w column ×0.5 and ×0.25, plus the view's environment light
      `g_environment+0xB0+view*0x40`.
  - The crash props are `0x1ACE00` (`gm+0x5B`). It walks the table `0x737674` (EDI) over the current block's 17
    linked sections and draws entries whose state byte is not 2 (knocked loose), with types from `g_streamIndex+0x3C`.
  - In the race: ~55 instances per frame take the `0x3AAD0` path, and there are 7 crash-prop types (r3).
- **Fix.**
  - All four are drafted under B3_MVP in the new `src/render/meshinstances.cpp` (its tu_split TU covers
    `0x3A840`-`0x3B060`). They are called from `Mvp_RenderStreamB_1ADD60` (`src/world/entitymgr.cpp`).
  - r1 and r4 show the town and the 55 gantry with their furniture and trees, like the original (gallery: mvploop38;
    r1 256.png vs round 37's o1 113.png; r4 356.png vs `20261009_232510_b3_mvp/117.png`).
  - No drift (2421).
- **Also seen.** From r1 on, the sky shows cumulus like the original. This round does not touch the sky; the likely
  cause is round 36's vertex-shader microcode fix in mvplink.
- **Not chased.** Our car scraped the town fence at 30-35 mph in r1 and r4, while the original drives at 106-118 mph
  and round 37 r2 reached 129 mph. The new draws write no game state, so this is probably driving variance.
- **Rules.**
  - The stream draws scenery in three ways:
    - light chains (`0x1AD510`/`0x1AD5E0`): static track geometry;
    - mesh groups (`0x1AD050`);
    - instanced types (`0x3A840`/`0x3AAD0`): a 4x4 matrix per instance.
    Missing street furniture or trees points at the instance pass.
  - The XDK's raw vertex-constant entry points (`D3DDevice_SetVertexShaderConstant4`/`NotInlineFast`) take
    Register+96. The game's raw `0x70` is public c16.

## Round 40 (mvp_loop40, 2026-10-10): the car drove on default handling data

- **Symptom.** With RT only, our car ended on kerbs and against the town fence at 30-50 mph, while the original
  stays near 120 mph.
- **Measured** (break on CB3OnePlayerStage::Render 0x1A6A0, every 50th hit; dumps through g_playerCar 0x73C610):
  - the steering input +0x1408 stays 0 in both builds, so the input path is not the cause;
  - ours accelerated faster (51 vs 37 m/s at t=7.4 s after the race start);
  - after a shallow fence contact at t~10 s, ours sat at 13.4 m/s with full throttle for 9 s. The original
    went from 44.7 to 42.6 m/s and drove on.
  - The car's handling block (+0x1370..+0x14E4) differed in ~45 fields. Ours held defaults: mass 1000 (800),
    all six gear ratios 5.0 (3.8/2.3/1.7/1.37/1.16/1.11), steering lock 50 (30), and +0x13A8 0.99 (1.0).
- **Cause.** RegisterTuning `0x132D10` (record=EAX, car=EBX, called by AcquireTuning 0x11A810) was declared but
  never defined, so it was a trap. It registers 64 ValueDB floats from `../Export/ValueDB/VehiclePhysics/<id>.cfg`
  into the tuning record, and CopyTuning 0x134710 then copies the record into the car.
  - +0x13A8 is "Wall Collsion Penalty". Body contact 0x11AEF0 multiplies the velocity by it on every contact
    step (0x11B5F1..0x11B654). The default 0.99 cost about 1.2/s of speed while touching a wall.
- **Fix.** A B3_MVP draft of 0x132D10 at the end of src/physics/vehiclephysics.cpp. It follows
  CVehicleStats::Register, then makes 64 RegisterFloat calls in the order of Unregister 0x133EC0. The names
  and groups come from the call immediates (build/agent_mvploop40/regtune.py).
  - r4: the handling block equals the original's. The car runs at 40-60 m/s all race and takes only glancing
    hits (131 mph, gallery mvploop40).
  - No drift (2421).
- **Left: the drive model is still the round-19 stand-in.** Ours is still about 1.4x quicker off the line. The
  real chain:
  - 0x11D460: 0x6F5 bytes up to `ret 8` at 0x11DB52, plus a chunk 0x11DB55..~0x11ECEF. Ghidra's 0x11D770 lies
    inside its main body.
  - The bicycle tyre model 0x11C7C0 (0xC88).
  - The trapped input tail 0x11ECF0 (0xB03): it does the steer slew and the wheel angle +0x1164, and sets the
    drive force +0x1520.
  - The trapped engine/gearbox 0x121560 (0x5E4): ESI = car+0x1448, and it returns the drive force. It is
    misnamed Mvp_CrashStep_121560 in src.
- **Rule.** Before tuning or drafting physics, dump the car's tuning/handling block in both builds. A trapped
  data loader leaves defaults that look plausible.
- Our runs vary from run to run because the stand-in locks the yaw rate: a contact (which depends on frame
  timing) fixes the heading for good.

## Round 42 (mvp_loop42, 2026-10-10): interior aliases, fixed in the link

- **The old list was mostly false.** `build/mvp_40/interior_aliases.csv` had 298 rows. The container size was
  the gap to the next symbol of our map, and unnamed data follows many globals there: g_fovMin (a `float`,
  0x3F7220) "spanned" 0x3788 bytes and 85 rows. With `sizeof` from our source:
  - 291 rows are false: the offset is beyond the container. g_fovMin 85, g_reverbRoomApplied 80, g_fe_56FC40
    27, g_boostRate 21, g_3F7278 21, g_environment 12 (sizeof 0x150; the rows at +0x1C0.. are g_fxFireSys, g_fxRng
    and g_world 0x60EA00, all blob-aliased, so consistent anyway), g_aiTuningCfg 12, g_blendFrom3 9, and 18
    rows over 12 smaller containers.
  - 6 rows are real: the HUD palette g_hudBarColour..g_hudColourLo = g_hudManager+0x100..+0x150 (round 35; the old
    list blamed g_hudWhite for two of them).
  - 1 row was a src type error: g_feGlyphOrigins was `float[6][8]` with a zero 6th row. The original 0x407960 has
    5 rows, and g_feGlyphSize follows at +0xA0 (data dump). Fixed to `[5][8]` in
    `src/frontend/widgets/onscreenkeyboard.cpp`.
  - Checked against the original code: no scalar container's address is taken as a base. The `push imm` sites
    (0x1FEB9 g_rumble..., 0xCBF7D g_promptLayoutB, 0x1B3257 g_driveNames stride 5) are field pointers or
    in-bounds loops.
- **Shapes the old test missed** (13 more real rows):
  - *reverse*: a src-defined global inside a blob-aliased extern. g_blendFrom1/3 = g_blendWaves[8] +0x34/+0x94;
    g_47A0D4/g_47A100/g_47A10C = g_raceKfsLoad (CKfsLoad, 0x48) +4/+0x30/+0x3C; g_2dTexelBias = g_2dVSConst[6..7];
    g_debugDisplay5A7F9C = g_debugColour[3].
  - *same address*: g_fe_46889C (blob) = g_feHelp (src) at 0x46889C; g_fxJolt{Mode,Fade}{0,A,B} (blob) =
    g_rumbleCar...JoltType/FadeTimeS (src) at 0x4A1CB0..0x4A1CC4.
- **Mechanism** (tools/mvplink.py; the matching harness is unchanged):
  - `interior_pairs()` finds candidates in three shapes: fwd-blob, fwd-src and reverse (the 16 nearest
    blob-data externs below each src global), including same-address pairs.
  - `sizeof_probe()` gets the real sizes. It compiles `#include "<TU or declaring header>"` plus
    `MvpSize<sizeof(name)> v;` with /Zs and B3_MVP, and reads N from each C2079 error. This takes about 85 s
    per link.
  - Outputs: `interior_aliases.csv` holds the real rows (shape, csize, isize);
    `interior_aliases_rejected.csv` holds the rest, with the reason.
  - `redirect_interiors()` runs after the final link and before imagebld. It rewrites every HIGHLOW
    base-relocation site of `default.exe` whose value lies in the interior's storage to the container's storage
    + offset. That covers src code and blob data alike. The duplicate storage stays in the image, unreferenced.
  - The windows by shape:
    - fwd-blob: `d(iva)` for min(sizeof extern, rest of the container);
    - fwd-src and reverse: the src interior for its sizeof, pointed at the src container or the container's
      `_d_<cva>` blob copy.
  - The pass writes `interior_redirects.csv`. `--no-interior-redirect` turns it off.
  - The round-35 palette macros in `include/hud/hudwidget.h` and the `#undef`s in `hudmanager.cpp` are removed.
    The redirect does the same job now.
- **Result (mvp_42):** 20 real rows, 20 windows and 198 relocation sites rewritten (the HUD palette alone 92;
  the g_fxJolt windows 0, since nothing references those names now). 426 candidates were rejected.
  `mvpdatadiff` is unchanged from round 39 (a 4578, b 13958, c 11, d 0, e 741). In race run r2 the HUD drew
  through the redirect (POS 1/6, LAP 1/3, 125 mph, boost bar track), with no fault and nothing else visibly
  changed.
- **Rules.**
  - A `sizeof` that is too large in src makes a false real row. The redirect then sends the neighbour into
    the container's padding, as the g_feGlyphOrigins zero row would have done. Check the original's layout
    whenever a new row appears.
  - Give one original object one definition in src. The redirect is an MVP stopgap. Merge items: the palette as
    CB3HUDManager members; g_blendFrom1/3 as g_blendWaves fields; g_47A0D4/100/10C as CKfsLoad fields; g_2dTexelBias as
    g_2dVSConst[6..7]; g_debugDisplay5A7F9C as g_debugColour[3]; one name each for 0x46889C and
    0x4A1CB0..0x4A1CC4.

## Round 41 (mvp_loop41, 2026-10-10): the speed blur
- **Symptom.** At 120+ mph the original smears the screen edges and keeps the centre sharp (o1 111.png); ours
  didn't.
- **The game has two screen blurs.** The frame end (`0x1AE620`) picks one per frame:
  - **Zoom blur.** When BlurSetup `0x459C0` returns true (the boost start for ~0.3 s, crashes, the pre-race
    intro), `0x461C0` (params `g_currentView2+0x60` in EAX) and `0x474D0` (the same params in EDI) run. The
    original runs them only in bursts: 369 hits in 75 s (o1).
  - **Edge speed blur.** On every other race frame, FeViewDrawPasses `0x42AD0` runs FeViewPassA `0x41480` (rec in
    EBX) and FeViewPassB `0x41EC0` (rec in ESI), with rec = `g_currentView2` (`0x4D6340`). In the race:
    - rec+0x1C (the strength) = 1;
    - rec+0x10/+0x14 (the tap scale) = 0.985;
    - rec+0x30 = 0.

    This is the speed blur.

  All four were traps.
- **What they draw.** Every pass draws QUADLISTs of four XYZRHW|DIFFUSE|TEX4 vertices (0x34 bytes) through
  RwXbDrawWithState `0x1D7D50`.
  - The A passes (`0x461C0`, `0x41480`):
    - source: the current target, which is the back buffer after the composite `0x3DA90`;
    - target: gm+0x8A8 (320x240, the bloom's intermediate);
    - shader: PS gm+0x474 `0x3EA868`, the average of four taps.
  - The B passes (`0x474D0`, `0x41EC0`):
    - draw gm+0x8A8 back over the back buffer with SRCALPHA / INVSRCALPHA;
    - shader: PS gm+0x478 `0x3EA958`, alpha = t3.a * v0.a.
  - The zoom pair scales the safe-area rectangle about the blur centre. The scales are s, then s raised again and
    again to a fixed power: -1.25 in A, K = pow(-1.1, 3) in B.
  - The speed pair draws a top quad and a bottom quad. Its taps move inward by 3/6/9 px (A) and 6/12/18 texels
    (B), times rec+0x10, at the screen edges and not at the middle line.
  - FeViewPassB samples the mask texture rec+0x40 on stage 3 in normalised coordinates.
- **Fix.** All four are drafted under B3_MVP in `src/render/zoomblur.cpp`, the TU of SetScreenBlurStates. Only
  the race variant (rec+0x30 == 0) is drafted for FeViewPassA/B. The `0x474D0` call in entitymgr.cpp now passes the
  params.
  - r3 at 122-134 mph shows the smeared edges and the sharp centre, like the original (gallery: mvploop41).
  - r1 at the GO boost start shows the zoom blur like the original's o2 98.png.
  - No drift (2421).
- **Rules.**
  - "No speed blur" means FeViewPassA/B. The zoom pair is only the boost and crash flash.
  - `fld x; fld y; call __CIpow` is pow(x, y).
  - Under C++ math.h, `pow(float, double)` is ambiguous. That compile error drops the whole TU from mvplink, and the
    link still succeeds with traps. Check `compiled: N objects, 0 failures`.
- **Per-frame render traps left (r3):**
  - FlushFlareA `0x33130` and SpawnFlare (the sun flare);
  - CModelFx `0x17A8B0`, CB3EffectsManager `0x1871E0`/`0x1839E0`, Mvp_CoronaDraw `0x17F7E0`;
  - Mvp_ScoreShadow `0x19A580`, Mvp_DrawResults `0x18EA50`;
  - HUD: DrawRaceMessages `0x1A1E0`, the boost flames, DrawBoostGlow, PromptDrawA, StepBarWidget.

## Round 43 (mvp_loop43, 2026-10-10): the real drive model

- **Change.** The round-19 drive stand-in is gone. Four B3_MVP drafts from the disassembly, all in
  src/vehicle/playercarphysics.cpp:
  - 0x11D460 `Func_11D460`. Its body runs past `ret 8` at 0x11DB52 into the chunk 0x11DB55..0x11ECEF, and Ghidra's
    0x11D770 is inside it. It holds the drag, the airborne probes, the per-wheel slip model with the steered front
    frame, the powerslide yaw control, and gravity re-aimed along the car's up row.
  - 0x11C7C0, the bicycle tyre model. It runs below +0x13AC mph and in reverse.
  - 0x11ECF0 `CPlayerCar::Func_11ECF0`, which was a trap. It does the steering lock, the gear direction, the
    countdown launch +0x1446, the steer slew, the wheel angle +0x1164, the drive force +0x1520 and the slide entry.
  - 0x121560, the engine and auto gearbox of the block at +0x1448. It was a trap misnamed `Mvp_CrashStep_121560`.
    The block has its own CRandom at +0x68.
- **Runtime constant.** 0x5A8054 holds 0 in the XBE image. At run time it is 23.8164 = 1/(2 sin 0.4 - 0.8 cos 0.4),
  the slip-curve normaliser (read at 0x11E0D4).
  - Rule: before drafting, dump every `.data` constant the function reads from the running original. A zero in the
    image may be filled in at run time.
- **Result.** Census at CB3OnePlayerStage::Render, every 50th hit:
  - Speed now equals the original's within 1%: 37.6 vs 37.4 m/s at hit 400 (t=7.4 s) and 44.2 vs 44.2 at hit 500.
    The stand-in gave 50.9 at hit 400.
  - Drive force, gear changes (2->3->4->5 at the same hits), rpm and rear wheel spins all agree.
  - Steering step (`sleft` held 1.5 s): a yaw rate of 1.14 rad/s against the original's 1.11, a wheel angle of 11.6
    against 10.6 degrees (ours at 25 against 30 m/s), and the same wall recovery.
  - No new traps. No drift (2421).
  - Gallery mvploop43: 132-138 mph with a takedown.
- **Left.**
  - Vehicle traps from round 40: Func_105FC0, Func_112E70, UnlinkSlot, CalculateSteerAngle.
  - A late #PF in FlushFlareC (render/lensflare, flare code from another round) at the end of r1.

## Round 44 (mvp_loop44, 2026-10-10): a trap census of a whole race; the GO message

- **Trap census tool.** `xemurun --count-silenced` keeps counting a trap after it is silenced. The silenced stub
  becomes `inc dword [name string]; mov eax,<ret>; ret <pop>` (14 of its 16 bytes). At the end xemurun halts the
  guest and prints one `census <hits> <first_s> <silenced_s> <name> va=` row per trap that was hit.
  - mvplink now puts the trap-name strings in `.data`. In `.rdata` the guest's `inc` faulted (#PF err 3).
  - `build/agent_mvploop44/census.py` turns the log into a table: TU and subsystem by VA from
    `config/tu_split.csv`, split into menus/boot and race by the race-start anchor.
- **Census of one race** (`build/reports/trap_census_race.txt`; RT held 220 s, no fault): 54 traps were hit, 26 of
  them first in the race. The once-a-frame traps sit at about 11966 hits (about 55 frames per second for 218 s):
  - effects: SpawnFlare (~9 per frame), FlushFlareA, CB3EffectsManager;
  - AI: CalculateSteerAngle 0x171E30 (5 per frame), AddBox 0x16E5E0;
  - player car: Func_105FC0;
  - HUD: StepBarWidget, BoostFlameDrawA and the side pieces;
  - score: Mvp_ScoreShadow, Mvp_DrawResults;
  - audio: music, ambient.
  The full list, with first-hit times, is in the report.
- **GO.** The race messages were traps: DrawRaceMessages 0x1A1E0 (racer=EAX) and its draw callback PromptDrawA
  0x5AC20. Both are drafted under B3_MVP, in `src/app/oneplayerstage.cpp` and `src/hud/stylisedtext2d.cpp`.
  - DrawRaceMessages lays out a prompt sprite with SetPromptText 0x5AA60 (60 high, pivot (0.5, 0) at the screen
    centre and y 180, colour (255,230,125)/255). It then calls the sprite's own draw callback at once, scaled from
    640x480 to the screen.
  - The message is chosen by the race start time racer+0x1350 against g_worldTime:
    - countdown digits while the start is ahead, unless the mode's slot 46 is true (a rolling start);
    - text 0x4A5 fading in over the last 1.2 s of a rolling start;
    - GO (text 0x4A3) for one second after the start.
  - r2 shows GO in the original's yellow/white/dark-gold gradient (gallery mvploop44). This route shows no
    countdown digits; the intro fly-by covers that time.
- **Bug in a shared draft.** Draw2DColouredVerts 0x1C7960 takes one colour per point. DrawBoostGlow passes 4
  points and 4 colours. DrawGradientQuads (0x5CA10, a NONMATCHING first-build draft) passed one colour per point
  pair, so the lower half of GO read colours past the four stops and came out green. It is fixed: both points of
  a pair get the pair's colour.
- **Left on the HUD:** the boost flames, DrawBoostGlow, and StepBarWidget (scope with sizes in mvp_loop.txt
  ROUND 44). The flames need CB3HUDBoostBar::Animate 0x4C390 completed first. Round 35's reduced draft spawns
  no particles, so even a drafted BoostFlameDrawA would draw nothing.
- **Rules.**
  - To size up trap work, run a census (`--count-silenced`) instead of reading silenced-at-20 logs. Hit counts
    that are multiples of the frame count give calls per frame.
  - Draw2DColouredVerts (0x1C7960): one colour per point.
  - A link of the shared tree picks up other rounds' unfinished edits. Two faults in this round came from them:
    FlushFlareC in c3, RoadLaneCheck in r2. Gate test code behind its own define, as round 45 did with
    `B3_MVP_FLARE`.

## Round 47 (mvp_loop47, 2026-10-10): boost flames, side pieces and pop-ups

- **Drafts.** All under B3_MVP, from the disassembly, in `src/render/hudboostbar.cpp`. Full table:
  `build/reports/mvploop47.txt`.
  - **CB3HUDBoostBar::Animate 0x4C390 is complete.**
    - Every frame an RNG byte goes into flags[1].
    - A level change sets the mode at +0x53A and starts its timer at -0.5. Mode 1 (a segment lost) bursts 20
      back particles. Mode 2 (a segment gained) plays PlayBoostGain at 0.3 s and shakes the flame by
      (50-125u)·sin(62.83u) until 0.7 s. PlayBoostLoss plays at 0 in mode 1.
    - While the bar rises, front particles spawn at 16 per second.
  - **BoostFlameDrawA 0x4A740** (the particles).
    - Each particle is a 4-point diamond strip.
    - Its size and colour move a→b→c through a 0x48-byte table (0x3FCB10 / 0x3FCB60).
    - Sizes are in pixels of the 360x28 flame sprite.
  - **The side pieces:**
    - 0x496E0: two strips over the row table at 0x3AB038;
    - 0x49AD0 (spr=EDI): animated tiles from texture table 0x4607C8;
    - 0x4A470: a strip that fades in and out, from texture table 0x460770.
  - **DrawBoostGlow 0x4B4D0** with its layout 0x4B280. It draws the shadow, the outline and the gradient glyphs,
    then the pips and the star.
- **Result (r2).**
  - No fault in 150 s.
  - In the census only StepBarWidget is left among the HUD traps. BoostFlameEdge 0x48C00 was not hit (it runs
    only on a level loss).
  - Gallery mvploop47 shows a pop-up, the SCORE panel and the bar glow.
- **Not compared with the original yet: the flames at a full bar.** Our build hardly earns boost. The level stays
  1 and the fill stays at or below 0.03; the original reaches level 2 about 22 s after the start. The likely
  feeder is the trap Func_105FC0, the near-racer drafting/near-miss results called 5 times a frame.
- **Left on the HUD.**
  - StepBarWidget 0x57040 (~0x1300 bytes). It is the CB3HUDScore race-message state machine: distance to the
    leader, final lap, bonus timer, countdown, and cues through the jump table at 0x57F74. It then calls 0x57FA0
    with the chosen text.
  - BoostFlameEdge 0x48C00.
- **Rules.**
  - Pass test defines as `B3_MVP_DEFINES=NAME`. In Git Bash, `"/DNAME"` in an environment variable is
    path-converted and the define is lost.
  - Check a B3_MVP TU before a link with `MSYS_NO_PATHCONV=1 python tools/xdk.py cl /nologo /Zs /TP /EHsc /DB3_MVP
    /Iinclude <tu>`. It takes seconds. A compile error, such as CVec4's missing binary `operator-`, otherwise
    drops the whole TU, and the link still succeeds with traps.
  - The tuning floats at 0x54F3B0.. are dynamic-init. The original's run-time values are in the report.
- **Merge items.**
  - One CFont: `hud/hudwidget.h` has a partial one and `render/eatrax.h` the full one (C2011 together).
  - Make s_signStyle (hudcomponent.cpp, 0x54F510) reachable. DrawBoostGlow reads it, and hudcomponent.cpp has a B3_MVP
    accessor for now.

## Round 49 (mvp_loop49, 2026-10-10): a side-by-side audit of one race; the lap counter

- **Audit method.** `xemurun --shots race+5:5` (new) starts the shot timer at the race-start anchor, so the
  original's and our shots pair by time after the race start. `build/agent_mvploop49/mkpairs.py` pairs two logs
  into half-size side-by-side PNGs (no PIL). 32 pairs (race+5..160 s) were read. Table:
  `build/reports/visual_audit_49.md`.
  - The races diverge from ~race+10 s. The original crashes and takes takedowns; ours never crashes and leads.
    So pairs compare like with like only in kind (HUD state, effects), not in place.
- **Top differences.**
  - Broken: LAP stayed 1/3 after the line, so the race could never end (fixed, below).
  - Broken: our car never crashes. It grinds walls at 120+ mph where the original shows CRASHED! / IMPACT TIME.
    The crash-path traps are Func_112E70, Func_1084E0 and Func_10DD20 (src/vehicle, round 46's area).
  - Wrong: no boost earning before the lap award (round 46); no wall-scrape sparks or boost streaks (effects pass
    0x17F7E0, round 48); no "YOU ARE N SECONDS BEHIND" split message (StepBarWidget 0x57040, still a trap); a
    rival between the camera and the player (p025, round 46).
  - Minor: no sun glare (round 48); our race+5 still shows the side fly-by camera where the original shows
    "Get Ready!" behind the car.
  - Close to the original: the HUD frame, SCORE pop-ups, world, sky, traffic, car, camera in normal driving.
- **Fix: ScoreLapEvent 0x194600** (score object on the stack, ret 4), drafted in `src/score/score.cpp` under
  B3_MVP from the disassembly. ScoreGateCheckA 0x194550 calls it when the racer crosses the lap gate. In order:
  - It stores the lap time (+0x1C[lap] from +0x2C8) and the best lap (+0x3C/+0x40), and picks the medal from the
    3-float threshold table at +0x7C (TruncateTimeToHundredths).
  - It pays two lap awards: +0x2D4 (boost 120 at 0x3F7424, 500 points at 0x3F7468, message 0x77, PERFECT
    LAP!) and +0x2D6 (240 / 1000 at 0x3F7428 / 0x3F747C, message 0x78).
  - It advances +0x14 lap. At numLaps (+0x2C4) it retires the racer: CRacer::Retire(1), or Retire(4) for a
    retired racer in a point-to-point race. That is the finish. Otherwise a leader of a multi-racer race gets
    message 0x76 for 250 points (0x3F7484).
  - It clears the split counters +0x338/+0x2DC, re-arms the awards and ends with mode slot 26 (racer).
  - r2: LAP 2/3 at the line (~race+143), "PERFECT LAP! 500", and the award fills the boost bar, so the flames
    are drawn for the first time in our build (gallery mvploop49).
  - r3 (default link, the draft un-gated, RT held 480 s): LAP 3/3 at race+400. **Our build finishes a race for
    the first time** at race+401, with no fault to the end of the run. Then:
    - two traps are hit once: `_f_0015F5E0` (a vtable slot called from CPlayerFlow::Func_167CE0+0x9F) and
      Func_61FC0 `0x61FC0` (from C_vt_003A9D50::Func_26D30+0x23C);
    - a results frame shows the panel outline and "Continue (A)" but no contents, and the car is not drawn;
    - CModelLight::SetColour first traps at race+283 (UpdateLights+0x1E1).
  - Next: the results screen, with those two traps and Mvp_DrawResults 0x18EA50.
- **Rules.**
  - Audit visual parity by time after the race start (`--shots race+`), not by wall-clock time. Boot times
    differ by 10-30 s.
  - A trap that is first hit late in the census is a cheap find. ScoreLapEvent was first hit at race+141 s, the
    first line crossing; check those first.

## Round 45 (mvp_loop45, 2026-10-10): sun flare, effects pass and blob shadows (drafts, still gated)
- **Status.** Drafts exist in `src/render/lensflare.cpp` but only build with
  `B3_MVP_EXTRA_DEFINES=-DB3_MVP_FLARE python tools/mvplink.py ...`. Default MVP links still trap them.
  - Use `-D`, not `/D`: Git Bash rewrites a `/D...` environment value into a Windows path and the define is
    silently dropped.
- **The sun flare is three steps.**
  - SetupFlareA `0x32DC0` fills the projection globals. environment.cpp calls it `SpawnFlare(pos, colour, 12.0,
    m_90)`; the MVP draft forwards that name. m_90 is a float.
  - FlushFlareA `0x33130` is an occlusion test. It draws the sun's screen rectangle at z 16775537, textured with
    the sky at the sun's direction, inside `D3DDevice_Begin/EndVisibilityTest` with a mod-10 query ring. The
    visible fraction of an earlier query goes into g_flareFade `0x45D180`. Its v scale `0x4D920C` (0.765625)
    comes from a .CRT$XCU initialiser, which the MVP link doesn't run, so the draft keeps its own copy.
  - FlushFlareC `0x33740` draws the sun quad and 12 ghosts scaled by that fade.
- **0x17F7E0 is the effects draw pass** after CB3EffectsManager::Render: sparks, the 24 streaks (Begin/CStreak::Update/
  EndTrails), three glow pools, two screen flashes, CScreenFade::Update. The light trails (`0x34130`, `0x38200`,
  `0x367C0`, about 14 KB) are not drafted.
- **0x19A580 draws the blob shadows** of racers, near traffic and HUD cars through DrawShadow `0x19A7C0`.
- **Why gated.**
  - r1 drew the flare ghosts and the shadows (gallery: mvploop45), then FlushFlareC faulted in
    RwXbFlushRenderStates from its ghost-loop draw. Three errors in the old FlushFlareC draft are fixed: the
    ghost-loop BlurSlotSet ids, 0x20-byte ghost UV rows, and the palette release. The fix is unproven: later runs
    died first in RoadLaneCheck, in another round's AI edit.
  - Our shadow is a large dark shape trailing the car. The original shows a faint darkening under it (o1
    `20261010_014537_b3_mvp/75.png`). Suspect DrawShadow `0x19A7C0`, never run before, or its arguments.
- **Not attempted:** CModelFx `0x17A8B0`, Func_1871E0 (boost glow), FxUpdate `0x1839E0` (mapped in
  build/reports/mvp_loop45.txt), DrawResults `0x18EA50`.

## Round 46 (mvp_loop46, 2026-10-10): rival AI traps and a rival census

- **Drafts**, all behind a TEMP gate (`B3_MVP && B3_MVP_AI46`; build with `B3_MVP_DEFINES="B3_MVP_AI46"`):
  - `0x105FC0` (aicarphysics.cpp): grades the squared distance to the nearest local racer in bands of a range,
    19600 or 15625. The `.data` copies 0x5A39E0/0x5A39FC are 0 in the image and 19600/15625 at run time.
  - UnlinkSlot `0x111BD0` (entitytable.cpp): the existing NONMATCHING body, formerly `#if 0`.
  - CB3AIDriver::CalculateSteerAngle `0x171E30` and CAIPlanner::CalculateEdgePosition `0x177B90` (aiplanner.cpp).
    The steering angle m_9c0 feeds the target speed and the drift check, not the car's steering input.
- **Layout facts.** A CB3AIDriver is the AI racer + 0x1A00 (0x740B90 + 0x2470 i; the player's racer has one at
  0x73BBD0), and it is also the planner. A g_slotCars record (0x30) holds racer+0x10 at +4, the car at +0xC and
  the position at +0x10, so one 72-dword dump gives every car's position (build/agent_mvploop46/rivals.py).
- **Rival census** (CB3OnePlayerStage::Render): every build matches the original until GO. At GO driver 1's wanted
  direction (+0x770, copied to +0x7B0; written by UpdateSteering `0x16AAC0`) points backwards in every build,
  also with the drafts off. The original's only swings sideways. The cause is upstream of the drafts.
  - Drafts off: rivals pile up and stop by 20-25 s. No fault.
  - With CalculateSteerAngle: the game spins in CalculateNextTargetPosition's link walk (`0x176B40`), which the
    original never runs (0 hits in 55 s), then faults in RoadLaneCheck on `g_roadSegs[0xFF]` (0x60F228 is 0 in
    the original too).
  - With 0x105FC0 + UnlinkSlot only: the field races together like the original's to ~25 s, then the same #PF at
    101 s.
  - Boost still does not fill with the 0x105FC0 draft (screenshot only).
- **Next:** dump +0x770 and the planner's node fields around GO in both builds. Then look at UpdateSteering
  `0x16AAC0` and its inputs: AddBox `0x16E5E0` (trap), the vtable traps `0x167F50`/`0x17D790`, and
  StepLanes/AILaneStep `0x1772A0`.
- **Rules.**
  - Dump our build's blob data by its `_d_<origva>` symbol. Our map VAs are not run-time VAs.
  - A trap that returns can hide a hang. When a draft makes an upstream state reachable, check that the census
    breakpoint keeps firing, not only that nothing faults.
- No drift (2421). Report: build/reports/mvploop46.txt.

## Round 50 (mvp_loop50, 2026-10-10): the planner node never followed the car

- **Measured** (every Render frame from the race start, planner fields of driver 1 at 0x740B90 in both builds;
  build/agent_mvploop50/planner.py, dumpargs.sh):
  - Original: the planner's node +0x1D8 equals the racer's node +0x18C8 every frame (0x2A8, 0x2A9, ...).
    m_steerDir +0x770 stays along the road, and m_steerDist +0x784 is 0.28 s and falling.
  - Ours: +0x1D8 stayed at 0x29D while the rolling car went 0x2A8 onward. The steer point fell behind the car,
    m_steerDist grew 2.6 -> 4.2, and at t=3.9 s the direction flipped backwards. This is round 46's "backwards at
    GO". UpdateSteering 0x16AAC0 was compared line by line with the disassembly and is correct; its inputs
    (m_steering = 1, m_190 = 0, side 0x10, the cruise dir) match the original.
- **Cause.** The B3_MVP draft of CAIPlanner::UpdateTarget `0x175B10` (CB3AITarget::Update, round 16) had replaced
  UpdateCurrentSegment `0x176290` with "take the driver's node when there is none". It had also reduced the
  segment re-sync to "adopt the driver's segment". 0x176290's tail is what moves the node. It calls KeyNodeFlags
  `0x174050` against the car position: bit 4 steps the node +1, bit 8 steps it -1, wrapping on a looped track
  and handing over to the linked segment (or the nearest drivable one, 0x173CB0) at the ends.
- **Fix** (src/ai/aiplanner.cpp, B3_MVP): 0x176290 is drafted from the disassembly as the file-static
  `MvpUpdateCurrentSegment`. It has the first-node arm, the side-by-side hop and the node step. The re-sync in
  0x175B10 is drafted too: LanesAreSideBySide, walks along link 0 and link 1 with ClearAhead, and RoadRangeClear
  on the driver's node in the last walked segment.
  - The original reads an uninitialised flag in the end-of-track arms of 0x176290. [esp+0xf] is only written
    when the planner had no node. The draft uses false there.
- **Result.**
  - b2 (fix only): driver 1's node, steer dir and dist equal the original's frame for frame to 6 s. The field
    stays together to ~33 s (it piled up at 20 s before), but the rivals then circle at (4100-4160, 1540-1590).
  - b3 (fix + the round-46 drafts): 198 s of race (12034 Render hits) with no fault and no link-walk hang. The
    rivals take the whole route for two laps. They pass (4190, 1700) at 43 s against the original's 41 s, and the
    player is P3-P6, mostly P6, like the original (gallery mvploop50).
  - **The B3_MVP_AI46 gate is lifted.** The four round-46 drafts (0x105FC0, UnlinkSlot 0x111BD0,
    CalculateSteerAngle 0x171E30, CalculateEdgePosition 0x177B90) are now plain B3_MVP.
- **Boost has not recovered.** The bar widget's m_level (0x3FD550+0x524) stays 0.25, level 1, for 198 s. The
  original reaches level 2 about 22 s after the start, so the feeder is still to be found.
- **Rules.**
  - When a rival misbehaves, dump the planner's node next to the racer's. A sync function that an MVP draft
    "simplified" freezes the state silently, and every consumer downstream then looks guilty.
  - Read the MVP SIMPLIFICATIONS block of every draft on the path before suspecting a NONMATCHING src function.
- No drift (2421). Report: build/reports/mvploop50.txt.

## Round 53 (mvp_loop53, 2026-10-10): boost earning restored
- **Symptom.** Our player never earned boost in normal driving: only the lap award (round 49) filled the bar.
- **Cause.** The mvploop20 B3_MVP draft of CB3Score::Update `0x1935F0` left out the per-frame detectors the
  original calls at `0x193A04..0x193A32`. Its own comment said so. Nothing was trapped: the calls were missing,
  so the trap census could not show it.
- **How boost reaches the bar** (CRaceProgress+0xCC, CBoostBar):
  - CBoostBar::Add `0x17A530`: tailgating (dt*15 a frame), air, oncoming, drift, the streak step, event awards,
    lap awards, and the rivals' UpdateBoostGrant (240 a time).
  - Inlined adds into progress+0x104 fill / +0x108 earned, capped at +0x100 (bar+0x38/+0x3C/+0x34): near miss
    (60 * (multiplier + bonus) * mode slot 43 GetBoostEarnScale), crash escape, non-slam takedowns. A break on
    Add misses these.
  - The HUD bar "level" (widget 0x3FD550+0x524, segments/4) grows with takedowns, not with fill. The original's
    level 2 at race+15..22 is a takedown ("BOOST NUDGE!" takedown cam).
- **Fix** (score.cpp, B3_MVP, from the disassembly): DetectAndScoreNearMiss `0x194EE0` with its box test
  DetectNormalNearMiss `0x195DD0`, DetectAndScoreTailgating `0x1959A0`, and CalculateScoreForAir `0x196940`
  (landing rumble left out). ScoreUpdate calls them at the original's positions.
- **Result** (default link, RT held): TAILGATING, NEAR MISS and ONCOMING combos; the bar is full of flames by
  race+40..49. A boosts 120 -> 152 mph with flames and blur, and the bar drains about half in 3 s (36 units/s of
  240). No fault to race+116. Gallery mvploop53.
- **Left (crash path, round 51):** DetectNonSlamTakedowns `0x194A80` and DetectAndScoreCrashEscape `0x195490`.
  Both add boost inline, and takedowns add bar segments. Until they land, ours fills more slowly than the
  original, which takes down a rival at race+15 on this route.
- **Rules.**
  - Watch progress+0x104 (fill), not a break on Add and not the HUD level, when measuring boost.
  - Read the "left out" list of every MVP draft on a dead path first: missing calls are not traps.
- No drift (2421). Report: build/reports/mvploop53.txt.

## Round 48 (mvp_loop48, 2026-10-10): round 45's effects drafts fixed, gate lifted
- **Status.** The sun flare (FlushFlareA `0x33130`, SpawnFlare, FlushFlareC `0x33740`), the effects pass
  `0x17F7E0` and the blob shadows `0x19A580` are in every MVP link: the `B3_MVP_FLARE` switch is gone from
  `lensflare.cpp` and `entitymgr.cpp`.
- **The shadow error was in DrawShadow `0x19A7C0`.** The original calls it (about 55 times a second).
  - LookAt `0x11A720` returns through a hidden pointer, and that push stays on the stack until the final
    `add esp,0x14`. So every esp offset after the call is 4 higher, and round 45 read the slots 4 off.
  - Correct reading: the segments scale by `1 + 0.4 * age`, ShadowDrawSegments gets
    `a = x = 1 - min(0.8 * age, 1)` and `b = k`, and the rear segment's car+0xBF8 goes into `.z`, not `.w`
    (SetupScoreShadow `0x19A3E0` had the same `.w` slip).
  - Checked by dumping the original's ShadowDrawSegments arguments: `a` = 1.0/0.99, `b` = 1.0, `c` = 0.06.
  - Our shadow is now a faint darkening under each car, as in the original.
- **FlushFlareA** writes the sky coordinates into the vertex's second uv set (+0x1C/+0x20). The first set
  keeps InitFlareQuad's corners for the "sunblob" texture. Writing the first set drew a white square in
  the sky.
- **FlushFlareC.** The stand-in `extern "C" int _ftol2(float)` pushed the float, but the CRT `__ftol2`
  reads ST(0), so the sun and ghost colours were garbage.
  - Symptom: alpha 0xFF with rgb 0, against the original's fade-scaled 0x12090908. The ghosts showed as a
    bright orange column.
  - Fix: write float-to-unsigned casts. MSVC 7.1 compiles those to `fld` + `_ftol2` even under
    `/arch:SSE`, as the original does at `0x33A35`.
- **Runs.** No fault in 153, 176 (9940 ghost draws) and 157 s of race in flare builds, nor in 119 s with
  the default link.
- **Not attempted:** the light trails (`0x34130`, `0x38200`, `0x367C0`), CModelFx `0x17A8B0`,
  Func_1871E0, FxUpdateHits `0x1839E0` and DrawResults `0x18EA50`.
- No drift (2421). Report: build/reports/mvp_loop48.txt.

## Round 52 (mvp_loop52, 2026-10-10): race finish and the results screen
- **1-lap races.** New `xemurun --poke [race+]T:MEM=VALUE` (emulator.md). `--poke race+3:0x73B564=1` sets the
  player's CRaceProgress::numLaps (racerPool[0]+0x10D0+0x2C4) from 3 to 1: on the original the race ends after one lap
  (o1, race+173) with the normal results; ours finishes at ~race+146. A results screen in ~3-4 min instead of ~7.
- **The chain (original, breaks).** ScoreLapEvent 0x194600 -> CRacer::Retire 0x18E050 -> in the same frame
  CPlayerFlow::Func_167CE0 switches to flow camera 8 and calls its slot 2, C_vt_003A9AB8::V02 0x15F5E0 (the static
  finish camera at the line), and C_vt_003A9D50::Func_26D30 calls Func_61FC0(&g_frontEndRequest) (results layout,
  record submission, profile credit). The panel's rows come from FeFindRowSource 0xE4E10. Continue (A) ->
  CMaskScreenView::Init 0x87900 (g_screenMgr.m_s0D28) + FeFindRowSprite 0xE5B90: RACE RESULTS (CONTINUE/RETRY,
  BURNOUT POINTS, TAKEDOWNS). CONTINUE -> AUTOSAVE.
- **Drafts (B3_MVP, from the disassembly, no fault):** Func_61FC0 (raceresults.cpp), V02 (cameratuning.cpp; the
  header's slot 2 is now `bool V02(CCamOut *out)`, ret 4), FeFindRowSource (widgets/postevent.cpp), a RoadFind 0x1752A0
  copy (cameratuning.cpp; merge item: move to aiplanner.cpp), and posteventpage.cpp's `#if 0` CMaskScreenView::Init body.
- **Result.** Our results panel now matches the original's: CONGRATULATIONS! YOU FINISHED 1st, 1st PLACE, BEST LAP /
  LONGEST DRIFT / LONGEST ONCOMING with RECORD tags, Continue (A), over the finish camera (gallery mvploop52).
  - Correction: a first claim that the finish shot showed our car was wrong (a traffic car). Which car is the
    player's in that shot is not confirmed.
- **After Continue (A), ours vs the original.** Ours opens RACE RESULTS with CONTINUE / RESTART / QUIT and "NEW CAR
  UNLOCKED", "5 NEW AWARDS UNLOCKED"; the original shows CONTINUE / RETRY, BURNOUT POINTS 410, TAKEDOWNS 1.
  - The point rows need FeFindRowSprite 0xE5B90 (still a trap).
  - The unlock rows and the menu come from the request flags Func_61FC0 and its callees set (SubmitRaceRecords
    0x1EE80 is NONMATCHING, Func_61CF0, RefreshMenuLists). Unresolved: dump g_frontEndRequest (0x463C78) after 0x61FC0
    in both builds and compare.
  - CONTINUE then hits traps 0x15EF00 / 0x15E040 (slots called by CPlayerFlow_Stop+0xA7), 0x6FDA0 (from
    CFeObject::Func_636D0) and faults in CB3FrontEnd::StreamReady+0x2C (write to 0): the race -> front-end transition.
- `Mvp_DrawResults_18EA50` is misnamed: 0x18EA50 draws the rivals' rank tags in the race, not results.
- Rule: a vtable slot body reached only from blob `.rdata` resolves to a src definition through its FUNCTION
  annotation, so its virtual must carry the real signature (V02 takes `out`, ret 4).
- No drift (2421). Report: build/reports/mvploop52.txt.

## Round 51 (mvp_loop51, 2026-10-10): the crash path

- **Symptom.** Our car ground along walls at 120+ mph and never crashed. The crash test in the body contact
  0x11AEF0 (round 27) did fire (14 hits in round 44's census), but its target, the crash start 0x10DD20, was a
  trap that returned.
- **The chain in the original** (three `--break`s in one run gave all of it):
  - The body contact 0x11AEF0 calls `Func_10DCA0(g_64ACE8, car, slot, 0, &wallRecord)` at 0x11B9F3. Rival crashes
    also come from 0x112E70 (car vs traffic, call at 0x11357E) and 0x113960 (crashed pairs, 0x1141EB).
  - 0x10DCA0 calls CSlotCar::Func_10DD20 (this=EBX, record=EAX, slot=ECX, table and pair on the stack, ret 8). It
    calls the game mode's vslot 18 and the car's vslot 2: 0x118E30 for the player (state copy 0x118E60, then
    0x11FC60) and 0x11FC60 for AI cars. Then it fills the slot's record at g_64ACE8+0x110+slot*0x3C:
    - a wall hit kicks a head-on car twice through 0x125100 (flags 2, then 0x10, scale table+0x590);
    - a car pair picks one of ten kicks from the two local contact quadrants.

    It sets the crash time (3 s in a race) and sends message 0x13 to the player's flow, which starts the crash
    camera and the IMPACT TIME HUD.
  - While the car is crashed (+0x210), 0x11BE50 runs the wreck step 0x123000, and vslot 4 runs the contact gather
    0x122D00, which calls the body contact 0x109EA0. 0x10D1C0 counts the record's timer down, then respawns
    through 0x114D10.
- **Drafts** (B3_MVP, from the disassembly; there's no gate):
  - 0x10DD20 in crashdirector.cpp;
  - 0x125100 in carbody.cpp: an impulse of dir·10·mass·scale at a body point, then the crash sound 0x151490;
  - in playercarphysics.cpp: 0x118E60 (a 0xF88-byte memberwise copy), 0x122D00, 0x123000 and CVtCar::Func_109EA0.
- **Result.**
  - With only 0x10DD20 drafted (r1), the crash camera and HUD appear but the car stays frozen.
  - Adding the wreck step (r2) makes it tumble with CRASHED!, but it falls through the world, because 0x109EA0
    was still trapped.
  - With 0x109EA0 (r3) the wreck lands on its side, comes to rest and respawns, and the race goes on. Gallery:
    mvploop51.
  - r4 (default link, 300 s): several crashes and takedowns, no fault. At about race+200 one wreck ended below
    the terrain and never respawned (open).
- **Runtime `.data`.** All of these are 0 in the image. Values dumped from the running original:

  | address | value | used by |
  |---|---|---|
  | 0x5A80B8 | 0.25 | 0x123000, settle spin |
  | 0x5A80C8 | 999 (g1: the 36 noted here before is 0x5A80D0's value; initialiser 0x2BA780) | 0x123000, part break |
  | 0x5A538C | 1.44e6 | 0x109EA0, friction-impulse threshold |
  | 0x5A3A94 | 0.09 | 0x109EA0, rest spin |
- **Open.**
  - Out-of-world wrecks.
  - Deformation and debris: parts never reach state 2, and 0x126D40, 0x126520 and CPartDyn 0x12E4D0 are traps.
  - The CRASHED! reason line: HudDrawPopupBar 0x4E450, PromptDrawB 0x5B670, FxBeginResult and
    UpdateTakeDownStats are traps.
  - Car-vs-traffic crashes: 0x112E70 and 0x113960.
  - DetectNonSlamTakedowns 0x194A80 and DetectAndScoreCrashEscape 0x195490, the score detectors from round 53,
    were not attempted. The analysis is in build/reports/mvploop51.txt.
- **Rule.** When an effect never happens, break on the original's chain before reading census counts. A trap that
  returns can hide the whole subsystem behind a test that does fire.
- No drift (2421). Report: build/reports/mvploop51.txt.

## Round 54 (mvp_loop54, 2026-10-10): the effects' hit update, per-car effects and boost glow
- **Drafted** (src/fx/effectsmanager.cpp, B3_MVP, from the disassembly):
  - FxUpdateHits `0x1839E0`: contact cues -> FxHitContact; each live car slot by kind -> `0x185360` (kinds 0/1/2),
    `0x186030` (4), HitSound (6), cue sound + FxHitSparks1868A0 (7); kind 7 always FxTrailSparks; then the burst
    requests at `0x734FC0` -> `0x186E70`. The original never calls `0x186030` or `0x186E70` in a normal race (o1).
  - FxCarEffects185360 `0x185360` (per car, per frame): skid trail, surface smoke/dust (SpawnSparksAlongLine),
    glass spray, `0x187E40`, the scrape-spark burst, the car audio step and the player's side rumble.
  - SFxHitCar::Func_187E40 `0x187E40`: body-scrape sparks along the box face nearest a plane, into FxBurst182CB0.
  - CB3EffectsManager::Func_1871E0 `0x1871E0`: the boost flame glow, three CGlowPool sprites per exhaust.
- **DrawSparkList `0x44170` was `#if 0`**, so the effects pass could never draw a spark. Enabled under
  `B3_MVP_R54`; its CSparkPoolFull had a 0xC0-byte pad that moved `config` to +0xE1D0 (fault at DrawSparkList+0xb5).
- **Runs.** No fault in 170 s (r3) and 150 s (r4) of race; the drafted functions left the trap census.
- **Not yet visible.**
  - The spark pools are drawn only while racer+0x18FA is set, which is the crash state. The yellow streaks
    when grinding walls are probably CStreak trails, fed by FxBurst182CB0 and drawn by DrawStreakList `0x34130`,
    which is not drafted. Draft it next.
  - Boost glow: sprites are queued (CGlowPool::Add hits), but the glow was not seen in the screenshots yet.
- **Rule.** An `#if 0` draft is a trap in every MVP link. Check the census for the callees of a newly drafted path.
- No drift (2421). Report: build/reports/mvp_loop54.txt.

## Round 56 (mvp_loop56, 2026-10-10): takedown and crash-escape detectors; the respawn loop

- **Drafted** (src/score/score.cpp, B3_MVP, from the disassembly): CB3Score::DetectNonSlamTakedowns 0x194A80
  (progress=ESI), DetectAndScoreCrashEscape 0x195490 (progress=EAX) and its helper DetectCrashNearMiss 0x1965F0
  (progress=ESI, idx=EDI, matrix and box on the stack, ret 8), called from CB3Score::Update's draft at the
  original's positions 0x193A04 / 0x193A10. Both pay boost through the inlined CBoostBar::Add (progress+0x104/+0x108,
  capped at +0x100; game-mode kind 6 and replay types 3-5 pay nothing). Takedown: 15 boost/s while a rival's timer
  +0x528[i] is past 0.3 s; crash escape: 120 boost, ScoreCrashEscapeAward 0x199AB0. Run r2: 3 crash escapes (the
  original logs 2 in o1); a player takedown did not occur, so the pop-up/segment is not confirmed.
- **A function referenced only by an undrafted caller has no blob and no trap** in the MVP link: 0x1965F0 was absent
  from the map until its caller was drafted, so it had to be drafted too.
- **The "wreck below the terrain" is a respawn loop**, not a stuck timer: 0x10D1C0 still calls the respawn 0x114D10
  4-5.5 s after each crash (as the original, o1). A crash on the grass past a bend is respawned into the terrain
  (gallery 2026-10-10_0431_mvploop56_*); from then on every respawn is followed in the same frame by a new crash from
  CPlayerCar::Func_11BE50's upside-down test (0x11C24E: matrix up.y < 0.5, state +0x215 != 3). Open: the placement
  of an off-route car (CVehicle::Func_11FE90, player vtable 0x3B1138 slot 3 -> racer vtable slot 4, 0x11F890).
  Method: break on the respawn and on the crash start together; both firing in one frame every few seconds is the loop.
- **A/B:** with crash starts disabled (a temporary gate, removed) the RT-only car rides the barriers but stays on
  the track to lap 2 (gallery 2026-10-10_0447_mvploop56_*): barrier riding is the RT-only line without crashes,
  not a physics regression from rounds 51/54.
- Full report: build/reports/mvploop56.txt. Check-ins: build/agent_mvploop56/checkins.txt

## Round 55 (mvp_loop55, 2026-10-10): RACE RESULTS rows, the CONTINUE path and the front-end restart

- **RACE RESULTS rows.** FeFindRowSprite 0xE5B90 drafted (widgets/postevent.cpp, B3_MVP; index=EAX, w/bit/mode on
  the stack, ret 0xC): the row values of the result copy racerPool[mode]+0x16D0 (bit 1 points +0x4C with a ','
  separator, 8 takedowns +0x68, 4 time +0x0C, 0x10/0x20/0x80 money +0x84/+0x90/+0x98, 0x40 the breaker kind name,
  0x100 race money, 0x200 count +0x88; series totals 0x4D5260/4 when request+0xD1). Ours (r4) now shows BURNOUT POINTS
  1,670 and TAKEDOWNS 0 (gallery mvploop55). Still differs from the original: CONTINUE/RESTART/QUIT and the
  "NEW CAR UNLOCKED" / "5 NEW AWARDS UNLOCKED" rows (original CONTINUE/RETRY, no unlock rows, EA Trax bar).
- **Request flags (g_frontEndRequest, 0x3A0 bytes), original o1 vs ours r4, after Func_61FC0** (dumped at the first
  FeFindRowSource): equal +0x1C (0xD), +0x24 (3), +0x6C..0x6F, +0xD0..0xDF; g_vehicleUnlocked 0x44CFC8 and
  g_profileCopyB 0x44D4B8 equal. Different: +0x28..+0x34 (race stats, expected), +0x40 1/0, +0x68 9/0, +0x78
  0x86B/0, +0x7C 2/0, and +0x368..+0x394 (12 ints, the pre-refresh menu-list counts) 1/0 while +0x35C counts are 0
  in ours. Dumps are live at a break (o2 shows the loader state moving between hits), and the original's block is
  the same at Func_61FC0's entry and after it, so these fields were already set before the finish: the difference
  comes from the front end before the race or from the race, not from the Func_61FC0 draft. c[0xD8] = 0 (kind != 0),
  so Func_61CF0 takes the totals path and doesn't write +0x68. Next: dump the block at the race start in both builds,
  and find the writers of +0x40/+0x68/+0x78/+0x7C (0x86B is a text id).
- **CONTINUE (original, o2).** CPlayerFlow_Stop calls camera slot 1 (0x15EF00 x2, 0x15E040 x6; both are ReleaseSlot
  0x160710 thunks of the 64-bit id at +0x10 / +0x20), then **CB3FrontEnd::Start 0x14860 runs at once**: loader
  +0x238 goes 0x18 -> 4 -> 0xB -> 0x17 and its step 2 takes the stream buffer (+0x25C = 0x82EC0400). Then the fader
  (CB3BackgroundComponent::Slot0) calls LoadMovie 0x14FB0 and StreamReady 0x151D0 (+0x23C 0x18 -> 2), and the AUTOSAVE screen's
  update C_vt_003ABE4C slot 1 0x6FDA0 runs every frame (this = 0x55C504 = g_obj_559390+0x3174).
- **Our StreamReady fault explained.** Start's jump table (0x14C50 bytes / 0x14C20 targets) maps state 0x18, the
  state CB3FrontEnd::Stop leaves, to step 1, so the restart retakes the buffer. Our Start draft had only `case 1`, so
  0x18 fell to the tail, +0x25C stayed 0 and StreamReady's memset wrote to 0 (r4: from the fader <- CFeObject::
  Func_636D0). Fixed (`case 0x18:` in feloadtask.cpp); **not run yet** (turn limit).
- **Drafts gated B3_MVP_R55 (never reached in ours: the fault came first):** the AUTOSAVE update 0x6FDA0
  (C_vt_003ABE4C::Slot1, screens/autosave.cpp) and the two ReleaseSlot thunks (cameratuning.cpp). Next round: link with
  B3_MVP_DEFINES="B3_MVP_R55", CONTINUE, and ungate them if there's no fault.
- **Where the original lands** (o2, A every 25 s after the finish): RACE RESULTS -> AUTOSAVE "Autosave successful /
  CONTINUE" -> BURNOUT POINTS (TAKEDOWN BONUS / AGGRESSIVE DRIVING / CRASH BONUS, GLOBAL TOTAL, WIN CAR AT) ->
  TAKEDOWN BREAKDOWN -> RACE / SELECT CAR (the front end, race+360). One more A starts the next race (Stop 0x14D80).
  No keys beyond timed A presses are needed.
- **Runs in a busy tree.** With round 51/56's crash path in the tree (ungated B3_MVP), the RT-only car did not finish
  the 1-lap race in r1-r3 (it stopped at a fence; fell into the lake). r4 relinked (`mvplink --relink`) with round
  52's objects of vehicle/crashdirector, vehicle/playercarphysics and traffic/carbody and finished at race+142.
- No drift (2421). Full report: build/reports/mvploop55.txt. Check-ins: build/agent_mvploop55/checkins.txt

## Round 57 (mvp_loop57, 2026-10-10): boost glow, crash sparks, the particle-trail pass
- **Boost glow is visible** (round 54's CB3EffectsManager `0x1871E0`): blue glows behind both exhausts after A at race+36, as
  in the original. Round 54 had boosted only inside the crash (race_start.keys crashes at ~+40..46).
- **Crash sparks.** DrawSparkList `0x44170`'s gate B3_MVP_R54 is lifted: >100 calls in the crash state without
  fault. Our crash shows a grey particle spray at the contact; the original shows yellow spark streaks.
- **DrawScrapes `0x453F0`** (skid/scrape trails) was `#if 0`, so it was a trap in every MVP link. It is now enabled
  for B3_MVP. It faulted with a #GP at DrawScrapes+0x283: a movaps on g_scrapeTypes, which sat at an address ending
  in 8. A `__declspec(align(16))` on the /GL variable definition was not kept by the LTCG link. The fix puts the
  alignment on the type: `struct __declspec(align(16)) CScrapeType`.
- **Particle-trail pass drafted** (lensflare.cpp, B3_MVP):
  - `0x38200` keeps a per-view camera history: 18 entries of the camera rows (g_graphicsManager+0x500) plus a time,
    at `0x5492B0`, shifted every 1/96 s. It also sets the trail states.
  - `0x367C0` draws each CTrail point (fx+0x39DD0, ×6) as a quad between its positions at two history times, each
    seen through that time's camera. The draw is immediate mode: inline push-buffer `0x417FC`/`0x4194C`/`0x818C8`/`0x101A00`
    = Begin/End, SetVertexDataColor, SetVertexData2f, SetVertexData4f.
  - This is where the original's yellow scrape and crash streaks come from. FxBurst182CB0 feeds CTrail 0 through
    `0x365D0`. DrawStreakList `0x34130` draws the car light streaks (CStreak), not the scrape streaks.
  - The drafts run without fault (>200 calls), but nothing is drawn: in our build, CTrail::AddPoint and
    FxBurst182CB0 are never hit. Next, find why `0x187E40` never reaches `0x182CB0` (contact planes at fx+0x644D0).
- **Default link:** 107 s of race (r6), no fault.
- **Rule.** Put alignment on the type, not on a /GL global's definition.
- No drift (2421). Full report: build/reports/mvp_loop57.txt.

## Round 59 (mvp_loop59, 2026-10-10): CONTINUE -> AUTOSAVE -> "Autosave successful"

- **CB3FrontEnd::Start case 0x18 confirmed** (round 55's fix): CONTINUE from RACE RESULTS reaches the AUTOSAVE screen with
  no StreamReady fault (r5). B3_MVP_R55 lifted: the AUTOSAVE update 0x6FDA0 and the ReleaseSlot thunks 0x15E040 /
  0x15EF00 are plain B3_MVP drafts now.
- **"Autosaving" forever = a trapped flow-master state.** The save-master slot writer C_vt_003AADF4::OnMessage 0x22040
  (g_saveFlowMaster+0x70, see Round 15's list) was a trap (census: ~1 hit per frame from the CONTINUE on). Drafted from
  the disassembly in profiles.cpp: ENTER cancels device I/O and opens the slot file (CreateSave mode 2; with SetState arg
  b set, step 4 re-creates it with mode 4 once the device is idle or reports error 9); UPDATE writes the block, closes,
  steps g_saveJob.m_60 up to m_5C, then g_saveGame.Load(g_saveJob.m_slot), g_saveJob.m_00 = m_slot, Notify(0xC);
  any device error is Notify(0xA). r6: "Autosave successful / CONTINUE" like the original (gallery mvploop59).
  The write goes to the run's HDD copy only.
- **Next: FlowStepA 0x64BD0** (stdcall, state on the stack, ret 4, 16-aligned frame; 20 steps). A on "Autosave
  successful" enters C_vt_003AC15C (mode 0: g_fe_463C98 = 9) and calls it; in the original (o1) it runs three times:
  BURNOUT POINTS (step 0xA: Func_76430(g_screenMgr+0x37E0, 0)), TAKEDOWN BREAKDOWN (0xC: mode 1), then done (m_2e) ->
  RACE / SELECT CAR. Steps 0/1/0x13 play unlock movies, 2..7/9/0xB/0xD/0xF/0x11 test FindCarOfClass (classes 1, 9, 7,
  3, 2, 6, 0xD, 4, 5, 0xB, 0xC) and show an unlocked car (0x71000), 8/0xE/0x10/0x12 start movies (0x782F0). Full case
  map: build/reports/mvploop59.txt (NEXT). 0x782F0 and 0x71000 are not drafted; the original's no-unlock run never
  calls them, but ours shows NEW CAR UNLOCKED on RACE RESULTS (request-flag differences, Round 55), so it may.
- **Race finish in a busy tree.** r1-r4 drove into the lake at the same left bend near race+180 (RT-only line); even
  round 55's whole object set did not finish (r4), so it is not this tree's code. With round 58's respawn placement
  (Func_18C940) the lake wreck recovers and the race finished at race+148 (r5, r6).
- No drift (2421). Full report: build/reports/mvploop59.txt. Check-ins: build/agent_mvploop59/checkins.txt

## Round 58 (mvp_loop58, 2026-10-10): the respawn placement was a trap

- **The chain** (original o1 and our r2/r3 break logs):
  - 0x10D1C0 counts the crash record down and calls 0x114D10. That calls each of the racer's cars' vslot 3:
    for the player's car (vtable 0x3B1160) CVehicle::Func_119C00, then 0x11FE90 and the part-state copy
    0x118E60.
  - 0x11FE90 calls the racer's vslot 4, which places the car:
    - the human player (racer vtable 0x3B11A0): CB3PlayerCar::Slot4 0x18C820 -> Func_18C940 -> 0x18E3E0;
    - AI racers: 0x1709B0 -> 0x1709F0 -> 0x18E3E0.

    Func_18C940 starts from the racer's road key (+0x18C4 segment, +0x18C8 node, which KeyAcquire updates every
    frame in 0x18D790), and FindFreeRoadNode 0x18E2F0 finds a free node. 0x18E3E0 then builds the car matrix at the
    road point, facing along the road and upright.
  - 0x11F890 does not choose a position. It drops the car on the ground under it: a ray from +4 m to -5 m, then
    LookAt(ground normal, forward), plus the respawn speed. In o1 the car moves ~10 m between 0x11FE90's entry and
    0x11F890.
- **Cause.** Func_18C940 was `#if 0` in vehiclemodel.cpp, because a real body costs 0x18E2A0 its harness match.
  So it was a trap at every player respawn (r2: `TRAP id=68`, caller orig 0x18C862).
  - The car stayed where the wreck lay. Off the road, the ray missed, and the upside-down test 0x11C24E crashed the
    car again in the same frame: round 56's respawn loop.
  - In r2 the car fell from y 150 to 33, then to -445 and -674.
- **Fix.** The guard is now `#if defined(B3_MVP)`, so the harness is unchanged.
  - r3 (RT, 300 s) and r4 (steering, 260 s): no fault. Every player respawn goes through 0x18E3E0, with no loop,
    and the car races into lap 2.
  - Gallery: 2026-10-10_0531_mvploop58_* shows the car 2 s after a respawn, on the road, upright, facing along the
    bend.
  - Not yet confirmed: an off-road wreck itself was not provoked in this round.
- **Rule.** When a respawned car is in the wrong place, look at the racer's vslot 4, not at 0x11F890. A function
  kept `#if 0` for a harness reason is a trap in every MVP link: enable it with `#if defined(B3_MVP)`.
- **Tooling.** For xemurun `--break` use map symbols, or the VA (0x11000 + the map's section offset). The map's
  Rva+Base column (0x4xxxxx) is not the image VA.
- **Open.** Car-vs-traffic crashes: 0x112E70, plus 0x1084E0 and 0x113960, about 7.5 KB, all traps.
- No drift (2421). Report: build/reports/mvploop58.txt.

## Round 60 (mvp_loop60, 2026-10-10): alignment audit; the spark speed tables

- **`tools/mvpaligncheck.py`** (new; mvplink runs `audit()` after imagebld and prints one `align audit:` line plus
  a `WARNING: misaligned SSE global ...` line per hit; it never fails the link). For every src-defined data
  symbol with an original address (load_name_maps), it compares the original VA with our run-time VA (map VA
  through the PE -> XBE section tables) and collects evidence:
  - one capstone pass over the original .text (function by function), cached in `build/map/sse_refs.json`:
    every legacy-SSE `xmmword ptr` access except movups/movupd/movdqu/lddqu, resolved by displacement or by the
    last `mov/lea reg, imm32` within 12 instructions;
  - *escapes*: `push imm32` / `mov reg, imm32` / `lea reg, [imm32]` of a datum followed by a call within 10
    instructions, counted when the callee has aligned-SSE accesses through registers (the DrawScrapes shape:
    `push 0x54F1A0; call 0x453F0`);
  - the same scan over our linked PE (direct accesses at a misaligned address of ours are definite).
  Classes: HIT (direct, misaligned), HIT-arg (escape, misaligned; verify by hand), arg-ok (verified false,
  `ARG_OK` in the tool), misaligned16 / misaligned8 (alignment lost, no evidence), sse-ok.
- **Validation:** on round 57's bad link (b3: align on the definition) it reports g_scrapeTypes as HIT-arg
  (orig-arg 0x44E9C -> 0x453F0, 6 register movaps; ours-arg likewise). On mvp_57 and mvp_60: HIT 0, HIT-arg 0
  after review. The three HIT-arg rows of the first run were false (ARG_OK): g_carArrowSize (SetImage 0x1C19A0
  takes it in ECX and copies dwords; its movaps reads the colour argument), g_fe_56D810 (0xECB60's movaps is a
  store into the widget), g_fxTable60DFD0 (read with movss). 18 SSE-accessed src globals are aligned (CVec4 and
  the HUD palette carry the alignment on the type); 31 misaligned16 rows have no SSE evidence (scalars, the
  g_axis* vectors read with movss).
- **The spark speed tables (Task 3 cause found).** 0x187E40 (SFxHitCar::Func_187E40) returns early unless the
  contact speed exceeds `tbl[0]`, then ramps the spark rate `tbl[2]..tbl[3]` over `tbl[0]..tbl[1]`. Its tables:
  - 0x60DFD0 {0.894 (2 mph), 8.94 (20 mph), 30, 150}, .CRT$XCU 0x2C75B0; HitSound 0x186BB0, 0x188600;
  - 0x60E010 {6.70 (15 mph), 44.7 (100 mph), 90, 420}, .CRT$XCU 0x2C7510; the body-contact path 0x185C6E;
  - 0x60DFC0 {6.70, 44.7, 90, 360}, .CRT$XCU 0x2C7560; 0x184188, 0x184790 via 0x188600.
  src had `char g_fxTable60DFD0;` / `char g_fxTable60DFC0;` (datadefs placeholders: one byte, the floats read
  from the neighbours) and the 0x185C6E call passed the raw original address `(const void *)0x60E010`. Now
  `SFxSpeedRamp` (include/fx/effectsmanager.h: four floats and a constructor, so the initialisers stay dynamic like
  the original's) and three definitions in effectsmanager.cpp. Census r1: FxBurst182CB0 573, Func_187E40 1019,
  CTrail::AddPoint 3503 hits (round 57: 0 / - / 0).
- **Still not visible:** in r4 the crash into the guard rail (268/269.png, race+40) shows no spark streaks; the
  producers fire now, so the next suspect is the draw side (Mvp_DrawTrail_367C0, the camera history 0x38200).
- Runs: r1 no fault race+0..158 (RT held), r2-r4 no fault. progress.py: 2421 (corona 12/51 unchanged; 24 TUs
  rebuilt through effectsmanager.h). Report: build/reports/mvp_loop60.txt.

## Round 61 (mvp_loop61, 2026-10-10): the `#if 0` bodies

- **Census.** `build/agent_mvploop61/ifzero.py <traps.csv> [census logs]` lists every function body in a `#if 0`
  block (it handles nesting, and takes the VA from the annotation or from the traps.csv symbol). The table is in
  build/reports/ifzero_census.txt.
  - src/ has only 11 `#if 0` blocks and no `NEVER` or `false` forms. 7 of them were trap stubs in link b0 (492 traps).
  - Only CSfxPlayer::PlayAward 0x1407B0 was hit on the race route: 12 hits, the first at the first award cue.
  - `hitbodies.py <run.log>` lists every trap hit in a census run, with each body of it in src/ and the guards around
    that body. No other trap hit in the race has a body under any guard. The remaining race traps have no body
    written at all.
- **Enabled with `#if defined(B3_MVP)`.** Each one was disabled for a harness reason only:
  - PlayAward 0x1407B0: it costs CSfxPlayer::Play 0x141010 its harness match.
  - PickEventCar 0x5EC40: it flips the lo/hi register homes in SetupMultiRace 0x5F4A0.
  - CPartDyn::Func_12C3F0: it costs 0x12C5F0.
  - LobbyTranslateError 0x1BCA20: it costs LobbyGameCallback 0x1BAF10.
  - The per-level swizzle copy in LoadWaterTextures 0x40820 (viewrender.cpp). Its calls were checked against
    0x40963-0x409B8, and xgraphicsltcg's XGSwizzleRect links in the MVP link. The harness LNK1000 crash does not
    happen there.
- **Runs.** r2 (b1) and r3 (b2): no fault in 240 s, and the car reaches lap 2. Nothing was reverted. Traps went from
  492 to 488. No visible change: the award cues are audio, and this track shows no water.
- **Skipped.** Round 59 had these files busy: CKey::Hermite 0x163630, PollAuth 0x96520 and CExtrasCredits::Show
  0x80BD0. None of them is hit on the race route.
- No drift: 2421.

## Round 62 (mvp_loop62, 2026-10-10): size audit of the src-defined globals

- **`tools/mvpsizecheck.py`** (new; mvplink runs `audit(OUT, probe=False)` after the align audit and prints one
  `size audit:` line plus a WARNING per OVERRUN-OURS / UNDERSIZED / UNDERSIZED-XCU row; it never fails the link).
  For every src-defined data global with an original address:
  - *our size*: the decorated name's scalar type (`@@3DA` char = 1, `3MA` float = 4: the linked object, never
    stale), else round 42's sizeof probe (now cached in `build/map/sizeof_cache.json`, keyed by file + mtime;
    mvplink's interior-alias probe fills the same cache), else the map gap (an upper bound only);
  - *the access extent*, from one capstone pass (cache `build/map/size_refs.json`): absolute `[imm32]`,
    `[reg + k]` with reg = imm32, movs/stos through ESI/EDI, and the address passed to a direct call followed into
    the callee's reads off that argument (register arguments, stack arguments through the esp depth or the ebp
    frame, one nested call level). Evidence from the global's own address (or an interior one) is strong; an
    absolute access at va + k, or an address past our size, is weak (it may be an undeclared neighbour);
  - the same scan over **our** linked PE: a read or write through our object's address past its sizeof is
    OVERRUN-OURS, a definite overrun in our image;
  - XCU values: the snapshot bytes at mvplink's `xcu_store_sites`.
  Classes: OVERRUN-OURS, UNDERSIZED (strong original evidence), UNDERSIZED-XCU (the placeholder shape: XCU stores a
  dword at a sub-4-byte object), weak, MISSING-INIT (XCU sets a value, the src definition has none; mvplink's
  `mvp_xcusrc.obj` patches those in the MVP link only), interior (round 42's redirected rows).
- **Validation:** round 57's link gives OVERRUN-OURS for g_fxTable60DFC0 and g_fxTable60DFD0 (the round-60 bug)
  with no hint.
- **mvp_62:** 186 globals; OVERRUN-OURS 1, UNDERSIZED 0, UNDERSIZED-XCU 0, weak 69, MISSING-INIT 7, interior 13.
  Before this round's fixes (mvp_60): OVERRUN-OURS 2 and MISSING-INIT 9.
  - **Fixed:** Mvp_EnvPrepareView_1891F0 (src/world/entitymgr.cpp) read `Field<float>(env, 0x180/0x184)`, past
    our 0x150-byte CEnvironment. The original 0x18950D/0x189557 reads 0x60E1C0/0x60E1C4 by absolute address:
    two file-scope floats set by XCU 0x2C7868/0x2C7888 (0.765625, 1.015625), the sky picture's last band v. Now
    externs g_envSkyBandVLo/Hi (blob-data aliases with the XCU overlay values). Initialisers added:
    g_hudSafeBottom = 458.0 and g_breakerRandScale = 2^-32.
  - **Deferred (round 59's frontend files):** g_promptIconW is passed as a CVec2 to CFeSprite::SetImage and works
    only because our link puts g_promptIconH right after it; 7 frontend MISSING-INIT rows.
  - **weak (69):** mostly runs of XCU-initialised per-TU float constants where src declares only the first (40 in
    frontend widgets). Our code never reads them past the size.
- **Rejected:** counting our absolute accesses in the map gap after an object as overruns gave 21 false rows: the
  map has no symbols for file statics and unnamed data, so the gap is not padding.
- Run r1 (mvp_62): no fault race+0..202. At race+110 a wall scrape drew spark streaks (round 60 had none), but
  this round's edits don't touch sparks; the concurrent rounds 59 and 61 changed src at the same time.
  progress.py on the 3 touched TUs: 2421 (unchanged). Report: build/reports/mvp_loop62.txt.

## Round 63 (mvp_loop63, 2026-10-10): AI avoidance boxes and car-vs-traffic crashes

- **AddBox 0x16E5E0** (aiavoidance.cpp, `#if defined(B3_MVP)`): the avoidance map's per-car box. It is called for
  each near traffic car (AddTrafficCars 0x16EB60, kind 4) and each racecar (CheckTraffic 0x16EA40, kind 5/6). rel =
  our velocity minus theirs, normalised (the racer's forward row when it is under 2^-32). dir/dist run from the
  map origin (+0x20) to the car. A crashing racecar adds its box swept over `dtBetweenEndVehicle` (0x47A198).
  Any other car is added where it is, with the time (dist / (closing x |rel|) - dt/2, at most 8 s) and reach (its
  speed x t x closing) before we get there. Racecars add the aggression offsets (0x47A1BC..C8). Both cases go to
  AIAddSweptBox 0x16D420. 0x16E910 is the function's own tail block, not a separate function. The tuning floats
  are CAITuning fields (0x47A140 + 0x3C/0x50/0x54/0x58/0x7C..0x88).
- **Func_112E70** (entitytable.cpp): a racer's car (slot a) against a traffic car (slot b, kind 3). It runs the
  HandleCarContact hull test. A car that is not crashed is also tested in 2D: the segment along its length
  against the traffic car's, with SegmentSegmentDistance 0x10FCE0. A hit slower than car+0x1534 x 75 mph
  (0x3EBE44; 20 at 0x3EBE48 in the replay) is a bounce: a push-out at +0x130, a capped impulse and rules slot 21.
  Otherwise it takes the crash path: 0x10DCA0 for a racer, 0x10E580 for another car, then 0x114910 (the traffic
  car becomes a pool car) and 0x113960.
- **The fault behind it:** in r1 the first traffic crash got #PF in C_vt_003B1188::Arm 0x125B30 (cr2=0x34). The
  call chain was Func_112E70 -> Func_114910 -> Func_10E580 -> ResetSlot. The pool car's +0x204 matrix pointer was
  null because **InitCrashRecord 0x120BA0 was still a trap**. A --watch on the original's pool car 0
  (0x67EC94) found two writers: 0x109452 stores 0 at world load, and only 0x122830 (called from 0x120BA0) stores
  the real pointer, which is the snapshot at +0x1360. Drafted 0x120BA0 (snapshot copy 0x120EC0, part matrices from
  def +0xD00/+0xB80, bind 0x122830, world and previous matrices, audio record 0x134ED0, box 0x109BB0,
  velocity along +Z).
- **Pool car update 0x120F30** (C_vt_003B11EC slot 0, this=ECX, dt, ret 4). It was a `from=rdata` trap once
  traffic crashes ran. Drafted as `Mvp_PoolCarUpdate_120F30` (trafficwreck.cpp, __fastcall with an unused EDX):
  the section/state bytes, the settled flag of the car and its tow partner, then the wreck step 0x123000. **Not
  drafted:** the tow-link block (+0x2428 == 1, 0x121051-0x121383, ReleaseTowed 0x121400).
- Runs (port 1247, race_start.keys, RT held):
  - Original o2: InitCrashRecord ran twice per traffic crash (the hit car and its partner) at race+146 and
    race+167, both for racer pool slot 0 (the player). No rival traffic crashes in 240 s.
  - Ours r2: one traffic crash at race+150 (oncoming, 150 mph), with the crash camera and IMPACT TIME (gallery
    2026-10-10_0646_mvploop63_...).
  - Ours r3: three, at race+150/155/168. No fault to 260 s; the race goes on after each respawn. The struck
    traffic car is not visible in the crash-camera shots, so whether it is knocked away like the original is not
    confirmed.
- Still traps: Func_113960 (crashed-pair response: separation and impulses, 86 hits in r3), Func_1084E0
  (box-box test, 284), Func_1121F0 (plain car-vs-car, ~1150). A rival-vs-traffic comparison over time was not
  done.
- Rule: **a pool or crash copy needs its set-up function before its users.** Func_114910 (src) called a
  trapped InitCrashRecord, and the converted car faulted on its first use. When a src function hands an object
  to a trap that "sets it up", draft the set-up first. --watch the field in the original to find the setter.
- progress.py on the 3 touched TUs: 2421 (unchanged). Report: build/reports/mvploop63.txt.

## Round 64 (mvp_loop64, 2026-10-10): the car-damage hit step

- **Original chain** (o1, breaks after the race start, 140 s): the per-hit damage step CPartDyn::Func_12E4D0
  runs 1446 times (about 7/s while a wreck tumbles). It is called from SpawnDebrisPiece 0x12FA40+0x489. That is
  called from EntityBankUpdate_110AF0 0x1110E2, the crashed-car branch (+0x210, +0x212 hit, +0x198 == 1). The
  step calls Func_12BEB0 (442 hits), which accumulates the part loads (damage +0xF90). Parts then reach state 2,
  and 0x126D40 (1488 hits) / 0x126520 (1596 hits) swing them. The player's first part step came 6 s after its
  crash.
- **Who writes the part load damage+0xF90:** 0x1253C0 (CarMgrCall's path), 0x126D40, 0x12A8B0 (via 0x12BEB0),
  0x12BEB0 and 0x12C860. 0x12BEB0 and 0x12C860 are reached only from 0x12E4D0. CarMgrCall 0x115130 (0xE6A,
  still a trap) calls 0x1253C0 and SpawnDebrisBurst 0x127180.
- **Drafted** in src/physics/partdamage.cpp under B3_MVP (the test gate B3_MVP_R64 has been removed):
  - CPartDyn::Func_12E4D0. This is the hit step: NearestParts, the 4/5 -> part 3 and 1/2 -> part 0 hinge chain,
    EdgeDots radii, the circle-intersection re-aim of partInput[s].row[2] about X, the PosePart calls,
    0x12E3A0/0x12CEF0, 0x12BEB0, then the skin and hull refit, 0x12C5F0, 0x12C860 and 0x12EBA0.
  - Func_129640, the matrix turn about a pivot on row 2. Its trap returned 0, so r1 faulted with #PF in
    Func_12A8B0+0x219 when it copied rows from that return.
  - Left as traps: 0x12D640 (the 0xD40 hinge solve), 0x12EBA0 (the 0xC75 leaf wear-level maths) and 0x12B390.
- **Result:**
  - r2 (230 s) and r3 (160 s) ran with no fault.
  - The new step runs, but **only once per crash in ours**: 5 SpawnDebrisPiece calls in 125 s, all from
    EntityBankUpdate_110AF0+0x645. The original makes about 7 calls a second per wreck.
  - Parts still never reach state 2: no 0x126D40/0x126520 hit. No deformation is visible.
  - The crashed-car branch needs +0x212 && +0x198 == 1 && +0x194 > 0 every contact frame. In ours that holds
    only at the first impact. Next: compare +0x212/+0x194/+0x198 per frame on a tumbling wreck in both builds (the
    0x109EA0 draft and the 0x123000 settle path).
- **Reason line ("Into The Wall + ..."):**
  - In o1, HudDrawPopupBar 0x4E450 starts 0.1 s after the player's crash and PromptDrawB 0x5B670 2 s after. Both
    are draw callbacks from 0x1C6640 (Draw2DPool).
  - FxBeginResult 0x17ABB0 (called from SetRaceResult) is the crash-camera effect start, not the text. It needs
    the Func_17A8B0 trap.
  - HudDrawPopupBar needs two callees that are neither in src nor in a blob, 0x4ED40 and 0x4E960. Not drafted.
- **Rule:** a trap whose function returns a pointer or a struct (through a hidden return slot) returns 0. The
  first caller that copies from the result faults. Before linking a new path, list the trap callees that return
  a value, such as Func_129640's CMatrix: those need drafts, while void traps can stay.
- progress.py physics/partdamage: 2421 (unchanged). Report: build/reports/mvploop64.txt.

## Round 66 (mvp_loop66, 2026-10-10): car-vs-car contact and slams

- **Drafts** (NONMATCHING MVP, under `#if defined(B3_MVP)`):
  - Func_1121F0 (entitytable.cpp): the plain car-vs-car contact, ~13/s in a race. It pushes the cars apart by
    mass and applies the two-body impulse 0x10F8D0 plus a side push scaled by each car's spin (+0x1408). Above
    150 mph closing speed, g_collideTable may crash either car (0x10DCA0). It then tells the mode (rules slot 25,
    CB3GameMode::V25) the contact kind:
    - 1: a plain bump;
    - 4/6: a light or hard rear shunt (one car's nose at t=1 on the other's tail at t=0, along the car lengths);
    - 3/5: a light or hard side swipe, when the speed beats a line that depends on the heading difference
      (0x41A4C4..CC).
    The attacker is the car behind, unless the other car is 40 mph faster. That threshold is a function-local
    static at 0x754B88.
  - Func_113960 (entitytable.cpp): the crashed-pair response. A driving racer whose impulse beats 5000 (2500
    against a racer's wreck) is crashed too, unless the 1.5 s takedown gap or the collide table forbids it.
  - Func_1084E0 (rigidbody.cpp): the 15-axis OBB separating-axis test, with axis order {0,2,1} from
    0x39A99C.
  - SlamImpl 0x1989A0 (score.cpp): the slam award, reached from Func_197BE0 for kinds 5/6. The HUD flow message,
    the sound cue, the combo, boost to the attacker and away from the victim, the "last slammed by" record
    (+0x16BC/+0x16C0), and the AI victim's rage and headlight flash.
- **Box-test gate.** Func_113960 reads g_app.debug+0x13 (0x4A52B3) absolutely. The original sets it to 1 at
  boot with ResetDebugDisplay 0x116080 (found with --watch 0x4A52B0 in o2). g_app is src-defined, so a blob
  alias of 0x4A52B3 read 0 in our link (r1). Read it through g_app.
- **Original (o1/o2):** side swipes were accepted at race+13.7/35.7/39.6/52.9. There were no rear shunts and no
  150 mph crash starts. SlamImpl fired at race+16..28, and the SLAM pop-up with SCORE 10 showed at race+16
  (gallery mvploop66).
- **Ours:**
  - r1/r2 (the drafts under a test gate): no fault to 240/220 s. Contacts and sparks against rivals; SlamImpl
    ran five times; SCORE 419 on the HUD at race+18 (gallery).
  - r3 (gates lifted): `#PF` at race+137 in Func_10DD20+0x766. This is the tail of crashdirector.cpp's crash
    start, `g_playerFlows[racer->27D0]` with a garbage racer reloaded from its stack slot. The path was
    Func_112E70 (car vs traffic, round 63) -> 0x10DCA0 -> the pair branch of 10DD20. **Open.**
- **Still traps:**
  - ScoreComboStep 0x19A050 (0x389): the SLAM pop-up and the combo points;
  - _f_0011a490 (CVehicle slot 4, contact-triangle re-gather, ~760 hits/s once props are hit, from
    EntityBankUpdate_110AF0);
  - UpdateTakeDownStats (a stand-in with no address, from SetRaceResult).
- **Rule:** when the game reads a field of a src-defined global at an absolute address (here 0x4A52B3 inside
  g_app), don't alias that address: the blob copy is never written. Reach the field through the src global. To
  find which global it is, --watch the address in the original and look at the writer's base register.
- progress.py surfaces / C_vt_003B1108 / score: 2421 (unchanged). Report: build/reports/mvploop66.txt.

## Round 67 (mvp_loop67, 2026-10-10): the wreck's collision hull; first visible crash deformation

- **Divergence.** The crashed-car branch of EntityBankUpdate_110AF0 (0x1110E2: +0x212 && +0x198 == 1 && +0x210)
  fires on about one frame in eight on the original's tumbling wreck and on none in ours after the crash start
  (dumps at the test, o1/r1). Our BuildContactManifold 0x10B500 returned 0 at all 404 wreck contacts (r2).
  Replaying its face clip offline from dumped operands (build/agent_mvploop67/replay.py) showed the cause: the
  wreck's hull planes (car+0x2C0) were NaN and its verts (car+0x540) garbage in ours.
- **Root cause.** CPartDyn::Func_12E4D0's tail rebuilds the car hull (CVehicleTables at car+0x220) through
  PartMeshRefit 0x1314D0 -> PartBoxFit 0x127340 -> PartBoxFromVerts -> BuildHull128180. PartBoxFit was a trap.
  The trap is void with an out-parameter, so it left the box uninitialised, and the first damage hit at the crash
  start (12E4D0 reachable since round 64) destroyed the hull. **Fix:** PartBoxFit drafted from the disassembly
  (partdamage.cpp, B3_MVP block).
- **BuildContactManifold** (first runtime use; hullcollision.cpp). Two semantics fixes from 0x10B96F..0x10BBDE:
  - fixed-axis branch: the ray starts at the mean contact point, and the push is axis * depth * used;
  - angle > 60 block: the push itself is normalised, and the sum is scaled by len * 0.5.
- **Result.**
  - r6: 12E4D0 600 hits by race+175 (was 5 in 125 s), and parts reach state 2 (126D40/126520 traps hit).
  - r7: the player's wreck is visibly crumpled (roof and body) at IMPACT TIME (gallery mvploop67 r7).
  - r6/r8: `#PF` at race+179/183. A ret lands on a float under EntityBankUpdate (esp 0xD003DA48), and the stack
    holds world points with w = 0.532. It reproduced with round 68's xemurun trap-skip fix. **Open**: suspect a
    caller-pop callee of EntityBankUpdate; round 66's contact drafts are in the same link.
- **Rule:** a void trap with a pointer output is as dangerous as a value-returning one: its caller consumes
  uninitialised memory. List both kinds before making a path reachable.
- progress.py physics/partdamage / vehicle/hullcollision: 2421 (unchanged). Report: build/reports/mvploop67.txt.

## Round 65 (mvp_loop65, 2026-10-10): FlowStepA and the race-summary rows; the second race loads

- **Original (o1):** after "Autosave successful", FlowStepA 0x64BD0 runs three times on A: BURNOUT POINTS
  (Func_76430 mode 0), TAKEDOWN BREAKDOWN (mode 1), then done. The flow goes to **SINGLE EVENT / SELECT MODE**,
  not SELECT CAR. A presses alone then lead to RACE / SELECT OPTIONS, the car preview and the second race
  (LAP 1/3). CMovieScreen::Play 0x782F0 and the car-unlock screen 0x71000 are never reached on this route.
- **Drafts (B3_MVP, NONMATCHING):**
  - FlowStepA 0x64BD0 (flow/takedowns.cpp): all 20 cases. The three inlined movie-screen activations are one static
    helper. 0x782F0 and 0x71000 stay traps.
  - CB3PostEventComponent::Func_E6F60 (the score rows of each summary) and Func_E8BC0 (their per-frame reveal), in
    widgets/postevent.cpp.
  - The two runtime-set fade floats 0x56B0E8/0x56B0F4 (300/29.97 and 510/29.97) were dumped from the running
    original.
- **Ours:**
  - r1 (FlowStepA only): BURNOUT POINTS title over an empty panel; A was ignored for good.
    C_vt_003ABF4C::Slot0 waits for CB3PostEventComponent+0x204, and only the trapped animator 0xE8BC0 sets it.
  - r2: all three FlowStepA calls behave as in the original.
    - BURNOUT POINTS shows its rows, totals and Continue (gallery mvploop65), then TAKEDOWN BREAKDOWN, then
      SELECT MODE.
    - SELECT OPTIONS leads to **the second race, which loads and starts** with no fault to 820 s.
    - Differences: red X decals on the road and a full boost bar at the second start; a small empty badge on
      the SIGNATURE row (g_feUV_571A88 is not XCU-set).
- **Rule:** a results screen that shows its title, an empty panel and ignores A usually has a trapped widget
  animator. The screen's Slot0 polls a "reveal done" byte that only the animator sets.
- progress.py flow/awards / CB3PostEventComponent: 2421 (unchanged). Report: build/reports/mvploop65.txt.

## Round 68 (mvp_loop68, 2026-10-10): a trap-skip artefact, combo pop-ups, round 67's fault reproduced

- **Round 66's #PF in Func_10DD20+0x766 was xemurun's, not the draft's.** The trap CCarView::Func_125490 (the
  pair-crash kick) ran just before it. `trap_return()` popped 8 bytes for its three pointer arguments: the
  demangler looked for `@@` to end a class name, and `PAU2@` (CVec4 as name back-reference 2) has none, so the
  third argument was dropped. esp stayed 4 low, and 10DD20's ebp-framed tail reloaded a wrong slot as the racer.
  Fixed in tools/xemurun.py: the name is parsed fragment by fragment, and a class returned by value now also pops
  its hidden result pointer and returns it in EAX. r1 (330 s, RT held) hit the same trap at race+~150 and ran on
  to the end without a fault.
- **ScoreComboStep 0x19A050 and UpdateTakeDownStats 0x197430** are drafted (score.cpp, B3_MVP). The combo now
  posts its messages: TAILGATING 5 at race+19 and GONE FISHIN' with a rival flipping at race+22.5 (gallery
  mvploop68). Message tables: 0x3A4AEB/0x3A4AF7 (repeats), 0x3A4B04 (events, 0x40 = takedown), 0x3A4B18/0x3A4B28
  (slams); points 0x3F75D8/0x3F7600.
- **Round 67's fault is in the default link.** r2 reproduced it at race+151: a return into a float with esp
  ...A48, ebp popped as a float, and the stack holding 16-byte records {x, 0.532, z, y} of world positions. It is
  not a trap-skip artefact: r2 had the fixed xemurun, and round 67 had none of the score drafts. Ruled out
  statically: the local arrays of 0x1084E0, EntityBankUpdate, PartMeshRefit and BuildContactManifold against the
  original frame sizes. Open: break on the returns of EntityBankUpdate's direct callees.
- **Rule:** if a fault follows a skipped trap in the same caller and reads an esp-relative reload, check the
  trap's pop count (`xemurun.trap_return`) against the call site's pushes before touching the draft.
- 2421 matched (unchanged). Report: build/reports/mvploop68.txt.

## Round 70 (mvp_loop70, 2026-10-10): broken parts and the reason-line draw

- **Drafts** (B3_MVP, NONMATCHING, from the disassembly):
  - in traffic/carbody.cpp:
    - Mvp_Func_107950 (box against the gathered triangles: ClipTriangleToBox's slabs in box space, then the mean
      point, the normal sum and the push-out);
    - 0x1220F0, the part contact impulse. It returns j in XMM0, which Ghidra shows as void;
    - CVehicle::Func_126D40, a broken part against the world. It sets the knock-off load of 1000 when j > 300;
    - 0x122270, the part body integration;
    - Func_126520, the hinge step: gravity, damping and drag torques, then the angle limits and the basis rebuild;
  - in hud/crashcombo.cpp: HudDrawPopupBar 0x4E450. Its scale 0x3FCD30 is 0 in the image and 0.0015625 at run
    time (xcu_snapshot.bin).
- **Original (o1):**
  - The crash at race+42 shows CRASHED! and "Into The Wall + 42ft Skid + 0.3s Air".
  - DetachPart has 446 hits from race+31.5. 126D40's knock-off store 0x126FC6 never fires: parts are lost through
    the 12BEB0/1253C0 part loads.
- **Ours (r1, 200 s):**
  - No fault to race+135. 126D40 has 1727 hits, 126520 1730 and DetachPart 58, from the first crash.
  - The wreck is crumpled, with a hinged panel swung up (gallery mvploop70).
  - HudDrawPopupBar runs (274 hits) but draws nothing, because its CFxSlot ring is empty. FxBeginResult 0x17ABB0
    (the slot's +0x11A active flag, +0x11B, the first record) and its reset Func_17A8B0 are traps.
  - The CRASHED! title is missing too. PromptDrawB is about 0xD08 bytes long, not 0x470, and is still a trap.
- **Rule:** if a draw callback runs every frame but draws nothing, look first for an empty data source and a trapped
  producer, not a draw bug.
- 2421 matched (unchanged). Report: build/reports/mvploop70.txt.

## Round 69 (mvp_loop69, 2026-10-10): the second race is reset; the red X rows are a separate draw issue

- **No reset bug in the boost bar.** I compared one run of the original (o1, runs/20261010_081627_b3_mvp) with one of ours
  (r1, runs/20261010_083356_b3_mvp_33). Both used the same keys (A every 22 s from race+200 to +640, RT from +560)
  and set 1 lap at race+3 and race+565. The player's CBoostBar is at racer+0x10D0+0xCC: 0x73B36C in the original,
  g_raceState+0x11E8 in ours.
  - Both builds end race 1 with a full bar (fill 240).
  - Both run the same set-up sequence: CB3World::Release 0x1AA990 after race 1 and again before race 2, then
    CB3Score::Prepare 0x192EA0 for each racer (called many times while loading).
  - In both, CBoostBar::Reset 0x17A3C0 sets fill and earned to 0, and +0x18 (m_pending) survives the reset.
  - Both reach 0x1AB1A0, the end of CB3World::Prepare, at race+358.
  - Our race 2 starts with an empty bar (578.png).
  - Round 65's "full, flaming bar at the start" was a shot at race+500, about 140 s into race 2. The bar was boost
    earned in race 2, not left over from race 1.
- **The second race drives.** The 1-lap poke at race+565 works on both builds (LAP 1/1).
  - The original drives the hill road at 106 mph (611.png).
  - Ours drives for a while and then stops at a crosswalk, facing a row of red Xs (711.png, 847.png) until the run
    ends. It never finishes the race.
  - No fault to 860 s.
  - Round 65 r2 stopped at the same spot.
- **The red Xs.**
  - What they look like: rows of large translucent red crosses, fixed in the world. They line the closed side roads
    at a junction (594.png, 610.png), fade with distance, and are drawn over the buildings.
  - They are on screen in race 1 too (round 68, runs/20261010_082252_b3_mvp_25/214.png), so they are not a reset
    issue.
  - They are not the boost glows. The CB3EffectsManager glow pools are reset each frame as the original does it:
    ResetAnchor 0x17F670 zeroes the counts, ClearLists 0x17F6E0 zeroes the unused ranges, and the pools draw with
    the coronaglow/coronaboost/coronaboostred textures.
  - Most likely they mark the closed roads of the event's route, drawn by a world pass that the original skips or
    draws differently. The candidates are our drafts of the stream's second pass: the chains [t+0x73, t+0x71)
    drawn by Mvp_RenderStreamB_1ADD60, and DrawStreamInstances / DrawCrashProps.
  - That the car stops facing a row of them suggests they stand where the original has the route's barrier walls.
  - Not tested yet: the run that turns the passes off one at a time was planned but not started. It writes a `ret`
    with `--poke` at each candidate's entry (the VAs are in the report).
- No source changes; 2421 matched (unchanged). Report: build/reports/mvploop69.txt.

## Round 71 (mvp_loop71, 2026-10-10): the stack overwrite under EntityBankUpdate was Func_1239C0's wheel arrays

- **The writer is CVehicle::Func_1239C0 0x1239C0** (wheel ground contacts, B3_MVP draft in
  src/vehicle/playercarphysics.cpp). The draft declared `CVec4 top[4], bot[4]; float topY[4], botY[4]` and loops
  `w < m_numWheels` (+0x1169, the model's byte +0xD). Cars have up to **six** wheels: the wheel records
  +0x820 + w*0xC0 end at +0xCA0, the wheel states are +0x4AC..+0x4B1, the wheel matrices +0xCC8..+0xCDC. The game's
  frame holds top[6] at ebp-0x140, bot[6] at ebp-0xE0, topY[8] at ebp-0x78 and botY[8] at ebp-0x58
  (0x123A7E/0x123A8E/0x123ADC/0x123AE2).
- **Mechanism.** In our old frame, bot[] sat at 0xD003DA00..DA3F, directly under 1239C0's saved EBP (DA40) and
  return address (DA44). Mvp_GatherContacts_122D00 pops EDI/ESI/EBX before `call Func_1239C0`, so above those lie
  GatherContacts' saved EBP (DA48) and the PreStep return slot in EntityBankUpdate (DA4C). A crashed six-wheel
  vehicle wrote bot[4] over DA40..DA4F and bot[5] over DA50..DA5F. 1239C0's `mov esp,ebp; pop ebp; ret` then
  popped a float EBP and returned into a float with esp = DA48. That is the signature of rounds 67 r6/r8 and 68 r2:
  two {x, y, z, w=0.532} records at DA40 and DA50 (the two transformed wheel-bottom points, ~8 m apart), EBU's own
  ESI/EDI/EBX intact, EAX=ECX=i and EDX=i*0x40 from 1239C0's last contact-list loop. It was intermittent because it
  needs a crashed six-wheel vehicle near the player.
- **How it was found.** r2 broke at EntityBankUpdate's entry (esp 0xD003DC8C) and after each PreStep call (body
  esp 0xD003DA50 on all 7434 hits). So the PreStep return slot is DA4C, and the faulting `ret` came from DA44,
  the slot of a call made after GatherContacts' three pops. That call is Func_1239C0, and our disassembly put bot[]
  right under it (`[esp+edx+0xC0]`).
- **Fix:** the array sizes now match the game. top/bot[6] and topY/botY[8] in 1239C0, imp[6] in Func_123FD0, and
  saveA/saveB[6] in Func_11BE50 (the game's copies are 0x60 apart at esp+0x20/+0x80, 0x11C074).
- **Result:** two long races on the fixed link without the fault: r5 (293 s, with a break on 1239C0) and r6
  (298 s, lap 2/3 at race+298). The old link also ran clean twice (r1, r4: the fault is intermittent). No 6-wheel
  sample was caught at the 1239C0 break. The cause rests on the frame arithmetic, which puts bot[4] and bot[5] on
  exactly the four smashed slots, and on the game's six-entry arrays.
- **Convention audit of the alias boundary** (scripts in build/agent_mvploop71):
  - aliasconv.py checks every `_f_` alias resolved to src, comparing the decorated pop with the original's ret N
    and register inputs. It found one mismatch, a latent one: `_f_00123000` (C_vt_003B1188 slot 0) resolves to
    `Mvp_CrashParts_123000`, which is stdcall(car, dt) with ret 8. The original is car=ECX with dt on the stack,
    ret 4. Nothing calls slot 0 through the vtable yet.
  - aliaspop.py (src-other-name) and blobconv.py (blob-func) found nothing harmful.
- Unrelated, seen once (r3, old link): a #PF at race+37 in CB3HUDPrimaryMessage::Update -> CFeSprite::SetText+0x129
  (cr2=1), probably from round 70's in-progress HUD edits.
- playercarphysics.cpp 22/54; 2421 matched (unchanged). Report: build/reports/mvploop71.txt.

## Round 72 (mvp_loop72, 2026-10-10): the CRASHED! title; the reason line is blocked by a HUD widget fault

- **Drafts** (B3_MVP, NONMATCHING, from the disassembly; not compared):
  - fx/crashrecorder.cpp, the crash summary recorder at racer+0x2480: reset 0x17A8B0, FxBeginResult 0x17ABB0, the per-frame
    step 0x17AF50 and its parts 0x17B980 (air/landing), 0x17B0A0 (half-turns about the local axes), 0x17B690 (slide
    distance). They fill the 16-record ring that HudDrawPopupBar reads. 0x17BBC0 (end-of-crash ScoreEvent) is a trap.
  - hud/stylisedtext2d.cpp: PromptDrawB 0x5B670 (0xD10 bytes; Ghidra's 0x470 is wrong), the CRASHED! title. Glyphs appear
    left to right, a lens bulge sweeps across, the vertices wobble by cosines, and a growing ghost fades out in 2D mode 1.
  - frontend/widgets/gradientbar.cpp: DrawFeSolidQuad is Draw2DStrip 0x1C7C90 (a #define under B3_MVP); under its own
    name it was an unresolved trap.
  - race/playerflow.cpp: C_vt_003A9510::OnMessage 0x167F50, the player flow's race state. Its NOTIFY 0xE..0x16 move
    the flow into the crash, takedown and finish states. **Held behind B3_MVP_R72** (see the fault below).
- **Original (o1):** the ring at 0x73C650 starts {car,1}, then {0,0xF,ft} (skid), {0,0x19,s} (air) and {0,0x17}. A wall
  crash starts with {0,0,0,0}.
- **Ours:** the ring fills the same way. CRASHED! is drawn with its animation (gallery mvploop72; r8 ungated, no fault
  to 170 s). HudDrawPopupBar and its helpers all run, but the bar stays hidden. The flow never leaves its race state,
  because 0x167F50 was a silenced rdata trap.
- **With 0x167F50 (r6):** #PF in CB3HUD::Update+0x85 at the crash, cr2=1. A widget's m_next (+0xC) is 1. This is
  the same signature as round 71's CB3HUDPrimaryMessage::Update -> CFeSprite::SetText cr2=1. Open.
- **Rule:** a silenced CState::OnMessage rdata trap (ret 0x10) freezes its flow without a fault. When a draw runs on full
  data and shows nothing, check that the state machine fading its widget in actually changes state.
- 2423 matched before and after (no loss). Report: build/reports/mvploop72.txt.

## Round 75 (mvp_loop75, 2026-10-10): the rival's risk test read the wrong channel

- **Method.** Break once per frame on 0x1AE340 (ours `EntityMgr_Prepare`). In both builds, dump the rival's
  avoidance map, its tables and the planner's steer:
  - The rival is aiDrivers[0] at 0x73F190, g_raceState+0x500C.
  - Its map is the planner (+0x1A00) + 0x2B0 = g_raceState+0x6CBC: free m_b at +0x140, kind m_a at +0x40,
    m_440..m_4AF at +0x440 (target +0x460, side +0x4AC).
  - The planner steer is +0x770 (dir) / +0x784 (time) = g_raceState+0x717C.

  `build/agent_mvploop75/av.py` prints one line per frame. sw.py and fill.py add the AIAddSweptBox arguments and the
  fill's raw channel bounds. Note that xemurun prints a break's `--dump` lines **before** its BREAK line.
- **What agreed.** Both builds agree on:
  - the player's kind-6 box: CheckTraffic -> AddBox -> AIAddSweptBox with the same arguments;
  - the channels it fills (0x84-0x90);
  - GenerateTarget's side and target (0x10 -> 2 -> 1).
- **Where it diverged.** In UpdateSteering 0x16AAC0, the original keeps cruising on the avoidance target, with
  +0x770 = (-0.97,-0.22) and 0.48 s. Ours cruised for 3 frames and then went back to the path
  ((-0.47,-0.88), 0.24 s), so the rival drove straight into the coasting player.
- **Cause: CalcRiskOfPosition 0x16FB50** (aiavoidance.cpp). Its job is to give the risk of a point at a given lane/node.
  It takes the point's offset across that lane as a fraction of the lane's length and scales it to the racer's own
  lane, whose length the map's channels are laid out on. The draft had the two lengths swapped. In the original:
  - the queried-lane length stays in [esp+0xc] and is the divisor at 0x16FC6F;
  - the racer-lane length goes into the dead Abs slot [esp+4] at 0x16FBF6 (`movss [esp+0xc],xmm0` with two pushes
    outstanding) and is the multiplier at 0x16FC79.

  The lengths differ whenever UpdateSteering asks about the planner's point m_200 on a later node, so the risk was
  read from the wrong channel. After the fix the function is still NONMATCHING, but closer: entry, frame, slots, the
  IsNearZero-shaped test and the AILanePoint set-up all match.
- **AILanePoint 0x175390: one declaration.** It is now declared `(lane, seg, side, out)`, because all four game call
  sites set EAX (seg) before ECX (lane) (0x16DD46, 0x16DE52, 0x16FBF2, 0x17551E; R9b). The second declaration
  `AILanePointAt` had no definition, so it was a trap in the MVP link. It is removed. AILaneOffset 0x1754B0 now calls
  the real body and stays MATCH.
- **Result** (b2):
  - The rival swerves: vx -11.7 -> -23.0 -> -16 m/s (original -11.5 -> -23.5 -> -17.9).
  - Race 1 with no input: our car stops before the Food Kart junction like the original
    (`gallery/2026-10-10_1058_mvploop75_round-75-race-1-with-no-input-race-37-ou.png`).
  - Race 1 with RT held: about 280 s with no fault.
- **Open.** The kind-4 (traffic) boxes have larger dist/cover in ours at the same position (34.3/5.1 against
  25.0/3.2 at (5113,1964)). The suspect is the traffic velocity AddTrafficCars 0x16EB60 passes.
- **Drift.** ai/ 72 -> 72, with 0 per-function changes. The full run gives 2440 matched (2427 at the start); the gain
  is from the concurrent rounds. Report: build/reports/mvploop75.txt.

## Round 78 (mvp_loop78, 2026-10-10): the flow record is filled by real code

- **g_nearRangeBehindA/B were never garbage.** Round 77 dumped 0x8C0480/0x8C049C, the map's "Rva+Base" column
  (PE layout), not run-time addresses. The original sets 0x5A39E0/0x5A39FC only in the .CRT$XCU bodies 0x2B8D80 and
  0x2B8DA0 (19600.0 from 0x39A850, 15625.0 from 0x39A854). xcu_overlay writes both values into our .data blob, and
  at run time `?g_nearRangeBehindA@@3MA` (0x4D1D40) holds 0x46992000. Use mangled symbols with --dump.
- **CFlowRecord::Func_164080** (harness MATCH) adds a car to the record. It reuses an entry flagged +0x69, or takes
  ring slot m_1034 (a full ring of 30 detaches the old leaf first), and queues the leaf on the pending list. It runs
  in the MVP link (12 hits per 150 s run).
- **Lifting the Func_165FA0 gate** hit three problems in turn:
  - KeyLookupP (a second declaration of 0x175570) had no address comment, so it was trapped and returned 0
    (#PF in Func_166C30, r1).
  - Func_166790, the 16-probe crash-shot chooser, was a trap, so 165FA0 applied an uninitialised snapshot to the
    camera rig (#PF in CCamRig::Prepare, r2). It is now decompiled (NONMATCHING: e on the stack).
  - With both fixed, the run had no faults, but the camera sat inside the scenery (r3) because CFlowSnapshot::
    Func_1664E0, the final mode-3 shot setup, is still a trap.
  165FA0 is back under `#ifndef B3_MVP` until 0x1664E0 and 0x1662A0 are written. r4 frames the car
  (gallery 2026-10-10_1448). The yellow line in the crash view is a world-space line: it moves with the camera.
  Report: build/reports/mvploop78.txt.

## Round 77 (mvp_loop77, 2026-10-10): the crash-end score event is real code

- **0x17BBC0 FxCrashSummaryEnd** (harness MATCH; `src/fx/fxcrashend.cpp`, to be merged into crashrecorder.cpp) replaces
  the trap hit at each crash end. It picks the one score event that names the crash and tail-jumps to
  CScoreCombo::ScoreEvent 0x199E10. In r2 it ran at both crash ends with no fault.
  - Matching cause: a value read through a local pointer into the object (`axis[0]`) and again through the base is
    not CSE'd between the two forms. The game reloads +0x170 there; reading it through `axis` cost a register.
- **CFlowRecord::Func_1645A0** (near-miss table, NONMATCHING, 44 lines) is in the MVP link and runs cleanly.
- **CFlowPartState::Func_165FA0** (NONMATCHING) is `#ifndef B3_MVP`. In r1 it faulted at the first crash, reading
  `m_entries[m_cur]` with m_cur = -1, because CFlowRecord::Func_164080 (which fills the record) is still a trap.
  Lift the gate after 0x164080 is decompiled.
- g_promptIconW became `g_promptIconSize` {42, 32} (8 bytes); the size audit now reports 0 undersized globals.
- r2: CRASHED! + "Into The Wall + 36ft Side Panel Skid + 0.3s Air + 120ft Skid". The yellow scribble under the
  bar is still there. Our g_nearRangeBehindA/B copies hold garbage mid-race (not 19600/15625).
- Report: build/reports/mvploop77.txt.

## Round 76 (mvp_loop76, 2026-10-10): the crash reason line was 0.001 units wide

- **The R72 gate is gone.** C_vt_003A9510::OnMessage 0x167F50 (harness MATCH) is now in the default MVP link.
  - Round 72's fault (CB3HUD::Update, a widget's m_next = 1) did not come back on today's tree. Runs r1-r6 on
    the R72 link had 6 crashes and no fault.
  - Write watchpoints (`--watch`) on the m_next of all 9 race widgets and on g_hudManager.players[0].widgets fired only in
    CB3HUDManager::Construct and Register. The widgets are .data blob statics at their original addresses: 0x3FD4A0,
    0x3FD4F8, 0x3FD550, 0x3FDC00, 0x3FDD48, 0x3FE268, 0x3FF2C8, 0x3FF304, and 0x3FF338 (the popup bar).
  - The likely earlier cause is round 71's Func_1239C0 stack overwrite, now fixed. This is not proven.
- **The state flow agrees with the original** (o2 vs r6).
  - At a crash: the flow's ENTER, CB3HUD::SetState(2) from CB3PlayerCar::Slot3 (0x18C812), then NOTIFY 0x13.
  - About 5 s later: NOTIFY 0x11 (-> SetState A6D42A7F), LEAVE, and SetState(1) from Slot4 (0x18C927).
- **Cause.** HudDrawPopupBar 0x4E450 ran in both builds. Dumping the sprite copy that the view passes (`*esp+0x4`)
  showed the difference in size.x:
  - original: pos (0, 365.4), size (640, 23.3);
  - ours: size.x = 0.001.

  CB3HUDCrashCombo::Init 0x4EDC0 takes the panel width and the bar extent.x from [0x54F5C0]. That is the TU's H5
  copy of 640, filled by .CRT$XCU. The draft used kH4_Epsilon. The harness masks addresses, so it cannot see which
  static a load reads. Init is still NONMATCHING; its status is unchanged.
- **Result (b3):** a crash shows CRASHED! + IMPACT TIME + "Into Car + 58ft Side Panel Skid + Into Rival + 0.8s Air +
  Wing Mirror Crush", with the newest entry scaling in from the right
  (`gallery/2026-10-10_1202_mvploop76_round-76-crashed-with-the-reason-line-in.png`). A 360 s race with RT held had
  7 crashes and no fault.
- **Open:** a small yellow glyph under the bar at x of about 615 (IMPACT TIME's A icon?). g_promptIconW is undersized
  (4 bytes against 8). 0x17BBC0, CFlowRecord::Func_1645A0 and CFlowPartState::Func_165FA0 are still traps.
- race/playerflow 15/19 and C_vt_003AB32C 1/7, both unchanged; 2448 matched. Report: build/reports/mvploop76.txt.

## Round 74 (mvp_loop74, 2026-10-10): blob-interior redirect, slot conventions, Class::Method aliases

- **The blob copy of a src-defined global.** The `.rdata`/`.data` blobs carry the original sections whole, so the
  original storage of every global our src defines is still in the image, as a copy nothing writes. Any
  relocation that lands there reads stale data. `redirect_blob_interiors()` (tools/mvplink.py, after
  `redirect_interiors`, before imagebld) rewrites every HIGHLOW base-relocation site of `default.exe` whose value
  lies in `[copy(va), copy(va) + sizeof)` of a src-defined global to our definition + offset. Sizes come from the
  decoration, `build/map/sizeof_cache.json` or `sizeof_probe`. Skipped: reverse-shape interiors (round 42 points
  them at the blob container), windows nested in another (fwd-src interiors), partial overlaps, and globals whose
  original address is 16-aligned (size >= 16) while ours is not (a movaps through the other name would #GP).
  End-of-object values are counted, never rewritten (56, all the start of the next scalar). Log:
  `<link>/blob_interior_redirects.csv` (one row per site, then windows and notes). On by default;
  `--no-blob-interior-redirect` turns it off.
- **Result (mvp_74):** 30 sites into 172 windows (11 alignment skips, 7 reverse, 6 nested). No site came from blob
  code: RW/EA online never point into game globals. All 30 are src code reaching a src global under a second name
  that round 42 missed:
  - **same identifier, two types**: `include/ai/aispline.h` declares `CVec4 g_splineBasis[8]` (aliased to the blob
    at 0x417390), trafficsystem.cpp defines `float g_splineBasis[8][4]`. interior_pairs skips pairs with the same
    `ident`, so AISplineEval 0x1792F0 read the blob copy (8 movaps sites). trafficmodels' definition is now
    `__declspec(align(16))` (ours was 0x...68: the redirect would have faulted).
  - **reverse shape beyond the 16-extern net**: g_fe_553F44 / g_fe_55490A / g_fe_554948 / g_fe_55494A are src
    globals inside the blob-aliased widget manager, reached through it from the online/profile screens (22 sites).
  - g_feAtlasSize +0x18/+0x1C (2 sites) is now skipped by the alignment rule (ours not 16-aligned).
  - Round 66's g_app+0x723 shape has no site left (Func_113960 reads through g_app since round 66).
- **Slot 0 of C_vt_003B1188** (`_f_00123000`): Mvp_CrashParts_123000 is now `__fastcall(CVehicle *, int, float)`
  (car=ECX, unused EDX, dt on the stack, ret 4), as the original. Its two src callers pass 0. The other slots
  were already right: 1 NullFunction, 2 Arm (ECX, ret 8), 3 Reset (ECX), 4 0x122D00 (fastcall ECX), 5 0x1A98D0
  (thiscall).
- **`_f_0011a490` was a trap for a tool reason.** CVehicle::Func_11A490 has been decompiled since p227_veh
  (NONMATCHING regalloc only). mvplink's `src_va` picks the map symbol by substring of the FUNCTION annotation's
  name, and `CVehicle::Func_11A490` is no substring of `?Func_11A490@CVehicle@@QAEXXZ`. It now retries with the
  decorated fragment `?Method@Class@@`. That aliases 3 traps to src: `_f_0011a490` and the two `V20`
  (`_f_00029080` C_vt_003AA240, `_f_00029d30` CModeCOnline). The pass-1 map is kept as `default_pass1.map`.
  `build/agent_mvploop74/qualtraps.py <link>` lists src-annotated traps. The other 8 have names that are absent
  from the pass-1 map (not compiled in the MVP build, or decorated annotations that don't match).
- **Runs** (port 1247, race_start.keys, RT held):
  - r1: race+210 s, no fault, HUD and laps normal.
  - r2: break on Func_11A490 armed at 110 s: 8040 hits in 90 s on the prop objects (ECX 0x63C190.., stride
    0xF00), no fault. Shot 432 shows a prop hit with sparks and the prop thrown.
- progress.py playercarrumble 22/54, traffic/trafficwreck 6/10, trafficmodels 27/59 (unchanged). 2423 matched in total.

## Round 73 (mvp_loop73, 2026-10-10): the red X rows are real; race 2 stops because a rival does not swerve

- **The red Xs are not a bug.** The original draws the same faded rows of red crosses at closed side roads
  (runs/20261010_091005_b3_mvp/112.png at race+19, left of the hill junction; gallery 2026-10-10_0911_mvploop73_*).
  They fade in as the car gets close. Round 69 saw them only in our build because the original's car never stopped
  near a closed road.
- **Why race 2 stops (chain of events).**
  1. Both builds coast after the rolling start.
  2. The original stops at the curb before the Food Kart junction. Ours stops on the crosswalk inside it.
  3. At about race+505, crossing traffic turns our parked car toward a closed side road.
  4. With RT from +560, it drives into that road's invisible wall (the X row) and stays there. This last step is
     correct game behaviour.
- **Reproduced in race 1 with no input.** Break once per frame on 0x1AE340 (ours EntityMgr_Prepare) with
  `--break-log 380` and dumps of the player's velocity (0x667E90+0xB0, w = speed m/s), position
  (`*0x668094@0x30`) and +0x1524 (4 during the rolling start).
  - The player's car is the same in both builds for 300 frames, including the handover frame.
  - A rival (vehicle `*(g_raceState+0x744C)` = `*0x7415D0`) swerves around the player from frame ~290 in the
    original. In ours it goes straight and rear-ends the player at frame ~355. That push carries our car into the
    junction.
  - With `--blob-interior-redirect` (g_splineBasis) the rival's acceleration stall (24.9 m/s for frames 288-306) is
    gone, but it still does not swerve.
  - **Open:** the AI's avoidance / overtake steering.
- No src changes. Report: build/reports/mvploop73.txt.

## Round 79 (mvploop79, 2026-10-10): the crash camera picks a clear shot

- **0x165FA0 is live in the MVP link (gate lifted)**, with its callees:
  - CFlowSnapshot::Func_1664E0: the final mode-3 shot setup plus the frustum weight. The game inlines Func_166DA0
    there. Returns float. NONMATCHING, harness-visible.
  - 0x1662A0: the re-frame test. It is under `#ifdef B3_MVP` because, harness-visible, it costs Update 0x165940
    its match: 0x165FA0's `this` moves from EDI-direct to an EAX copy. The bisection is in the report.
  - FlowQueryCb 0x164AD0: the visibility callback. A first draft, harness-visible.
- **A trapped callback fails silently.** With FlowQueryCb still a trap (id 33), r1 ran clean but every candidate
  shot scored 0, and the crash camera sat behind trees (runs/20261010_152017_b3_mvp_22/273.png).
  With it decompiled, r2 frames the car centred and unobstructed (runs/20261010_152947_b3_mvp_22/213.png). Both
  runs were 150 s with no fault.
- Return values the caller reads (EAX/AL/XMM0 after the call) made 0x166D60 MATCH and fixed 0x1666A0's `this`.
- Report: build/reports/mvploop79.txt.

## Round 80 (mvploop80, 2026-10-10): the yellow scribble and the rival's traffic boxes

- **The yellow scribble under the CRASHED! bar was a 2D draw, not a 3D line.** The original has no such line
  (o1 runs/20261010_174114_b3_mvp/119.png). A Draw2DPoly break armed after HudDrawPopupBar showed that the only
  yellow polygons come from PromptDrawB -> PromptDrawA -> DrawFadeQuads (the CRASHED! title). DrawFadeQuads 0x5DD40
  runs (count + 2) / 6 passes (0x5DE35: `mul 0xAAAAAAAB; shr edx,2`); the draft had / 3, so it drew as many quads
  again from stale g_2dCorners (the reason line's glyphs, which is why the scribble moved with the reason text). Fixed
  in stylisedtext2d.cpp: r2 shows four crash screens with nothing under the bar (runs/20261010_175549_b3_mvp_22/239.png).
- **The rival's traffic boxes now have the original's size.** AddTrafficCars 0x16EB60 uses the traffic frame's
  forward row (0x16EC02 `add ecx, 0x642C30`, g_trafficFrames 0x642C10 + 0x20) times the route speed; the draft
  read the up row. In r3 (race 1, no input) the first 136 kind-4 boxes agree with the original's o2 within 0.04
  (fr162: dist 33.26 / cover 4.39 against 33.27 / 4.39; before the fix 45.87 / 7.28).
- Neither bug was visible to the harness: it masks the global's address (with the folded field offset in it), and
  /3 and /6 differ only in a shift count, in a function that is NONMATCHING anyway.
- Still different: the green A icon to the left of IMPACT TIME is missing in our build. 0x1662A0 is still MVP-only
  (re-checked: harness-visible, Update 0x165940 still loses its match).
- Report: build/reports/mvploop80.txt.

## Round 81 (mvploop81, 2026-10-10): the A button icon of IMPACT TIME

- **The icon is CB3HUDLap (hud/buttonprompt):** an "A_Button" image sprite (CFeSprite::SetImage 0x1C19A0) next to the
  IMPACT TIME label, with uv0/uv1 from the file static s_buttonUV (0x54F800, built by its own .CRT$XCU entry).
  A break on CB3HUDLap::Update 0x51230 in both builds showed the same pos, size, colour and texture. Ours had uv
  (30, 610)-(27, 31) where the original has (1/32, 1/32)-(1, 1), so the icon sampled outside its texture.
- **Cause: mvplink's generated initialisers.** A `--watch` on our s_buttonUV (0x6E9868) showed the CUVRect
  constructor writing the right values, then `_MvpXcuSrcInit` overwriting them. The initialiser bounded each src
  global by the gap to the next public symbol. The map lists no file-static data, so g_feGlyphUv[4] (0x40 bytes)
  got a 0x70 gap that covered hud/buttonprompt's statics, and the original's bytes past g_feGlyphUv went into them.
- **Fix (tools/mvplink.py):** both generated initialisers (mvp_xcusrc.obj, mvp_srcdata.obj) are now also bounded
  by sizeof, from build/map/sizeof_cache.json (`known_sizes()`). The XCU initialiser went from 173 dwords to 77;
  27 globals were cut back to their size. In r3 (build/mvp_81, 150 s, no fault) the crash screens show the green
  A left of IMPACT TIME (runs/20261010_184002_b3_mvp_22/326.png).
- 0x1662A0 is still MVP-only. The inlined CFlowTimer::Start's constant `i174 = 6` is what makes 0x165FA0 hoist 6
  into ESI: from a volatile, the hoist goes away. But no source form of Start tried so far removes it
  (ltcg-matching.md esc17, "Open (mvploop81)").
- Report: build/reports/mvploop81.txt.

## Round 82 (mvploop82, 2026-10-10): the two-race loop completes; the takedown award

- **Regression check after round 81's initialiser change** (build/mvp_82, r1 860 s, no fault): race 1 -> results ->
  AUTOSAVE -> BURNOUT POINTS -> TAKEDOWN BREAKDOWN -> SELECT OPTIONS -> race 2, which now drives and finishes
  (CONGRATULATIONS, runs/20261010_185435_b3_mvp_22/853.png). Nothing regressed in the shots.
- **TAKEDOWN BREAKDOWN rows stayed 0** although RACE RESULTS said TAKEDOWNS 2 (the original shows STANDARD 1 for one
  takedown). Traced with write watchpoints in the original: Func_61CF0 copies the counters from CRacer::Retire
  0x18E050's snapshot of CRaceProgress (racer+0x10D0 -> +0x16D0), and the live counters CRaceProgress+0xBC/+0xC0/+0xC4
  are incremented by CAwardTracker::Credit 0x1994D0. That was trap 12 (`va=?`) in our link, so takedowns never
  counted by kind and never paid takedown points (BURNOUT POINTS' TAKEDOWN BONUS was 0 in every round).
  Credit is now in score.cpp (harness-visible, NONMATCHING); r3 hit it twice without fault (both takedowns were
  rival ones, so the player's rows still need a run with a player takedown).
- **Initialiser audit:** g_unitX/g_axisPosY were already copied at 16 bytes (bounded by the next original global);
  only `data_zero_report.txt` printed the gap (48/64) and listed g_saveLoadResult as STILL ZERO. The report is now
  bounded by sizeof too. Of 204 src globals with an original address, 27 are cut by sizeof and one has no size
  (g_pD3DDevice, gap 4).
- Reading `mov esi, A; sub esi, ecx; lea eax, [ecx+K]; ... [esi+eax]`: the base is A + K, not A (a wrong turn here).
- Report: build/reports/mvploop82.txt.

## Round 83 (mvp_loop83, 2026-10-11): the CB3HUDSpeedo #PF was a swapped SetBarSlot call

- **Cause.** `#PF cr2=1` at CFeSprite::SetText+0x129 (`mov [ebx], ecx`, a write) means the sprite `this` was 1: g_speedWidget0
  +0x20 (m_sprites[NUMBER]) had been overwritten. `xemurun --watch 0x32d448` (VA from the link's map symbol) on the faulting
  link (82c; the fault repeats at ~60 s on the race.keys route) logged the writer as the second hit:
  SetBarSlot+0x89 with edx = 0x23. CB3HUDPrimaryMessage::Refresh (awardmessage.cpp) passed (slot, 1) where the original (0x54A1F,
  0x54A2F) passes edx = idx = 1, ecx = value (the award value, then 0); `w->m_slot[idx]` with idx up to 0x23 stored 1 up to
  0x8C bytes past the 2-entry array, onto the next static widget. Intermittent because it needs an award value > 1.
- **Fix.** Callers pass SetBarSlot(1, slot, w) and (1, 0, w) (src + the hud/hudscore harness driver). hud/hudscore 5/6 and
  strikeout 11/23 unchanged. The harness MATCH never saw it: under /GL the callee takes idx in EDX whatever the
  declaration order, and the driver used the same swapped order.
- **Smoke.** Loop on build/mvp_83b passed twice (all milestones, no fault; race 1 finish 193 s, race 2 finish 385 s; a third
  run's race 1 car stuck against the bridge rail, a divergence, not a fault). The loop golden was re-recorded;
  `smoketest --record-golden` now accepts a run whose only failures are NEW traps; loop shots are absolute (20:5) because
  `race+` counted from race 2.
- **Car select (bug 3), compared with the original (carsel.keys / runcar.sh):** ours draws a noise texture where the garage
  scene is, no centre 3D car, a stale header string, and overlapping list cars. Not fixed; see build/reports/mvploop83.txt.

## Round 84 (mvploop84, 2026-10-11): car select screen, first drafts

- **Missing pieces (all skipped traps in the car-pick screen):** the lobby 3D pass `EntityMgrSetLobbyCursor` 0x1AE6F0 (called every
  frame by FeLoaderSlot3 0x14D20: EntityMgr_Prepare for view 0 without a stream, a cube pass 0x3FEE0, the garage = g_meshRenderer's
  "static.dat" world, and the selected car drawn mirrored then upright), `Func_BA1C0` (the loader picture's four sprites) and
  `Func_C0230` (the show-car state machine; it sets g_feLobbyCursor, which is CB3CarViewComponent::m_slotB, so with it trapped the cursor
  stays -1 and no centre car is ever loaded).
- **Drafted (B3_MVP, NONMATCHING):** 0x1AE6F0, 0x3FEE0 (face loop shared with 0x3FA20 via Mvp_CubeFaces), 0xBA1C0. They run every
  frame without fault, but the noise background stays: a purple clear inside 0x1AE6F0 never showed, so the noise quad is drawn by
  something else or samples another RT. Func_C0230 is decoded in build/reports/mvploop84.txt (not written). Next: break/watch the
  composite quad's `D3DDevice_Begin` to see which draw covers the 3D pass; write C0230; check Func_D2020 / Func_CB5F0 traps.
- Race smoke on build/mvp_84d: faults 0, 4/4 shots OK (one unrelated new trap). Report: build/reports/mvploop84.txt.

## Round 85 (mvploop85, 2026-10-11): trailer trap fixed, car select scene renders

- **Race smoke PASS again.** The new trap was `CB3TrafficVehicle::InitaliseTrailerPosition` 0x1A8220 (reached once Setup left B3_MVP). It is
  now harness-visible source in trafficvehicle.cpp (NONMATCHING, one register swap; stand-in removed from trafficvehicle.axle.cpp). The racer
  loop matches once the near-traffic arrays are written as members of `g_trafficSystem` (see ltcg notes in the report).
- **Func_C0230 written** (carview.cpp, harness-visible, NONMATCHING; harness gains real SetCar, PlayStart/SlotIndex stand-ins). With the
  show car loaded the lobby 3D pass shows: garage, mirrored floor, big centre car (ours build/xemurun/runs/20261011_013956_b3_mvp_22/98.jpg
  vs original .../20261011_001509_b3_mvp/82.jpg). The "noise background" was the unrendered scene sampled by the FE camera sprite.
- **Still wrong on that screen:** header "From The Ashes" (should be SELECT CAR), list cars 1.6x and overlapping, stat labels/bars misplaced and
  purple. Func_C0960, Func_D2020, Func_CB5F0 are still traps. 0x1AE6F0 / 0x3FEE0 / 0xBA1C0 remain B3_MVP drafts.
- Race smoke PASS on build/mvp_85b (faults 0, new traps 0). Report: build/reports/mvploop85.txt.

## Round 86 (mvploop86, 2026-10-11): takedown camera white screen, crash camera cars

- **Bug 5 (white takedown camera): cause found.** CFlowTimer::Apply calls state->Enter (slot 2); for the orbit camera (vtable 0x3A94FC) that is 0x15F0A0,
  which was a trap (id 351, hit right before the white shot). It is now `C_vt_003A94FC::V02` (cameratuning.cpp, NONMATCHING: convention and calls match,
  frame/scheduling left). No takedown happened in the later runs, so the fix is not yet confirmed on screen.
- **Bug 4 (other cars gone in the crash camera): reproduced, not fixed.** A flatbed visible before the hit disappears in the crash camera
  (build/xemurun/runs/20261011_022841_b3_mvp_22/243.jpg vs 253.jpg); rivals stay. Traffic goes through the MVP draft 0x1A4710 which omits the
  flow-car loop (g_flowCars 0x731E90), the stream visibility table and has no source for the VIP bit (+0x174 & 4, exempt from the distance test).
  See build/reports/mvploop86.txt for the next steps.
- **Matching side effect:** AILaneRight2/3 (0x1744F0, 0x174580) MATCH once their bodies re-read the field chains at every use (v=ESI, out=EDI, frameless).
- Report: build/reports/mvploop86.txt.

## Round 87 (mvploop87, 2026-10-11): traffic in the crash camera, takedown camera confirmed

- **Bug 4 fixed and confirmed.** 0x1A4710 (CB3TrafficSystem::Render) is now written whole from the disassembly as `RenderTraffic` in src/world/trafficsystem.cpp
  (harness-visible, TARGET in harness/world/trafficsystem.render.cpp, NONMATCHING; the MVP draft in trafficvehicle.cpp is gone). The missing piece was the
  FLOW-CAR loop: a traffic car a racer hits leaves the near list and becomes a `g_flowCars` physics body (draw view at car+0x1360, flag block +0x13E0), and the
  game draws those in a second list (sorted by distance and by the dword at +0xC that the game never writes, comparator 0x1A46F0 = CompareByKeyDword12, MATCH).
  The VIP bit +0x174&4 turned out not to matter. Also written: the stream-block visibility batch (CDriverBatch ids + a visibility byte per entry), the
  "camera inside the car" flag (+0x17A bit 1, flow flags 0x4D0740 bit 2), the wheel spin/steer matrices (AxisAlignedRotation about X +-spin, front wheels also
  about Y -steer, products via CMatrix::operator* out of line), the car lights (0x187C70) and the traffic-light glows (CGlowModelRef::Streak per phase colour).
  Evidence: seeded run build/xemurun/runs/20261011_031056_b3_mvp_22/255.jpg (race+21.2 s, "Into Flatbed + Payload Spill": the flatbed trailer is drawn next to the
  wreck; round 86's 253/255 had only the wreck).
- **Bug 5 confirmed fixed.** Unseeded run build/xemurun/runs/20261011_031905_b3_mvp_22/207.jpg (race+26.2 s): "TAKEDOWN 2-IN-A-ROW 1300" with the takedown camera on the
  upturned rival car, not white; the V02 BREAK fired at the same second. (Small blue blocks in two corners of that shot: not investigated.)
- Bug 6 (AI cars pop through the player when rubbing): first diagnosis only, see build/reports/mvploop87.txt.
- Report: build/reports/mvploop87.txt.

## Round 88 (mvploop88, 2026-10-11): physics bugs 6 and 1, causes in code

- **Bug 6 (AI cars pop through the player when rubbing).** Func_1121F0 (the car-vs-car pair resolver) checked out line by line against the disassembly; the wrong
  data comes from the hull contact generator it calls. CollideHulls 0x10AC20 (src/vehicle/hullcollision.cpp, NONMATCHING with the note "ops agree") read and wrote
  prevMatrixB's row 3 (pair+0x190) in two places where the game uses matrixB's row 3 (pair+0x150): `c2 = TransformPoint(prevA, matB.row3)` (0x10AD2A, c2 picks
  A's silhouette edges and is the ray direction of A's depth) and the final "move apart" (0x10B1F3, A's move goes to matrixA row 3 at pair+0x60, B's to
  pair+0x150). 0x1121F0 and 0x113960 read `work.matrixB.row3 - carB.pos` as B's push-out, which was therefore always 0. Fixed. Static evidence only: the macro
  race never rubs, so no teleport was reproduced or confirmed gone.
- **Bug 1 (wreck slides as on ice).** Func_123FD0 (wreck wheel/suspension step, called by 0x123000) had been drafted without its crashed-car blocks. One is the
  wreck's tyre friction (0x1248EA): per grounded wheel, when +0x210 is set, +0x116B clear and speed > 0.1, an impulse of -0.75 * mass * numWheels * (|v.right| + 1)
  along the normalised contact-point velocity (halved for a car not driven unless the damage block's +0x101B is set), applied at the wheel contact point
  (+0x830 of the wheel record). Also the spring softening above half of 0.75 * travel (0x1242E5). Both written; the function moved out of B3_MVP
  (harness-visible, NONMATCHING, harness stand-in for Func_106720). The player did not crash in the runs, and the original's seeded run had no wreck either,
  so there is no on-screen/measured confirmation yet; 0x109EA0's friction was verified faithful (constants included).
- Bug 2 not started. No match lost (2509); race smoke PASS on the first fix link (build/smoke/20261011_042430_race). Report: build/reports/mvploop88.txt.
- **Rule:** a NONMATCHING note that says "ops agree" does not vouch for the destination of each store; compare the field each load/store uses (here
  [ebp-0x74] = pair+0x60 and [ebp-0x2c] = pair+0x150) when the function feeds a visible bug. Draft headers that say "left out" are the first place to look for
  behaviour bugs.

## Round 89 (mvploop89, 2026-10-11): the loop "stuck player" is the macro; car select screen fixes

- **Loop smoke, player at 0 mph (r85, r88): macro variance.** loop.keys released RT after 145.25 s (run clock ~192 s, the user's lap-1 recording). The failed
  runs (build/xemurun/runs/20261011_044138_b3_mvp_22: `[192.2s] key rt up`, POS 6/6, crash + respawn traps at 176 s, 82 mph at 195 s, 0 mph in the town street
  at 230 s, shots 306 / 340 / 365) were late over the line, so the car coasted to a stop short of it. Race 1 normally finishes at 178-186 s (ours) / 198 s
  (original, which coasts over the line too). Not a trapped respawn: the respawn worked (82 mph afterwards). Peeks of g_playerCars[0] every 20 s on 4 ours runs
  and 1 orig run (build/agent_mvploop89/{o1,o2,o3,p4,p5,g1}.log, parse.py): throttle +0x1400 = 1.0, speed 30-65 m/s, all finished; the original and ours both show
  a +0x210 = 1, +0x212 = 1, throttle 0 frame at race+110 s that recovers. Fix: loop.keys race 1 `rt*200` (race.keys already had 200 s, hence no race failures).
  Note: the HUD's POS shows 6/6 while the results say 1st place (shot 265.jpg vs 272.jpg of run 20261011_045741): the HUD position is wrong in ours (open).
- **Car select screen, three of the four leftovers fixed** (screenshot ours: build/xemurun/runs/20261011_055801_b3_mvp_22/110.jpg; original: .../20261011_001509_b3_mvp/82.jpg):
  - header: FeSetScreenHeader (g_gameMode = 1, mode 9, id 0 in both) used strings[0x1EA] ("From The Ashes") where 0x71F4D loads `[ecx+0x5A8]` = strings[0x16A];
  - list cars: Func_BCBA0's vehicle icon size is (local_60, local_70) = (120, 60), selected (150, 75); the draft passed (h, h);
  - stat labels / bars: C_vt_003AB578::Init (matched, so the harness could not see it: addresses are masked) stored the two cursor positions through `g_feTune[0x58/4..]`
    = 0x406A88 (the arrow colour in .rdata: arrows (0.789, 0, 1, 1) = purple) instead of 0x570088, so Open read zeros and put both labels at x = 0. Now `g_carCursorPos`.
  - **Rule:** a MATCH does not prove which global a store goes to (the harness masks addresses). When a matched Init writes through an array index, compare the
    absolute address with the disassembly (`movss [0x570088]` vs g_feTune+0x58 = 0x406A88).
- Method for "wrong text": break on the widget's SetText in both builds with `--dump *esp+0x4:10` (original: text pointer at [esp+4]); same style, different pointer = wrong index.

## Round 90 (mvploop90, 2026-10-11): HUD position, wreck decay, crash-time traps (no code change)

- **HUD POS 6/6 is the original's behaviour.** `--peek race+T:<g_raceState>+0x111C` (racer 0's rank word, +0x18 numRacers, +0x20 numHuman) at race+20..160 s gives 4/6/6 then 6 6 6 ... in both builds (seeded). Rank re-sorts finished racers first only at the finish, hence "1st PLACE" on the results. Method: compare the widget's source value with the original at the same race time before hunting a bug.
- **Bug 1 confirmed**: forced wall wrecks (build/agent_mvploop90/crash.keys = race.keys + left stick at race+22; 0.7 s `--peek` of g_playerCars[0]+0xB0..+0xBC, +0x210). Original 71 -> 26 -> 8.2 -> 7.4 -> 4.2 m/s in ~2.2 s then respawn; ours 27 -> 19 -> 15 -> 4.5 -> respawn in ~2 s. Wrecks happen in only some runs (timing).
- **Bug 6**: no rub seen in 6 runs; unverified.
- **Bug 2 first diagnosis**: both builds deform; ours is dark purple-red, no shattered glass, stretched slivers. Still TRAP stubs hit at every crash: 0x12B390 (0xB15 bytes: part skin blend, bone matrices x weights into part+0x1B0, basis rebuild with MakeBasis/LookBasis for part states 6/2, wheel loop; disassembly in build/agent_mvploop90/d12b390.txt), 0x12D640 (hinge solve), 0x12EBA0 (wear level). All in partdamage.cpp. Next: draft 0x12B390.
- Smoke on build/mvp_89: race PASS (build/smoke/20261011_063636_race), loop PASS (20261011_064029_loop); traps 417 as in round 89.

## Round 91 (mvploop91, 2026-10-11): bug 2 (crash deformation) fixed: the three crash-time traps are real source

- `Func_12B390` (part skin blend, 0xB15 bytes), `Func_12EBA0` (wear level; sets the detach flags damage +0xF78..+0xF8C that shatter glass/parts) and `Func_12D640` (hinge solve, 0xD40 bytes) are now harness-visible source in `src/physics/partdamage.cpp` (NONMATCHING first drafts; drivers/stand-ins: `PIN_FUNC` for the two stdcall ones, `CallHinge` for the EBX one, a MakeBasis 0x121C00 stand-in in `harness/physics/partdamage.standins.cpp`). 0x12EBA0 is the five part boxes of `GetBox` 0x128D40 expanded inline (GetBox's body is now the shared `GetBoxFrom`); the game takes (min - max) for boxes 4 and 5, so those two fractions are always 0. Physics_002: 14 matched before and after.
- Runtime: tools/macros/crash.keys (moved from the round 90 scratch) forces a wreck. mvp_91 (12B390 + 12EBA0): car bright red again instead of dark; mvp_92 with the first 12D640: `#PF` in EdgeAnchor (the game's second EdgeAnchor is of the link part `c`, not `pairB`, which can be -1); mvp_93: lit red crumpled car with folded bonnet, hanging door, detached wheels and a shattered window texture, no stretched slivers (build/xemurun/runs/20261011_072518_b3_mvp_22/140.jpg 141.jpg 146.jpg; original reference 20261011_062123_b3_mvp/181.jpg 187.jpg).
- Method: an MVP draft of a trap-stub function is checked by the first run's fault line (`FAULT #PF ... bt`): a wrong callee argument shows up as a bad table index in the callee, so re-read every call's register/stack set-up (`mov eax,[esp+N]` after pushes is `esp0+N-4*pushes`).
- Smoke on build/mvp_93: race PASS (build/smoke/20261011_072958_race, 26 distinct traps); loop: see report build/reports/mvploop91.txt.

## Round 92 (mvploop92, 2026-10-11): crash particles and ScoreComboExpire are real source

- `0x1991B0` (ScoreComboExpire) is a real function, not part of 0x199080: ScoreComboUpdate ends in `jmp 0x1991b0` (a tail call); the target has its own `push esi ... ret`. Written in `src/score/score.cpp` (Post(msg=[+0x140], 0, -1, false) when the award id is <= 0x93, then [+0x140]=0xD1, [+0x144]=-1.0f); harness stand-in removed; both functions MATCH. `tools/falsestarts.py` flags tail-jump targets wrongly.
- `FxCar186030` (0x186030, the type-4 hit slot: spark / dust / smoke streaks along the slide, glass spray, scrape point) and `SFxFireSys::Func18AB50` (0x18AB50, 16 flame segments into streak 22) are harness-visible source in `src/fx/effectsmanager.cpp` (NONMATCHING first drafts; frame/scheduling differ). Data: `SFxFlameTune g_fxFlameTune` (0x41A570) and `g_fxEpoch` (0x60DF78). SFxSurface/FxSurface/FxDot3/FxRand moved out of the B3_MVP block.
- Runtime (build/mvp_94, crash.keys): crash "Into Car" at race+23 s; FxCar186030 hit every frame, Func18AB50 hit, no fault, orange spark streaks around the wreck (build/xemurun/runs/20261011_085048_b3_mvp_22/167.jpg). Our glass shards are dark gray flat polygons (original: light translucent, runs/20261011_062123_b3_mvp/181.jpg): a separate rendering path, open.
- Traps 385 (391 in mvp_93). See build/reports/mvploop92.txt for smoke reports.

## Round 93 (mvploop93, 2026-10-11): bug 9 (EA Trax now-playing pop-up) fixed; bug 8 cause found

- **Bug 9 had two causes** (build/reports/mvploop93.txt). (1) Race: `CMusicPlayerImpl::Func_154A70` (0x154A70, mode 5 = in-race music step of `CMusicPlayer::Update`) was a trap, so no song ever started in a race (`--peek race+N:0x4115E8+0x538:14` on both builds: original state 2 / m_54c 4 at race+2 s, ours state 0 / m_54c 1). Written as harness-visible NONMATCHING source in `musicplayer.cpp` (stand-ins in musicplayer.standins.cpp). (2) `gameobj.cpp` allocated the panel sprite with `g_feTexDict.Alloc` (0x557A20) where the original does `mov ecx, 0x45BAD0; call 0x1C6850` (g_eaTraxDisplay): the sprite sat in the front end's view (drawn among the menu sprites, and the FE view is not rendered in a race). The harness masks addresses, so it had matched with the wrong global. Fixed with `((CFeTexDict *)&g_eaTraxDisplay)->Alloc(...)`.
- Confirmed on screen: race+4 s original runs/20261011_100727_b3_mvp/100.jpg, ours after runs/20261011_103344_b3_mvp_22/125.jpg (same panel, same place); menu runs/20261011_103344_b3_mvp_22/84.jpg (panel over the frame).
- **Bug 8 cause (not fixed):** `CB3MessageBoxComponent::Func_D2020` (0xD2020, 0x988 bytes, the message box's layout incl. the save-slot stats rows) is a trap; the LOAD PROFILE screen shows the list but no stats and two stray panel outlines (ours runs/20261011_103344_b3_mvp_22/69.jpg, original runs/20261011_100727_b3_mvp/48.jpg). Structure notes in the report: write it next (stand-ins for 0x1C2790, 0x1C32C0, 0xED6C0, 0xED140, 0x1B5BC0/0x1B5CE0, 0x1BE60, 0x1B2EF0, 0x18510).
- Method: when a widget is missing in a race and mis-ordered on menus, check which sprite view it was allocated from (pool free-list head in the view struct vs the original).

## Round 94 (mvploop94, 2026-10-11): bug 8 (LOAD PROFILE stats box) fixed

- `CB3MessageBoxComponent::Func_D2020` (0xD2020, 0x988 bytes) is written from the disassembly (src/frontend/widgets/profilemessagebox.cpp, NONMATCHING, `#ifdef B3_MVP`). It builds the message line (text ids 0x22C4 / 0x220 / 0x22C8) for empty, unreadable and no-space slots, and otherwise the stats table: five label/value styled cells (`DrawFeCellFitB` 0x1C3750 / `FeDrawCellText` 0x1C4750 records at +0x16C, cells at +0x1F0 / +0x380), the table descriptor at +0xF8, the profile's name, save date (`CDateTime::FromSeconds` + `ToLocalTime`, month/day/year), playing time, events (`g_44D15C + g_44D160`) and gold medals (`g_44D1BC`) from `ApplyProfile`, and the panel (the game expands `CB3TableComponent::Func_ED090` inline).
- On screen ours (build/xemurun/runs/20261011_111955_b3_mvp_22/72.jpg) equals the original (runs/20261011_100727_b3_mvp/48.jpg): NAME BURNOUT, DATE OF SAVE 10/9/2026, PLAYING TIME 0 HOURS 5 MINS, EVENTS UNLOCKED 5, GOLD MEDALS 1, one panel outline.
- Why it is not harness source: as harness source its convention comes out as this/pos on the stack (game: ECX/EAX), which cost `Func_D1660`, `FormatThreeNumbers` and `FormatTwoNumbers` their matches (the formatters through R7a: a CVec2 in D2020 re-homes WStrFormat's EBX argument; plain `float x, y` structs fix that part). Tried: plain structs for the 8-byte pairs, the game's goto structure, early uses of `this`, no 16-byte local, ALIGN_NEED stand-ins. A body with the stats part cut gets this=EDI and pos on the stack: the full body's register allocation drops one of the two parameters. The driver keeps its stand-in; CB3MessageBoxComponent stays 5/13.
- New in the stats path: the widget `CB3TableComponent` (g_widgetMgr+0x49D0) is live, so its vtable slots run: `Slot0` (the shared nop) and `Release` (= `Func_ED140`) were traps (race smoke FAIL on mvp_97: 2 new traps); now defined under `B3_MVP` in recordlist.cpp (the harness drivers keep their own stand-ins).
- Audit DA1 check: `mvpcallcheck.py --data --link build/mvp_98` lists only SplineBasis 0x19EBA0 under "ours only"; the five fixed functions are gone.
- Method: a vtable slot of a widget that was never active before is a hidden trap; after making a widget live, run the race smoke at once (new traps show as "NEW trap vs the golden run").

## Audit DA1 (dataaudit1, 2026-10-11): wrong-global sweep with `mvpcallcheck.py --data`

Report: build/reports/dataaudit1.txt. The 54 "ours only" functions of the first run (mvp_96) split into: 4 real bugs, 1 duplicate-name symbols.csv row, and the rest tool artefacts that the tool now drops (list in its docstring).
- **Real: `CB3FrontEnd::Reset` 0x14760** stored `g_frontEndRequest.m_dirty` (+0x39C = 0x464014) where the original stores the byte 0x464015 (`g_fe_464015`, flow/awards's "award entered" flag). Fixed.
- **Real: the HUD two-player widget pairs** were declared `T g_x[2]`, but the original's two instances are not `sizeof(T)` apart (message widgets 0x3FE4B8/0x3FF190 = 0xCD8, crash breakers 0x3FDF10/0x3FEF88 = 0x1078, strike widgets 0x3FE268/0x3FEFE8 = 0xD80). `g_messageWidgets[1]` landed on the player-1 position widget 0x3FE5F0 and `g_strikeArgs[1]` (0x3FDC00+0x20) was neither 0x3FED50. Split into `g_messageWidget0/1`, `g_crashBreaker0/1`, `g_strikeWidget0/1`; the strike `arg` is `&g_barWidget0/1` (same addresses).
- **Real: `g_feTextLimit`** was two symbols.csv rows (0x571BC8 box width, 0x570E18 right edge) with one name, so `CB3OnScreenKeyboardComponent::Func_CFCC0` and its FeFitText callers read 0x571BC8 where the original reads 0x570E18. The 0x570E18 row is now `g_feTextRightEdge`. Also renamed the other duplicates: `g_feIconTextures` 0x4646D4 (a sub-array of 0x464418: `g_feIconSlotTextures`), `g_splineBasis` 0x417390 (`g_splineBasisFrame`), `g_saveSpaceFree` 0x44CB20 (`g_profileStorage`).
- **Artefacts** (now filtered): offsets past the end of a src global that are really header statics (`kRandScale`, `kScreenWidth` copies), immediates that look like addresses (0x5C3A78, 0x2A002A), indexed-vs-absolute access of one symbol, functions.csv sizes cut at a branch, aliases of one address mapping to different originals. Still listed, harmless: callee inlined in the original and called out of line in ours (`CNetSession::FindSlot` in Func_2B4C0/Func_E59A0, `g_feTexDict.Free` in C_vt_003AB5B0::Release).
- Method: a symbols.csv name that appears twice with different addresses is a wrong-global trap (`python build/agent_dataaudit/dupnames.py`-style check); an `extern T g_x[N]` with a comment listing several addresses must have those addresses `sizeof(T)` apart.
- Smoke-test items: 2-player HUD layouts 2/8/14 (message, crash breaker, strike widgets), front-end loader Reset (the dirty flag is no longer set there: check a menu to race transition and back), widgets using FeFitText/Func_CFCC0 text limits (online/menu captions).

## Known issue (noted 2026-10-08, not yet investigated)

- Audio in our build plays slightly too slow and a little jittery in xemu (the user heard it while runs were going). 2026-10-08: the original XBE plays its audio correctly in the same xemu with the permuter running, so system load is ruled out: the fault is in our build (audio update timing, buffer sizes, a stream/voice set-up draft, or a trapped/bypassed audio step). To investigate later.
