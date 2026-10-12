# Phase 5: the hybrid final link, measured (p5_link1, 2026-10-12)

`python tools/finallink.py` builds `build/finallink/default.xbe` in the shape the real build must have, and
`python tools/finaldiff.py` measures how far it is from `orig/default.xbe`. It is **not** byte-identical and was
not expected to be. The point is the list of what blocks byte identity beyond the functions that don't match yet.
Only the full-link SHA-1 proves byte identity; "identical" for a single function below is evidence only.

## Method

| part | source | how |
|---|---|---|
| game code (`0x11000`–`0x1CF05E`) | `src/**/*.cpp`, game flags + `/GL`, **without** `/DB3_MVP` | `ltcgfull.compile_one`; 522 objects, 0 failures |
| game functions src doesn't define | the XBE | one delinked **COMDAT** blob per function (`mvplink.Blobs`, the `delink.py` mechanism: relocation sites zeroed, relocations against `_f_<va>`/`_d_<va>`) |
| function order | the original's | an `/ORDER` file lists all 4,246 game functions in address order: src ones by decorated name, blobs by `_f_<va>` |
| `.CRT$XCU` initialiser bodies `0x257580`–`0x2CC200` | the XBE | one blob in section `.text$yc` |
| RenderWare, EA SDK, XHV | the XBE | blobs, as in mvplink |
| `.rdata`, `.data` | the XBE | whole data blobs (minus the IAT); the `.data` zero-fill tail as a `.bss` blob |
| kernel thunk table | linker | an `.idref` object referencing all 147 `__imp_` in the original order, linked first (phase3-relink.md) |
| XDK | the real 5849 `.lib`s | in the order of the original's library records: xapilib, xmv, dsound, xboxkrnl, xonlines, xvoice, libcmt, libcpmt, libc, d3d8ltcg, xgraphicsltcg |

Unresolved names close as in mvplink (`mvplink.resolve`: alias to a blob, library or src symbol at the
name's address). What is left becomes a trap stub or zero-filled data, and is counted: the real build has neither.
The link is `/LTCG /OPT:REF`, then imagebld with the original certificate fields, then `xbe_finalize.py`. That
refuses, because the section digests differ.

Game function list: the vetted 16-aligned starts in the game range (`harness.original_function_starts`) minus
`config/not_functions.txt`, each running to the next start, with padding and jump tables included.

Options: `--relink` (reuse `build/finallink/obj`), `--no-order` (the linker's natural order), `--no-init-blob`,
and `--out DIR` for experiments. `finaldiff.py --dir DIR` writes `finaldiff.txt` and `finaldiff.json`, with one
row per game function. `finaldiff.py --show VA ...` prints the instruction diff of single functions. A link takes
about 4 minutes, and finaldiff about 1.5 minutes.

Tool changes this needed, all safe for the MVP build:
- `coff.Coff.section(..., comdat=SEL)`;
- in `mvplink.Blobs.build`: the region keys `comdat` and `bss`, and no read for an empty raw range;
- `mvplink.link(..., extra_args)`.

`mvplink.py --out build/mvp_check` still links (220 traps; mvp_103 has 309, and the extra ones come from src
changes since). `relocs.py && delink.py` is still byte-identical (`2b25b18c…`).

## Facts established

- **`/ORDER` interleaves LTCG-generated functions with COMDATs from ordinary objects**
  (`build/finallink/exp/exp.py`: `fc, blob_h, fa, blob_g, fb` came out in exactly that order). In the order file
  the linker prefixes `_`, so C names drop their leading underscore (`_fc` is reported as `'__fc' does not exist`).
  `?` names are given as they are.
- **Without `/ORDER`, all `/GL` code is emitted first, as one block, ahead of every object COMDAT.** That block
  holds the game and xgraphicsltcg's LTCG code, which also follows the game code in the original at `0x1CF05E`.
  Inside the block, LTCG does not keep object (TU) order: only 2,708 of 4,152 game functions stay in their
  original relative order. Header-inline copies are emitted far from the first TU that uses them. For example,
  CVec4::GetX `0x11540` lands at `0x159960`, while the original keeps such copies in the first module that uses
  them (tu_split TU 2).
- **With `/ORDER`, 4,126 of 4,152 are in the original order.** The 26 out of order are functions that LTCG made
  file-local, or that only an `/ALTERNATENAME` alias references. `/ORDER` can't see them (LNK4037: 58 names,
  including `DvdFOpen` `0x1B3410` and `EvaluateCurve` `0x158F40`). The linker places them after all ordered
  functions.
- **LTCG puts dynamic initialisers in `.text$yc`.** Our map has a `.text$yc` group after `.text`. That explains
  why the original's 13,959 initialiser bodies sit at the end of `.text` (`0x257580`) after the CRT. The blob in
  `.text$yc` lands at the end of our `.text` as well.
- **The IAT order is reproduced** by the `.idref` object: the first `0x250` bytes of `.rdata` are identical.
- **Every carried-over game function is intact**: all 136 blob functions that aren't identical are equal once
  the original's relocation sites are masked (`build/finallink/blobcheck.py`). The instruction-level comparison
  misread relocated jump tables (`0x14860`). finaldiff now masks relocation sites for blobs.

## Results (SHA-1 `1739a1b4…`, 4,497,408 bytes; the original is 4,308,992)

| harness status \ final link | identical | masked-equal (addresses only) | differs | not emitted |
|---|---|---|---|---|
| MATCH (2,591) | 458 | 907 | 1,182 | 44 |
| differs (1,505) | 1 | 6 | 1,458 | 40 |
| blob (decompiled, not in this link: MVP-only and others) | 2 | 126 | 0 | 10 |
| blob (not decompiled) + `??_H` | 2 | 10 | 0 | 0 |

- 13 of 4,246 game functions are at their original address. The first differing `.text` byte is `0x11031`
  (`??0CLoadQueue@@QAE@XZ`, harness differs). `??_H` at `0x11000` is placed and identical.
- `.text` is `0x2A8E60` bytes against `0x2BB200` (−74,656).

Sections:

| section | difference |
|---|---|
| `WMADEC`, `DOLBY`, `.data1`, `$$XTIMAGE`, `$$XSIMAGE` | same size (`DOLBY` and the last three identical) |
| `XMV` | +0x88 |
| `DSOUND` | −0x38 |
| `XONLINE` | +0xFC |
| `XNET` | −0x120 |
| `D3D` | −0x1F8 |
| `XGRPH` | −0x80 |
| `XPP` | −0x558 |
| `XON_RD` | +0x50 |
| `.XTLID` | −0x28 |
| `.rdata` | +197,880 |
| `.data` | raw +75,812, zero-fill +639,440 |

Section order also differs: ours has `XNET` before `XONLINE` and `XGRPH` before `D3D`.

### Causes of non-identity, ranked by original bytes

| # | cause | bytes | functions | kind |
|---|---|---|---|---|
| 1 | function not matched yet (harness differs) | 1,074,544 | 1,458 | not matched |
| 2 | **relocated operands only**: code equal, but addresses moved (layout shift from #1, data layout #5) | 383,374 | 1,049 | structural (follows) |
| 3 | **harness MATCH lost in the whole-program link**: conventions and inlining | 291,040 | 1,182 | structural |
| 4 | src function not emitted: 121 MVP-only drafts, 21 inlined away or ambiguous names, 2 HEADER_INLINE annotations | 38,240 | 94 | source |
| 5 | **data layout**: src data placed before the data blobs, so every original global exists twice; `.rdata` diverges right after the IAT (`0x36BA10`) | `.rdata` +197,880; `.data` +75,812; zero-fill +639,440 | — | structural |
| 6 | extra src code that isn't in the original's function list (unannotated helpers, R6e twins, out-of-line copies) | 53,509 | 206 | source |
| 7 | **link order of RenderWare, EA and XHV**: the original interleaves them with the XDK libraries; as command-line objects they all come before the libraries | whole tail of `.text` | — | structural |
| 8 | XDK library contributions: section sizes and order differ (see the section table), and the LIBCPMT/LIBC records are missing because no member is pulled | ~3 KB code | — | follows (different references) plus link order |
| 9 | names: 322 traps (161 have no address; the rest are declarations whose signature differs from the definition) and 98 `src-other-name` aliases. The real build has no aliases | — | — | source |

**Cause 3 in detail.** A function's convention is decided over the whole program, and callers' bytes follow
their callees' conventions. Examples (`finaldiff.py --show`):

| function | original | our link |
|---|---|---|
| `0x11550` CVec4::GetY | `this` in EAX, result in xmm0 | thiscall with `fld` |
| `0x13BD0` `CVec4::operator+=` | `ret 4` | `ret 8` |
| `0x11240` CLoadQueue::Load | `this` on the stack, `ret 0x14` | ECX, `ret 0x10`; its caller is blob `0x14860`, an MVP-only draft |
| `0x62DA0` LoadHudSlotTextures | stack argument, `ret 4` | argument in EAX |
| `0x1532D0` | `this` in EAX | `this` in ECX |

548 of the 1,182 lost matches are functions that blob code or data references through an alias. A non-LTCG
reference forces the standard convention, and this group loses 59%, against 38% for functions with no blob
reference. So part of cause 3 belongs to the hybrid and disappears as blobs are replaced. The rest comes from
callers in src that are NONMATCHING drafts. The initialiser blob is not a factor: `--no-init-blob` changes
1,183 to 1,179.

## Recommended next steps

1. **Data at its original addresses** (cause 5): split the `.rdata`/`.data` blobs around src-defined globals
   (`datadefs.data_address_map`) and order them by `/ORDER`-like means. Data has no `/ORDER`, so this needs
   object and section order (see bss-order.md and ltcg-data-layout.md). Without it, every function's address
   operands differ (cause 2).
2. **Link RenderWare, EA and XHV as libraries** in the original's position (cause 7): wrap the blobs in `.lib`
   archives and insert them into the library list (xapilib, dsound, xboxkrnl, **RW**, xonlines, **EA**,
   xvoice, **XHV**, libcmt, ...).
3. **Get rid of the MVP-only drafts** (cause 4): 121 functions exist only under `B3_MVP` and fall back to blobs,
   which makes their callees standard-convention (CLoadQueue::Load `0x11240`).
4. **Unify names** (cause 9): every trap with a known address, and every `src-other-name` alias, is a declaration
   that must use the defining name and signature. `build/finallink/traps.csv` and `aliases.csv` list them.
5. **Static and alias-only functions** can't be ordered (LNK4037): give them external linkage, or reach them
   without aliases.
6. Rerun after each coverage step. The causes table is the progress measure: cause 3 should fall as callers
   match, and cause 2 should fall once the first divergence moves past `0x11031`.

## Name unification, first pass (esc53, 2026-10-13)

`src-other-name` aliases 97 -> 78 and traps 322 -> 319 (`build/finallink_esc53`), with no harness match lost
(progress 2596 / 4244 before and after, compared per function).

**Second pass (esc54_names2):** src-other-name 78 -> 51, traps 319 -> 313 (`build/finallink_esc54`), no harness
match lost (per function vs build/esc54_before.json). Rule: a view class's method that is really another
class's method becomes an inline forwarder `void F() { ((CReal *)this)->G(); }` (no codegen change; stand-ins
re-homed to the real class), or the one caller calls the real object directly. Done this way: CTrafficRoute
GetFrame, CVehicleAudioAI Init/UpdateCommon, CPlayerCar Func_11F890/1204C0, CPlayerCarRumble, CModelSlot1/
CAIDriverSlot0 (qualified `->C_vt_003B1204::Slot0()`), CGameObjStartup/CNetSessionShutdown (main),
CChoiceView::Show, CExtrasList::Close, CPopupView::Show (bool, +0x0C), CFeObject::Reset (new
frontend/fefade.h), CHudView::Reset (new cg1/spriteview.h), CSplitView::Apply, CStatusTable V00/Update (private
gamemodes/statustable_aae48.h), CAILanePicker, and the free-function views OpenPauseMenu, OnlineListOpen,
Func_E54F0 (member calls, stand-ins with CONV_STACK_THIS where the original passes this on the stack) and
Func_CED80 -> Func_CED80B. finaldiff: identical 464, masked-equal 1027, differs 2664, not emitted 91 (other
agents' promotions landed between the two runs). Left: build/reports/esc54_names2.txt.

Done in the first pass:
- **Address-only callbacks** declared `void Name();` (or under a placeholder name) to store their address: the
  render2d_005 cell callbacks DrawFeCellFitB/A, DrawFeCellTextXformA, DrawFeCellTextFit, FeDrawCellText/A
  (0x1C3750-0x1C4850; also FeDrawCell, FeDrawBlank, FeDrawBlankText). The real prototypes are in
  `cg1/fenode.h`; stores into `void (*)()` fields cast (`= (void (*)())DrawFeCellFitB;`), which changes no code.
  HandleJoinInfo (0xFDBA0) likewise.
- **Pointer-type and const differences**: CarAOf/CarBOf take `const SProfileRecord *`; the opaque `CProfile`
  of assets_010/011 and events.h is `SProfileRecord` (Func_1E1A0/Func_1E2B0, GetCourseStatus,
  GetRegionCourseStatus); FlowProjectCars takes race_001's CFlowPathV/CFlowRecordV (the camera caller casts).
- **Return/argument shape**: TrackRecords/EventRecords (0x1EF80/0x1EFB0) take `(SRecords *, CgsID)`, not two
  ints; the ABF9C caller reads the id as one CgsID (`push hi; push lo` is unchanged).
  CStreamVoice::Func_1CB900 (void) merged into Func_1CB900b (bool).
- Tool: `tools/unifydecl.py SPEC.json [--apply] [paths]` renames identifiers and rewrites one-line declarations
  and stand-in definitions to a canonical parameter list (dry run by default).

Left, and why (build/reports/esc53_names.txt has the full list):
- **View classes** (one object, two class names): CPlayerCar/CVehicle, CVehicleAudioAI/CVehicleAudio,
  CTrafficRoute/CTrafficCar, CGameObjStartup/CRaceObj, CAILanePicker/CB3AIAvoidance, CHudSprite/CFeSprite/
  CFeSpriteDef, CHudView/CSpriteView, CFeObject/CFeFade, CPopupView/CPopupViewEx, CStatusTable/C_vt_003AAE48.
  Each needs the caller to use the defining class, which touches its harness stand-ins too: one agent task each.
- **Screen placeholders in screenmgr.h** (C_vt_003AC084/AC094/ABFFC/ABEFC/ABFA4, C_vt_003A9AEC, the CGameMode
  slot-0 classes): the embedded member must become the real class. Empty slots (0x20CD0) fold by ICF in the
  original, so the real classes need `{}` bodies, not aliases to NullFunction.
- **Header inline vs out of line**: Vec4LerpPlain/Vec4NegPlain are out-of-line copies of the inline `Lerp` and
  `CVec4::operator-` (0x340E0/0x11570): unify only together with the inline decision.
- **Costs a match**: CVehicle::Func_109560(int) at C_vt_003B1108.cpp:54. Calling the float view there loses
  0x106D00 (its harness then reaches the src definition of 0x109560 instead of the stand-in).
- C_vt_003AB4C8::SetItemOn(int, bool) vs (int, int): the definition is the wrong one (0xF0CB0 takes the full
  dword); changing it touches a matched definition, so left for a harness check.
