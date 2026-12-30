# The final link: building the game's file

**Where it stands: the result has the original's SHA-1** since 2026-12-27. This file is a diary, oldest entry first; what an entry says about the state of
the link was true on its date only. What you need today:

- **How to do it.** On a machine that can build single files (docs/CONTRIBUTING.md "Setting up"):

      python -X utf8 tools/fullbuild.py NAME

  It compiles all files, makes the game's file and compares the SHA-1. The original's: done. Another one: it compares every function, searches the
  symbol pads, links again and says what differs; its docstring lists the steps and the single tools. `config/finallink_steers.json` holds what the last
  proven build found out (names the libraries lack, second names of folded functions, pads); it only saves links, and a build without it gets there too.
- **What is not built from source** and which bytes the tool puts in place instead of the linker: "q38x" near the end, with "q26x" for how the data gets its
  addresses and "rwl" for RenderWare.
- **Which file a piece of data belongs to:** "dp1" at the end.

## p5_link1: the hybrid final link, measured (2026-10-12)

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
CAIDriverSlot0 (qualified `->CB3AICar::Slot0()`), CGameObjStartup/CNetSessionShutdown (main),
CChoiceView::Show, CExtrasList::Close, CPopupView::Show (bool, +0x0C), CFeObject::Reset (new
frontend/fefade.h), CHudView::Reset (new cg1/spriteview.h), CSplitView::Apply, CStatusTable V00/Update (private
gamemodes/memorymanagerxbox.h), CAILanePicker, and the free-function views OpenPauseMenu, OnlineListOpen,
Func_E54F0 (member calls, stand-ins with CONV_STACK_THIS where the original passes this on the stack) and
Func_CED80 -> Func_CED80B. finaldiff: identical 464, masked-equal 1027, differs 2664, not emitted 91 (other
agents' promotions landed between the two runs). Left: build/reports/esc54_names2.txt.

Done in the first pass:
- **Address-only callbacks** declared `void Name();` (or under a placeholder name) to store their address: the
  render2d/sprites cell callbacks DrawFeCellFitB/A, DrawFeCellTextXformA, DrawFeCellTextFit, FeDrawCellText/A
  (0x1C3750-0x1C4850; also FeDrawCell, FeDrawBlank, FeDrawBlankText). The real prototypes are in
  `cg1/fenode.h`; stores into `void (*)()` fields cast (`= (void (*)())DrawFeCellFitB;`), which changes no code.
  HandleJoinInfo (0xFDBA0) likewise.
- **Pointer-type and const differences**: CarAOf/CarBOf take `const SProfileRecord *`; the opaque `CProfile`
  of assets_010/011 and events.h is `SProfileRecord` (Func_1E1A0/Func_1E2B0, GetCourseStatus,
  GetRegionCourseStatus); FlowProjectCars takes race/crashcamera's CFlowPathV/CFlowRecordV (the camera caller casts).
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
- **Screen placeholders in screenmgr.h** (C_vt_003AC084/AC094/ABFFC/ABEFC/ABFA4, C_vt_003A9AEC, the CB3GameMode
  slot-0 classes): the embedded member must become the real class. Empty slots (0x20CD0) fold by ICF in the
  original, so the real classes need `{}` bodies, not aliases to NullFunction.
- **Header inline vs out of line**: Vec4LerpPlain/Vec4NegPlain are out-of-line copies of the inline `Lerp` and
  `CVec4::operator-` (0x340E0/0x11570): unify only together with the inline decision.
- **Costs a match**: CVehicle::Func_109560(int) at rigidbody.cpp:54. Calling the float view there loses
  0x106D00 (its harness then reaches the src definition of 0x109560 instead of the stand-in).
- CB3VOptionsSelectComponent::SetItemOn(int, bool) vs (int, int): the definition is the wrong one (0xF0CB0 takes the full
  dword); changing it touches a matched definition, so left for a harness check.

## esc55 link-only diffs (2026-10-13)

Question: which harness MATCHes lose their match in the final link although their whole call context is our own
source? Baseline `build/finallink_esc55a`: identical 465 / masked-equal 1030 / differs 2663 / not emitted 88;
harness MATCH x link: 460 identical, 922 masked-equal, **1,170 differs (289,472 B)**, 40 not emitted.
Scripts: `build/agent_esc55/classify.py` (split), `blobrefs.py` (which blob object names each `_f_<va>`),
`trans.py` (two-level context), `ancestors.py` (transitive callers with `and esp` on both sides), `xtab.py`
(against `ltcgfull.py`). The call graph is rebuilt from the current function starts:
`build/callgraph.json` (2026-10-04, used by `tools/hotlist.py`) predates later start fixes.

**Split of the 1,170.** A function is boundary-affected (A) if it or a direct caller/callee is a blob, not
emitted or a trap, or if **blob code** (a `g_*.obj` game blob or a RW/EA/XHV `code_*.obj`) names it or a direct
callee through an `_f_<va>` alias. Everything else is context-complete (B).

| group | functions | bytes | also differs in ltcgfull |
|---|---|---|---|
| A boundary-affected | 958 | 239,520 | 391 |
| B context-complete | 212 | 49,952 | 152 |
| B, of which a direct neighbour is a src NONMATCHING draft | 147 | 38,672 | |
| B, every direct neighbour harness-MATCH (B1) | 65 | 11,280 | |
| B, self or neighbour named only by blob **data** (a vtable/handler table in the data blob) | 108 | 18,656 | 73 |

The first-pass split by direct neighbours alone (391 A / 779 B) is misleading: 795 neighbour edges are calls
*from blob code* that the original call graph lists under a src caller or not at all (for example CFeTexDict::Free
0x1C68C0 is called by MVP-only blob 0xEF600, so it is standard thiscall in our link; the original passes the
dictionary in EAX). Count blob-code references from the blob objects, not from the call graph.

**Causes in group B (sample of 14, smallest first):**

1. **A shared non-virtual helper of virtual functions whose vtable is not in src** (11 functions): 0x29B40
   CModeCOnline::ResetState takes `this` in ECX in the original and its 6 callers (V51/V00 overrides 0x27D40,
   0x28300, 0x28890, 0x2A050, 0x2B5C0, 0x2BED0) pass it there; ours picks EAX and every caller adds `mov eax,ecx`.
   Same for 0x18DD20 (callers Slot2 0x170990, 0x18C3C0, 0x18C6C0: ours passes `this` on the stack) and
   0x1CA710 CSoundMgr::ResumeVoices (ECX in the game, EDI here; the "open" item of ltcgfull-gap.md (b)). None of
   these helpers is address-taken in the original (no dword or imm32 of their address). The harnesses force ECX
   with a member-pointer pin (gamemodes/onlinemode `g_pResetState`, vehiclemodel `PIN_METHOD(... Func_18DD20 ...)`) or by
   keeping the vtable alive (audioengine `KeepMgrVtable`). Toy `build/agent_esc55/exp1.cpp` (a CBase::F called
   only by overrides of a virtual): ECX when LTCG sees objects of the derived classes (global objects or
   placement new; with or without virtual call sites; with the blob table as well), EAX when the overrides are
   reached only from a non-LTCG table through `/alternatename` (the final link's shape), only `/include`d, or
   only `/EXPORT`ed. **But** adding the same placement-new keeper for CSoundMgr, C_vt_003A9280/9EA0/98A0/9528,
   CAA240, CB3AICar/11A0/11C8 to `ltcgfull.py --extra` (`build/agent_esc55/vtkeep.cpp`) changed nothing
   (2047/4245 either way; 0x29B40 still EAX). So vtable visibility is not sufficient in the game; the selection
   is a caller-side register heuristic that still needs a toy closer to the game (the original's 0x2B5C0 reuses
   ECX *after* `call 0x29B40`, i.e. LTCG knew ResetState leaves ECX alone: a custom convention that happens to use
   ECX, not thiscall). Open.
2. **Alignment-mode cascade from a re-allocated caller** (R7a/R7d, 7 functions): callee-saved `this` in EBX in
   the game, `push ebx; mov ebx,[esp+8]` + `ret N+4` here. CAudioStreamPool::Shutdown 0x1CE100,
   CListenerSet::Release 0x1CA220 (callers' parent 0x1CA620), CAudioStreamPool::SetPaused 0x1CE1B0 and
   CVoiceSlotPool::SetPaused 0x1CDB70 (callers PauseVoices 0x1CA680 / ResumeVoices 0x1CA710), CRelocGroup::Relocate
   0x1596B0, FormatStrUnit 0x17C0A0 / FormatArgs 0x641C0 (WStrFormat 0x1B2FF0 all-stack here, the esc4 case). For
   0x1CDB70/0x1CE1B0 the parent is ResumeVoices of cause 1: with `this` in EDI it pushes one register where the game
   pushes three (`push ebx; push esi; push edi`), so the callee's parity flips and LTCG re-homes its EBX
   parameter. They differ in `ltcgfull.py` too, so they are src-side and follow cause 1.
3. **A callee whose convention is set by another caller that is a src NONMATCHING draft** (2): SetRaceResult
   0x197750 (EAX + stack in the game, both on the stack here; caller 0x27250 is NONMATCHING, and its own callee
   UpdateTakeDownStats 0x197430 moved from ESI to EDI), CMusicStream::Stop 0x155C00 (ESI in the game, ECX here) ->
   Func_152ED0 0x152ED0. Expected to fall as the drafts match.
4. **Data identity / escape** (1): UpdateGoals 0x1D490 keeps `g_numGoalsDone++` in ESI and stores once after the
   loop; the game increments memory each iteration. The harness escapes `&g_numGoalsDone`; in the final link the
   global is a data-blob alias, which LTCG treats as non-escaping (R-ltcgfull-2). profile.cpp also names the
   same address twice (`g_numGoalsDone` line 23 and `g_fe_44D158` line 1342, both 0x44D158): merge item.

No harness artefact was found in the sample (no case where the final link shows the source wrong): every harness
pin examined reproduces a property the real program has and the hybrid link lacks or computes differently.
`finallink.py` was not changed: an `/EXPORT` experiment (as ltcgfull does) is ignored by the XBE link
(LNK4077 "exports file '' used; ignoring other export specifications").

**Rule (esc55):** before blaming a harness for a match lost in the final link, check (a) whether blob *code*
names the function or a callee (`_f_<va>` in a `g_*.obj`/`code_*.obj`: forced standard convention), (b) whether
a callee shared by virtual overrides changed its `this` register (cause 1: decide the class's vtable/ctor first),
(c) whether an EBX parameter was re-homed (cause 2: look one level up for a caller whose push count changed),
and (d) whether the global it updates is only a data-blob alias (cause 4). Only what is left is a harness problem.

## esc56 conventions from the whole program: dead base-class virtuals (2026-10-13)

**Cause 1 of esc55 is solved, and it was a source error, not a link artefact.** The "non-virtual helpers shared
by virtual overrides" with `this` in ECX are each **the common base class's own override of a virtual slot**.
Every concrete class overrides that slot again and calls the base version qualified (`Base::Slot()`), and the base
is never instantiated by itself. So the base vtable is discarded and the helper's address appears nowhere in
the XBE, but the function is still virtual, and R1 keeps the declared thiscall. Declared as a plain member it
gets a custom convention (`this` in EAX, or on the stack under R11), in the harness without a pin and in the
final link with one.

Lab `research/esc56_convctx/lab1_virtbase.cpp` (three classes overriding V00/V51 of a base, a 176-byte reset
shared through the intermediate base): a plain member gives `this`=EAX in all three object-visibility variants
(overrides only `/include`d, global objects, placement new). Declared as the intermediate base's V51 it gives
`this`=ECX in all three, and a caller reuses ECX after the call (`mov [ecx+0x44],0; call; mov [ecx+0x3c],0`),
which is exactly the original's 0x2B5C0. So it does not depend on what LTCG sees of vtables or objects.
That explains why esc55's vtable keeper changed nothing.

How to recognise one (`build/agent_esc56/detect_c1.py <finallink dir>`): the function's address is in no dword
of the image; its original convention reads only ECX (plus stack arguments); and every direct caller is a vtable
slot, at the *same slot index* in different vtables (`build/agent_esc56/whereref.py <va>...` prints where each
caller is stored). A forwarder override that only `jmp`s to it (0x2A050, 0x18C3C0) is common. Which slot it
is: the index shared by the callers (when two indices qualify, take the one not occupied by a pure forwarder:
the forwarder would not exist if the slot were simply inherited).

| function | was | now | callers (slot) |
|---|---|---|---|
| 0x29B40 ResetState | CModeCOnline plain member, pinned in the gamemodes/onlinemode driver | `CModeCOnline::V00` (slot 0) | 0x27D40, 0x2B5C0 (slot 0); 0x28300, 0x28890, 0x2A050, 0x2BED0 (slot 51) |
| 0x29BF0 | plain member, pinned | `CModeCOnline::OnQuit` | 0x28250, 0x287A0, 0x28E30, 0x2BC40 (OnQuit) |
| 0x276C0 ResetSlots | CModeSlots plain member, pinned | `CModeSlots::V09` | 0x248F0, 0x271F0 (slot 9) |
| 0x27700 | plain member, pinned | `CModeSlots::V02` | 0x25050, 0x26050, 0x26D30 (slot 2) |
| 0x18DD20 | CB3AICar plain member, pinned | `CModelBase::Slot2` (new include/vehicle/modelbase.h) | 0x170990, 0x18C3C0, 0x18C6C0 (slot 2) |
| 0x1CA680 / 0x1CA710 | CSoundMgr::PauseVoices/ResumeVoices, pinned | `CAudioMgrBase::Pause/Resume` (soundmgr.h; slot 2 of the base is 0x1CA780, which CSoundMgr inherits) | 0x1356E0 / 0x135710 (slots 0/1); 0x16EF0 calls Pause directly on g_soundMgr |

Source form: the old name stays as an inline forwarder, so no caller changes: `void ResetState() {
CModeCOnline::V00(); }`. For view classes (the model/driver family and CSoundMgr, which don't share a base in our
headers), a small view base holds only the virtual declarations, and the forwarder casts:
`((CModelBase *)this)->CModelBase::Slot2()`. A qualified call is direct, so it needs no vtable. The base never
gets a constructor, so its vtable is never emitted.

Harness consequence: the member-pointer pins of these functions were standing in for "virtual". They can go,
except where a stand-in's mere presence matters to other functions (soundcore.standins.h: dropping the
Pause/Resume stand-in pins cost C_vt_003AD188's 0x13F2C0 and 0x141010; the pin on the virtual stand-in was kept).
Any driver that instantiates a derived class now needs stand-in definitions of the base's virtuals
(moderules.standins.h: both under NEED_MODEC and NEED_MODE98, or LNK2001).

Still open, same rule, not applied here (each needs the body rewritten from `this->` to a cast `self`):
CVehicleAudio::InitCommon 0x136F80 / UpdateCommon 0x1372F0 = CVehicleSound::Init / Update (slots 0/1 of the
abstract base: callers 0x135F40/0x1357E0 and 0x136120/0x135900; today they are pure virtual in
vehicleaudiomgr.h); CVehicleSoundSet::Load 0x148EE0 (callers 0x149510, 0x149FE0, two vtables). The detector lists
72 candidates in all (`build/agent_esc56/c1_candidates.tsv`). Most have one caller and are already identical or
masked-equal; the multi-caller ones that differ are the useful ones.

## esc57 EBX parameters re-homed on the stack: an aligned object in main (2026-10-13)

**Cause 2 of esc55 was one source line in `main`.** Of the 113 harness-MATCH functions whose original convention
reads a parameter in EBX, 59 lost it in the final link (`build/agent_esc57/ebxcount.py <finallink dir>`): the
parameter arrives on the stack and is loaded with `push ebx; mov ebx,[esp+8]` (`ret 4` for members). ESI/EDI
parameters of the same functions survive (SetCount 0x1CA1E0: EBX+EDI in the game, EDI + stack here).

Method: `build/agent_esc57/sublink.py` LTCG-links any subset of `build/ltcgfull/obj` into a DLL (about 15 s) and
prints conventions; `objbisect.py` bisects the object list. CListenerSet::Release 0x1CA220 loses EBX with only
audioengine.obj + gameobj.obj + main.obj, and keeps it without assets/main (main). Lab
`research/esc57_ebxstack/lab3_alignobj_ebx.cpp` (main -> noinline mid -> 0x1CA620 -> Release): a deleted CVec2
in main (`CONV_ALIGN_OBJ()`) moves Release's `this` to the stack three levels down. `_controlfp` or a deleted
double (`CONV_ALIGN_NEED()`) does not. The alignment parity of the intermediate calls is not the trigger: with
0x1CA620 taking ESI (no re-home of its own), Release still moved.

**Rule (esc57, extends R11):** an 8-aligned object (CVec2, any `__declspec(align)` type, even one that is
optimised away) in a function's body takes EBX away as a parameter register from every function below it in
the call graph, at any depth (R11 already limits EAX/ECX/EDX to two there). In a harness the driver is the only
ancestor, so it never shows; in the final link `main` is everyone's ancestor. Never give `main`, a frame loop or
any other broad ancestor a CVec2 to reproduce an `and esp,-8`: use `CONV_ALIGN_NEED()` (a double), which makes
it W for R7b without the R11 effect.

Fix: main 0x156400 (src/assets/main.cpp) `CONV_ALIGN_OBJ()` -> `CONV_ALIGN_NEED()`; main stays harness
MATCH and keeps `and esp,-8` in the final link. Final link before/after (build/finallink_esc57a / _esc57b; other
agents' commits landed in between, so the totals mix both): identical 466 -> 483, masked-equal 1045 -> 1098,
differs 2642 -> 2572; harness MATCH x differs 1131 -> 1040. Per function, 96 harness-MATCH functions improved
(0x1CA220, 0x1CE100, 0x1CE1F0, 0x1CA1E0, 0x1596B0, 0x17C0A0, 0x13E980, 0x153310, ...) and 6 got worse, none
through this change (4 became "not emitted" through blob changes, 2 identical -> masked-equal by layout). EBX
losers: 59 -> 32.

Still open (32 EBX losers, `build/agent_esc57/ebx_b.txt`): check the other `CONV_ALIGN_OBJ()` /
`CONV_ALIGN16_OBJ()` users and CVec2/CVec4 locals in broad ancestors (frame loops, flow dispatchers) above each
one, e.g. 0x31010, 0x44E10, 0xF8590, 0x152330, 0x1B2FF0 (WStrFormat), 0x18E2A0.

## esc58 drafts that cost a neighbour's match (2026-10-13)

About 23 B3_MVP drafts stay hidden because, made harness-visible, a matched neighbour loses its match. In the final
link every draft exists, so those neighbour matches are only real once the pair is solved. The neighbour's diff
sorts the pairs into three groups:

1. **The draft is a direct callee and its entry convention is wrong** (diff only at the call to the draft):
   SlamImpl 0x1989A0 -> 0x197BE0, DrawFeQuad 0xF96F0 -> 0xF9650/0xF96A0, 0x10DD20 -> 0x10DCA0, 0x187E40 ->
   HitSound 0x186BB0, FeViewPassA 0x41480 -> 0x42AD0, 0x1659A0/0x1662A0 -> Update 0x165940, AddBox 0x16E5E0 ->
   0x16EA40. Under LTCG the callee's register parameters are whatever its own register allocator gives the
   parameter at entry: a parameter homed in a callee-saved register for its whole life arrives there directly, a
   parameter whose first stretch is scratch arrives in EAX/ECX/EDX. The stand-in's pins (CONV_STACK) only push
   parameters to the stack; they cannot pull one into a register the body does not want. Evidence (SlamImpl, game
   `mine`=EAX then `mov ebx,eax`, other/arg/flag on the stack): unpinned draft -> `other` in EAX; CONV_STACK on
   the other three, or `mine` declared first -> `mine` passed in EBX direct (no copy); the same draft under an
   aligned ancestor (driver helper with CONV_ALIGN16_OBJ, so EBX is no parameter register, esc57) -> all four on
   the stack, TU 49 -> 46/73. DrawFeQuad: rewriting the corners as CVec2 copies (the game's GPR dword copies)
   still gave quad=ECX/ctx=EAX. The fix is the draft's body (its register allocation), i.e. R3c: these pairs are
   ordinary matching work on the draft's entry, not a harness problem. All kept B3_MVP.
2. **The draft is an extra (aligned) caller above a matched register-parameter function** (diff deep in the
   neighbour, `push ebx; mov ebx,[esp+8]` / `ret 4`): UpdateTarget 0x175B10 -> UpdateRoadDistance 0x178190 (two
   levels down via 0x176AF0), and by their notes SpawnOnLink 0x1A2B20 -> ReleaseCar/AdvanceLink, 0x12E4D0 ->
   0x12AC70/0x12ACC0/0x12AD10 (via 0x12BEB0), probably 0xC3E90 -> 0xC40C0. This is esc43/esc44: the draft holds
   CVec4/`and esp` objects and its direct call into the subtree re-homes the EBX parameters below. **Solved:
   UpdateTarget** calls 0x176AF0 through `static __forceinline CallNextTargetPosition(pl)` (no aligned object in
   the wrapper): UpdateRoadDistance MATCH with UpdateTarget visible (ai/aiplanner 45/82 before and after; the draft was
   "symbol not found", now "differs"). One wrapper on the edge into the subtree root covered a callee two levels
   below it. The draft also needed a driver entry calling it (HarnessEntry5c) and a stand-in for its callee
   CAIBehaviour::Update 0x169540 (this=EAX).
3. **The draft's body is wrong in a way that changes shared code** (inline decisions, library inlining):
   0x123000 -> 0x1202A0 (CVec4::operator+= out of line), 0x118E60 -> 0x118E30 (memcpy instead of the member
   copy), DrawSparkList 0x44170 -> DrawSparks (D3D BeginPush inlined), SetItem 0xEF600 (XMM numbering, esc51),
   OpenCarShow -> WStrFormat (a second caller of FeSetScreenHeader flips WStrFormat's convention). Not attempted
   beyond reproducing 0x123000 (playercarrumble 24 -> 23/58 visible, reverted).

Rule (esc58): before tuning a neighbour, read where its diff starts. At the call to the draft = group 1, fix the
draft's entry (body allocation); pins and declaration order will not do it. Deep in a matched register-parameter
function below the draft = group 2, apply the esc44 wrapper to the draft's call into that subtree root.

## esc59 group 3 of esc58: what the "shared code" really was (2026-10-13)

Of esc58's group 3, four pairs are solved (draft harness-visible, neighbour still MATCH, no TU lost a match);
none of the four was the draft's body changing a shared helper. Three were EBX taken by an aligned ancestor
(esc57) and one was module size:

1. **EBX taken by an aligned caller of the draft (esc57), fixed with an esc44 wrapper.** OpenCarShow 0x717B0's
   call to FeSetScreenHeader 0x71F30 (WStrFormat 0x1B2FF0 arg4 left EBX, FormatOneString 0x72290 lost;
   reproduced by removing the wrapper: 2/6 -> 1/6). 0xBE250: its callers (0xBD180, ...) hold CVec2s, so
   CIdList::CountOfClass 0x1574A0's `this` went from `mov ebx,0x4D2000` to a push in the matched
   FeVehicleIndexInClass 0xBCA70. Both fixed with `static __forceinline` wrappers (CallSetScreenHeader,
   FillEntries). In the game 0xBD180 is `ebp8` and BE250 still passes EBX: the pre-inlining direct caller is
   what counts, as esc44 found.
2. **The driver's aligned context was wrong.** PlayAward 0x1407B0 cost Play 0x141010 + StartTakeLoop 0x13F2C0
   because the driver's PlayAwardAligned held a CVec4, which took EBX from 0x1C9E50 inside Play. The game's caller
   0x54700 is `realign8` (`alignscan`), so the right stand-in is `CONV_ALIGN_NEED()` (a double); then both stay
   MATCH with the draft visible.
3. **Module size changes inlining decisions (new).** 0x123000 -> 0x1202A0 was not the draft's body. Cutting the
   draft down showed that any ~20 extra statements anywhere in the module flip 0x1202A0. That includes an
   unrelated, uncalled function in a separate harness file (build/agent_esc59/probe4.cpp; 20 stores; small 2-3
   statement probes do not). One of 0x1202A0's four `imp += c0*f` then stays an out-of-line
   `CVec4::operator+=` call (`lea ecx,[eax+0xF0]` hoisted, type ECX -> EDX). The final link
   (finallink_esc57b, ours 0x10E320) has exactly this flipped code, so the harness MATCH was a small-module
   artefact. `imp = Vec4Add(imp, c0 * f)` matches at both sizes, with the draft hidden and visible. A
   100-function filler did NOT make the d3d8ltcg.lib BeginPush go out of line in DrawSparkList 0x44170, so that
   pair is not this effect.

Not solved: 0x118E60 -> 0x118E30 is group 1 (the game passes src=EDI and dst=ESI to a member-wise SSE struct
copy; the draft's memcpy wants the reverse, so it needs the real struct copy). DrawSparkList 0x44170 -> DrawSparks
is group 1 too: lib BeginPush is inlined, so the pool param goes to the stack where the game has it in EBX.
SetItem 0xEF600 -> 0xF0CB0/0xF0CF0 is group 1 (x is in XMM5 from the game body's allocation, XMM6 in ours).
Func_D2020 was not attempted.

## esc60 group 1: what decides a draft's own entry registers (2026-10-13)

Group 1 of esc58 (the neighbour's diff starts at its call to the draft). Labs ran on scratch copies of each TU
with the draft visible (build/agent_esc60/{q,tm,r1,ai,cp}); two pairs solved, both drafts now real source and
MATCH, neighbours kept: DrawFeQuad 0xF96F0 (render/listbar 3/3) and CTrafficCar::Advance 0x19F1C0 (trafficmodels
31 -> 32/66, UpdateLaneLink 0x1A0B00 kept).

The register parameters are not chosen at the entry. They are whatever the body's register allocation gave
each parameter's live range, so read the draft's entry diff as a body diff. Four causes, in the order to check:

1. **The draft calls a register-parameter callee from an aligned body (R11/esc44), and the callee changes.**
   This is group 2 hiding in group 1. Advance holds a CVec4 (`and esp,-16`), so its direct calls re-homed
   UpdateLaneLink's offset=EDX/car=ESI and CTrafficRoute::Attach's this=EBX onto the stack. The callee loses
   its own MATCH, and the draft's entry moves with it, by R3f. The game forwards `this` to UpdateLaneLink's ESI
   parameter, so `this` arrives in EAX and is copied (`mov esi,eax`). Once the callee took it on the stack,
   ours took `this` directly in ESI. Two `static __forceinline` wrappers (CallUpdateLaneLink, CallAttach)
   fixed both: the callee kept its convention and the draft's entry became the game's. The rest of the diff
   was the draft's body: an off-by-one segment index (entries[i-1]/[i-2] read one segment back; the game
   reads e[i] - e[i-1] after `i++`) and the expression below.
2. **Copies through integer registers versus float scalars decide which scratch register a parameter gets.**
   DrawFeQuad built its corners from float locals (x0, y0, x1, y1), so the body needed no integer
   temporaries and LTCG gave quad=ECX, ctx=EAX. The game copies CVec2s with `mov edx,[eax]` / `mov [esp+x],edx`.
   With `pts[0] = q->pos; pts[3] = q->size + q->pos;` and member-wise `pts[1].x = pts[0].x; ...` (uvs the
   same), quad=EAX and ctx=ECX came out, and both callers MATCH again. Bisect (build/agent_esc60/q/v_corner.cpp,
   v_scale.cpp): the corner form alone flips the registers; the scale CVec4s (block-scoped, one shared slot)
   and the store order (`s.x = 1; s.y = 1; s.z = 1;` as separate statements, colours stored [0],[2],[1],[3])
   only fixed the body.
3. **A callee-saved parameter arrives directly only if no other value in the body uses that register (R3).**
   The game's 0x1662A0 copies `this` from EAX into ESI because ESI later holds the flow owner
   (`mov esi,[eax+0x160]` in the inlined FlowTimerStart). The game also keeps p (EBX) and cur = p+0x10 (EDI)
   in separate registers. Ours folds p into cur (`add ebx,0x10`, every `p+k` rewritten as `cur+(k-0x10)`),
   which leaves EDI free, so `this` arrives directly in EDI. 0x165FA0 then forwards its `this` to an EDI
   parameter and, by R3f, takes it in EAX and copies it, so Update 0x165940 loses its `mov edi,esi`. Viewing
   p as a struct with the snapshot as a member did not stop the folding. Not solved.
4. **A spilled parameter goes to the stack.** In 0x10DD20, `this` is memory-homed (`mov esi,[ebp+8]`
   reloaded about 8 times), so it is passed on the stack. Ours has three register candidates where the game
   has `this` in EBX for the whole function: our body keeps `rec` in EBX, and its frame is 0x124 against the
   game's 0xC8. The game uses one CMatrix slot for both inverse matrices and calls 0x13CA0/0x116A0 out of
   line where we inline TransformPoint. The body needs matching work first.

So: (a) first look for a register-parameter callee of the draft that lost its own MATCH or convention in the
visible build. If there is one, fix it with an esc44 wrapper; the entry often follows by R3f. (b) Otherwise,
list the callee-saved writes in the game body and in ours (`mov/lea esi|edi|ebx,` over the disassembly and
`--dump`). The parameter's home is the register that no other value in the game's body writes. Find the
local that takes that register in ours: a cached pointer (R3b), two related pointers folded into one, or a
float-versus-integer copy.

Expression note (Advance): VC7.1 compiled `f = (f - 1.0f) * prevLen / len` (and `prevLen * (f-1) / len`,
`(f-1) / len * prevLen`) as subtract, divide, multiply. The game's subtract, multiply, divide needs two
statements: `f = (f - 1.0f) * prevLen; f /= len;`.

## p572: finalclass.py and group B fixes (2026-10-13)

`python tools/finalclass.py [--dir build/finallink_m1]` turns esc55's scratch classifier into a tool: A (a direct
neighbour is a blob, not emitted, a trap, or named by blob/init code) vs B (context complete; first differing
instruction; `diffnb=` lists neighbours that differ themselves, B0 = none do) -> `build/reports/finalclass.tsv`.
Link m1: A 680 / 174,528 B, B 238 / 69,216 B (B0 15). After the fix below: A 679, B 225 (B0 5).

**Rule (link-only escape).** Many B functions differ because a global that the harness drivers must escape (the game
reloads it after pointer stores; no address of it is taken anywhere in the XBE, checked with an immediate scan) is an
extern resolved to the data blob in the final link, so LTCG hoists its loads. Fix with no image bytes: in a src TU,
`__declspec(selectany) void *volatile g_linkEscapeX[] = { &g_a, &g_b };` (LTCG sees the address taken, /OPT:REF removes
the array). Every listed global must also be defined in that TU's harness. Done for g_numFlowCars (race/crashcamera),
g_race2E1F0/g_752D30/g_752D31/g_752D80/g_localOwnerId (gamemodes/onlinemode), g_60EA24/g_raceOver (gamemodes/crashmode): 10 listed
functions differs -> masked-equal, 18 in the whole link, none lost in harness (TU counts unchanged). The same cure
should apply to the other drivers' `harness_escape` arrays; 0x24940 (callee convention), WStrFormat-dependent
functions and init-blob-called constructors are boundary cases, not this.

## esc61 data placement (2026-10-13)

Recommended step 1 (cause 5), measured. All three runs link the same object snapshot
(`build/agent_esc61/objroot`), so the differences are layout only. Report: `build/reports/esc61_data.txt`.

| run | identical | masked-equal | differs | not emitted | masked-equal: data operands all at the original / some moved |
|---|---|---|---|---|---|
| A default (`build/finallink_esc61a`) | 509 | 1,205 | 2,488 | 44 | 2 / 886 (5,085 of 5,087 operands moved) |
| B `--data-at-orig` (`_esc61b`) | 688 | 1,026 | 2,488 | 44 | 207 / 502 (1,386 of 4,435) |
| C B + `--data-redirect` (`_esc61c`) | **783** | 931 | 2,488 | 44 | **409** / 205 (375 of 4,143) |

317 masked-equal functions have no data operand at all. Harness MATCH x identical goes 506 -> 779. The first
differing `.text` byte stays at `0x11031` (CLoadQueue ctor, harness differs). Data placement can't move it: it is a
code difference. B and C have the original `.rdata` + `.data` raw bytes at their VAs for 162,834 of 179,192 dwords. The
rest are code pointers, because code moved.

**What the linker allows (the B layout).** Data has no `/ORDER` (q37x: not quite: `/ORDER` takes strings, class tables and
float literals, which are COMDATs, but puts them in FRONT of all of .rdata). Within one section group, non-LTCG contributions come
in command-line order and LTCG's data comes after all of them (ltcg-data-layout.md §1). So **no object or section
order can put a src (/GL) data item inside or between blob pieces**: "split the blob around src globals and let our
definitions fill the gaps" is impossible while src data is LTCG output. What does work is one contiguous blob at the
original VA:
- the original `.rdata`, `.data` and the `.data` zero-fill tail are all plain `.rdata` contributions, in three
  consecutive objects. They need the **same characteristics as `.rdata`**: a writable `.rdata` contribution becomes a
  second PE section of that name, placed after `.data`. They also need **alignment 16**: a group starts at its largest
  contribution alignment, and with 32 the run starts at `+0x260` instead of directly after the 0x250-byte IAT.
  `0x36BA10`, `0x3B2360` and the bss cut are 16-aligned anyway;
- `.idata$x/y/z` groups do **not** work. Only `.idata$5` is merged into `.rdata`; the other groups become an `.idata`
  section (CODE class), which imagebld drops;
- a `.text$ya` pad of int3, between `.text` and the initialiser bodies `.text$yc`, moves `.rdata` to `0x36B7C0`.
  `finallink.py` measures the PE and relinks once (pad `0x155A0` for this snapshot). The library sections are
  0x854 smaller in total, so `.text$yc` ends up 0x854 past the original's `0x257580`. The initialiser bodies are
  referenced only from the XCU table, so this doesn't matter here.

The image does not run (`.data` is read-only and the XBE is 8 MB), and it isn't meant to.

**C, `--data-redirect` (`tools/finaldata.py`).** This is a post-link rewrite of `default.exe` before imagebld. Every
base-relocation site whose value lies in a src-defined data object is pointed at the blob copy of that object, at the
same offset. Codegen is untouched. The objects found are 260 globals, 949 string literals, 606 float literals and
156 vtables. Globals come from `datadefs.data_address_map` plus `finaldata.definition_addresses`, because
data_address_map misses every initialised definition (`float g_x = 1.0f; // 0x...`: its declarator group swallows
`= value`). That is left unfixed there, because mvplink resolves names through it. Strings are found by their bytes at a string start, preferring the LTCG
string area from `0x383000`. Floats are found by value, once in the pool `0x3B1684`-`0x3B2354`. Vtables are found by
their slots translated to original function addresses. Literals owned by `d3d8ltcg:`/`xgraphicsltcg:` members count
too: `__real@3f800000` (1.0f) is owned by `d3d8ltcg:state.obj`, and 183 operands moved until it was included. The
rewrite covers 15,974 sites. `data_redirects.csv`/`.json` list every object, and those left with a reason.

**Data order of src (LTCG) data, measured from C** (longest increasing subsequence of original addresses in our
order): strings 706/949, floats 234/606, globals 114/260, vtables 35/156, all 1,089/1,971. This is the score for
step 2 (ordering). The string walk already matches mostly, because the object order follows `tu_split`. Floats
follow code-generation order (§5), so they can only line up once the code does.

**What still moves (375 operands, `build/agent_esc61/moved.py <dir>`):**
1. **The original reads a const object where src uses a literal** (160 operands, e.g. 0.15f at `0x384A80` in
   `0x11FB0`...`0x12170`; `0x3A34B8`, `0x395BE0`). The value is in the const block (`0x383000`-`0x3AA000`), not in the
   pool. The source must read a named const or table. The harness can't see this (masked operand). Another 33
   operands read a pool value that occurs twice in the pool, which the value search can't place.
2. **Wrong float constants** (21 operands, `float [left: absent]`). The src literal is a rounded decimal and the
   original holds the exact value: `3.14159f` (`0x40490FD0`) against `0x40490FDB` in 0xEED30/0x102FD0;
   `0.0174533f` against `0x3C8EFA35` (0x17F290); `0.0223694f` (0x1202A0); `16777216.0f` against `16777200.0f` `0x4B7FFFF0`
   (0x39D60); `0.261799f` against `0x3E860A92` (0x2ECC0); plus 0x1432A0, 0x147DF0/0x197EA0, 0x162350, 0x189660, 0x189940,
   0x1899D0, 0x189A90. The full list with both bit patterns is in the report. These are provably wrong in source,
   and no harness can see them.
3. **Harness MATCHes with wrong data addresses** (54 operands, 13 functions, all harness MATCH). A swapped or wrong
   global passes the harness's 1:1 address mapping:
   - swapped pairs: IsGoalMet 0x1D2C0 (`0x44D14C`/`0x73B308`), V06 0x269A0 (`0x752D80`/`0x4D538C`),
     ScrollBack 0xA3420 (`0x5729A8`/`0x4A1D4C`), Slot2 0x18DD20 (`0x73A190`/`0x73A194`), Init2DState 0x1C7150 (four
     2D-state globals permuted: `0x4A1ACC`, `0x4A1ABC`, `0x4A1B78`, `0x4A1B9C`);
   - wrong address: CModeSlots::V02 0x27700 writes `feLocalPlayer` (`0x4D537C`); the game writes `0x4D5380`
     (`crashmode.cpp:912`). SplineBasis 0x19EBA0 reads `g_splineBasis` `0x415BA0`; the game reads `0x417390`.
     InitBoardLayout 0x8A0E0 reads `0x56F230`/`0x56ED58`/`0x46889C`/`0x56ECCC`; the game reads
     `0x56D820`-`0x56D82C`. Also 0x26BD0/0x28900/0x2ECC0/0x10ED30 (`0x3A7964` read as `0x3B17E8+0x2C`) and
     0x142020 (`0x3B1730` read as `0x3B1684`).
4. Src globals with no known address: 39 operands before `definition_addresses`, 9 after. Among them are
   `input/rumbletuning.cpp`'s `g_rumble*` (`0x3C8418`-`0x3C8498`; some are in symbols.csv under another name:
   `0x3C846C` is `g_fxJoltScale0` there) and `g_bank*` (`0x3EC234`-`0x3EC264`, audio C_vt_003AD188). Proposed
   symbols.csv rows are in the report.
5. Statics with no map symbol, next to a src global (44, e.g. `g_hudSafeBottom+0x78` = `0x54FB50`). Ambiguous strings
   (22: one-character strings that occur several times) and vtables (7: the identical SEnt* vtables of
   `world/entitymgr.cpp`).

**What blocks the next step.** Identity of the 409 functions whose data is now right needs their code at its
original address: their call targets and stored code pointers differ. That is cause 1/3 (the first difference is
at `0x11031`), not data. For the real build, src data must be emitted in the original order by LTCG itself:
ltcg-data-layout.md (string walk per module, const block position, float pool in codegen order) and bss-order.md
(name hash). The order scores above are the measure. Items 1-3 are source errors, and cheap batch work can fix them.

Flags: `finallink.py --data-at-orig [--data-redirect]`, `--obj-root DIR` (objects in `DIR/obj`, a private snapshot
while other agents compile into `build/finallink/obj`). finaldiff now also prints "masked-equal by data operands" and
"original .rdata+.data raw dwords equal at the same VA". The default layout is unchanged.

## esc62 data operands: fixed in the source, and checked by the harness (2026-10-13)

**The check (tools/datacheck.py).** harness.py masks image addresses, so esc61's errors all MATCHed. Now, for every
MATCH, each (original, ours) address pair that the compare matched, with the original operand in the game's
.rdata/.data/.bss (0x36B7C0-0x76B940), is resolved on our side to `symbol + offset` through the harness map (nearest
public symbol outside .text) and checked:
- `__real@<hex>` (offset 0): the original dword/qword must have the same bits -> `FLOAT` (also when the game reads a
  .bss variable there);
- `??_C@` string: the original bytes must be our string -> `STR`;
- a named global with a known original address (symbols.csv, `// 0x...` on declarations and definitions;
  datadefs.data_address_map + finaldata.definition_addresses): address + offset must equal the original operand ->
  `WRONG` (`WRONG?` when the offset may run into an unlisted static: LTCG maps list no statics);
- not errors: `array - k` displacements of the next symbol (strength-reduced loops, 0x1E050 `[esi + g_unlocked-1]`), an
  earlier symbol + offset that does land on the original (a harness stand-in array declared smaller than the game's),
  offsets past the object's known sizeof (build/map/sizeof_cache.json), vtables and unknown names; `LIT` (information):
  a float literal with the right bits where the game reads it outside the LTCG float pool 0x3B1684-0x3B2354, i.e.
  from a named const object.
harness.py prints `  0x<va> DATA? <kind> <detail>` lines after the status line (`--data-verbose` adds WRONG?/LIT,
`--no-datacheck` skips it); progress.py stores them per TU as "data" in progress.json and the cache, and prints
"data-operand check: N MATCH(es) ..." (MATCH still counts as MATCH). `python tools/datacheck.py --all [--verbose]
[--json F]` re-checks every MATCH from the last harness builds without compiling (about 10 s for 2605 MATCHes).
tools/datacheck.py is a progress.py global input.

**False positives found and fixed on the harness side** (each made datacheck report a correct source):
stand-in arrays smaller than the indexes the src uses (batch2d.drv `g_blurSlotValue[16]`, used up to [0x4C]);
harness `const` stand-ins with another value (trafficsystem.drv `kTrafficFixedStep = 0.5f`; the game's 0x3B1770 is
45.0). A harness definition of a `const float` with an initializer becomes a pool literal (`__real@`) in the map.

**First run (before the fixes): 2605 MATCHes, 51 with an error** (FLOAT 31, WRONG 79 findings), 24 WRONG?, 319 LIT.
**After the esc62 fixes (full progress run): 2606 MATCHes, 8 with an error**: 7 are in files another agent had open
(corona 0x17F290, score 0x196940/0x196BE0/0x196E10/0x197EA0 `2.23694f` -> `2.23693633f`, playercarrumble 0x1202A0
`-> 0.0223693624f`, CB3VOptionsSelectComponent 0xEF450 swapped g_fe_572104+4 / g_fe_408A28), 1 is a harness artefact (0x18AF90:
the function-local `static SGravity gravity` sits after g_effectsManager in the harness). No MATCH lost (2603 -> 2604 + 0x1BEAE0
from another agent).

**Causes of the source errors.** (1) Operand/store order: the compiler emits the two loads of `a + b`, `a | b`,
`a * b` in reverse and stores a chained `x = y = 0` inner-first, so a swapped source order still MATCHes with the
globals crossed (0x18DD20/0x153A40/0x153E50 `f0c | f10`, 0x1BE60, 0x1D2C0, 0xA3420, 0xBF5F0, 0x67B40). (2) Zero stores
share a register and keep source order (0x1C7150 Init2DState: the batch resets go first). (3) Two names on swapped
addresses (g_safeAreaLeft is 0x4D6B20, Right 0x4D6B24). (4) Wrong index/member (0x78160 `g_promptButtons[2]`,
0x27700 `g_game.fe2E1E0` = 0x4D5380). (5) A second identical table (0x19EBA0 reads 0x417390 `g_splineBasisFrame`,
not 0x415BA0). (6) Rounded or wrong float literals (12 functions; 0x142020 used 0.5f where the game has 0.25f;
0x39D60 16777216 vs the game's 16777200). (7) A definition smaller than its use: `char g_fe_56D810[16]` while
0x8A0E0 writes SFeGrid +0x10..+0x1C (now [0x20]; in the final link the writes ran into the next object).
Not done: the 324 LIT operands (92 const objects, 222 functions; build/agent_esc62/lit_groups.txt, largest 0x3A69C4
0.1f x27, 0x3A2928 100.0f x19) are batch work; esc61's 0x269A0 swap is not reported by datacheck (not examined).

## esc63 library order and /ORDER coverage (2026-10-13)

Recommended steps 2 and 5. All runs link one object snapshot (`build/agent_esc63/objroot`, the 8 step-5 TUs recompiled
for run E) with `--data-at-orig --data-redirect`. Report: `build/reports/esc63_layout.txt`.

| run | change | identical | masked-equal | differs | not emitted | LNK4037 | out of order |
|---|---|---|---|---|---|---|---|
| A `build/finallink_esc63a` | baseline | 804 | 944 | 2,454 | 44 | 39 | 26 |
| B `_esc63b` | blob end-label fix | 806 | 944 | 2,457 | 39 | 35 | 26 |
| C `_esc63c` | B + `--blob-libs` (aliases) | 806 | 944 | 2,457 | 39 | 35 | 25 |
| E `_esc63e` | B + `--blob-libs` (direct names, `b3rw2`) + 20 statics made external | **809** | 941 | 2,457 | 39 | **15** | **5** |

The first differing `.text` byte stays `0x11031` (CLoadQueue ctor, harness differs) in every run, so no masked-equal
function has its code operands right: finaldiff's new line "masked-equal by code operands" gives 2 (E: 94 without
code operands, 845 with some moved; 3 with every code and data operand at the original address).

**A blob's end label shadowed src functions (fixed in `FinalBlobs.region_of`).** `Blobs.build` binds a DIR32 target
equal to a region's end to that region (an end-of-table pointer). With one blob per game function, the end of blob
`g_159750` is the start of the next game function, src `0x159A80`: the vtable slot in the data blob bound to the
blob's end label, the src function lost its only reference and /OPT:REF dropped it (LNK4037, "not emitted"). Same for
`0x18CA70` after `g_18c940`. A game function start is now never an end label: 5 more functions emitted.

**RW, EA and XHV as libraries (`--blob-libs`).** `finallink.BLOB_LIBS` packs the code blobs into `b3rw.lib` (0x1D7036),
`b3ea.lib` (0x210710), `b3xhv.lib` (0x241FE0) and `b3rw2.lib` (0x24D594), inserted as xapilib, xmv, dsound, xboxkrnl,
**b3rw2, b3rw**, xonlines, **b3ea**, xvoice, **b3xhv**, libcmt, ... Two linker facts were needed:
- **A member reached only through `/ALTERNATENAME` is pulled one library sweep late.** With the blob references
  aliased (`_f_<va>` -> `_nciCreateVoiceFont@8`, mvplink "libhits"), xvoice's codec landed after libcmt (run C). With
  the blobs referencing the library names directly (`Blobs.rename`, set only by `--blob-libs`), xvoice sits between
  EA and XHV as in the original (run E).
- **The original's RW code after the CRT (0x24D5A0) is a second-sweep pull.** It is referenced only by RW code at
  0x1ED1EA...0x20E356. In one library the linker pulls it together with its referencer; in a library listed *before*
  the referencing one it comes in the second sweep, after xapilib's cancelio/muldiv/process, as in the original
  (`0x24D2D7`...`0x24D5A0`). So RenderWare was linked as several libraries, and the one holding 0x24D5A0 precedes the
  one that calls it.

Our tail order in E: xgraphicsltcg, (trap stubs), xapilib, dsound, xboxkrnl, RW, xonlines, EA, xvoice, XHV, libcmt,
xvoice, libcmt, xapilib, RW2, libcmt, d3d8ltcg, then the initialisers. RW, xonlines and EA keep one delta (-0x13F20)
to the original. What still differs: (1) the trap stubs (269) sit between xgraphicsltcg and xapilib; the real build
has none; (2) xvoice's second part (0x24DAD2-0x257470, xhvengine...wmsdecfuncs) is pulled in the first sweep, because
the data blob holds xvoice's own vtables and references their methods from the start: in the original those vtables
are xvoice's .rdata. XHV is therefore 0x9330 later than RW's delta; (3) the game code is 0x13F20 shorter (cause 1/3).
The XDK section sizes hardly move (DSOUND -0x38 -> -0x2C, D3D -0x2A8 -> -0x288, XPP -0x558 -> -0x554): they follow
which members are pulled, not the order.

**Statics (step 5).** 20 of the 39 LNK4037 names were `static` functions; LTCG's output lists them only as statics,
which /ORDER can't name: DvdF* (9) and FindDevice (cg1/fs/filedevice), Buddy*Callback/BuddyAdminMessage
(cg1/online/online_007), ShowPromptBar, ComparePlayerIds, CountPlayer, EvaluateCurve, SmoothTangents, CopyToNextArg.
All are now external; every TU keeps its harness count. The other 19 were not emitted: 4 fixed by the end label
above (0x159A80, 0x18CA70, FlowScanEntries 0x1653A0, FlowKindCallback 0x165EF0; also emitted now: 0x17E150), and **15 are inlined into every caller** (all callers are src): 0x2D4B0,
0x32DC0, 0x458C0, 0xA9590, 0xA9A90, 0xAAD00, 0xF96A0, 0x10AAD0, 0x120880, 0x120990, 0x120AA0, 0x16C370, 0x16C390,
0x1A9C40, 0x1C15A0. The original calls them; that is an inlining (source) difference, not linkage.

The 5 left out of order: NullFunction 0x20CD0 and V14@CB3GameMode 0x24B90 (ICF-folded with unordered identical
functions; the original folds too: only 2 byte-identical pairs among its game functions, and those call different
targets), GetVehicleIcon 0xF9170, FindVehicleIndex 0x157720, GetLapProgress 0x194400.

Checks: the default layout links (`build/finallink_esc63f`, LNK4037 15); `mvplink.py --out build/mvp_esc63` 0
unresolved, 217 traps; `relocs.py && delink.py` still `2b25b18c…` (byte-identical).

## esc64 group A: what the boundary neighbours really were (2026-10-13)

Question: with 4,245 of 4,269 functions decompiled, why is finalclass group A still ~679? All runs
`--data-at-orig --data-redirect --blob-libs`. Report: `build/reports/esc64_groupa.txt`; scripts `build/agent_esc64/`.

| run | change | identical | masked-equal | differs | not emitted | MATCH lost (differs) | A | B |
|---|---|---|---|---|---|---|---|---|
| `finallink_esc64` | baseline (old classifier) | 816 | 950 | 2,441 | 39 | 857 | 678 | 179 |
| `finallink_esc64` | classifier: only blob *calls* count | | | | | | 656 (+22 Aw) | 179 |
| `finallink_esc64c` | annotation-name fallback in `src_va_map` | 830 | 1,035 | 2,354 | 27 | 760 | 505 | 233 |
| `finallink_esc64h` | + `B3_FINAL_DRAFTS` drafts, DISABLED-FUNCTION, overload pick | **880** | **1,150** | **2,185** | 31 | **581** | **264** (+13 Aw) | 304 |

**What the neighbours were (baseline).** A 678 = 503 functions whose only boundary neighbour is a callee that
blob code calls (`blob-code-calls`), 161 next to a blob function, 97 called by blob code themselves, 6 next to a
not-emitted function, 4 constructors called by the `.CRT$XCU` initialiser blob, 9 next to a `nofunc` address. **No
trap is a neighbour of anything:** the 269 trap stubs are referenced nowhere in the image (no call, no dword: they
close references from IL that LTCG later discards), so they cost no convention. The RenderWare/EA/XHV code blobs name
only 7 src functions, the game blobs take 9 addresses; neither changes a convention (below). **Every** remaining
cause was one of the 46 game functions still carried over as original code, i.e. src functions finallink did not
use:
- 17 had a definition in our link that `src_va_map` did not find: `// FUNCTION: 0x... NONMATCHING` made
  `harness.find_targets` take the status word as the symbol (0x6E370, 0x121560, 0x150D40, 0x159750, 0x1B2C60,
  0x1B2EF0, 0x1C6660, 0x121B50), `?Sym@@(NONMATCHING:` glued it on (0xB2350), a function-local class's members
  matched the substring too (`??0__unnamed@?2??GatherWalls@...`: 0x1AB820, 0x1AC430, 0xCF640, 0xED530, 0x11D460),
  a guard line sat between annotation and definition (0xCA090), or two overloads matched (0xF0EA0 Setup, 0xEF600
  SetItem, CVec4 operators 0x115C0/0x11610).
- 22 were drafts kept out of every non-MVP build (`#ifdef B3_MVP`, `#if 0`, a private define) because, harness-visible,
  they cost a neighbour's harness match; 3 more were `// DISABLED-FUNCTION:` drafts (0x5EC40, 0x162A90, 0x1BCA20).
- 7 were not decompiled or inlined (0x115C0/0x11610 header inlines, GetLayoutBoxEnd 0x1588A0, ...).

**Why a blob costs so much: one blob call forces the callee's convention for all its callers.** The blob is
original code that calls `_f_<va>`; a non-LTCG object referencing an LTCG function makes LTCG give it the standard
convention, so every src caller of that callee changes its call site. CSfxPlayer::Play 0x141010 was called only by
the PollAuth 0x96520 (`#if 0`) and Func_E8BC0 0xE8BC0 (B3_MVP) blobs and cost 142 callers; CStateMachine::SetState
0x146E0 (only blob caller 0x6E370, a name-parse miss) cost 83. **This holds even when the blob is not emitted**
(the COMDAT is dropped by /OPT:REF afterwards: SetState stays 96 bytes against 80 while g_06e370 is "not emitted"),
so a dead blob is no excuse.

**Rule (esc64, classifier).** Only a REL32 *call* from carried-over LTCG code (a `g_*` game blob, `xcu_init`) is a
boundary: an address the blob takes (DIR32) was taken in the original too, so the target had the standard convention
there as well; RenderWare/EA/XHV were not LTCG in the original either, so their references, calls included, are the
original's own boundary. A caller whose own entry a blob forces does not force *this* function (class Aw, weak).
finalclass also ignores pass-1 `g_*.obj` files that the final pass does not link (stale DISABLED-FUNCTION blobs).

**Fixes.**
1. `finallink.src_va_map`: `annotation_hints` (the definition's symbol when the annotation's symbol field is a status
   word or has one glued on; a guard line between annotation and definition is skipped), prefix filter against
   function-local classes, overloads by the class types of the parameter list, then by elimination of symbols
   another address claimed; `// DISABLED-FUNCTION:` annotations are mapped too (`disabled_targets`). New output
   `unmapped.csv`: every annotated function still a blob, with the candidates found.
2. `B3_FINAL_DRAFTS`: finallink defines it (opt out `--no-final-drafts`); 17 draft guards in 15 files now read
   `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)` and PollAuth's `#if 0` reads `#if defined(B3_FINAL_DRAFTS)`.
   The harness and progress.py define neither, so every harness compiles the same text (16 TUs re-run, counts
   unchanged); mvplink defines B3_MVP as before. A draft with a wrong convention costs its own interface; a blob
   costs every caller of each of its callees: measured with `--mvp-tus` (whole TUs with -DB3_MVP, run
   `finallink_esc64d`): 830/1,035 -> 839/1,064, A 505 -> 414, before the guarded drafts were wired in.
3. `--mvp-tus SUB,...` (measurement only, private `--obj-root`): compile those TUs with -DB3_MVP.

**What remains of A (264, `build/finallink_esc64h`).** By blob: 0xEF600 SetItem 119 (voptionsselect.cpp, under
B3_MVP; the file had another agent's edits, so its guard was not touched: same one-line change), 0x80BD0
CExtrasCredits::Show 65 (`#if 0`: returns bool where flowscreens.h declares void, harness stand-in in
rewards.drv.cpp must change with it), EntityMgr_Prepare 0x1AE340 48 (the only body calling real names is the
MVP one with MVP glue; the annotated `B3_ENTITYMGR_PREPARE_BODY` one calls address stand-ins), SlamImpl 0x1989A0 43
(score.cpp), 0x187E40 14 (effectsmanager.cpp), 0x162A90 6 (cameratuning.cpp), 0x118E60 2 (playercarphysics.cpp): those four
files also had another agent's edits; each needs the same guard change. Then `not-emitted` 11 (inlined src
functions the original calls), `nofunc` 7 and 4 init-blob constructors. **`nofunc` neighbours are interior call
targets:** 0x11B3F0 (in 0x11AEF0), 0x12B590 (0x12B390), 0x16E910 (0x16E5E0), 0x33270 (0x33130), 0xB7120 (0xB6F90),
0xEBB00 (0xEB5E0), 0xEFA90 (0xEF600) are `call` targets in the original that `harness.original_function_starts`
lists but the game function list does not: split candidates.

Checks: harness counts of the 16 touched TUs unchanged; mvplink and delink results below in the report.

## esc65 the next causes: the last blobs, and aligned ancestors in other TUs (2026-10-13)

All runs `--data-at-orig --data-redirect --blob-libs`. Report: `build/reports/esc65_next.txt`; scripts
`build/agent_esc65/`. Another agent (p580) landed CExtrasCredits/EntityMgr_Prepare between runs, so the totals mix
both; the per-function lists below are this escalation's.

| run | identical | masked-equal | differs | MATCH lost (differs) | A | B |
|---|---|---|---|---|---|---|
| `finallink_esc65` (start) | 887 | 1,155 | 2,171 | 563 | 239 (+13 Aw) | 311 |
| `finallink_esc65c` (end) | **907** | **1,333** | **1,975** | **367** | **15** | 352 |

**Group A is done.** Of the 239, 135 came from SetItem 0xEF600: it was guarded `B3_FINAL_DRAFTS` in esc64 but
`src_va_map` could not choose between `SetItem(int, int, float)` and its forceinline `(int, bool, float)` overload
(the sibling has no annotation, so esc64's elimination did not apply), so the original stayed a blob. finallink now
compares the mangled codes of builtin-only parameter lists (`builtin_param_codes`: `HHM` vs `H_NM`). The 77 + 62 of
CExtrasCredits::Show and EntityMgr_Prepare went with p580. Three more B3_MVP-only drafts got the esc64 guard
(0x111BD0, 0x152800, 0x453F0, one neighbour each). What is left of A: 10 not-emitted (inlined src functions the
original calls), 4 nofunc (interior call targets, esc64), 4+2 init-blob constructors, 1 blob (0x1752A0, `#if 0`).

**Group B is now the whole problem: 319 of its 352 have a NONMATCHING neighbour** (esc58 group 1: the draft's
convention or inlining differs, so its matched caller's call site differs). The most-blamed drafts are hubs:
SetupFontText 0x1C1B20 (19), 0xD4700 (18), CFeTexDict::Alloc 0x1C6850 (16), Utf8ToUnicode 0x1B2C60 (12), 0xCCC90 (12),
0xB9620, 0xCBE40, EntityMgr_Prepare 0x1AE340 (11 each), LoadStep 0x15F10, 0xC9240 (10). Matching those drafts' entry
conventions (esc60) is where the next bytes are. First differing instruction of B: instruction order 206, register
choice 94 (47 at entry), push/pop set 17, XMM numbering 13, call vs inline 10, frame 6.

**Rule (esc65): a matched register-parameter function that loses EBX/EDX only in the final link has an aligned
ancestor in another TU.** esc57 found `main`; the rest are mostly NONMATCHING drafts that hold a CVec4 and call
straight into the subtree. The harness cannot see them (the ancestor is in another TU). Method, about 2 minutes per
function, unattended:
1. Snapshot finallink's objects (`build/agent_esc65/objsnap`, recompile edited TUs with `cc.py`, -DB3_FINAL_DRAFTS).
   `sublink.py all` LTCG-links them into a DLL in 15 s; `convcmp.py all` lists every harness-MATCH function whose
   register parameters differ from the original's (441 of 2,605; most "ecx->eax" ones are virtuals whose vtable is
   only in the data blob, so not real).
2. `ancbis.py --from <convcmp list>`: for each EBX/EDX loser, bisect over the objects of its original-call-graph
   ancestors (depth 8) for the ones that reproduce the loss with the function's own object.
3. `pathfind.py LOSER:CULPRIT.obj` prints the culprit TU's ancestors, whether each aligns the stack, and the path.
   Put an esc44 `static __forceinline` wrapper (no aligned object) on the aligned ancestor's direct call into the path.

| loser | culprit (aligned ancestor -> direct callee) | wrapper | link |
|---|---|---|---|
| CValueRegistry::Register 0x1AEDB0 (EBX), RegisterFloat 0x1AEE20 (EDX) | UpdateLoad 0x1A13F0 -> CVehicleStats::Register 0x134AC0; EntityMgr_LoadRaceFlow 0x167220 -> InitCamTuning 0x160B90 | TrafficLoad_RegisterStats, LoadRaceFlow_InitCamTuning | masked-equal / identical; callers 0x190430, 0x146A70, 0x134AC0, 0x136210, 0x160840 masked-equal |
| CScrapeMgr::Alloc 0x44E10, AddPoint 0x44EF0 | FxCarEffects 0x185360, 0x186030, FxHitSparks 0x1868A0 -> 0x44EF0 | FxScrapeAddPoint | masked-equal |
| CSkidMgr::CopyPoint 0x3B0B0 (EDX) | FxWheelEffect 0x1807C0 -> 0x3B350 | FxSkidAddPoint | identical |
| CMemStream::Write/Read 0x1C9500/0x1C9580 | UpdatePlayerControls 0x118410 | CtlStreamRead/Write | identical |
| RelocateBlurFile 0x31010 | 0x18D0E0 -> FixupLoadedModel 0x310F0 | CallFixupLoadedModel | masked-equal |
| DrawEffectStrip 0x32580 | RenderEnvCube 0x3FA20 / RenderLobbyCube 0x3FEE0 (fixed), then world/entitymgr.cpp + world/environment.cpp | CubeDrawEffectStrip | still differs |
| AddSpan 0x16F400 | UpdateSteering 0x16AAC0 -> CB3AIAvoidance::Update (fixed); now lost through a non-ancestor | SteeringUpdateAvoidance | still differs |

Not fixed (culprit found, file busy or culprit not aligned): 0x3A740 (app/carviewer + world/entitymgr), 0x63A80
(C_vt_003ABEDC), 0xCFCC0 (C_vt_003ABE14), 0xD3F30/0xD45E0 (C_vt_003AC108), 0xF8590 (CB3HeadingComponent), 0x111680
(trafficmodels, second path), 0x131780 (C_vt_003B1188), 0x152330 (CTrackAudio::Update 0x14C880 in audio/trackaudio, being
edited), 0x1574A0 (C_vt_003AC044 + CB3CarouselComponent), 0x158B10/0x17DC40 (CB3PostEventComponent, being edited), 0x172BC0/0x172D20
and 0x18E2A0 (CB3AICar Slot1/Slot4, not aligned: another mechanism), 0x17DCA0 (score + vehiclemodel), 0x17DEB0
(hud/crashstyle), 0x1976D0 (assets/main), 0x1A0B00 (world/trafficjunction), 0x1AD050 (C_vt_003A939C), 0x1B2FF0 WStrFormat and 0x1B8EF0
(C_vt_003ABE74), 0x1BF640 (race/crashcamera), 0x1C9200 (feloadtask + C_vt_003ABEFC). Full list with objects:
`build/agent_esc65/anc1.log`. Every touched TU kept its harness count.

## esc66 aligned ancestors, round 2, and tools/ebxhunt.py (2026-10-13)

Report: `build/reports/esc66_ancestors.txt`. esc65's scripts are now one tool, `tools/ebxhunt.py` (usage in its
docstring): `snap --dir <finallink dir>` copies finallink's objects and links the full sublink (15 s); `conv --differs`
lists harness-MATCH functions whose register params differ from the original's; `hunt VA[:REG] ...` (or `--losers`)
bisects the ancestors' objects, about 2 minutes per function with `--jobs 4` (29 functions in under 4 minutes);
`path` prints each ancestor in a culprit object, whether it realigns in our link (`A`) and in the original (`oA`),
and every direct call of an aligned ancestor that leads to the loser (`WRAP`); `cc` recompiles an edited TU into the
snapshot and `show` checks the loser again.

| run | identical | masked-equal | differs | MATCH lost (differs) |
|---|---|---|---|---|
| `finallink_esc66a` (start) | 910 | 1,326 | 1,979 | 371 |
| `finallink_esc66b` (end) | **917** | 1,326 | **1,972** | **364** |

20 functions better, 7 worse; the 7 (0x1A590, 0x2ECC0, 0x56B30, 0xCAE20, 0xF31B0, 0x1414C0 in files p581 was editing
during the run, and 0x5F4A0 SetupMultiRace, whose callees did not change) are not from these edits.

| loser | culprit -> wrapped call | link |
|---|---|---|
| FeStartScreenForward 0x63A80 (EDX) | C_vt_003ABEDC::Slot0 0x72810 -> 0x63A80 | masked-equal |
| CLightVolume::Setup 0x3A740 (EBX) | CBootTask::Render 0x134D0 -> CB3World::BeginFrame (entitymgr.obj only carried the path) | masked-equal |
| CIdList::CountOfClass 0x1574A0 (EBX) | C_vt_003AC044 Slot0 0x71AF0 / OpenCarShow 0x717B0 -> FeVehicleIndexInClass, Func_BD5E0, BeginPageForward/Back; then CExtrasCredits::Show 0x80BD0 -> Func_BD5E0 | identical (+ 0xBCA70 masked-equal) |
| PartProbeExtents 0x131780 (EBX) | CVehicle::Func_122830 -> SCarPartFx::Func_1318F0 | masked-equal |
| BreakerPlayedCount 0x17DEB0, CrashBreakersLeft 0x17E030, BreakerScale 0x17DCA0 | hud/crashstyle SetCount/Update -> CrashBreakersLeft; ScoreUpdate 0x1935F0 -> CrashBreakersLeft, ScoreGateCheckA, Retire (+ CONV_STACK(reason) in Retire) | identical / masked-equal / masked-equal |
| CSphereQueryTree::Query 0x1BF640 (EDX) | race/crashcamera 0x164C80 and 0x166DA0 -> Query | masked-equal |
| CLayeredLoop::Start 0x152330 (EBX) | CTrackAudio::Update 0x14C880 -> CLayeredLoop::Update | masked-equal |
| WStrFormat 0x1B2FF0 (EBX) | COnlineScreen3ABE74 Activate/ShowJoinProgress realigned only in ours (CVec2 locals removed), Slot0 0xAA4D0 -> ShowJoinProgress, C_vt_003ABE7C Slot0 -> FormatWithText; next culprit online_002 (not aligned) | still differs |
| CMovieFrame::Create 0x1C9200 (EBX) | StreamReady 0x151D0 from C_vt_003ABEFC, C_vt_003AC06C, CB3SatNavComponent, CB3BackgroundComponent Slot0s | EBX back in the sublink; EAX still differs |

**Three lessons.** (1) The bisection returns one culprit set; after a fix, hunt again (CountOfClass needed two
rounds, StreamReady four). A set of two objects often means one aligned caller plus one object that only carries the
path (boottask + entitymgr). (2) When the original passes one of the wrapped callee's own params on the stack, the
wrapper hands it a register (Retire's `reason` went to EBX, ret 4 lost): the original's stack param has another cause,
so pin it with `CONV_STACK(reason)` in the callee. Retire stayed harness MATCH and masked-equal. (3) An ancestor
that realigns in our link but not in the original (`A` / `o-`) has an aligned object the game does not have. Remove
it: the CVec2 `offset` locals in COnlineScreen3ABE74::Activate 0xA9590 and ShowJoinProgress 0xAA2F0 became scalar
stores.

Not alignment (the hunt finds a culprit object with no realigning ancestor, or the loser's own object alone):
RestartDriver 0x111680 (ReleaseCar 0x1A3970 loses EAX with trafficsystem.obj alone: the SpawnOnLink draft), 0x158B10
and 0x17DC40 (CB3PostEventComponent drafts 0xE7640/0xE5B90), 0x1A0B00 (world/trafficjunction junction drafts), 0x1B8EF0
(OnlineListGames), 0xF8590 (CB3HeadingComponent SetText/FeTitleSetStyle drafts), 0x172BC0/0x172D20 (CB3AICar Slot1 +
vehiclemodel), and own-object losses 0xCFCC0, 0xD3F30, 0xD45E0, 0x1976D0, 0x1AD050, 0x165F30, 0x18E2A0, 0x6E0C0,
0x6E220, 0xB50C0. These are esc58 group 1: a NONMATCHING draft's own convention or body, not an ancestor.

## esc67 Func_D4700's real signature: a 64-bit flag mask (2026-10-13)

Report: `build/reports/esc67_d4700.txt`. `CB3PromptsComponent::Func_D4700` 0xD4700 (the button-prompt overlay, ~190 callers)
was declared `(int a, int b, int c)`. The game reads `this` from [esp+4], the mask from the pair [esp+8]/[esp+0xC]
and `c` from EDX, stores lo/hi/c to +0x10/+0x14/+0x18, tests `mov ecx,eax / and ecx,K / xor edx,edx / or ecx,edx`
(a 64-bit test with no frame) and ends `mov al,1 / ret 0xC`. Callers push `hi, lo, this`. It is
`bool Func_D4700(unsigned __int64 flags, int c)`; 0xD5DA0 (Release-if-active, then D4700; this=ESI) forwards the same
pair: `void Func_D5DA0(unsigned __int64 flags, int c)`.

Rewrite: `tools/mergeargs.py` (new, on top of swapargs' parser) merges literal (lo, hi) pairs in 180 call sites
(`(0x105, 0, 3)` -> `(0x105, 3)`, `(0x105, 8, 3)` -> `(0x800000105ULL, 3)`) and rewrites the 33 harness stand-ins
(`--standins [--ret bool]`); the ~45 variable sites were rewritten by hand to natural `unsigned __int64` locals.

Results: harness 2611 -> 2613, nothing lost (eatos Slot0 0x8E0C0 and C_vt_003ABEBC Slot0 0x74450 now match: their
"lo/hi load order" diffs were the split signature). 0xD4700 itself went from a whole-body diff to its last 23 lines
(buddy-client Has* stand-in conventions). Final link: **none of the 18 neighbours blamed on 0xD4700 changed** (17 in
esc66b's class B; each still has the same first differing instruction): their causes are other NONMATCHING
neighbours (0xB9620, 0xC9240, SetupFontText 0x1C1B20, CFeTexDict::Alloc 0x1C6850, 0xF2140) or their own bodies, so
"blamed by finalclass" (`nm=`) is a list of suspects, not a cause. 0x74450 is masked-equal in the link. MVP link
closes (0 unresolved, 216 traps).

Two traps when splitting a u64 back into halves (each cost matches until removed):
- `(unsigned __int64)hi << 32 | lo` from two variable halves is not folded by VC7.1: it emits `xor ecx,ecx / or esi,ecx`
  pairs (lost PollRosterList 0x92EA0 and five C_vt_003ABF04 functions until the call passed the u64 itself).
- `x & ~4u` on a u64 clears the high half (`~4u` is a 32-bit constant): write `& ~4ULL`.

## esc68 the most-blamed culprits: an alias target keeps its declared convention (2026-10-13)

Report: `build/reports/esc68_culprits.txt`. Link `build/finallink_esc68` (before: `build/finallink_m2`).

**Rule (alias target).** A src function that finallink reaches through a `src-other-name` `/ALTERNATENAME`
alias (a second declaration under another class or name, e.g. `CHudSprite::SetFontText` for
`CFeSpriteDef::SetupFontText`) is emitted with its *declared* convention: the callers that use the alias name are
not seen by LTCG as callers of the target, so R1 ("every caller visible") fails, the same as for a blob reference.
SetupFontText 0x1C1B20 came out as plain thiscall (this=ECX, font and height on the stack) in finallink_m2 while
its harness and the ebxhunt src-only sublink both gave the game's this=ESI, font=EAX, height=XMM2. ebxhunt `show`
cannot see this (the sublink has no aliases): compare the link's own entry (`finaldiff.py --show`) and grep
`link_pass2.rsp` for `=?<target>`. Fix: the alias users call the defining name (`((CFeSpriteDef *)spr)->
SetupFontText(...)`, takedowns.cpp 0x5A010, crashtimer.cpp 0x4FA10), the second declaration is removed and the
stand-in re-homed (harness/hud/hud_text_standins.h).

Effect (finallink_m2 -> finallink_esc68, per function): 15 better, 10 worse. Better: the 13 SetupFontText
neighbours SetupStyledText 0x1C1BF0 (identical), SetupCaptionText 0x1C1C50, SetupStyledTextB 0x1C4EE0,
SetupCaptionTextB 0x1C4F40, Slot0 0xCB380, PlaceLabel 0xCCF00, Func_D1830, FeRowSetText 0xE41A0, FeRowSetCaption
0xE4270, FeRowUpdateText 0xE80D0, Func_EDC70, Func_EF450, RefreshItem 0xF1160 (masked-equal), plus 0x8EF10/0x90F00.
Worse: the callers of the CB3VOptionsSelectComponent::SetItem draft 0xEF600 (ShowMenu* 0x79880/0x79A00/0x79B20,
0x8D020-0x8D590, 0xB2B90/0xB2E50; 0xAB750 is a draft): SetItem calls SetupFontText directly, and with the
real register convention its float parameter moved XMM5 -> XMM6 (no callee of it touches XMM4+, so the draft's
own body holds one more XMM value than the game's). The earlier masked-equal was a coincidence of the wrong
callee convention; SetItem 0xEF600 is now the culprit to fix. Crosstab MATCH row: identical 912 -> 913,
masked-equal 1313 -> 1317, differs 365 -> 361.

The other 53 `src-other-name` aliases in finallink_m2's aliases.csv have the same exposure whenever the target's
original convention is a custom one (NullFunction/V22/virtual targets are address-taken anyway): KeyLookup,
SCarPartFx::Func_1318F0, CVehicle::Func_109560, DvdFTell, RetireFinishedSlots, BreakerIdBody, BreakerAddHit,
NotifyLobbyEvent, Func_FD710, Func_61FC0, ShowDiscError, SetItemOn, HudLoadSignTextures, Lerp, RenderStreamCube,
DrawSplitBar, SetupBlobShadow, ResetBlurPassStates.

Bodies: Utf8ToUnicode 0x1B2C60 MATCH (index the trailing-bytes table with `*src`, not a `first` copy, and loop on
`while (*src != 0 && size > 1)`: the case-3 read of *src then CSEs with the index's zero-extension, which puts it in
ESI and the index in ECX as in the game, and the loop keeps one exit tail). CFeTexDict::Alloc 0x1C6850 32 -> 31
lines with `CFeBlock *used = list->used; block->next = used; if (used) used->prev = block;` (not applied; the
game's null-path-first layout with three tail copies is still not reproduced). SetupFontText's body: 17 lines
(slot layout and the 1/w store), unchanged by the Place/SetupRect-inline/reused-temporary shapes.

## esc69 SetItem: one call site per arm, one out-of-line name per function (2026-10-13)

Report: `build/reports/esc69_setitem.txt`. Link `build/finallink_esc69` (before: `build/finallink_esc68`).

**SetItem 0xEF600's float parameter (XMM6 -> XMM5).** The draft built `anchor(x, y)` once and called SetupText
once, choosing only the size pointer by `type == 6`. The game has two arms, each with its own pivot/anchor and
its own SetupText call. With one call, xr (= x + 5) came before x in the allocation and took XMM5; with two
arms x has two more uses and keeps XMM5, xr XMM6, as in the game. A callee-side cause, so all callers moved
together. Measured in an LTCG sublink of the finallink object snapshot with the one TU recompiled
(`build/agent_esc69/sl.py`, ebxhunt's link with its own snapshot directory): about 15 s per try, and the callers'
diffs can be read straight away.

**Two out-of-line names for one function.** SetItemOn 0xF0CB0 was defined as (int, bool) and called as (int, int)
by eatos/C_vt_003ABECC, so finallink aliased the int name to the bool definition (aliases.csv
`src-other-name`) and the target kept plain thiscall (esc68 rule). SetItem's (int, bool, float) overload was a
real out-of-line forwarder (finallink_esc68 0x1B49F0), and SetItemOn called that instead of 0xEF600. Fix: one
out-of-line form each (the game's: `on` is a full int, 0x85138 pushes `movsx eax, al`), and the bool forms as
`__forceinline` in-class forwarders in include/frontend/voptionsselect.h. The harness stand-ins were re-homed to
the int forms.

Effect (finallink_esc68 -> finallink_esc69, per function, fdcmp): 16 better, 2 worse. Better: SetItemOn 0xF0CB0
and SetSeparatorOn 0xF0CF0 (masked-equal), ShowMenuThreeCols/TwoCols/OneCol 0x79880/0x79A00/0x79B20, StoreName
0x7AB90, 0x8D020, ShowMenuThree/Two/ShowMenu 0x8D330/0x8D490/0x8D590, 0xB2B90, 0xB2E50, the draft 0xAB750 (all
masked-equal), plus 0x25FD0, 0x10ED30 (identical) and 0x1B2C60 (esc68's Utf8ToUnicode). Worse: Update 0xBD850 and
PartProbeExtents 0x131780, both from p585_lit's literal-operand edits that landed between the two links
(0xBD850's diff is the g_k3A7F34 load), not from this change.

**Harness caveat.** SetItemOn's harness MATCH depends on how the driver calls it: with a bool variable
(`movzx eax, bl; push eax`) it lost the game's dead `push ecx` pad, with the game's own call shape (0x7AC02
`push 0`) it matches. Drivers have to copy the original call site (CLAUDE.md), and here it decides a pad.

**CFeTexDict::Alloc 0x1C6850: 31 -> 2 lines (harness).** The game's empty-heap-first layout with three tail
copies is an inline helper with an early `return 0`, expanded into Alloc (`FeMoveBlock(list)`: pop from the heap's
free list, push on the used list, return the block). Its two link tails are `if (!used) b->next = used; else {
b->next = used; used->prev = b; }` (the `!used` arm first; one hoisted store, or `b->next = 0`, gives 11 and
25 lines). The two lines left are the SIB order of the entry loads (`[edx+eax+4]`, game `[eax+edx+4]`), unchanged by
eight address forms.

## esc70 standalone globals that are fields of an address-taken object (2026-10-13)

Report: `build/reports/esc70_culprits.txt`. Links `build/finallink_esc70` (start) and `build/finallink_esc70b`.

**The blame counts mostly name suspects, not causes.** Re-ranked from finalclass `nm=` (D4700 17, Alloc 0x1C6850 14,
0xCCC90 13, SetPromptTexts 0xCBE40 12, LoadStep 0x15F10, Open 0xB9620, SetText 0xC9240 10 each), but the
neighbours' first differing instructions are mostly elsewhere: PollPrompts 0x8A940 differs at the call of 0xECB60
(the game passes `&this->m_18` in ECX, ours pushes it), not at 0xCCC90 whose entry is already the game's.
Several Alloc and Free neighbours differ for one shared reason instead.

**Rule (esc70).** LTCG's alias analysis treats a global whose address is never taken as unreachable through any
pointer. Its loads move above stores through pointers, and its value stays in a register across calls. The
game's data here are fields of address-taken objects: every widget passes `this` to calls and links itself into
`g_feWidgets`, and `g_feTexDict` (0x557A20) is the `this` of Alloc/Free. Their loads stay in order after pointer
stores and are reloaded after every call. Our standalone `extern` views of those fields (`g_fe_554968` =
`g_widgetMgr.m_w4A30.m_layer`, `g_feTextureId` = `g_feTexDict+0x14`, ...) are not aliasable, so matched callers
differ in the final link. The harness cannot see this: its stand-ins make every global look the same.
Fix: access the field through the object.

| function | standalone global | link before -> after |
|---|---|---|
| ShowLoadFailedPrompt 0xA5D80 | g_fe_554968/554990/554994/55496A: our link kept the layer in ESI across Free; the game reloads `movsx ecx,[0x554968]`. Now `g_widgetMgr.m_w4A30.ReleaseInline()` (textpanel.h, the same body) | differs -> masked-equal |
| ShowTermsText 0xA59A0 | the same block, the same fix | first diff #0 -> #51 |
| Show 0xC6690 | g_feTextureId load hoisted above the m_active/m_0B byte stores. Now `g_feTexDict.m_textureId` (new member, feheap.h) | differs -> masked-equal |
| NextSprite 0xC3CA0 | g_feTextureId load sunk below the counter store (the game keeps it first) | differs -> masked-equal |
| Start 0xB9C30 | g_feTextureId order | first diff #4 -> #17 (0x464658/0x557990 load order left) |

All five stay harness MATCH. finallink_esc70 -> esc70b per function: 7 better, 3 worse. The 3 worse (0x3A740,
0x15BC50, 0x172E80) are in TUs another agent (p588_lit) was editing during the run, not in files touched here.
`build/agent_esc70/inobj.py [lo hi]` lists the standalone globals inside an object's extent with their use counts:
61 inside g_widgetMgr's range (0x54FF30..0x557A20; the g_fe_5549xx online-entry fields alone have about 250 uses)
and 14 inside 0x557A20..0x557A80 (g_feTextureId 116 uses, g_feHeapLayers = m_layers 106; whether g_feScreenPhase,
g_feScreenTimer, g_feCurrentScreen at +0x3C..+0x50 are members too is not yet checked: test with a sublink
before converting them). `build/agent_esc70/sl.py` is esc69's sublink with VA-to-symbol lookup from src_va.csv.

## esc71 the esc70 rule applied across the front end (2026-10-13)

Report: `build/reports/esc71_fields.txt`. Links `build/finallink_esc71a` (HEAD before) and `build/finallink_esc71b`.

`tools/fieldify.py <spec.json> [--apply]` (dry run by default) rewrites every whole-word use of a standalone global
into a member expression outside `//` comments and deletes the lines that only declare or define it (`extern int a;`,
`void *a, *b;`). Specs used: `build/agent_esc71/{texid,layers,widgets,lobby}.json`. Its `objdef` option (put the
object's definition where a harness defined only the field) is not useful: all 20 such harness files already got the
object from another file of the same case, so the definitions were removed again (`--drop-objdef`); three harnesses
needed one by hand (online/rankresults, flow/yesno, screens/cheatmenu).

| standalone global | now | uses |
|---|---|---|
| g_feTextureId 0x557A34 | g_feTexDict.m_textureId | 146 (+42 decl lines) |
| g_feHeapLayers 0x557A4C | g_feTexDict.m_layers | 129 (+26) |
| g_fe_554968/55496A/554990/554994 | g_widgetMgr.m_w4A30.m_layer / m_active / Raw<void *>(0x30) / Raw<void *>(0x34) | ~170 |
| g_fe_55490A | g_widgetMgr.m_w49D0.m_active | |
| g_fe_554948..55495C | g_widgetMgr.m_w4A10.m_layer / m_active / m_0B / Raw<>(0x0C..0x1C) | |
| g_fe_550E8C, g_fe_553F44 | g_widgetMgr.m_w0F40.Raw<bool>(0x1C), Raw<const unsigned short *>(0x30D4) | |
| g_fe_555994/55599C/5559A4 | g_widgetMgr.m_w4BF0.Raw<>(0xE74/0xE7C/0xE84) | |
| g_feLobbyCursor/Busy/Pairs 0x55609E/0x556094/0x556000 | g_widgetMgr.m_w60C0.m_slotB / m_a4 / m_phys[slot][0/1] | 10 |

Harness: no MATCH lost (2615 -> 2617: PlaceCursor 0xD0610 and C_vt_003AB568::Init 0xCAE70 gained, both with
g_feTextureId). Final link esc71a -> esc71b, per function: 18 better, 2 worse. Harness MATCH x differs 344 -> 329;
identical 924 -> 922, masked-equal 1344 -> 1364, differs 1947 -> 1929; finalclass B 329 -> 315. Better (differs ->
masked-equal): 0x5F4A0, 0x7CB90, 0x816D0, 0x89950, 0x8E0C0, the three ShowLobbyError 0x99130/0x9C790/0xA98E0,
0x9ED10, 0xBF5F0, 0xCAE70, 0xCB470 (harness differs), 0xD0610, 0xD06F0, 0xD3AF0, BuildPromptLabel* 0xD42E0/0xD43D0/
0xD44D0. Worse: 0x194400 / 0x194430 (CRaceProgress, identical -> masked-equal: only a call target moved with the
.text layout; nothing near the edited files). MVP link (`build/mvp_esc71`): 0 unresolved, 216 traps. In the MVP the
converted code now reads the widget's own storage instead of separate src-defined copies (the mvploop11 bug class).

Not done: g_feLobby (0x5560F0 is m_w61C0 itself; CFeLobby would have to become CB3CarouselComponent's layout);
0x557A54.. (g_feNextLayer, g_feWidgets, g_feScreenTimer 0x557A5C, g_fe_557A60, g_feScreenPhase 0x557A64,
g_fe_557A68, g_feCurrentScreen 0x557A70): Alloc 0x1C6850 reads only `this+0x2C`, and no caller uses a register
loaded with 0x557A20 as a base (`build/agent_esc71/scan.py` finds none: they only pass it as `this`), so nothing in
the code proves these are members; test one caller in a sublink before converting.

## esc72 the cause table again: a member-pointer call, and the WStrFormat hub in rounds (2026-10-13)

Report: `build/reports/esc72_rank.txt`. Links `build/finallink_esc72` (start, HEAD 9e9726dd) and
`build/finallink_esc72b`. Scripts in `build/agent_esc72_rank/`: `rank.py` ranks finalclass B rows by the kind of
first difference and by the callee whose call the difference sets up (the original's next call within 10
instructions); `pair.py`, `rmbisect.py`, `callers.py`, `ebxlive.py`, `sdis.py` work on the ebxhunt snapshot.

| run | identical | masked-equal | differs | harness MATCH x differs |
|---|---|---|---|---|
| `finallink_esc72` | 922 | 1,364 | 1,929 | 329 (104,320 B) |
| `finallink_esc72b` | 921 | **1,378** | **1,916** | **317** (100,496 B) |

Cause table (start): of the 315 B functions, 180 differ in a call's set-up (by callee: WStrFormat 0x1B2FF0 12,
CVec4::Normalise 0x11640 10, IntToWStr 0x1B2EF0 4, then 0x197750, AngleBetween 0xFF160, Activate 0x977D0 3 each),
82 in the body, 49 at entry, 4 operands only.

**Rule (esc72): a member-pointer call takes the function's address.** entitytable.cpp called `(dir.*(&CVec4::Normalise))()`
and `(dir.*(&CVec4::operator-))()` to keep the two header inlines out of line in Func_111CD0. An address-taken
function keeps its declared convention for every caller in the program (R1), so the out-of-line copies came out as
thiscall (this=ECX); the game's take this in EAX. A `static __forceinline` wrapper under the function's
`#pragma inline_depth(1)` keeps them out of line (the call inside the wrapper is at depth 2) without taking an
address: 0x11640 and 12 callers differs -> masked-equal (0x11A720, 0x125790, 0x15B540, 0x15E060, 0x162F60, 0x1716D0,
0x1717B0, 0x171A10, 0x1754B0, 0x1781C0, 0x1B0FE0, 0x1B2A90), and 0x114F30 became a harness MATCH.

**WStrFormat (not resolved).** `ebxhunt hunt` was run six times; each round removed one culprit set: online_002 (the
draft cached `request` in EBX across the call: reload it from the volatile parameter; CVec2 `offset` -> scalar
stores), C_vt_003ABF9C (esc44 wrapper Func_B1EA0 -> FormatRankField), CB3HeadingComponent (FeTitleApplyStyle: the game's
inlined FindSlot shape, CVec2f pivot/pos, wrapper FeTitleApplyStyleW on its callers in Func_C8A60/FeTitleSetStyle),
CB3MessageBoxComponent (Func_D2020 -> FormatThreeNumbers/FormatTwoNumbers), C_vt_003AB570 (Func_D6320 ->
BuildMilestoneTexts), C_vt_003AB32C (HudDrawPopupBar -> FormatScoreLine). The next set, {CB3MessageBoxComponent, hud/hudscore},
loses EBX only jointly: each object alone with string/wstring keeps it. The hunt's culprit set is a minimal
*sufficient* set (positive bisection), not "remove this and it comes back": removing all 18 direct-caller objects
except flow/formattext does not restore EBX (`rmbisect.py`), so the rest is upstream of FormatArgs 0x641C0. Check
candidates with a pair link before editing, and expect joint sets for hubs.

## esc73 the WStrFormat hub: joint sets are split paths (2026-10-13)

Report: `build/reports/esc73_hub.txt`. Link `build/finallink_esc73` (before: `build/finallink_esc72b`). Scripts
`build/agent_esc73/`: `lk.py` (named sublinks of ebxhunt snapshot objects or variant objects; `regs`, `cmp` two
links function by function, `anc` ancestors with realign flags, `am` aligned-mode callers), `ccx.py` (compile a TU
the finallink way with extra `-D` knobs into a variant object), `oam.py` (the same aligned-mode view of the original).

**A joint culprit set is one path split over two objects.** {CB3MessageBoxComponent, hud/hudscore}: hud/hudscore holds FormatInt
0x589E0 (a WStrFormat caller); AB538 holds Func_D19F0, which calls FormatInt and is called by the realigning draft
Func_D0890 (CVec2 locals in its own body). Only with both objects does D0890 -> D19F0 -> FormatInt -> WStrFormat
exist (`lk.py cmp` of the pair links shows D19F0's FormatInt calls resolving). The next two rounds were the same
shape with hud/hudscore again: screens/stats (the goal list) and C_vt_003AB4B8 CreateEntry 0xC2FC0.

**The game realigns the same ancestors and keeps EBX.** D0890, Slot0 0x819A0, Func_82010 and RefreshGoalTexts
0x82290 all `and esp` in the game, and FormatInt's game callers are nearly all in aligned mode (`oam.py`). So the
game's aligned objects are not in those functions' own bodies. In Slot0 they are SetArrows(1)/(2) of CB3TableComponent
inlined (the source comment already said so): `CVec4 on/dim` moved into `__forceinline` GoalArrowsLast/First, Slot0
stays harness MATCH and became masked-equal in the link. RefreshGoalTexts' dead `CVec4` (its `and esp,-16`) moved
into the call-free row-clear helper GoalRowClear; an empty helper holding only CONV_ALIGN16_OBJ lost the
realignment (harness differs). The own-body CVec4 had also put FormatGoalText's third param on the stack (R11), as
in the game, so FormatGoalText (draft) pins it with `CONV_STACK(out)`: RefreshGoalTexts stays MATCH. Variant links
showed each of Slot0, Func_82010 and RefreshGoalTexts alone was sufficient to lose EBX.

| round | culprit set | fix | pair link |
|---|---|---|---|
| 1 | AB538 + hud/hudscore | esc44 wrapper MsgBoxFillItems on D0890 -> D19F0 | [] -> [ebx] |
| 2 | screens/stats + hud/hudscore | helpers above + RefreshGoalTextsW wrapper in Func_82010 | [] -> [ebx] |
| 3 | AB4B8 + hud/hudscore | wrapper EntryFormatInt on CreateEntry -> FormatInt | (not re-hunted) |
| 4 (open) | CB3SatNavComponent + hud/hudscore | WRAP Slot0 0xD9730 -> Func_E1F10 | |
| FormatArgs ECX | screens/posteventpage Slot2 0x88CF0 -> FormatTime | wrapper BoardFormatTime | next: screens/groupboard BoardApply 0x8BFF0 -> FormatTime |

Result: WStrFormat still loses EBX in the whole program (more aligned FormatInt ancestors remain: `lk.py am all
"?FormatInt@@YAXPBHPAGPBG@Z"` lists the A callers Activate 0x85F70, Func_E6320, LayoutResultCells 0x759F0, Play
0x782F0, Show CB3EventSummaryComponent). Link totals unchanged (identical 921, masked-equal 1378, differs 1916; harness MATCH
x differs 317): Slot0 0x819A0 differs -> masked-equal, UpdateUsers 0x1B64E0 (xnet, not touched; two loads swapped)
masked-equal -> differs.

## esc74 the CFeSprite::SetText reorder, reverted (2026-10-15)

Goal: give SetText 0xF68E0 the game's convention (text=EAX, pivot=ECX; this, pos, colour, colour2, height, scale,
flags, maxWidth on the stack, ret 0x20) by declaring it (text, pivot, pos, ...) instead of (pos, ..., maxWidth,
pivot, text), so its final-link callers line up. The reorder cost 5 harness MATCHes (0x4F630, 0x51970, 0x520D0,
0x59BD0, 0xC9370).

- The losses were the HUD stand-in's convention, not the callers' frames: harness/hud/hud_standins.h's plain body
  took pos=EAX and pushed text. `T *volatile` on pos/colour/colour2 (esc52) left text/pivot as the register
  params but swapped (text=ECX); declaring (pivot, text, pos, ...) gave text=EAX, pivot=ECX and 4 of the 5 matched
  again. CB3HUDLapTimer::Refresh 0x51970 did not: register params declared first are evaluated last (right-to-left
  argument order), which reschedules its first SetText call (this in EDX not ECX). The old order matches it.
- The real body never takes text in a register, in any order and with any pinning (CONV_STACK on pos and on
  every stack param, volatile params as a diagnostic, no pins, a game-like caller in the driver): pos or pivot
  get EAX, text is the first stack param. The one form that registers text stores `t->text` before the
  MeasureFeText call, which the game does not do. The HUD stand-in with nearly the same body does register
  text, so the cause is in the body or in its callee MeasureFeText 0xF67B0 (NONMATCHING); unresolved.
- Final link made with the reorder (build/finallink_esc74): 921 / 1385 / 1909, harness MATCH x differs 308
  (esc73: 921 / 1378 / 1916; 317). The gain is p590_fe's 0x75DB0 group (0x6E220, 0x6E680, 0x6E6D0, 0x6EE90,
  0x6F900, 0xB50C0); 0xF68E0 still reads text from [ebp+0xC] and 0x4F630 still differs at the call.
- So the reorder was reverted (swapargs.py --order; the tree is HEAD again for every SetText file). Rule: before
  a declaration reorder, check the callee's own entry with the new order (tryfn <callee>), and every harness caller.

## esc75 B3_MVP drafts promoted by fixing their alignment interface (2026-10-15)

Report: `build/reports/esc75_drafts.txt`. Scripts: `build/agent_esc75/chk.py <src-rel> [flags]` runs one TU's
harness from a private copy of the src file (its own `build/harness/` dir) and compares with the start-of-task
progress.json. **Use a private copy**: two runs of the same TU from different agents share
`build/harness/src__<tu>/` and give flaky results (a drafts-on run showed 26/26 and then 25/25 for the same source;
DrawSparkList looked free and was not).

Promoted (harness-visible real source, no harness MATCH lost):

1. **CB3HUDManager::Setup 0x52AB0** (holds back 5 in the final link). Two causes, both R7b alignment:
   - Setup's own CVec2 locals for SetRoot made it W. HudInitLayoutWidgetsA/B 0x53300/0x53420 then re-homed the
     `player` (EDX) of the widget Inits they call onto the stack (R7b "register parameter re-homed" pad form;
     game: `push ecx` pad, player in EDX). Fix: the CVec2s live in `static __forceinline HudSetRootRect` (m10).
   - ResetView 0x538B0 (game: realign8, `and esp,-8`, although Setup is aligned at the call) had a *named*
     CVec2 local, which makes it W, so Setup aligned for it and it lost its own `and esp,-8`. The game's form
     is a temporary stored straight into the member (`root->size = CVec2(...)`, esc30): not W, so no caller
     aligns for it, and the live slot makes it realign itself. ResetView stays MATCH alone and under Setup.
2. **Func_E8BC0 0xE8BC0** (holds back 3). Its 16-aligned body re-homed the EBX item of 0xE8A70 two levels
   below (via SetItemsOfType 0xE8B70: `push ebx; call 0xe8a70`). Fix: the three SetItemsOfType calls go
   through `static __forceinline CallSetItemsOfType` (esc44/esc43_traffic). p570's attempt had linked the draft
   next to the stub's stand-in (now removed).
3. **CoronaFxDraw 0x17F7E0**: no cost at all any more; promoted with a driver entry (HarnessEntry4, both
   arguments pushed as at 0x1AE4CB).

Kept B3_MVP, cause written at the block: **DrawSparkList 0x44170**: in the harness module LTCG inlines the lib's
D3DDevice_BeginPush into the body, the extra pressure takes EBX, `pool` arrives on the stack and DrawSparks
0x44860 loses its MATCH. In the final link BeginPush stays out of line (as the game) and only the pool re-home
(`push ebx; mov ebx,[ebp+8]`) differs: a final-link problem, not the body's.

Rule (esc75): when a function in the game realigns itself (`and esp,-8`) even though its caller is aligned at the
call (alignscan: caller `at-this-call=A`, callee realign8), its 8-aligned object is a temporary stored into a
member, not a named local; a named CVec2 makes the caller pad for it and drops the `and esp`.

## esc76 more B3_MVP drafts: one more realign8 case, and the R3c wall (2026-10-15)

Report: `build/reports/esc76_drafts.txt`. Checker: `build/agent_esc76/chk.py <src-rel>` (esc75's, against
`build/esc76_before.json`).

Promoted (NONMATCHING real source, no MATCH lost in their TUs):
- **Func_C3E90 0xC3E90** (C_vt_003AB518): the second case of the esc75 rule. alignscan: FeCentreNodes 0xC40C0 is
  realign8 and its caller 0xC3D00 is `at-this-call=A`. With C3E90's real body (own CVec2 locals) compiled, 0xC3D00
  is aligned at the FeCentreNodes call, and FeCentreNodes' named `CVec2 pa, pb` made it W: the `and esp,-8` went
  (4/9 -> 3/9, p441/p551). FeCentreNodes now writes `a->pos = CVec2(..)`; control run with the named locals back
  and C3E90 on: 0xC40C0 MATCH -> differs; with temporaries: MATCH.
- **SetHelp 0xCA090** (CB3HelpBarComponent): the old harness reason (R7d re-homing `help` in SetHelpOne 0xC9F10) no
  longer reproduces; SetHelpOne keeps MATCH with the body compiled and the drv stand-in removed. Tooling trap: the
  annotation had no symbol and an `#if` sat between `// FUNCTION:` and the signature; harness.py's FUNC_RE needs
  only comment/blank lines there, so the target was silently missing ("symbol not found").

Kept B3_MVP, all for the same reason: R3c, the draft's entry registers follow its own (NONMATCHING) body
allocation, and a matching caller that passes those registers then changes:
- **UnlinkSlot 0x111BD0**: index in ESI (game EDI; the game keeps a second, spilled scan pointer) -> RestartDriver
  0x111680 differs.
- **Func_18C940 0x18C940**: as the second caller of FindFreeRoadNode 0x18E2F0 it changes that (NONMATCHING) body's
  allocation (EBX taken by the track pointer, `sub esp,8` vs `push ecx`), so IsRacerIdFree 0x18E2A0's EBX id goes
  to the stack. The fix is FindFreeRoadNode's body.
- **FeViewPassA 0x41480**: record in EDI (game EBX), the loop-form body is far from the game's -> FeViewDrawPasses
  0x42AD0 differs.
These are body-matching work, not interface fixes; the causes are written at each `#if`.

Final link (`build/finallink_esc76`): identical 922 / masked-equal 1390 / differs 1903 (esc75: 922 / 1389 / 1904),
harness-MATCH-differs 307 (308). Per function vs esc75: one change, FeCentreNodes 0xC40C0 differs -> masked-equal
(the same realign8 fix also holds in the whole program). MVP link: 0 unresolved, 216 traps.

## esc227: B0 roots (2026-10-18)

The 12 B0 roots of `build/finallink_oct18` (harness MATCH, differs in the link, no differing game neighbour).
Every one had a harness context that was unfaithful to the whole program in one of four ways. Link
`build/finallink_esc227` (same flags; it also contains the esc224/esc226 commits landed after oct18):
identical 1000 -> 1002, masked-equal 1575 -> 1601, differs 1641 -> 1613, harness-MATCH-differs 415 -> 389;
29 functions better, 2 worse (GetLapProgress 0x194400 / 0x194430 identical -> masked-equal: score.cpp's
GetLapProgress became file-local after esc226's score.cpp change; no esc227 edit touches it). 10 of the 12 roots
are now identical or masked-equal; 18 other functions improved with them.

| root | cause | fix | link now |
|---|---|---|---|
| CSeries::Slot6 0x2D530 | dead-base virtual (esc56): Abort was a plain member pinned in the harness, so LTCG dropped its unused `this` in the link (no `mov ecx,esi`) | `CRaceTaskBase::Slot6` (series.h, virtual, never instantiated); `CSeries::Abort()` an inline forwarder; pin removed | masked-equal |
| CPlayerCar::Slot7 0x10F770, C_vt_003B11C8::Slot8 0x18E6B0 | COMDAT callee (R6b): Func_104840 is a header inline in the game, so callers assume EAX/ECX/EDX clobbered (car kept in ESI, `mov edx,esi` per call, flags or'ed through AL); our plain function's real clobbers let the link keep the car in EDX. The stand-ins hid it with an opaque call | body as `inline __declspec(noinline)` in vehicle/playercar.h, HEADER_INLINE in aicarphysics.cpp; stand-ins in vehicle/networkcarphysics/vehiclemodel removed | masked-equal (both) |
| SFxObj::ClassifyAxes 0x17AEC0 (+ 0x125D70) | COMDAT callee (R8, XMM): AngleBetween 0xFF160; the game reloads 40.0f after every call and 0x125D70's float stays on the stack; ours kept them in XMM5/XMM6 | definition marked `inline __declspec(noinline)` in net/networkplayer.cpp (emitted there because MatrixSlerp calls it); a header move is the clean form | masked-equal (both) |
| CVehicleSoundSlot::Set 0x14A0D0 | COMDAT callee: LimitParamChange 0x1595A0 (the game recomputes `lea ebx,[esp+0x1C]` after the call; ours `mov ebx,ecx`). audio/trafficaudio's own driver note: "their real bodies cost 0x14A0D0 7" | **open**: an `inline` in engineparamlimit.cpp is not emitted (no caller in that TU: LNK2001 in its harness), so the body must move into audio/engineaudio.h and audio/trafficaudio's stand-in go | differs |
| C_vt_003AB5B0::Release 0xCB560 | inline in harness, call in link: the w3b_feheap.h stand-in defines CFeTexDict::Free `inline`, render2d/batch2d defines it plainly | `g_feTexDict.FreeInline(..)` in the loop (the W4D twin) | identical |
| C_vt_003AB568::BuildList 0xCB1F0 | inline in harness, call in link: driver defines FindTrackIndex / CIdList::GetRegion `inline`; camera/tracklookup / assets_007 define them plainly | TrackIndexOf (trackregion.h) and a local `__forceinline` GetRegion twin | masked-equal |
| CPlayerFlow::Tick 0x167940 | link-only escape (p572): harness_escape_tick escapes g_flow47A105/g_audio4D53AC; in the link +0xC38 stayed in a register across the g_flow47A105 store | `g_linkEscapeFlowTick` in playerflow.cpp | masked-equal |
| COnlineScreen3ABF84::Open 0x89FE0 | link-only escape: g_feTextHeap (escaped by every online-screen driver); the link sank two member stores past the heap bump | `g_linkEscapeFeTextHeap` in boardinput.cpp; also fixed 0x6C920, 0x6DAC0, 0x6E730, 0x6EAC0, 0x6EF70, 0x70BF0, 0x7CD40, 0x7F040, 0x87900, 0x95430, 0xA59A0, 0xB0460, 0xB08A0, 0xE2880 | masked-equal |
| C_vt_003AB578::Slot0 0xBF7F0 | link-only escape: g_fe_557A60 / g_feScreenPhase (scheduling of the CVec2 copy's load) | `g_linkEscapeFe578` | identical (and 0xC1970) |
| CMusicStream::Init 0x155720 | link-only escape: g_musicRandom / g_musicBufferClaimed (EDI popped early) | `g_linkEscapeMusic` in musicstream.cpp | masked-equal |
| CPackedTexture::Unfixup 0x1C8DA0 | XDK LTCG drift, not a game cause: in our link d3d8ltcg's D3D::BlockOnResource takes the resource in EAX (game ECX) and D3D_BlockOnTime 0x351770 goes all-stack (game: time in EAX). Neither address is taken in our image and no blob names them; the D3D section differs as a whole (-0x298 bytes). B0 misses it because finalclass only looks at game neighbours | open | differs |

Kinds of cause, and a script check for each among the other B functions:
1. **COMDAT callee** (3 callees, 5 roots). Check: for each B function, scan our link's code for a scratch register
   (EAX/ECX/EDX, XMMn) written before a `call X` and read after it without a rewrite; if the original's copy of the
   function does not do so, flag X. X with several flagged callers, a src definition that is not `inline`, and
   harness stand-ins ending in g_fp()/g_clob() are header inlines in the game. A cheaper pre-filter: harness stand-ins
   of a src-defined leaf whose real body makes no call, but the stand-in does.
2. **Link-only escape** (4 roots, 18 functions with them). Check: collect every `&g_x` in harness `void *volatile
   ...[]` arrays, subtract those in src `g_linkEscape*` arrays and src address-takes, and list the B functions that
   reference each remaining global (finaldiff data_refs / the source text). Test by adding a src
   `__declspec(selectany) void *volatile g_linkEscapeX[]` and relinking.
3. **Inline in harness, call in link** (2 roots). Check: count `call` instructions per B function in our link vs the
   original; where ours has more, the extra target is a src function that a harness file defines `inline` (grep
   `^inline .*Name(` in harness/). Fix with the existing forceinline twin, not by making the definition inline.
4. **Pinned plain member** (1 root). Check: harness pins (`&C::M` in `volatile` member pointers, PIN_METHOD) of src
   functions whose address is in no dword of the XBE (build/agent_esc227/finddw.py) and whose original convention
   reads ECX: esc56's dead-base virtual.

Scripts: `build/agent_esc227/callerstate.py <callee>` (each original call site's function and its harness/link
state), `finddw.py [xbe] <dword>` (address-taken check), `linkcmp.py <dirA> <dirB> [va...]` (per-function link
states of two finaldiff runs).

## esc229: tools/linkctx.py and the esc227 merge items (2026-10-18)

`python tools/linkctx.py [--dir build/finallink_esc229] [--va ...] [--all-differs]` runs esc227's four checks over
every harness-MATCH function that differs in a final link, plus a fifth, and writes `build/reports/linkctx.tsv`:
1+/1- COMDAT callee (scratch ECX/EDX/XMM1-7 read after `call X` before any write, ours vs the original's copy;
aggregated per callee), 2 link-only escape (a global in a TU-harness `void *volatile x[]` array, named in the
function's source, escaped nowhere in src), 3+/3- call counts per callee name (aliases resolved through
aliases.csv; 3+ flags callees a harness file defines `inline`), 4 pinned member not address-taken in the XBE,
5 callee swap (ours calls X where the game calls Y, equal counts; `(TRAP)` = X has no definition in this link).
The harness masks call targets, so kind 5 is invisible to it.

Link `build/finallink_esc229` (same flags as esc227, private --obj-root): identical 1002 -> 1006, masked-equal
1601 -> 1611, differs 1613 -> 1599, harness-MATCH-differs 389 -> 376; 17 functions better, 0 worse
(build/agent_esc227/linkcmp.py). finalclass: A 23, B 353, B0 1 (0x1C8DA0, the XDK drift root of esc227).
Harness: no MATCH lost (incremental whole-tree runs, 3007 -> 3007).

| fix | kind | effect in the link |
|---|---|---|
| LimitParamChange 0x1595A0 body into audio/engineaudio.h (`inline __declspec(noinline)`), HEADER_INLINE in audio/engineparamlimit, audio/trafficaudio's opaque stand-in removed | 1 (esc227 merge item) | CVehicleSoundSlot::Set 0x14A0D0 differs -> masked-equal |
| CVec4::NormaliseLength 0x2C0D0: every caller's harness used the COMDAT form (harness/common/normaliselength.h, esc175) while src had a plain member in gamemodes/normaliselength, so the link knew its real XMM0-3 clobbers. Body into core/vec4.h, HEADER_INLINE in gamemodes/normaliselength | 1 | 0x164480, 0x1A7600, 0x1A8220 differs -> masked-equal |
| CSoundPlayer::Play 0x1CD8D0: src had a free PlayVoice plus an out-of-line member forwarder `Play`, which the link kept; 21 harness-MATCH callers called the forwarder. The member is now the function (game sites set params=EDI first, this=ESI last: a member call), PlayVoice a `__forceinline` view | 5 | callee identity right in all 21 (still differ for other reasons) |
| GetLapProgress 0x194400 / LapFraction 0x194430: an out-of-line copy of the header inline LapProgress (hud/escapedistance, then hud/hudscore after a twin there) was ICF-folded with GetLapProgress, and the folded function lost its /ORDER place (map flag `i`, placed after every ordered function). LapProgress is now `__forceinline` (the game expands it everywhere) | ICF | masked-equal -> identical (both) |
| AngleBetween 0xFF160 + its normalise helper into core/anglebetween.h (included by fx/fxtypes.h), HEADER_INLINE in C_vt_003AC6E8; seven harness stand-ins removed (ClampedDotR stand-ins added where none existed) | 1 (esc227 merge item, ODR) | no change (esc227's .cpp form already worked) |
| `g_linkEscape*` arrays: g_feFlag_55927F + g_fe_557A68 (C_vt_003ABE34), g_slotCars (score), g_audioTime (C_vt_003AC6E8), g_breakerRandScale (audio/trafficaudio), g_engineDuckTime (audio/trackaudio), g_font + g_fe_571A54 + g_fe_5A3759 (CB3PostEventComponent) | 2 | part of the 17; g_fe_557838 was tried and **cost 8** front-end functions (0x74450 0x76740 0x7A1C0 0x7BC60 0x7EA20 0x85590 0x983E0 0x99B90: its load moved later), so it is not escaped |

Kind 2 is noisy: a harness escape is often there for a reason that doesn't hold in the whole program, and an
escape in src applies to every function in the link, not only the flagged ones. Add arrays one global at a time
(or a few) and compare links with linkcmp.py; keep only those with no worse function.

Open, by count (linkctx on finallink_esc229): kind 5 traps from B3_MVP-only forwarder names: CHudSprite::SetText
(6 callers, is CFeSprite::SetText 0xF68E0), SpawnFlare (4, is SetupFlareA), SetVSConstant4 (3), HudFlush (2, is
Set2DMode 0x1C82E0), CHudSprite::SetImage (2), D3D_DestroyResource (2): the callers should call the real names
(hud harness stand-ins in hud_standins.h etc. must follow). RegisterInt -> CValueRegistry::Register (2, a
forwarder kept out of line, like Play). Kind 1+: D3DResource_AddRef (3, XDK). Kind 4: 15 functions.

## esc230: kind 5 callee swaps: second names of one game function (2026-10-18)

Link `build/finallink_esc230` (same flags): traps 225 -> 213, identical 1006 -> 1007, masked-equal 1611 -> 1623,
differs 1599 -> 1588, not emitted 30 -> 28, harness-MATCH-differs 376 -> 365; 15 functions better, 2 worse
(build/agent_esc227/linkcmp.py; build/agent_esc230/linkcmp.txt). finalclass: A 18, B 347, B0 2. linkctx kind 5:
58 -> 36 functions. Harness: no MATCH lost (whole-tree incremental runs compared per function with
build/agent_esc229/tustat.py; 0 lost). Every touched TU also compiles with /DB3_MVP.

Every trap in kind 5 was a second src name for one game function, defined only under `#ifdef B3_MVP` (a forwarder
written so the MVP boots) or nowhere. None was an MVP draft of a real function, so the esc64 `B3_FINAL_DRAFTS`
guard was not the fix for any of them: the callers now call the real name, and the harness stand-ins carry it.

| second name (trap) | real function | fix | link |
|---|---|---|---|
| CHudSprite::SetText / SetImage, CSpriteLayer::CreateNode, CHudView::Render, HudFlush (hud/hudwidget.h; forwarders in hudcomponent.cpp / eatrax.cpp under B3_MVP) | CFeSprite::SetText 0xF68E0 / SetImage 0x1C19A0, CGt2dFrame::AddChildAt 0x1C15A0, CSpriteView::Render 0x1C67D0, Set2DMode 0x1C82E0 | `__forceinline` views in hudwidget.h (CFeSprite moved to frontend/fespritecore.h so the HUD header can see it); the 7 callers whose harness MATCH the view cost call the real member through a cast; HUD stand-ins renamed (hud_standins.h, hud/timewidget/009/012/013, worldtime, C_vt_003AB368.flames) | 0x4E100 0x4F7F0 0x4F880 0x52D50 0x53540 0x536C0 better; 0x1C15A0 not emitted -> identical |
| SpawnFlare (environment.cpp; render/lensflare B3_MVP forwarder) | SetupFlareA 0x32DC0 | callers call SetupFlareA; its parameters declared (p, a, height, size); CEnvironment::m_90 is a float | 0x188EE0 0x188F80 0x189150 better |
| SetVSConstant4 / SetVSConstant1 (water, vehicle/debugdisplay, entitymgr, envlight.h; entitymgr B3_MVP forwarders) | d3d8ltcg D3DDevice_SetVertexShaderConstant4 0x34F8F0 / ...1 0x34F840 | called by their d3d8.h names | 0x405F0 0x40500 0x1ACD20 better |
| RwMatrixMul (shadow.cpp) | XGMatrixMultiply 0x1CF153 (stdcall) | called by name (the harness links the real xgraphicsltcg.lib) | identity right |
| CGearbox::SelectGear (B3_MVP twin in traffic/trafficwreck) | CGearbox::Select 0x121B50, which returns the gear index | Select returns int; SelectGear removed | identity right; 0x106290 masked-equal -> differs (Select is NONMATCHING; 0x1204C0's clobbers changed) |
| Finish2D, FeReleaseHandle (frontend/feview.h, no body anywhere) | HudEndBatch 0x1C6F30, RwObjectRelease 0x1D9280 | render/panelsprite / discerror call the real names | identity right |
| RegisterInt / RegisterFloats (static inline helpers) | expanded in the game (it calls CValueRegistry::Register) | `static __forceinline`: the harness expanded `inline`, the whole-program link did not | 0x1F7C0 better |

Two lessons:
1. **A `__forceinline` view is not neutral for its callers.** With `CHudSprite::SetText { ((CFeSprite *)this)->SetText(..); }`
   7 of ~45 callers lost their harness MATCH (stack slots, register allocation; 0x4F630 0x4F880 0x51650 0x51970 0x536C0
   0x59BD0 0x5A3F0), and all 7 came back by calling `((CFeSprite *)spr)->SetText(..)` directly. The other callers
   kept the view. (aicarphysics.cpp's note at 0x106370 found the same for a free-function view of a member.)
2. **A callee's declared parameter order sets its callers' local slot order**, even when LTCG keeps the same
   register homes. SetupFlareA declared (a, p) gave its four environment callers the two CVec4 locals in swapped
   slots (8 stack-slot rows each); declared (p, a) they match, and SetupFlareA's own harness state (a=EAX, p=EDI)
   is unchanged.

Left (linkctx on finallink_esc230): traps D3D_DestroyResource (0x31800, 0x1C6B30: the XDK's
`?DestroyResource@D3D@@YGXPAUD3DResource@@@Z`, resource in EDI), CLobbyScreenView::Activate (0x6F0E0, is
COnlineScreen3ABE74::Activate), CRaceProgress::IsAheadOf (0x106370; vehicle/raceposition too: the game's 0x194200 is
score.cpp's RaceProgressAhead, and a free-function view at the call site schedules differently, so the member
form should become the definition, as esc229 did for CSoundPlayer::Play). Kind 4 (15 pinned members): not
attempted. Non-trap swaps left: atol -> atoi (0xB23F0, 0x1B8EF0), MmFreeContiguousMemory -> XPhysicalFree
(0x16D00), CInput::SendRumble -> CXInputPad::SetLargeMotor (0x21B40), render2d/sprites's DrawTexStrip/DrawTexRects ->
Draw2DTexturedStrip/Draw2DRects (0x1C2110, 0x1C5230), FeReleaseVoice -> CStreamVoice::Func_1CB900b (0x152E0); the
rest are XDK names linkctx can't pair (`_f_0034...` / `_f_001cf153`).

## esc489: full-link census, Func_D2020 compiled, g_gravity4 shared (2026-11-06)

ltcgfull after esc489: 2850/4250 annotated functions match in the whole-program link, 0 files fail to compile.
build/ltcgfull/link.log (the final relink with exports and data stand-ins) has 2816 distinct unresolved
symbols and no duplicate definitions (/FORCE:MULTIPLE is on; no LNK4006). Classified with
build/agent_esc489/classify.py (-> unres_classified.tsv):
- **Declaration/definition mismatches between src TUs (fix before the real link; same class and name, other
  decoration):** Draw2DSprite 0x1C1930 (hud/letterbox.cpp:17 declares `(CHudSprite *, void *)`, render2d/sprites
  defines `(CFeSprite *, void *)`); CVehicle::Func_109560 0x109560 (rigidbody.cpp:63 calls the int view, the
  definition takes float: esc53 merge item); CB3VOptionsSelectComponent::SetItem(int,int,float) 0xEF600 (called
  by frontend/online/creategame; the definition is a guarded draft, esc487). Two globals with two types:
  g_feBoardCells (`SFeStep026[5]` and `SFeStep[5]`), D3D_DestroyResource (`D3DResource *` and `void *`).
- **Guarded drafts referenced from compiled code:** PickEventCar 0x5EC40, SetItem 0xEF600 (above); Func_D2020
  0xD2020 is compiled now (esc489: 0xD1660 MATCH in the full link too).
- **Undecompiled code:** ~250 code symbols, most of them vtable slots of classes not decompiled yet (Slot0/Slot1,
  CLobbyClient::VfnNN, CStageBase::V0N) plus RW (RwCameraSetup, RwObjectRelease, RwDspPushParam) and XDK-internal
  names (D3D_SetVSConstNotInlineFast).
- **Data:** 2073 symbols; the data stand-in pass defines only header-declared globals (540, 9 headers do not
  compile alone), so `.cpp`-local externs of data owned by undecompiled TUs stay unresolved.
Open items from earlier rounds:
- **s_border escape (esc399):** 0xD0150 still differs in ltcgfull. The harness reproduces the game's four re-reads
  of s_border (0x407B00) only with a driver escape array; src has no escape and the XBE has no data pointer to
  0x407B00 (s_window, whose address the function does pass, is at 0x570F10, not adjacent). Needed: the source of
  the escape (a reference/pointer to s_border passed out of line somewhere, or s_border inside an aggregate the
  game takes the address of); until then the full link keeps it in registers.
- **RejoinResult ICF fold (esc420):** game.map has RejoinResult 0x60 bytes and JoinResult 0x90 (0x7CAC0 /
  0x7D6A0): not identical in the whole program, so /OPT:ICF (ltcgfull uses /OPT:NOREF and no ICF) would not fold
  them into 0x6E060. Needed: identical code for both (same inlining in the whole program) and /OPT:ICF in the
  final link.

## esc491: declaration consistency, .cpp data stand-ins (2026-11-06)

Fixed (each now one type everywhere; harness: 0 MATCH lost in the 7 changed TUs):
- **Draw2DSprite 0x1C1930**: declared once in include/frontend/fespritecore.h `(CFeSprite *, void *)` (moved from
  frontend/scrollbar.h, which includes it); hud/letterbox.cpp stores it through `(HudDrawFn)` (CHudSprite is
  the HUD's view of the same 0x40-byte sprite node; CFeSprite::draw / CHudSprite::draw are both +0x3C).
- **CVehicle::Func_109560 0x109560**: the int view is gone (vehiclesim.h; landed with esc490's commit). The game
  passes dt as a float copy (0x106E5F `mov edx,[ebp+8]; push edx`). Harness 0x106D00 stays MATCH. **Full link:
  0x106D00 differs** (A/B with build/agent_esc491/abtest.py: old int call 2850, float call 2849, only 0x106D00): at
  0x106E63 the game sets `mov ecx, esi` (thiscall), ours `push esi`: our whole-program link gives 0x109560 a stack
  `this`. The harness driver escapes its address (g_esc109560), which pins thiscall; nothing does in src. The game
  keeps thiscall with 5 direct callers and no address taken: the cause is in 0x109560 itself (NONMATCHING 6: the
  game keeps `this` in EBX, aligned frame) or in the callers we lack; the opaque int call had hidden it.
- **g_feBoardCells 0x467760**: `struct SFeStep { int a, b, c; }` + `extern SFeStep g_feBoardCells[9][5]` in
  include/frontend/online/boardinput.h (all five users include it); screens/posteventpage's SFeStep026 and
  screens/scoreboard's `SCellCb g_feBoardCells[]` (now `[0][2].a = (int)DrawFeCellFitB`) removed. screens/scoreboard's
  `SCellCb g_fe_46779C[8][5]` (= &g_feBoardCells[1][0]) is still a second name for the same table.
- **D3D_DestroyResource 0x34C750**: NOT changed: lensflare.cpp (`void *`) belonged to a concurrent agent;
  render2d/batch2d/radialblur use `D3DResource *`. Merge item: lensflare.cpp:270 -> `D3DResource *` + cast at 400.

tools/ltcgfull.py + tools/datadefs.py: data stand-ins for externs declared only in src .cpp files. One TU per
declaring .cpp (build/ltcgfull/standins/standin_cpp_*.cpp) made of that .cpp's declarations only
(datadefs._cpp_context: #include/#define/#if lines, local struct/class/union/enum bodies without trailing
declarators, typedefs, externs, integral constants; function bodies and definitions dropped), then the definitions.
Per mangled name the declaration whose type names occur in the demangled symbol (arrays mangle as pointers) is
used; a TU that names an incomplete type is retried without the named definitions (ltcgfull._retry_standin).
`[]` bounds and non-pointer const are skipped (as for headers). Header stand-ins are unchanged;
`--no-cpp-standins` restores the old behaviour.
Measured on the same objects (build/agent_esc491/ltcgfull_*.json, lcmp.py):
- no .cpp stand-ins: 2849/4250; .cpp stand-ins not exported (default): **2848** (-2 score.cpp 0x190430/0x192320,
  +1 C_vt_003AB540 0xC1630); exported like the header ones (`DATADEFS_CPP_ESCAPE=1`, address_taken_data = all minus
  config/data_noescape.csv): 2842 (-24 +17: profile/profile +6, ...). The esc14 way to keep the 17 is a measured deny list.
- Unresolved after: 1000 distinct symbols (was 2816), 714 data: 324 header-declared (const, `[]`, several forms,
  9 headers that do not compile alone), 264 .cpp `[]`-bound, 75 with no single-line extern (static members,
  multi-line), 45 .cpp const, 6 other; 286 code (undecompiled vtable slots/callbacks/RW/XDK internals, esc489).

## esc568: the final-link gap measured on ltcgfull; aligned ancestors again (2026-11-07)

Report docs/research/batches/esc568.txt; scratch build/agent_esc568/. ltcgfull at the start: **2805/4250**; 567
functions harness MATCH but differ in the whole-program link.

**Tools on ltcgfull output.** linkctx.py and ebxhunt.py read a finallink directory; ltcgfull has none. Adapters:
- `build/agent_esc568/lctx.py`: linkctx's kinds on build/ltcgfull/game.dll + game.map (+ kind U from link.log).
- `build/agent_esc568/convcensus.py`: entry convention (convprobe) of every annotated function, game vs
  ltcgfull, crossed with harness/full-link state.
- `build/agent_esc568/mkfd.py <dir>`: a minimal finaldiff.json from ltcgfull.json + progress.json, so
  `ebxhunt.py snap --dir <dir> --objs build/ltcgfull/obj` / `conv` / `hunt` / `path` work on ltcgfull objects.
  ebxhunt's snapshot copies every object in obj/, including stale ones from deleted TUs (core__random.obj gave
  LNK1179 duplicate COMDAT): prune it to link.rsp's list (`prunesnap.py`), relink with `relinkall.py`.
- `build/agent_esc568/sub.py NAME --cc src/x.cpp --objs all|a.obj.. --va 0x..`: recompile TUs with ltcgfull's
  flags (no B3_FINAL_DRAFTS, unlike `ebxhunt cc`) and print game-vs-sublink conventions; about 40 s for 'all'.

**Classes of the 567 (lctx.py; a function can be in several):**

| kind | functions | note |
|---|---|---|
| entry convention differs (convcensus) | 123 | 40-odd lost a callee-saved register param (EBX/EDI/ESI): aligned ancestors (esc57/esc65) |
| 3+ / 5 calls to an unresolved symbol | 127 / 92 | CRT/XDK/RW not in ltcgfull (0x243215, D3D, RwObjectRelease 0x1D9280): opaque cdecl calls, not fixable in src |
| 3- the game calls X more often | 186 | 28 of them SetState 0x146E0: our full link had it on the stack and tail-jumped to it (see below) |
| 2 link-only escape | 167 | g_profile 9, g_slotCars 9, g_feCameraTarget 6, ... (esc229: noisy, one global at a time) |
| 1+/1- COMDAT callee | 9 / 18 | no hub |
| 4 pinned member | 3 | |

**The largest fixable class was one aligned ancestor.** CStateMachine::SetState 0x146E0 (game: arg in EDI) and
FindState 0x1B4260 (game: this in EBX) were both all-stack in ltcgfull, so the 28+ src callers of SetState pushed
the argument and tail-jumped (`jmp SetState`) where the game pushes, sets EDI and calls. `ebxhunt hunt
0x1b4260:ebx` named feloadtask.obj + raceresults.obj; a three-object sublink (feloadtask, statemachine,
loadscreen) reproduced it. CFeObject::Func_636D0 0x636D0 (loadscreen, NONMATCHING 44) holds a CVec2 `scale`
(esc556 put it back for its EBP frame), which in the whole program gives it `and esp,-8` (the game's 0x636D0 has a
plain EBP frame), and it calls SetState directly. Fix: that one call through a `static __forceinline` helper
(FeFadeEnterMenu): the call is now written in an inline candidate, which carries no aligned context (esc500), and
0x636D0's own code is unchanged (loadscreen 41 -> 41). The same for its `g_widgetMgr.m_w5E20.Slot0` call
(FeTickPrompt: FreeEntry 0xC3260 EBX back). Then trafficmodels: CB3TrafficSystem::Update 0x1A20F0 ->
CTrafficJunction::Update (TrafficUpdate_Junction: UpdateLane 0x19C3B0 EBX) and RenderTraffic 0x1A4710 ->
FxSub187C70 (RenderTraffic_CarFx: 0x187C70 EBX); vehiclemodel: DrawModel 0x18DE00 -> Func_17F730 (DrawModelCarEffects).

**ltcgfull after: 2919/4250 (+114, 0 lost)**, per function build/agent_esc568/lcmp.py: SetState, FindState and
~95 SetState callers (savegame, gamemodes/saveflow/002/007/013, track/championshipchallenge, C_vt_003AA0F8, the whole frontend/flow
set, race/playerflow, ai OnMessage handlers), 0xC3260, 0x187C70, 0x19C3B0, 0x1A0B00, 0xFE5F0, 0x111850. Harness: 0 MATCH
lost in the 3 changed TUs (loadscreen 41, vehiclemodel 27, trafficmodels 45). Other agents edited src in between
(esc567: annotations and driver arrays), so a few of the 114 may be theirs; none of the listed TUs was in their diff.

Tried and reverted (no gain or a cost):
- vehiclemodel 0x18D0E0 -> SCarPartFx::Func_1318F0 through a forceinline helper: fixed ModelPartMatrix 0x128680's
  EBX in the sublink but **0x18D0E0 lost its harness MATCH**: it sits in a `#pragma inline_depth(0)` region, where
  the helper is not expanded (esc547). (CallFixupLoadedModel in the same region is an older exception.)
- hud/hudscore Update 0x58380 -> StepBarWidget and SatNav Slot0 0xD9730 -> Func_E1F10 (the WStrFormat 0x1B2FF0 culprit
  pair): no change. WStrFormat needs both objects together and has 366 ancestors; the culprit is another path.
- C_vt_003B1188 Func_126520 -> CTrackAudio::Func_14FC80: no change in the sublink.
- ButtonAPressed 0x179D0 via C_vt_003ABEFC Slot0 0x787C0: not applied; esc502 measured the same wrapper at 93 -> 103
  for 0x787C0 (conv right). A trade for one full-link function.

Open (ebxhunt on ltcgfull, not fixed): WStrFormat 0x1B2FF0; Func_14FC80/14FE60 (traffic C_vt_003B1188);
DrawEffectStrip 0x32580 (entitymgr + environment.cpp, the latter busy); FindSound 0x1C9E50 (C_vt_003ABE74 Activate/Slot0
+ audio C_vt_003AD188, busy); TargetSpeedA/B 0x172BC0/0x172D20 (no aligned ancestor); own-object losses 0x6E370's
neighbours were fixed by SetState, 0xCFCC0, 0xD3F30, 0xD45E0 (esc58 group 1).

## esc570: fullgap.py, and which objects make a function an aligned holder (2026-11-07)

Report docs/research/batches/esc570.txt; scratch build/agent_esc570/. ltcgfull **2920 -> 2930/4250 (+10, 0 lost)**;
harness unchanged in every touched TU (entitymgr 27, audio/trafficaudio 38, C_vt_003ABE74 12, C_vt_003ABE7C 9).

**Tools.** esc568's adapters are now committed tools:
- `tools/fullgap.py`: per harness-MATCH function that differs in ltcgfull: entry convention game vs ours (convprobe;
  `lost=` the callee-saved register params EBX/EDI/ESI the game has and ours lacks), linkctx's kinds 1+/1-/2/3+/3-/4/5/U
  on build/ltcgfull/game.dll, and for register losers the src ancestors (original call graph, `--depth 6`) that align in
  ltcgfull, `A o-` (only ours aligns) before `A oA`, with the WRAP edge -> build/reports/fullgap.tsv, ~40 s. `--cmp A B`
  compares two ltcgfull.json per function (gained/lost), `--finaldiff DIR` writes ebxhunt's input. Tests:
  tools/test_fullgap.py. The `align` rows are static candidates (a hub like FindSound has 40+ aligned ancestors in
  both images); the culprit is what `ebxhunt hunt` bisects.
- `tools/ebxhunt.py --ltcgfull` on snap/cc/conv/hunt/path/show: snap writes build/ebxhunt/ltcgfull/finaldiff.json and
  copies only link.rsp's objects (no stale core__random.obj), cc compiles without B3_FINAL_DRAFTS like ltcgfull.
- Known artefact: an ambiguous src name (two `Setup` overloads, CB3VSelectComponent::Setup = 0xF0EA0) shows as a
  kind-5 "callee swap" to `_f_000f0ea0`; kind 3+/5 UNRESOLVED rows are CRT/XDK/RW (not in ltcgfull).

At the start (2920): 454 harness-MATCH functions differ; 100 have another entry convention, 39 of them lost a
callee-saved register param. The esc568 SetState "3-" rows are gone.

**Fixes (each confirmed in an ebxhunt --ltcgfull sublink before the full run):**
- DrawEffect 0x188E10 / DrawEffectStrip 0x32580 (EBX mode): entitymgr's EntityMgr_Prepare 0x1AE340 and
  EntityMgrSetLobbyCursor 0x1AE6F0 (its own CVec4 `zero`) call CEnvironment::DrawEffect through a static
  __forceinline EnvDrawEffect(). 0x32580's convention is now the game's (it still differs: D3D/XDK calls unresolved);
  0x188E10 MATCHes in the full link.
- BankRead 0x1C9660 (EBX) and CSoundBankList::Load 0x1C9C80: CAmbientLoop::Init 0x142550 (audio/trafficaudio) held its deleted
  `CVec2 alignNeed` (the game's `and esp,-8`) in its own body. Moved, with the field resets, into a forceinline
  AmbientLoopResetFields(): Init keeps its aligned frame and its harness MATCH, and its Load calls no longer carry the
  aligned context. **An aligned object in a call-free forceinline helper still realigns the caller; only the helper's
  own calls would carry the context.**
- LobbyParseInts 0x1B8EF0 (EBX) + 0x1BB040/0x1BB370/0x1BBD90/0x1BC710: C_vt_003ABE7C's Func_9C360 and UpdateList
  0x9CB60 (own CVec2/CVec4 locals) call ListGamesRange through a forceinline BrowseListGames().
- FindSound 0x1C9E50 (hub, not fixed): C_vt_003ABE74 Slot0 0xAA4D0 was a holder twice: the CVec2 temporary of its
  hand-expanded ShowTextPanel (case 3) and four `CVec4 = CVec4` colour copies. **CVec4::operator= returns by value,
  so every CVec4 copy statement is a (deleted) aligned temporary of the function that writes it.** With both in
  forceinline helpers (JoinShowTextPanel, JoinSetColour) the three-object sublink audioengine + C_vt_003AD188 +
  C_vt_003ABE74 keeps FindSound's EBX (either one alone does not); the full link then names the next pair,
  C_vt_003ABE7C Slot0 0x9D580 (colour copies through a helper were not enough there: more holders). Left in place
  (no harness cost) as the first step on the hub.
- Side gains in the same run: 0x17E0C0 (fx/crashcount), 0x18EE10 (vehicle/cartags): not on these paths, maybe
  other agents' edits.

Tried and reverted: Activate 0xA9590's SetText calls through a forceinline helper (A o- in fullgap; no effect on
FindSound, and it is a harness MATCH): an `A o-` ancestor is not necessarily a culprit.

Own-object losses (`ebxhunt hunt`: lost with its own object alone, not an ancestor effect): 0xCFCC0, 0x165F0,
0x156400, 0x15BC50, 0x1C92C0. No ancestor cause found: 0x165750 (non-ancestor), 0x172BC0 (C_vt_003B1204 +
vehiclemodel, no aligned function on the path), 0xFA4E0 (C_vt_003AB5C8 carries the path only).

## esc572: CVec4::operator= is by value in the game; changing it loses (2026-11-07)

Report docs/research/batches/esc572.txt; scratch build/agent_esc572/ (the experiment ran in a copied tree, the
repository's vec4.h was never edited).

**The original form.** The game's out-of-line CVec4::operator= at 0x116A0 is `mov edx,[esp+4]; movaps xmm0,[edx];
movaps [ecx],xmm0;` then a four-dword copy of `*this` into `[eax]`, `ret 4`: this=ECX, o pushed, a return slot in EAX.
Its 127 call sites (`xbedis --callers 0x116a0`) all pass a caller temporary (`lea eax,[esp+0x20]` at 0x9DA11). So the
game's `operator=` returns CVec4 by value, as include/core/vec4.h has it. `CVec4 &` or the implicit copy assignment
cannot produce that body or those call sites.

**The game's frames agree with ours.** Prologue census over build/ltcgfull (build/agent_esc572/census.py, every src
function, `and esp,-2^k` in the game vs ours): both plain 3112, both aligned 1085, ours only 12, game only 19 (of 4228).
10 of the 12 ours-only hold a CVec2. The CVec4 one is RestartDriver 0x111680. The by-value temporary is the only aligned
object of game frames such as RetireFinishedSlots 0x111850 (`and esp,-16; sub esp,0x18`; its only 16-class objects
are the `s->lanes0 = last->lanes0` copies).

**Measured: `CVec4 &operator=`** (vec4.h plus the vec4.cpp HEADER_INLINE marker, in a copy of the tree; 409 TUs rebuilt):
- harness 3375 -> 3297: **78 lost, 0 gained** in 53 TUs (0x116A0 itself, 0x111850, 0x111680, render2d/sprites/006,
  C_vt_003AB500, the online screens, hud, net, ...; list in build/agent_esc572/harness_cmp.txt);
- ltcgfull 2930 -> 2863: **67 lost, 0 gained** (build/agent_esc572/lf_cmp.txt).
Not kept.

**The copy does not strip the register param; the context does.** RestartDriver 0x111680 matches in its harness with
an unaligned driver caller (no frame, car=EBX). In ltcgfull it has `and esp,-16` and car on the stack. `ebxhunt hunt
--ltcgfull 0x111680:ebx` blames world/trafficsystem.obj (SpawnOnLink 0x1A2B20 / RunLink 0x1A6070, aligned in both
images). With its two copies written as `((CVec4 *)&dst->x0)->v = ...->v` (no temporary), the sublink drops the
`and esp` but RestartDriver **still** loses EBX. So the dead CVec4 temporary turns into a frame only under an aligned
context; it neither creates the context nor causes the loss. esc570's "every CVec4 copy makes an aligned holder" holds
for the frame of a function that is already in an aligned context. The remedy stays at the holder's call edge
(esc500/esc568 forceinline wrapper). trafficmodels already routes SpawnOnLink's ReleaseCar calls through the
forceinline SpawnRelease (inside `#pragma inline_depth(1)`), yet hunt still names SpawnOnLink -> ReleaseCar as a WRAP
edge, along with RunLink -> SpawnOnLink and TrafficUpdate_1A20F0's calls. Not pursued here.

## esc575: the culprit object can be the callee's home; statement-level inline_depth (2026-11-07)

Report docs/research/batches/esc575.txt; scratch build/agent_esc575/ (`sub.py`: compile a source file, or a scratch
copy of one, with ltcgfull's flags and link it with chosen snapshot objects in ~2-20 s; much faster than `ebxhunt cc`,
which relinks the whole program).

**RestartDriver 0x111680: the hunt's culprit object held the intermediate callee, not the holder.** `ebxhunt hunt
--ltcgfull 0x111680:ebx` says own=surfaces, culprit=trafficmodels, and lists SpawnOnLink -> ReleaseCar as the WRAP
edge, but SpawnOnLink already calls ReleaseCar through the forceinline SpawnRelease (expanded: the ltcgfull map's
out-of-line SpawnRelease copy has no callers). trafficmodels is needed only because it holds ReleaseCar 0x1A3970, the
function between the culprit call and the loser. The loser chain was ReleaseCar's own convention: in ltcgfull it is
this=EDI/car=ESI (game this=ESI/car=EAX), and RestartDriver below it gets an `and esp` frame with car on the stack.
Removing call sites one at a time in the two-object sublink found the culprit: surfaces' own Func_114910 0x114910
(NONMATCHING) calls ReleaseCar directly. Through a forceinline SlotReleaseCar both functions got the game's
convention in that sublink. The full link has a third direct caller, traffic/trafficvehicle's Remove 0x1A75A0 / ReleaseRoute
(expanded into the aligned Update 0x1A6B40), so traffic/trafficvehicle needs the same helper (VehicleReleaseCar). Rule: when
hunt names an object that holds an intermediate function on the loser's path, list the direct callers of that
intermediate function in every object (own object included) and wrap those.

**A forceinline helper inside an `inline_depth(0)` body: switch the depth for the one statement.** esc568's wrapper
for vehiclemodel 0x18D0E0 -> SCarPartFx::Func_1318F0 was not expanded under the function-wide `#pragma
inline_depth(0)`, so 0x18D0E0 lost its harness MATCH. With `#pragma inline_depth(1)` before the call statement and
`#pragma inline_depth(0)` after it (the pragma applies per statement inside a body, esc392), the helper expands, its own
call stays out of line, 0x18D0E0 keeps its harness MATCH, and ModelPartMatrix 0x128680, PartProbeExtents 0x131780
and Func_1318F0 match in ltcgfull.

**FindSound 0x1C9E50 (hub), next step.** C_vt_003ABE7C Slot0 0x9D580 holds aligned objects of its own: CVec4 copy
temporaries in the colour stores and the CVec2 of its written-out ShowTextPanel. Moving the colour copies into a
forceinline helper also fixed FindSound in the sublink, but it shrank Slot0's frame by 0x10 (harness 109 -> 230): the
by-value temporaries are part of the game's frame. Routing Slot0's 23 g_sfx calls through forceinline helpers (the
holder keeps its objects; its calls carry no context) fixed FindSound in the sublink audioengine + C_vt_003AD188 +
C_vt_003ABE7C at no harness cost (109). When the holder's aligned objects are the game's own, wrap the calls, not the
objects.

## esc577: sublink fidelity (exports), `ebxhunt sub`, and where the wrap rule stops (2026-11-07)

Report docs/research/batches/esc577.txt; scratch build/agent_esc577/. No source change kept: ltcgfull 2939/4250
before and after.

**`ebxhunt.py sub`** (esc575's sub.py promoted): `python tools/ebxhunt.py sub --ltcgfull [--name N] OBJ|TU ...
[--cc SRC[=OBJ] ...] --va VA ... [--aligned]` links a few snapshot objects (TU names like `vehicle/entitytable` work)
in 1-5 s, optionally with a freshly compiled source or scratch copy standing in for one object (`--cc
build/x/copy.cpp=frontend/online/lobbyroom`), and prints each VA's register params, original vs sublink.

**Sublinks without ltcgfull's /EXPORTs gave virtuals a convention the whole-program link does not.**
CPlayerCar::Func_104A90 0x104A90 (vtable slot 0, thiscall in the game) got EAX/EDI in every ebxhunt sublink, because
ltcgfull's 1159 `/EXPORT` lines (export_names / export_data: address-taken functions keep their standard
convention) were not in the sublink's response file. `--ltcgfull` sublinks (snap's 'all', hunt's trials, sub) now
carry them (an export nothing in the sublink defines and that /FORCE does not cover, e.g. `DirtyMemAlloc`, LNK1141,
is dropped and the link retried); with them 0x104A90 is ECX as in the game. Hunts before esc577 ran without exports:
re-check "not reproduced"/"own object alone" verdicts that involve virtuals.

**0x105AA0 (lost ESI) is not alignment.** With exports, vehicle/aicarphysics alone gives 0x105AA0 ESI (game); adding
playercarrumble gives EAX (full link EDI). The only caller is 0x104A90, whose callee CVehicle::Func_1204C0 0x1204C0
(playercarrumble, harness MATCH) takes `this` in ESI/EDI in our links where the game uses EAX (lost=- class in
fullgap). 0x1204C0 is ESI already with playercarrumble alone and with each of its other caller objects added
(vehicle/aicarphysics, vehicle/networkcarphysics, gamemodes/crashmode, ai/b3aicar, score): its register comes from playercarrumble's own
callers (the NONMATCHING 0x11F890, which keeps `this` in EDI and moves it to EAX in the game). Fix 0x1204C0's
convention through its in-object callers first; 0x105AA0 follows.

**"Lost with its own object alone" = the context that keeps the param lives in a caller's caller elsewhere.**
UpdateReplay 0x165F30 (game EBX): race/crashcamera alone gives ESI, race/crashcamera + race/playerflow gives EBX (race/playerflow holds OnMessage
0x167F50, the caller of Update 0x165940, which calls UpdateReplay/Func_1659A0/Func_165FA0 and realigns as an R7b
provider): the three sibling callees' registers are assigned together from Update's frame, and Update's frame needs
its own caller. With race/playerflow added the hunt says "not reproduced with own + 0 ancestor objects": every ancestor is
already in the base, so what takes EBX in the full link is not above the path (a descendant or sibling convention).
`hunt --with race/playerflow` adds such objects to the base; `hunt --all-objs` bisects over the whole snapshot but did
not finish in 20 minutes (50+ links of ~400 objects): use `sub` by hand on descendants' objects instead.
0x10DCA0 (crashprops alone ebx/edi, game esi/edi; 15 game callers in 8+ objects), 0x3D9E0 RenderWater and 0xD3F30
AddHint / 0xD45E0 (C_vt_003AB5D0 alone: esi/edi and eax/esi) are the same class: their convention is decided by
callers in other objects, so the own-object test can not be the hunt's baseline.

**FindSound 0x1C9E50: the wrap rule found culprits that are the game's own structure.** Each hunt round names
C_vt_003AD188 (holds CSfxPlayer::Play 0x141010) plus one aligned frontend holder: online/lobbyroom Func_A76D0 0xA76D0
(direct Play calls; a forceinline wrapper fixed the 3-object sublink, scratch copy only: esc576's TU), then
C_vt_003ABEFC Slot0 0x787C0 (Func_141440; wrapper fixed the sublink, harness score 93 kept), then C_vt_003ABF1C
Slot0 0x8CDB0, then C_vt_003AC06C (Show 0x86F70, Slot0 0x871D0). 0x8CDB0 is a harness MATCH whose `and esp,-8; push
ecx` provider frame is the game's, and the game calls 0x8CDF0/0x8D020 directly from it. Both fixes lose that MATCH:
the deleted CVec2 (CONV_ALIGN_OBJ) in a forceinline helper drops the realignment (esc570's helper form does not carry
over to a provider frame), and wrapping the two calls drops it as well: a provider realigns only for the
need-alignment callees it calls itself. So the game has the same aligned holder calling the same path and keeps
FindSound's EBX; our loss comes from something else on the path. In the 3-object sublink 0x8CDF0 takes ESI (game
EDI; the full link has EDI) and 0x8CDB0 does not realign at all, i.e. the small sublink is not a faithful context for
this hub. `wraps.py` (build/agent_esc577/) lists 425 WRAP edges in ~90 objects for FindSound: one-at-a-time wrapping
is neither faithful nor finishable. Both kept-sublink fixes (ABEFC) were reverted since they gain nothing alone.
Next step for this hub: compare FindSound's direct callers (Play 0x141010 and the CSoundPlayer paths) in the full
link vs the game, not the aligned holders.

## esc591: FindSound's direct callers, removal/keep ddmin over full sublinks, unresolved view classes (2026-11-07)

Report docs/research/batches/esc591.txt; scratch build/agent_esc591/ (edges.py, rmhunt.py, keephunt.py,
aliasscan.py).

**Direct callers agree.** FindSound 0x1C9E50 has 28 call sites in 15 functions in both binaries (same functions,
same counts), the same frame kinds (only AmbientSlotUpdate 0x146530 aligns, in both) and no caller expands it
differently; the only difference is the id (EBX in the game, pushed in ours). The cause is upstream.

**A whole-snapshot sublink takes ~20-35 s**, so plain delta debugging over all 812 ltcgfull objects is affordable
(`rmhunt.py`: minimal set of objects whose REMOVAL restores the register, 123 links; `keephunt.py`: minimal set
whose ADDITION to a small base loses it, ~17 links of 1-5 s). Removal gave {audio/sfxplayer, audio/audio_007,
audio/trackaudio}: the three objects every culprit path enters through (Play family, StartEffectsTest 0x141D20,
CTrackAudio). Keep-ddmin per entry object (the other two excluded) names one culprit object each:
frontend/screens/soundoptions (audio_007), frontend/screens/movieupdate (AD188; esc577's Slot0 0x787C0),
fx/effectsmanager (audio/trackaudio). A keep-ddmin finds ONE minimal culprit set; after fixing it, re-run it.

**0x828F0's dead CVec4 was the culprit, not its frame.** Func_828F0 (NONMATCHING draft) wrote `CVec4 align16;`
in its own body to get the game's `and esp,-16`; the game's 0x828F0 is realign16 too and calls 0x141D20 directly,
yet FindSound keeps EBX there, so the game's 16-aligned object is not an __m128-class value. Moving the dead CVec4
into a call-free forceinline helper (conv.h's CONV_ALIGN16_OBJ advice, esc570) kept the frame and the harness score
(106) and fixed the 3-object sublink. 13 more drafts write a dead CVec4 in the body (app/appstate 262, worldtime 106,
camera/camerarig 479, render2d/batch2d 257, screens/posteventpage 669, C_vt_003AB4D0 1764/3159, net/networkplayer 1347,
race/crashcamera 781/1599, surfaces 366, vehiclemodel 1166): batch candidates for the same move, each kept only with its
harness score.

**Unresolved view classes cut call edges in the whole program.** C_vt_003AC180 OnMessage 0x6F0E0 called
COnlineScreen3ABE74::Activate 0xA9590 through `struct CLobbyScreenView` (gamebrowserview.h): a different mangled name, so
ltcgfull left all three calls unresolved, Activate had no caller and realigned itself (`and esp,-8`; the game has a
plain EBP frame because its caller 0x6F0E0 aligns for it), making it an extra aligned ancestor on the FindSound path.
The view is now a partial `class COnlineScreen3ABE74` (guarded by the real header's include guard) with
`typedef COnlineScreen3ABE74 CLobbyScreenView;`, so the harness driver's stand-in still binds (0x6F0E0 MATCH kept).
`aliasscan.py` lists such pairs from link.log (unresolved `?M@ViewClass@@sig` with `?M@Other@@sig` defined):
besides this one only CSeriesNextView::Restart/Slot5 (flowviews.h; CSeries 0x2D4B0/0x2D510 already match in ltcgfull,
left) and MVP-only bodies (CExtrasCredits::Show) remain.

**Not finished:** corona's path (HitSound 0x186BB0's live CVec4 wrapped: no change; FxHitContact 0x183BD0 takes its
param in ESI where the game has EBX, NONMATCHING draft) and C_vt_003ABEFC Slot0 0x787C0 (esc577: its Func_141440
wrapper fixed the sublink at harness score 93).

## esc593: link-order noise, private ltcgfull dirs, FindSound's remaining paths (2026-11-07)

Report build/reports/esc593.txt -> docs/research/batches/esc593.md; scratch build/agent_esc593/ (fdiff.py: harness
diff of one VA in any ltcgfull/sublink dir; mhunt.py: keep-ddmin on "VA's code differs" or an instruction pattern;
order.py: link-order test; xedges.py: call edges between objects of a sublink; stub.py: empty given function bodies
in a scratch copy; kh.py: esc591's keephunt with ltcgfull's /EXPORTs).

**Link order decides some functions.** SetupMultiRace 0x5F4A0 (lost in esc591's window) differs only in the order of
its two loads of data->track. A full-snapshot sublink with eventrecords.obj first or the list reversed MATCHes; path
order or eventrecords last differs. statkeys 0xB4B10 is the same (lost in this round with nothing changed on its call
graph). LTCG's code generation follows the input order and its tie-breaks follow that. `ltcgfull.py --order addr`
(new; objects by lowest FUNCTION address) gives +4/-2 on identical objects (+0xFF160 +0x1633F0 +0x174960
+0x1C0790, -0x76010 -0x8A730), so neither order is clearly the faithful one; default unchanged. Treat lone ltcgfull
gains or losses with no change on their call graph as order noise until order.py says otherwise.

**Shared build/ltcgfull is not safe for parallel agents.** Two runs at once deleted each other's objects (C1083
"Invalid argument", LNK1181). `B3_LTCGFULL_OUT` (ltcgfull.py, fullgap.py, ebxhunt.py) and `B3_EBXHUNT_WORK`
(ebxhunt.py) point the tools at a private directory.

**Dead CVec4 -> helper (esc591's rule) across 12 drafts:** 0x88890, 0xDAC70, 0xDD250, 0x18D0E0 (one-statement
inline_depth(1)), 0x14470 (same), 0x1A590, 0x15B100, 0x1C8650, 0x164200, 0x166DA0, 0x110420: every harness score held.
Net 0x101120 is the exception: the helper gave 86 and cost its TU three matches, so it was reverted.

**FindSound 0x1C9E50.** Keep-ddmin per entry object (with exports) after these fixes: the audio_007 and audio/trackaudio paths
are clean. fx/effectsmanager's culprit was SFxHitCar::HitSound 0x186BB0 (found by emptying bodies in a scratch copy:
FxHitContact, FxUpdate_1839E0 and the FxCar* functions were not it). Its CVec4 pos and `and esp,-16` are the game's
own, so its Func_14E510 call goes through a forceinline HitSoundPlay (MATCH kept). C_vt_003AD188 path: C_vt_003ABEFC
Slot0's Func_141440 (MovieSkipSound, 93 kept), then online_004 Func_A76D0's two Play calls (LobbyBackSound, 3 kept),
then **C_vt_003ABF1C** (open: Func_8CDF0 takes ESI where the game has EDI in the 3-object sublink; Slot0 0x8CDB0 is a
MATCH provider, see esc577). FindSound still DIFF in the full sublink.

## esc595: valued .rdata constants and custom-convention exports in ltcgfull (2026-11-07)

Report build/reports/esc595.txt -> docs/research/batches/esc595.md; scratch build/agent_esc595/ (rh.py: esc591's
rmhunt with ltcgfull's /EXPORTs; constblame.py: gained/lost functions per constant; xrefs.py: call/jmp sites of a
symbol in any ltcgfull/sublink dir). **ltcgfull 2964 -> 3003/4250 (+39, 0 lost)**, src/ unchanged, harness unchanged.

**Valued constants.** datadefs left every `extern const float g_k<addr>` undefined in ltcgfull ("needs its real
initialiser"); 89 were unresolved in link.log. The harness drivers define them with a value, so LTCG folds them there:
PlayGTurn 0x1414C0 matched in its harness with `push 0x3d75c28f` and loaded `[g_k387C04]` in ltcgfull.
`datadefs.const_initialiser()` now defines the constants listed in config/ltcgfull_consts.txt with the original's value
(read from orig/default.xbe, a literal that round-trips exactly). Measured on identical objects (`--relink` copies):
all 99 defined and exported 2959 (+33 -38); 12 listed and exported 2988 (+28 -4: the game hoists the load of
g_k3A7964 out of 0x28900's loop, an exported const is not hoisted); listed and NOT exported 2992 (+28 -0); every
constant unexported 2996 (+8 -4: cameratuning 0x160080/0x1630D0/0x1631E0 and race/crashcamera 0x164200, whose harnesses
define those constants in .nogl.cpp files, i.e. as opaque objects, esc203); 17 listed 2998 (+34 -0). Gains: the
audio/trackaudio CTrackAudio family (0x14D2C0..0x151490), C_vt_003AB500 0xE4990-0xE7C40, 0x1414C0, 0x137AF0, 0x142E70,
0x172E80, 0xF31B0, 0x1A590, 0xDAC70 and others. Merge item: the race/crashcamera/cameratuning constants are read through
memory where every other TU folds them; the final build needs a distinct object there, not the shared name.

**Custom-convention exports.** `ltcgfull.export_names` exports functions whose address the original seems to take
(address_taken: a matching dword). A function the game gives a custom register convention can not be address-taken,
so such a hit is a coincidence; exporting it forces the declared convention. CGameOptions::Apply 0x20800 (this=EAX in
the game) was ECX in ltcgfull for that reason. Non-vtable targets whose game convention reads EAX/EBX/ESI/EDI/EBP
plainly (convprobe `why` = (site, None)) are no longer exported: Apply and ShowDiscError 0x214B0. Gains 0x20800,
its caller 0x69460, and render2d/sprites 0x1C3750/0x1C3A80/0x1C4030 in the same run. (A looser filter would have
dropped LobbyPlayerCallback 0xFD490, a real callback convprobe reads as ebx/esi/edi.)

**Recursive cycles (R1), not kept.** CMusicStream::Stop 0x155C00 keeps the declared ECX in ours (game ESI); Stop and
Update 0x155900 call each other. In an audio/musicstream(+audio/musicplayer) sublink, defining Stop BEFORE Update gives Stop ESI and
Update ECX (= game); removing Stop's Update() call gives ESI too. In the full ltcgfull run Stop stayed ECX, so the
move was reverted: which cycle member keeps the declared convention follows the definition order inside one object,
but the whole program decides something else as well. Open.

**FindSound 0x1C9E50.** In the baseline full link C_vt_003ABF1C's Slot0 0x8CDB0 and Func_8CDF0 both MATCH, so
esc593's 3-object keep result (Func_8CDF0 ESI) came from an unfaithful context. Removal ddmin over the full snapshot:
removing audio/sfxplayer alone gives EBX back (Play is a FindSound caller); a removal ddmin that keeps AD188 needs
more than 200 objects removed after 97 trials (stopped). Many independent paths, no single culprit. Open.

**TargetSpeedA/B 0x172BC0/0x172D20 (EBX).** ai/aiplanner alone, or ai/aiplanner + ai/b3aicar: EBX (= game); adding
vehicle/vehiclemodel: stack. The path CB3PlayerCar::Slot1 0x18C510 -> CB3AICar::Slot1 0x170820 -> Update 0x171A10 ->
CalculateDesiredSpeed 0x1724F0 has the same calls and frames as the game (0x18C510 is not aligned in ours). Not alignment.
Open. (esc598: fixed, see below.)

## esc598: per-TU opaque constants; 16-class callers that do not align (2026-11-07)

Report build/reports/esc598.txt -> docs/research/batches/esc598.md; scratch build/agent_esc598/ (recomp.py: recompile
some TUs into $B3_LTCGFULL_OUT's obj dir for a following `--relink`; repl.py: scratch copy with text replaced, for
`ebxhunt sub --cc`; addrorder.py: snapshot objects in `--order addr` order). **ltcgfull 3004 -> 3011/4250 (+7, 0
lost)**; harness unchanged (vehiclemodel 27/34, worldtime 17/18, scores held).

**Per-TU opaque constants (tools/ltcgfull.py opaque_consts).** esc595's merge item: race/crashcamera and cameratuning read
some `g_k` constants through memory where every other TU folds them; their harnesses say so by defining those
constants in non-/GL `harness/<tu>.*.nogl.cpp` files. ltcgfull now compiles such a TU with `/Dg_kX=g_kX__opaque`
for each of them (an unresolved name = an opaque load for that TU alone), and config/ltcgfull_consts.txt has a `*`
line (datadefs: every constant valued, never exported). Relinks on identical objects: esc595's 17-constant list 3004;
every constant without the renames 3002 (+2 -4: the four esc595 losses); every constant with the renames 3007 (+3
-0: radialblur 0x2ECC0, render/trackmesh 0x3A740, statkeys 0xB4B10 = esc593 order noise). A strict variant
(`LTCGFULL_OPAQUE_STRICT=1`: also opaque for every constant the TU reads that no /GL harness file of it defines, which
is what its harness links from support.lib's non-/GL pool stubs) changed 38 TUs and gave the identical set, so the
explicit .nogl rule is enough. For the final build this is the same merge item: those TUs need their own object or
name for these constants. `ebxhunt sub --cc` scratch copies outside src/ get no renames.

**A 16-class caller that does not realign still re-homes EBX params four levels down.** TargetSpeedA/B
0x172BC0/0x172D20: stubbing vehiclemodel functions one at a time (build/agent_esc593/stub.py + `ebxhunt sub --cc`) named
CB3PlayerCar::Slot1 0x18C510; removing either its direct `CB3AICar::Slot1()` call or its one `m_19d0 =
CVec4(_mm_setzero_ps())` store restored EBX. A plain `m_19d0.v = _mm_setzero_ps()` did not; the same store in a
call-free `static __forceinline` helper did (ZeroModelDir). 0x18C510 has no `and esp` in either binary, so the 16-class
property travels without a realigned frame. Full run: +0x1724F0 +0x172BC0 +0x172D20 +0x173690.

**IntToWStr 0x1B2EF0 (dst=EAX, 64 callers; FormatDistance 0x640B0's "ECX vs EAX" is this).** Keep-ddmin
(build/agent_esc593/kh.py, base string/wstring) named app/oneplayerstage alone: DrawRaceMessages 0x1A1E0 is realign16 in both
binaries and calls IntToWStr directly; wrapping that call in a forceinline helper (RaceMsgDigits, esc568's rule)
restored EAX in the sublink, harness 180 held. The full run still loses EAX: a second keep-ddmin names
frontend/online/lobbypage (SetPlayerHeadsetStatus 0xA2760 / BuildGameOptionsText 0xA3D80 call it; lowprio TU,
not touched). One culprit per keep-ddmin round, as esc591 said.

**CMusicStream::Stop 0x155C00 is link-order bound.** With Stop defined before Update (esc595's a021_order.cpp), a
full-snapshot sublink gives Stop ESI (= game) only when audio/musicstream is the LAST object; in path order or in `--order
addr` order (the game's own) Stop keeps ECX either way. So which member of the Stop/Update cycle keeps the declared
convention follows the global processing order, and the definition order inside audio/musicstream is not the lever. Open.

## esc600: IntToWStr's dst=EAX, one direct caller per keep-ddmin round (2026-11-07)

Working file docs/research/batches/esc600.md (the agent ran out of turns before writing this section; esc602 copied
it here); scratch build/agent_esc600/ (trywrap.py, acallers.py, chk.py, kh_its*.log). ltcgfull at the start
3011/4250; the commit after it recorded 3012 (+2 -1, noise). Harness: no MATCH lost.

**A hub's non-callee-saved register param is lost like an EBX param.** IntToWStr 0x1B2EF0 (64 callers) takes `dst` in
EAX in the game; in ltcgfull it was all-stack plus ECX. Some of its direct callers take EAX away for the whole
program: realign16 ones (FeDrawFlash 0xD77A0, Func_AE800), 16-class ones, and also a plain one with no `and esp`
(CFeOptionItem::SetItem 0xEF600). Not every aligned caller is a culprit.

**Method.** Keep-ddmin with ltcgfull's exports (`build/agent_esc593/kh.py 0x1b2ef0 eax cg1/string/wstring`, private
`B3_EBXHUNT_WORK`): the minimal object set whose ADDITION to string/wstring loses EAX. Each round named one object; wrap
that object's IntToWStr calls in a TU-local `static __forceinline` helper (esc568's rule), recompile it into the
snapshot (build/agent_esc598/recomp.py, then `ebxhunt snap`), and run the next round. Sometimes one call is enough
(SetPlayerHeadsetStatus 0xA2760; BuildGameOptionsText 0xA3D80 in the same object was not the culprit), sometimes
every call in the object is needed (C_vt_003ABF84: Func_96FE0 and Refresh 0x97520 together; C_vt_003AB500: all 8
calls; E68F0 + E7A70 alone not enough).

Rounds and wraps (all harness scores identical or better):

| round | object | function(s) wrapped | helper |
|---|---|---|---|
| esc598 | app/oneplayerstage | DrawRaceMessages 0x1A1E0 | RaceMsgDigits |
| 1 | frontend/online/lobbypage | SetPlayerHeadsetStatus 0xA2760 | LobbyValueDigits |
| 2 | frontend/online/crashboard | Func_96FE0, Refresh 0x97520 | BoardDigits |
| 3 | frontend/online/playerstats | FORMAT_SIGNED in Func_AE800 | StatDigits |
| 4 | frontend/screens/soundtrack | Func_84570 | SongNumberDigits |
| 5 | frontend/screens/scoreboard | Slot2 0x755E0 | BoardScoreDigits |
| 6 | frontend/screens/posteventpage | C_vt_003ABEA4::Slot2 0x88CF0 | BoardSignedDigits |
| 7 | frontend/screens/groupboard | BoardApply 0x8BFF0 | BoardApplyDigits |
| 8 | frontend/widgets/voptionsselect | SetItem 0xEF600 (not aligned; 450 -> 427) | OptionValueDigits |
| 9 | frontend/widgets/satnav | FeDrawFlash 0xD77A0 (fenced then; wrapped by esc602) | FlashDigits |
| 10 | frontend/widgets/postevent | Func_E7A70, Func_E68F0, FeFindRowSource, FeFindRowSprite | PostDigits |
| 11 | frontend/widgets/profilemessagebox | Func_D2020 (2 calls; 1323 -> 1316) | MsgBoxDigits |

Round 12 (AB4D0 excluded) was cut off at a 38-object keep set (kh_its11.log, not minimal); the full run still lost
EAX. esc602 continues.

## esc602: IntToWStr rounds 13-16; AddHint's EBX and CVec2 temporaries next to Func_D4700 (2026-11-07)

Report build/reports/esc602.txt -> docs/research/batches/esc602.md; scratch build/agent_esc602/ (stubloop.py: stub
each FUNCTION body of a TU in turn, void or `return 0`, and sublink BASE + the stubbed TU, printing one VA's
registers; callees.py: direct callees + `and esp` of functions in a sublink dir; tmpscan.py: src functions that call
a given callee and hold a CVec2/CVec4 temporary; chk.py: harness before/after for a TU + recompile its ltcgfull
object into the private snapshot). Harness: no MATCH lost.

**IntToWStr 0x1B2EF0 (dst=EAX).** FeDrawFlash 0xD77A0 (esc600 round 9's culprit) wrapped (FlashDigits). Next keep-ddmin
rounds: (13) a PAIR, C_vt_003AC094 + screens/stats: Func_AEE30 calls FormatDistanceText 0x81800 / FormatCountText
0x817D0, both IntToWStr callers in screens/stats; wrapping those two calls in AEE30 (OptDistance/OptCount) fixed the
pair, so a keep set of two objects can mean "this caller's call into that object's IntToWStr caller". (14)
widgets/crashtallysprites DrawTallySprite 0xB6F90 (TallyDigits). (15) hud/crashstyle Func_4F630 0x4F630: fenced, open. (16) hud/crashtimer
CB3HUDCrashTimer::Refresh 0x4FA10 (CVec4 local; CrashTimerDigits).

**AddHint 0xD3F30 / Func_D45E0 0xD45E0 (this=EBX in the game).** Their only caller Func_D4700 matches its convention
(EDX + stack) in ltcgfull but holds `this` in ESI with a `push ecx` pad, so the EBX `this` of both callees goes.
- Base choice matters: C_vt_003AB5D0 alone loses EBX too (AddHint then realigns, since its callees' objects are
  missing), so a removal search keeping only AB5D0 says "culprit in the kept objects". The right base adds the
  objects of AddHint's and D45E0's callees (render2d/batch2d, render2d/sprites, render/buttonsprite, online/buddyclient): EBX kept. From there
  a keep-ddmin names one culprit object per round, and stubloop.py names the function inside it.
- Culprits, each a direct caller of Func_D4700/Func_D5DA0 that is aligned-class in our build:
  - OnlineEnterWait 0xB3840 (C_vt_003ABE34): not realigned in either binary, but it wrote
    `g_feTextBoxParams.offset = CVec2(0.0f, 0.0f)` in its body. The temporary went into a call-free forceinline
    helper (WaitTextBoxOffset).
  - Func_9A3A0 / Func_9A8D0 (C_vt_003ABECC): the same store, the same fix (PanelTextBoxOffset).
  - ShowResults 0xA9D10 (C_vt_003ABE74, realign16 in both): its three Func_D4700 calls go through forceinline
    ResultsPrompt.
  - The twin screen C_vt_003ABE7C: no single stub fixed it. UpdateList 0x9CB60's Func_D4700 calls plus Slot0
    0x9D580's Func_D5DA0 calls, both wrapped, did (ListPrompt/ListPromptRe).
  So esc598's "a CVec4 temporary makes a 16-class caller without `and esp`" holds for a CVec2 temporary (8-class) as
  well. tmpscan.py 'Func_D4700\(|Func_D5DA0\(' lists the remaining candidates: ABF94 0x95510, ABFAC 0x90FC0,
  online/lobbyroom 0xA8330/0xA80F0, headdu 0x774B0, screens/messagescreen 0x72600 (fenced), screens/stats 0x82350, AB4C8 0xEFC60, AB5A0
  0xCBE40. Use them only when a keep-ddmin round names their object: in the game, many aligned callers call D4700
  directly and do no harm.
- After the four fixes, round 5 was not run (turn budget). The other EBX losers in the cluster (CFCC0/CFDE0
  OnScreenKeyboard, WStrFormat 0x1B2FF0) keep EBX in a sublink of their home object plus its callees' objects, so
  the same base + keep-ddmin method applies. Profile_1DBB0 0x1DBB0 loses ESI with profile/profile alone (base needs its
  callees' objects first).

## esc639: data stand-ins that escape in ltcgfull but not in the game (2026-11-08)

Report build/reports/esc639.txt -> docs/research/batches/esc639.md; scratch build/agent_esc639/ (escblame.py: per
gained/lost function of a `fullgap --cmp`, the exported-only globals its GAME body references; escaudit2.py: exported
globals referenced by harness-MATCH functions that differ in ltcgfull, crossed with the TU harnesses' escape arrays).
Private dirs build/ltcgfull_esc639 + build/ebxhunt_esc639. src/ unchanged; only config/data_noescape.csv.

**Baseline.** ltcgfull 3026/4250 on the tree as found (3023 at 2026-11-07 20:08): +0x2EBE0 +0x2F380 +0x2F480 +0x109270
(esc631/esc636 AssignRef / `.v =` work), -0x715F0 C_vt_003ABFF4::Slot1. None of the other edits of the day
(assign.h AssignRef, CVec2/int slot pointers, widgetmgr.h bool returns, the audio/trackaudio/surfaces/playercarrumble/score/
vehicle/aicarphysics behaviour fixes) cost a full-link match.

**0x715F0 was a real regression from a correct behaviour fix.** esc632 made the inlined SetMusicMode read
`g_sfxScaleC` (0x3EC930) instead of the literal 0.455f (the game's `movss xmm0,[0x3EC930]`). ltcgfull defines that
global in a datadefs stand-in and /EXPORTs it, because every data stand-in escapes except config/data_noescape.csv
(esc14's default). An escaped float's load is not hoisted above the byte stores to g_musicPlayer, so it moved two rows
down. The harnesses define it unescaped ("the game never takes their address"). Adding 0x3EC930 to the deny list gave
back 0x715F0 and also 0x848A0 and 0x153F80 (3026 -> 3029, 0 lost).

**The deny list, measured against an escape-only-what-the-image-takes mode.** `DATADEFS_ESCAPE=all` (escape only
globals whose address appears in the image as push/mov imm32 or as an aligned data dword, plus members of known
container objects) vs the default, on identical objects (`--relink`): +29 -23. escblame.py attributes each gained
function to the default-only exported globals that its game body reads. The 66 globals read only by gained functions
(never by a lost one) went into data_noescape.csv as one batch: **3029 -> 3055 (+26, 0 lost)**: hud (0x4DD00 hudsigns,
0x51C70, 0x53700, 0x53DE0), the widget fader screens C_vt_003AB490/AB4C0/AB4A0 (0xC7F10 0xC8BF0 0xC9240 0xC9870
0xC9F50 0xCA090 0xD3AF0), C_vt_003AB500 0xE6B70/0xE78B0, traffic 0x1A8C90/0x1A9360/0x1A9600, audioengine
0x1CC3E0/0x1CC700/0x1CD620, audio/musicplayer 0x153390/0x1554A0, 0x14090, 0x269D0, 0x110280, 0x19C740, 0x1B9480. The
globals are mostly config strings, tuning pointers, HUD layout values and fader colours that the game only reads, or
writes directly.
- The remaining three gains of the `all` run (0x135040 CSoundMgr::Init, 0x160840 InitSlot, 0x16AFD0) need
  `g_valueDB` 0x4A1E94 unescaped (the game hoists `mov reg,[0x4A1E94]` above the this-> stores). Unescaping it also
  costs crashprops Func_10C5F0 0x10C5F0 (frame 0x10 bigger; its harness escapes g_valueDB together with g_cadCfgPath),
  so it is left escaped: +3 -1 measured, not kept. g_valueDB is g_game+0x83E0 in the game (an escaped object), so
  the hoist in the three gainers probably comes from something else (the store base is a known distinct object
  there); open.
- escaudit2.py's list (globals the ltcgfull link escapes and the TU harnesses list in no escape array) is
  dominated by hub globals (g_textBank, g_feScreenPhase, g_widgetMgr ...) that harnesses escape by other means
  (opaque stand-ins, .nogl definitions). It is not a usable predictor. Only a measured `fullgap --cmp` attribution
  is.

**Final full run of the tree as left: 3055/4250 (+29, 0 lost against 3026).** Harness unchanged (no source file
touched).

**Register loser SetRaceResult 0x197750 / UpdateTakeDownStats 0x197430 (score), open.** The game passes result
in EAX and progress in ESI. In our full link SetRaceResult is all-stack, UpdateTakeDownStats is EDI, and
OnRacerResult 0x27CC0 tail-jumps into SetRaceResult. score.obj alone or with its three caller objects gives
the game's ESI. `hunt` says non-ancestor. A keep-ddmin from score.obj is BAD only with 480+ of the 813 objects,
and every half keeps EAX. A cause spread over many objects, like FindSound's; not pursued further.

## esc641: the escape search, the .cpp stand-in allow list, g_valueDB (2026-11-08)

Report build/reports/esc641.txt -> docs/research/batches/esc641.md; scratch build/agent_esc641/ (lf_*.json of every
relink, blame_*.txt, takenbase.py, cp/ = the crashprops experiment). src/ and harness/ unchanged.

**tools/escblame.py** (esc639's script promoted; tests tools/test_escblame.py). `snap` hardlinks a finished full
run's objects into a private dir; `relink` skips the first LTCG link (link1.log reused), regenerates the data
stand-ins with an experimental escape set (`--deny`, `--escape`, `--cpp-escape`: datadefs env
DATADEFS_DENY_EXTRA / DATADEFS_ESCAPE_EXTRA / DATADEFS_CPP_ESCAPE_EXTRA) and links once: ~5.5 min, two snapshots in
parallel (32 GB machine; a third did not fit). `blame` attributes each gained/lost function to the toggled globals
its GAME body reads (extent = up to the next known global, at most 0x400); `cands` lists the exported globals the
harness-MATCH ltcgfull losers read, with `taken` (the image holds the address) as ground truth; `writers` lists each
global's game writers and how many are undecompiled; `show` diffs one function of the last relink.
- A snapshot relink first gave 3055 -> 3004 on an unchanged config: export_data read the SECOND link's map, where
  the stand-ins and valued g_k constants are defined too, so they were exported through link.rsp. Fixed by
  skipping symbols whose map object is `extra__standin_*`; the null relink then reproduces the full run exactly.

**Deny direction (header stand-ins) is exhausted.** Denying all 137 not-taken exported globals read by the 360
ltcgfull losers: +3 -27, the three gains being g_valueDB's. Denying the 104 that no loser reads: +0 -0. Reverse:
escaping the 20 esc14 rows loses 39; escaping the two rows the image takes (g_fe_557A68, g_sfx) is neutral.

**.cpp stand-ins: config/data_cppescape.csv (new, an allow list).** esc491 left the stand-ins declared only in src
.cpp files unexported. Exporting all of them (DATADEFS_CPP_ESCAPE=1) is +20 -31 today; blame gives 40 globals read
only by gainers, and exporting those alone is **+19 -0** (relink cg1): the profile block 0x44D118-0x44D23C (the image
takes 0x44D068) and g_saveSpace* (0x1BE60 0x1CE70 0x1D090 0x1D490 0x1DBB0 0x1DE50 0x7D8B0 0x7DBD0 0x7F9D0 0x7FC60),
the blur table 0x45BB20-0x45BB8C (taken at 0x45BB20; 0x30150), FE textures (0xD5DD0 0xE47B0 0xE4840), 0x21C20,
0x24BB0, 0x5E8C0, 0x1653A0, 0xFD400. Escaping the remaining 1125 that no cppesc loser reads on top: +0 -0. Ground
truth agrees for the big groups: they are members of objects whose base address the game takes.

**g_valueDB 0x4A1E94: deny it, with a crashprops source change.** The game never takes its address (400 [abs]
reads, one writer: `g_valueDB = db` in src/game/gameobj.cpp); escaped, it may alias the this-> stores, so the load is not
hoisted (0x135040 0x160840 0x16AFD0). Denying it costs crashprops Func_10C5F0 only through its frame (0x14 -> 0x24,
13 !s rows): the seven inlined RegisterFloatInl copies each own a `char tag[16]`, and without the escape two copies
get separate slots. The crashprops harness reproduces this when &g_valueDB is dropped from harness_escape_p349, so
that escape was a stand-in. One `char tag[16]` in Func_10C5F0's `if` block passed to RegisterFloatInl (a new last
parameter) matches 0x10C5F0 with and without the escape (crashprops 17/21 either way), and in ltcgfull the deny
relink then gives **+3 -0** (relink vdbtag). Not applied (src fence): merge item.

**Static predictors do not separate the classes.** Neither "every game writer is decompiled" (escblame `writers`)
nor "distance to the nearest taken address below" (takenbase.py) separates the globals that must escape (g_profile,
g_feScreenTimer, g_fontSmall ...) from the deny rows; only measured relinks do.

## esc644: g_valueDB applied, address aliases (2026-11-08)

Report build/reports/esc644.txt -> docs/research/batches/esc644.md; scratch build/agent_esc644/ (recomp.py: recompile
src files into an escblame snapshot with ltcgfull's flags, optionally with a forced-include header; aliasscan.py,
aliasloser.py, aliastu.py, aliasgen.py; lf_*.json of every run). **ltcgfull 3074 -> 3080 (+6, 0 lost)**, final full
run in a private dir (deleted): +0x135040 +0x160840 +0x16AFD0 (g_valueDB), +0x148EE0 (alias fix), +0xB4B10 (statkeys,
esc593's link-order-sensitive function: came with the audio/trafficaudio recompile), +0xC0080 (carstats, the tree moved).

**esc641's merge item, done.** crashprops: RegisterFloatInl takes `char *tag`, Func_10C5F0 declares one `char tag[16]`
in its `if` block; &g_valueDB left the driver's harness_escape_p349; crashprops 17/21 with the same MATCH set;
config/data_noescape.csv row 0x004A1E94. Full run: +3, 0 lost, as esc641's relink predicted.

**Address aliases split one game global into two link objects.** trafficaudio.cpp declared 0x3EC31C-0x3EC324 twice:
g_slotStep{Blend,PeriodMin,PeriodMax} (CWaveBank::Init 0x148C10 registers their addresses) and
g_vehSnd{Level,RateMin,RateMax} (CVehicleSoundSet::Play 0x148EE0 reads them). The harness defined both sets, both
escaped; ltcgfull's data stand-ins define every name separately, so the full link had two objects where the game has
one. esc641's mixed result (escaping g_vehSnd* gains 0x148EE0 and loses 0x148C10) was this split. Play now reads the
g_slotStep* names (harness 38/53 unchanged, both MATCH); relink +2 -0 (0x148EE0, 0xB4B10).
- Scale: 174 game addresses have 2+ names in src/include; the ltcgfull map defines 126 of them as separate objects; 58
  are read by harness-MATCH ltcgfull losers. But a forced-include `#define alias canonical` over every alias group
  whose declarations agree in type (57 groups, 94 TUs recompiled into the snapshot) relinked **+1 -0** (0x5F4A0,
  link-order noise). The split matters only where both names meet in code that is compiled together, as in
  audio/trafficaudio; most second names live in unrelated TUs (g_raceSetup4D532C = g_textBank only in world/entitymgr.cpp).
  Type-differing groups (CLock vs int, hud widget classes vs SHudWidgetHdr, CMusicPlayer vs float) were not
  measured; unifying them is readability work with no measured ltcgfull gain.
- esc639's 23 `all`-mode losers were not chased: esc641 showed that denying every not-taken exported global the
  losers read gains only g_valueDB's three, so a slip fix that lets one of them be denied gains nothing by itself.

## esc647: one game global, one name (2026-11-08)

Report build/reports/esc647.txt -> docs/research/batches/esc647.md; scratch build/agent_esc647/.
**45 of 48 same-type alias groups unified, harness 3414 -> 3414 MATCH (per function: 0 lost, 0 gained), ltcgfull
3080 -> 3080 (per function vs esc644's lf_full2.json: identical set)**, final run in a private dir (deleted).
- tools/aliasscan.py (esc644's scan as a tool, test_aliasscan.py): every game address src/include declare under 2+
  names, classed same-type / different-type / member-of-container / harness-alias, with `together` = TUs whose own
  files use two of the names (where a harness defines two objects for one global). Before: 48 same-type groups,
  after: 3 (all fenced). tools/gate.py warns `[alias]` on a new extern for an already-named address.
- tools/aliasfix.py did 37 groups mechanically (137 files); the 8 where both names meet in one TU (audio/musicplayer
  g_musicScale3EC928/C = g_sfxScaleA/B, score g_score3F73D0 = g_boostMsgRange, profile/profile g_fe_44D14C/158/168/1BC,
  race/playerflow g_47A12C = g_raceCamStep) were done by hand, dropping the driver's second definition and escape. These are
  esc644's audio/trafficaudio pattern, yet none moved ltcgfull: the losers they could reach already match or differ for other
  reasons. The value is source quality and a final link with one object per game global.
- Harness trap: renaming g_audio4AE1FC to g_timeStep cost 3 harness MATCHes (0x8A730 0x8B0B0 0x887C0) through an
  out-of-bounds stand-in: the source reads g_onlinePlayers[4] (= g_game.input.m_b38, 0x4AED44) and the drivers had
  [4] elements, so the read hit whichever global the linker placed next; data layout follows names, so the rename
  put g_timeStep there ("addresses map inconsistently: new <- orig 0x4AE1FC and 0x4AED44"). Drivers now define [5].
- Left: 102 different-type groups (hud widget headers vs typed widgets, RW render-state tables under blur names,
  char[] stand-ins for typed objects, pointer-type disagreements), 21 member-of-container (CLock vs int lock words,
  CApp fields), 27 harness-alias; recommendations in the batch file.

## esc648: typed reads for alias stand-ins, descriptive names (2026-11-08)

Report build/reports/esc648.txt -> docs/research/batches/esc648.md; scratch build/agent_esc648/. **Harness: 0 lost,
0 gained (per function). ltcgfull 3080 -> 3080** (private dir, deleted); per function vs esc647's lf_final.json
-0xB4B10 (statkeys) +0x5F4A0 (eventrecords): esc593's link-order pair, which flips together whenever the tree moves
(esc644 saw the same two); statkeys only had g_44D1B8 renamed to g_profileCompletion.
- `g_onlinePlayers[4]` (16 reads, 12 TUs) is `g_game.input.m_b38` (0x4AED44 = 0x4A71A0 + 0x706C + 0xB38, the game's
  `movsx r, byte ptr [0x4aed44]` at 0x8A81E/0x8A8AC/0x88814); esc647's `[5]` driver storage is gone.
- Seven hex names renamed to descriptive ones in symbols.csv and the source (`tools/aliasfix.py --rename`, new);
  0x752D33 left for vehiclemodel's owner.
- Different-type groups: 0x395D54 (const pool name), 0x4608F0, 0x4D4008 (`&g_frontEnd` for two char[] stand-ins),
  0x4D4798 (audio/musicplayer's char[] -> `&g_special`; the driver needs the storage + /alternatename form because CStageBase has
  virtuals), 0x4D532C (`g_textBank->strings[0x2FC + ..]` for `Field<char *>(char *, 0xC)`). aliasscan 153 -> 149.
  Like esc647's renames, none moved ltcgfull: the value is one object per game global and readable source.

## esc652: data the ltcgfull stand-ins never defined (2026-11-11)

Report build/reports/esc652.txt -> docs/research/batches/esc652.md; scratch build/agent_esc652/ (classify.py: primary
fullgap class per harness-MATCH loser; unresclass.py: why each data symbol is still unresolved in a link.log;
cstand.py: compile one stand-in TU with ltcgfull's flags). **ltcgfull 3080 -> 3103 (+23, 0 lost; tools only, src/
unchanged)**, measured as escblame relinks on identical objects and confirmed by a full run.

**Loser classes at 3080** (336 harness-MATCH functions that differ; one primary class each): lost callee-saved
register param 30, other entry convention 56, link-only escape (kind 2) 80, COMDAT 1+/1- 8, callee swap / unresolved
call (5) 33, call-count (3+/3-) 21, no context kind 108. Many of the 108 are callers of a conv loser (WStrFormat
0x1B2FF0's EBX arg4: FormatWithText 0x2C080/0x62B00, FormatOneString 0x72290, OnlineFormatPair 0x97FF0, FormatStrUnit
0x17C0A0; CFeSprite::SetText 0xF68E0's text=EAX, esc74: the HUD Init/Refresh family) or of XDK/D3D code unresolved in
ltcgfull (CreateTiledSurface 0x3D500, OpenRenderWare 0x3D690: `call 0x10000000` where the game inlines D3D).

**647 data symbols were unresolved in the final ltcgfull link** (link.log, not link1.log), and an undefined
external is a non-escaping global to LTCG:
- 391 unsized arrays (`extern T x[];`, header 133 + .cpp 258): datadefs.standin skipped them (no bound). Among them
  g_slotCars, g_comboValues, g_takedownChainPoints, g_rsList/g_rsValueTab, g_fe_572104.
- 9 header stand-in TUs failed to compile, so none of their definitions existed (g_world, g_numPlayers, g_raceOver,
  g_playerCars, g_viewCamera, g_uiClock, g_breakerState ...): C2079 a type the header only forward-declares
  (CBoostEffectView, CFont, CRandom, CMatrix), or C2086, two manglings of one global (a declaration mismatch in some
  TU: `bool g_fe_463D49` vs `char`, `int g_laneKeys[128][2]` vs `SLaneKey[128]`, g_carMgr as CEntityTable) that
  produced the same definition text twice. The .cpp TUs already had a retry (esc491); header TUs did not.
- The rest stay undefined on purpose or for now: 100 `g_k*__opaque` (esc598), 81 const tables that need their
  initialisers (defining them zero-filled would let LTCG fold wrong values), 13 second manglings / incomplete types.

**Fix (tools/datadefs.py standin, tools/ltcgfull.py data_standins/_retry_standin).** An unsized array is defined as
`extern T x[]; T x[(gap + 0x400 + sizeof(x[0]) - 1) / sizeof(x[0])];` with gap = to the next known data address
(capped at 0x4000); the TU's own `extern` makes `sizeof` valid where the .cpp declares the array inside a function.
The +0x400 slack matters: symbols.csv names interior elements (g_rsValue 0x75D5A8 inside g_rsValueTab), and with the
tight bound HudEndBatch 0x1C6F30's `g_rsValueTab[0x42]` landed on the next stand-in (an address-map clash in the
comparison, -1). Header TUs now emit one definition per text, and every failing stand-in TU is retried first with the
header that defines the undefined type, then without the failing definitions. `DATADEFS_UNSIZED=0` restores the old
behaviour.

Relinks (escblame snapshots of the 3080 baseline): unsized only, tight bounds +3 -1; + slack and extern +5 -0
(0x1298B0 0x190430 0x192320 0x1C7710 0x1C7C90); + one-text dedupe + header retry **+23 -0** (adds the frontend
group 0x722C0 0x7A4F0 0x7ADF0 0x813B0 0x83500 0x84E20 0x85440 0x8DCA0 0x8F080 0x921A0 0x95F10 0x96120 0x98050 0xA52F0
0xAB320 0xAF4D0 0xAF7B0 0xB2520: readers of the posteventpage.h / eventcars.h globals); the include retry +0 more (4
TUs). Whether the new array definitions are exported made no difference (all exported where the image takes the
address, none exported, and the .cpp ones exported too: the same 23), so for these globals what matters is that a
definition exists, not its escape. linkctx kind 2 ("escaped in harness, not in src") keeps listing g_slotCars after
it is defined and exported: kind 2 is a label from the harness side, not a measured cause.

Merge items (src, not done: declaration mismatches that keep a second mangling unresolved, esc491):
`bool g_fe_463D49` (widgets/postevent.cpp) vs `char` (posteventpage.h); `int g_laneKeys[128][2]` (trafficsystem.cpp:704) vs
`SLaneKey g_laneKeys[128]` (fxtypes.h); `bool *g_carUnlocked` (C_vt_003ABEE4) vs `char g_carUnlocked[67]`;
`CEntityTable g_carMgr` (crashprops) vs `CCarMgr g_carMgr`.

## esc692: forwarder cuts, callback tables, ICF (2026-11-17)

- A register loser whose direct callers are few plain frames: wrap those callers' calls in `static __forceinline`
  helpers before scanning the aligned ancestors (Func_D4700: one edit fixed 14 hubscan culprits, +3; keyboard +5).
- Callback tables must be defined in src/ (src/cg1/render2d/drawtables.cpp, +4): an `extern`-only table is a zero
  stand-in in ltcgfull, and `address_taken()` misses .rdata/.data dwords (sections flagged executable;
  `B3_LTCGFULL_DATAREFS=1` opts in).
- `B3_LTCGFULL_ICF=1` = `/OPT:ICF` (the game folded twin handlers 0x6E730 / 0x6EEE0): +3 -2, opt-in.
- (esc693) The native-reference object also takes the address of D3D globals the game's native code (RenderWare)
  references (D3D__DirtyFlags, D3D__RenderState, D3D__TextureState: +4); never a global without native references
  (D3D__pDevice lost 3). ltcg-matching.md "esc693: native references to D3D globals; decorated names for nativerefs; CONV_STACK pins on roots (2026-11-17)".
- (esc694) main must be referenced as the native CRT references it, or LTCG treats it as called-aligned and the
  aligned entries below it are wrong: `B3_LTCGFULL_NATIVE_CALLED=1` (3357 vs the default 3351; +12 -2, opt-in until
  0x1C8C10 / 0x1AA990 are fixed; build/esc694_ltcgfull_libs_main.json). ltcg-matching.md "esc694: one view per game object, real types, stdcall members; main must be referenced; fullwhy.py (2026-11-17)".
- (esc695) main is referenced by default: baseline build/esc695_ltcgfull_libs.json (3358); earlier jsons made
  without `B3_LTCGFULL_NATIVE_CALLED=1` are another baseline. 0x1AA990 EntityMgr_Release (lowprio) matched only in
  the old link (pads for ResetLighting's CONV_ALIGN_NEED). W-function call-site rule: ltcg-matching.md "esc695".
- (esc696) `--order addr` is +7/-2 against path order (3366 vs 3361, build/esc696_ltcgfull_libs_addr.json): alignment
  pads follow object order. 0x76010 / 0x8A730 (frontend/screens) decide whether it can become the default.
- (esc697) Default order is now `addr`: baseline build/esc697_ltcgfull_libs.json (3366); path order
  build/esc696_ltcgfull_libs.json (3361). Not proven to be the game's link order (ltcg-matching.md "esc697", rule 2).
- (esc698) Address order stays the default (the game scan and the .CRT$XCU table support it); baseline
  build/esc698_ltcgfull_libs.json (3369). `--order file:config/ltcgfull_order.txt` is an opt-in experiment.
- (w5d) config/ltcgfull_native_pins.cpp pins library-internal conventions the game's native callers fix (D3D::MakeRequestedSpace 0x3518E0 stays stdcall with two pushes): RenderBloom 1211 -> 969, CompositeView 1204 -> 1028, DrawLightTrails 651 -> 461, count unchanged (3373). `$B3_LTCGFULL_LINKFLAGS` adds link flags for experiments. RenderBloom's remaining gap: the game calls D3DDevice_End at all three sites where ours inlines it (a per-site inliner decision; global -inlT <= 52 fixes it but loses 200+), SetRenderTargetFast's EBX param lost through 0x1AE6F0's CVec4 (docs/research/batches/w5d.md).
- Details: ltcg-matching.md "esc692: one cut inside the hub's forwarder; unread params as one-member PODs; the 2D callback tables; dead-asm stack pins (2026-11-17)".
- (f41a) A link-only 4-byte frame pad can be a NONMATCHING callee draft's CVec2 (0x195DD0 -> caller 0x194EE0 17 -> 0
  with an unaligned 2-float struct); 0x214B0's eager `add esp` needs both D3DDevice_Clear and DrawFontString among its
  callees; D3D::BlockOnTime's all-stack convention is not caused by the dead library callers `/OPT:NOREF` keeps;
  0x115C0 / 0x11610 "ambiguous" was the annotation name. ltcg-matching.md "f41a: a callee draft's CVec2 pads its
  caller in the whole-program link (2026-11-27)".

## f41b: library functions by their library names; what flips D3D::BlockOnTime (2026-11-27)

Snapshot build/ltcgfull_f41 (3533). Report: docs/research/batches/f41b.md. Scratch tools: build/agent_f41b/.

- **A CIL-library function called under a stand-in name is an opaque cdecl call in the whole-program link.**
  `void D3D_DestroyResource(D3DResource *)` (batch2d.cpp, carmeshdraw.cpp, lensflare.cpp) is unresolved there:
  `push eax; call; add esp,4` where the game has `call 0x34C750` with the resource in EDI. Declared by the library
  name, `namespace D3D { void __stdcall DestroyResource(D3DResource *res); }`
  (`?DestroyResource@D3D@@YGXPAUD3DResource@@@Z`, d3d8ltcg:resource.obj), the call binds to the library's CIL
  function and gets its LTCG convention: Present2D 0x1C6B30 link 46 -> 0 (relink f41b_r2, 0 lost), and the same
  edit in a scratch copy of carmeshdraw.cpp gives ResetBlurDeviceState 0x31800 (relink f41b_r3). The harness stand-in
  takes the same name. Check: build/agent_f41b/unreslib.py lists unresolved function symbols of link.log whose
  symbols.csv address lies in the D3D / XGRPH sections (1 row left: D3D_DestroyResource from render/).
- **The convroots `ebx(fwd ..CgsIDToString)` roots are a tool artefact.** CgsIDToString 0x1AECC0 reads EBX after
  `call __aulldvrm` 0x24B1E0, which returns the remainder's high half there. In our link the helper is unresolved
  (0x10000000), so convprobe sees EBX read before any write and reports an EBX parameter, and every forwarder above
  it (GetTrackPath 0x1574F0, CTrackAudio::Func_1513E0, CgsIDToTrimmedString 0x1AED30) inherits it. All four score 0
  against the game. convroots.py should treat `__aulldvrm` / `__alldvrm` as writing EBX (merge item).
- **ICF-only rows**: 0x6E730, 0x6EEE0 (esc692) and InstallRwFileSystem 0x1B3190 (DvdFGets / DvdFFlush both fold
  into the game's 0x24B90 `xor eax,eax; ret`) agree instruction for instruction; only `B3_LTCGFULL_ICF=1` matches
  them. 0x7A030 is a scorer artefact: the loop end `&g_fe_4D4960[2]` is g_onlineSetup's address 0x4D4968 in the
  game and lands on g_fe_570D40 in our data layout.
- **D3D::BlockOnTime 0x351770 (time in EAX in the game, both arguments pushed in our link; root of
  CPackedTexture::Unfixup 0x1C8DA0, CreateTiledSurface 0x3D500, CreateShape 0x3BFB0 through D3D::BlockOnResource
  0x351B50 ECX vs EAX) depends on which library members the link pulls.** BlockOnTime -> SetFence 0x351490 ->
  MakeRequestedSpace 0x3518E0 -> BlockOnTime is a recursive cycle (R1: one member keeps the declared convention).
  Sublinks of cg1__movie__movie_003.obj + the CIL libraries (build/agent_f41b/sub.py; ebxhunt's sublinks carry no
  d3d8ltcg.lib):
  - no native objects: BlockOnTime takes EAX, MakeRequestedSpace stays stdcall, Unfixup scores 0: the game's state,
    with no pin at all;
  - nativerefs.obj present: BlockOnTime stdcall, Unfixup 2. Each of the 60 table rows alone leaves the game's state
    except `_D3DDevice_Swap@4`, `_XGSetTextureHeader@36` and `_XGSetPaletteHeader@12`: the rows that pull library
    members the sublink does not otherwise have (present.obj / pshader.obj / shadersnapshot.obj; xgraphicsltcg
    header.obj). A member that has nothing to do with BlockOnTime (header.obj) flips it, so the cause is the
    module set or order LTCG walks, not a caller of the cycle;
  - with Swap referenced and no pin, MakeRequestedSpace turns custom (first size in EAX): w5d's pin
    (config/ltcgfull_native_pins.cpp) repairs a symptom of the same flip;
  - did not restore the game's state with Swap referenced: the native object first / before the libraries, the
    libraries first on the command line, the table reversed (the member order in the image does change: it follows
    the order of first references), a pin on D3D::SetFence, a CIL root calling D3DDevice_BeginPush before or after
    the libraries.
  The game's member order by address is clear, resource, d3dbase, .., drawprim, present, texture, pusher,
  dxgcreate, .., state, .., lazy. Next step: extract d3d8ltcg.lib's members and link them as explicit objects in
  that order (tools/relink.py link line), then drop the MakeRequestedSpace pin; expected to move 0x1C8DA0, 0x3D500,
  0x3BFB0 and the D3D section's size together.

## f41c: library names in render/, and what does not explain the mod/ref class (2026-11-27)

Snapshot build/ltcgfull_f41 + HEAD's f41a / f41b files (null relink f41c_null2). Report: docs/research/batches/f41c.md.

- **D3D::DestroyResource in render/ (landed).** f41b's rule applied to src/render/carmeshdraw.cpp and
  src/render/lensflare.cpp: ResetBlurDeviceState 0x31800 link 69 -> 0 (relink f41c_r1 vs f41c_null2: +0x31800, 0
  lost; f41b_r3's -0x1B64E0 did not happen with both render files in). A harness that links d3d8ltcg.lib
  (`HARNESS-LINK: d3d8ltcg.lib`) must DROP its stand-in for the function: with the library name the stand-in is a
  duplicate definition (LNK1169), and the real body gives the same score (radialblur 23/28, render/lensflare 5/11, 0
  changed).
- **Other stand-in names still unresolved in the link** (list: `grep "unresolved external symbol" link.log`, the
  `@@Y` rows): `D3D_SetVSConstNotInlineFast` 0x34F9A0 = `@D3DDevice_SetVertexShaderConstantNotInlineFast@12`
  (batch2d.cpp x3, fe3d.cpp, render/hudboostbar.cpp; fastcall on both sides, every caller that harness-matches
  also link-matches, so no MATCH to gain: tidy-up only), `SetScreenSpaceOffsetCall` 0x34E4E0 (viewrender.cpp
  RenderEnvCube, NONMATCHING), `Vec4LengthPlain` / `Vec4NegPlain` 0x13C10 (camera/blendcamera.cpp CFlowTimer::Update,
  NONMATCHING: the real CVec4::Length exists, the stand-in name hides it in the link).
- **Mod/ref class (0x15BEF0 Retarget after 0x13E50, 0x74C60 after 0x158920): three more refutations.**
  (1) Store-to-load forwarding across the visible call is by type class, not by spelling: the m_68 read as
  `*(unsigned *)&c->m_68`, the store as `*(void **)&c->m_68 = (void *)slot` or as a 4-byte struct assignment all keep
  `slot` cached in EBX (45 / 45 / 48); only a float-typed store (`movss`) breaks the forwarding and gives the game's
  re-read (34, wrong store instruction). So no integer spelling of the store or the load explains the re-read.
  (2) CQuatPos::ToMatrix as an `extern inline` COMDAT defined in BOTH app/mathcopies and camera/flyaroundcamera (the caller's own
  copy discarded by the linker): still cached (45). src/app/mathcopies.cpp's own header says 0x13B80-0x13EB0 are header
  inlines placed at the head of the first module, so 0x13E50 probably is one, but a duplicate COMDAT does not hide
  its summary. (3) g4's seven callee forms stand. Open: only a call the link cannot see reproduces it.
- **0x14170 DrawDebugString pad:** `CONV_ALIGN16_OBJ()` (a dead CVec4) in the function gives `and esp,-16` (link
  6 -> 31): esc651's "dead CVec4 switches alignment mode off" does not apply here. Reading of the game: the only
  caller 0x14470 has an `and esp,-16` frame whose 16-aligned object is the live colour (four floats at [esp]), and
  DrawFontString 0x1C1250 is an aligned-entry EBP frame (CVec2 locals); the game's DrawDebugString is simply not in
  alignment mode (no pad, DrawFontString entered 0 mod 8), ours inherits alignment mode from 0x14470.

## f41d: the CIL module order decides D3D::BlockOnTime; library members as explicit link inputs (2026-11-27)

Snapshot build/ltcgfull_f41 (3533). Report: docs/research/batches/f41d.md. Scratch: build/agent_f41d/ (sub.py =
sublink with explicit members, runb.py = parallel variants, cyc.py = the cycle's entry shapes, libcalls.py =
library functions a sublink's game code calls, mkrefs.py = nativerefs subsets).

- **Rule: D3D::BlockOnTime 0x351770 has the game's convention (time in EAX, `ret 4`; MakeRequestedSpace 0x3518E0
  stdcall `ret 8` with NO pin) exactly when d3d8ltcg's `globals.obj` is the last CIL module of the link that
  matters.** A game object, xgraphicsltcg `header.obj` or `xgmath.obj` after it gives the other state (BlockOnTime
  stdcall `ret 8`; MakeRequestedSpace first size in EAX unless pinned). The order of the modules in front of
  globals.obj is neutral. The linker appends library members in the order it pulls them, so with the libraries on
  the line the module order followed the order of first references: that is all of f41b's "member set" effect.
- Evidence, sublinks of cg1__movie__movie_003.obj + all 60 nativerefs rows, no pin (G = the 28 d3d8ltcg code
  members; good = the game's state):

  | link inputs after the game object | state |
  |---|---|
  | libraries only, nativerefs (f41b's case; pulled: .., globals, .., header) | bad |
  | libraries only, no native object (no header.obj pulled) | good |
  | G explicit in the game's address order, header pulled from the library (lands after globals) | bad |
  | G + header explicit, globals pulled (lands last): game order / alphabetical / reversed / our old pull order / members in front of the game object | good (5 of 5) |
  | G, header, xgmath explicit, globals pulled | good |
  | G, header, globals explicit in that order (t2) | good |
  | globals, G, header (t3) / G, globals, header (t4) / G, header, globals, xgmath (t8) | bad |
  | G without enum, header, globals, enum (t10: a d3d8ltcg member after globals) | good |
  | G, header, globals explicit, then the GAME object (t13) | bad |
  | globals.obj as the very last line of link.rsp, members pulled from the libraries (pulled members land after every command-line input) | bad |

  Each of render/carmeshdraw, render_004, render_010, render/shapeparticles, water, shadow alone turned the "G + header
  explicit" sublink bad: they call `_XGMatrixMultiply@12` / `_XGMatrixRotationAxis@12` out of line (libcalls.py),
  which pulls xgmath.obj after globals.obj. That is why the first full relink with 29 explicit members changed
  nothing, and why the nativerefs rows `_XGSetTextureHeader@36` / `_XGSetPaletteHeader@12` (header.obj) and
  `_D3DDevice_Swap@4` (present.obj -> texture -> header) each flipped f41b's sublink.
- The game agrees with the rule as far as its image shows: D3D__TextureState 0x35D498 / D3D__DirtyFlags 0x35FB50
  (globals.obj) are the end of the D3D section, after every d3d8ltcg code member. The mechanism inside the
  compiler (which member of the BlockOnTime -> SetFence 0x351490 -> MakeRequestedSpace cycle keeps the declared
  convention) was not opened further; the good state is the one where MakeRequestedSpace is the member that stays
  declared, the bad one where BlockOnTime is.
- **Recipe (`B3_LTCGFULL_LIB_MEMBERS=1`, the default since 2026-11-27 with baseline build/ltcgfull_f42 = 3542 on a
  clean HEAD; `=0` = the old recipe; tools/libmembers.py, config/ltcgfull_lib_members.txt).** The
  members the game's image holds (28 d3d8ltcg code members in the game's address order: clear, resource, d3dbase,
  pshader, vshader, surface, buffer, drawprim, present, texture, pusher, d3ddev, floatmath, pixeljar, math,
  dxgcreate, state, mp*, lazy, shadersnapshot, pushres, debug, combiner, enum; xgraphicsltcg header), xgmath, then
  globals.obj last, are extracted with `lib /extract` (cache build/libmembers/) and written into link.rsp as one
  block in front of `d3d8ltcg.lib`; the libraries stay on the line. ltcgfull.py warns when the map still shows a
  member pulled from a library (`python tools/libmembers.py --pulled <dir>`): add it to the list before
  globals.obj. tools/relink.py applies the same switch to a snapshot (`=0` removes the block), and
  `B3_LTCGFULL_NATIVE_PINS=0` drops nativepins.obj there.
- Results. Relinks of build/ltcgfull_f41 against a null relink made alongside (3535 with the tree's annotations):
  f41d_final (recipe) +0x1C8DA0 CPackedTexture::Unfixup, +0x3BFB0 CreateShape, +0x3D500 CreateTiledSurface, 0
  lost; f41d_final_nopin (recipe, no MakeRequestedSpace pin) the same +3, 0 lost: w5d's pin is no longer needed.
  Wrong variants: 29 members without xgmath = 0 gained (xgmath pulled last); globals explicit in front of the
  xgraphics members and no pin = -0x3DA90 (MakeRequestedSpace takes EAX). Full run build/ltcgfull_f41d on the
  tree of 2026-11-27 (f41a / f41b landed, f41c's radialblur edit in the tree): 3541, against
  build/f41_ltcgfull_libs.json +8 (0x115C0, 0x11610, 0x194EE0 = f41a; 0x1C6B30 = f41b; 0x31800 = f41c; 0x1C8DA0,
  0x3BFB0, 0x3D500 = the recipe), 0 lost. Control: the same objects relinked with the old recipe
  (`B3_LTCGFULL_LIB_MEMBERS=0 relink.py f41d_ctl --dir build/ltcgfull_f41d`) 3538: exactly those three, 0 gained.
  Baselines: build/f41d_ltcgfull_libs_members.json (recipe, 3541), build/f41d_ltcgfull_libs.json (old recipe on
  the same objects, 3538).
- **convroots.py: callee-saved inputs hidden by an unresolved leaf.** A function whose convention differs from the
  game's only by extra EBX/ESI/EDI/EBP inputs is counted as same when the game function (or a source function it
  calls, 3 levels) calls a LEAF outside our source that writes that register without pushing it: `__aulldvrm`
  0x24B1E0 returns in EBX, and in our link the call goes to the image base. On build/ltcgfull_f41: 40 functions
  (CgsIDToString 0x1AECC0 and every forwarder: GetTrackPath 0x1574F0, 0x1513E0, CgsIDToTrimmedString 0x1AED30,
  GetVehicleClass 0x157300, ..); convroots reports 3 roots where it reported the EBX family before. The CRT's SEH
  prolog helpers (0x243215: they push EBX/EBP for their caller) are excluded by the "never pushes it" test.

## f41e: the NEED marker belongs in the function the game's callers pad for, not in a callee stand-in (2026-11-27)

Snapshot build/ltcgfull_f41 + HEAD's f41a / f41b / f41c files (null relink f41e_null: 3,538, gained 5, lost 0).
Report: docs/research/batches/f41e.md. Scratch: build/agent_f41e/.

- **Rule (0xD1440 CB3MessageBoxComponent::Release, link 19 -> MATCH).** The game pushes EDI at entry, before the
  first `call 0x1C68C0`, where our link pushed it three calls later (shrink-wrapped): with `push ebx; push esi;
  push edi` the three one-argument calls to CFeTexDict::Free are entered 8-aligned, so the early push is the pad of
  an aligned-entry NEED function. The harness reproduced it since esc160 with `ALIGN_NEED()` in the driver's Free
  stand-in, which esc676 already flagged UNBACKED (the game's 0x1C68C0 has no aligned frame and an early `pop esi`).
  Two relinks decide which function holds the deleted aligned object:
  - f41e_r1, `CONV_ALIGN_NEED()` in the real CFeTexDict::Free (batch2d.cpp): +0xD1440, but 15 lost (Free
    itself: its `pop esi` moves to the two exits; 14 callers, among them the game's MIS callers 0x561A0, 0xA8D70,
    0xBBB10, 0xC2ED0, which now pad). Free is not W.
  - f41e_r2 / r3, `CONV_ALIGN_NEED()` in Release itself: +0xD1440, 0 lost. Evidence on the game side:
    `alignscan.py 0xD1440 --callers`: all 29 calling functions enter Release 8-aligned and 8 of them pad for it
    (0x64580, 0x68980, 0x70400, 0x70ED0, 0x7B8D0, 0x7CD40, 0x7E0D0, 0x7F040); 0xED140, the sibling with the same
    Free calls and no padding callers, pushes EDI late in the game.
  The harness stand-in's `ALIGN_NEED()` is gone (harness 8/13, 0 changed). General form: when a harness MATCH needs
  an UNBACKED `ALIGN_NEED()` in a callee stand-in (`tools/alignneed.py`) and the game's callers of the TARGET pad
  for it, the dead aligned object is the target's own: `CONV_ALIGN_NEED()` in the src function (R7b recipe 4), and
  the stand-in marker goes. A relink that puts the marker in the real callee shows the cost of the wrong choice.
  Cross-check of the 44 UNBACKED stand-ins against the gap list (build/agent_f41e/cross.py): 0xD1440 was the only
  harness-MATCH / link-differs function of that kind (0x1A99F0, 0x1AABD0, 0x1AA990 in world/entitymgr and 0x2AEA0
  are other classes: 0x2AEA0 is two adjacent loads in the other order).
- **relink.py --score with a scratch path:** a `--replace build/..scratch.cpp=<obj>` run counts the scratch file's
  functions as an extra TU, so the `matched A -> B` totals are inflated (3538 -> 3552 with 1 gained / 15 lost);
  only the gained / lost lists are right. The final relink used the real src path (3538 -> 3539).
- **BuildLangDir 0x1CC130 (root of 0x14B600), still 22.** New refutations (build/agent_f41e/mk.py, tags e1-e3, d1,
  d2, g1, g2, s1, v1): the copy loop written out with the game's three values (offset first / pointer first / a
  biased destination pointer) 26 / 22 / 22, same registers; two more declaration orders 22 / 23; the digit written
  into the index parameter itself (`Hex(name[at], &a)`, the else arm gone) 96-97: the parameter is loaded into DL
  at entry; the index as a one-byte struct by value 62 (still enregistered, MakeSoundPath unchanged). A 4-minute
  permuter run (6,305 variants) found only a `volatile` constant form (14, not usable). What the game's code says:
  the index parameter is never enregistered (two separate reads of its home: `movzx edi, byte [esp+0x14]` at entry,
  `mov dl, [esp+0x14]` in the invalid-digit arm) and no non-volatile spelling keeps it in memory; the copy loop's
  values take difference EAX / pointer ECX / byte BL, i.e. the byte is the last of the three to get a register,
  where every build of ours gives the byte AL first (35 of the game's 55 inline strcpy loops are pointer EAX / byte
  CL / difference EDX: build/agent_f41e/scpy.py). name's ESI follows from that: it arrives directly in whichever
  callee-saved register the body never writes.
- **0x74C60 Slot0 (mod/ref class):** IsRegionAvailable 0x158920 has three game call sites, all in this TU (the
  other two in the source are under `#if 0`); the callee tree's only calls outside our source are the compiler
  helpers `__allmul` 0x244750 (CgsIDFromString) and `__aulldvrm` (CgsIDToString), unresolved in our link and native
  in the game: not a visible difference. No experiment run.
- **0x9F790 OnPlayerName (lowprio):** ours `sub esp,0x104`, the game `sub esp,0x100`: ours is in alignment mode.
  The function is only address-taken (CB3OnlineLobbyPage::Open 0x9EA20 and COnlineScreen3ABDF4::Open 0xA6EE0, both
  MATCH in the link); the game's copy calls Utf8ToUnicode and Func_C1ED0 misaligned. Lead: esc160's ALIGN_TAKE (an
  address taken in aligned code), i.e. the alignment context of one of the two Open functions.

## f42m: virtual roots are visited in the wrong order (0x8A730), an alias of a g_soundMgr field (0x74C60) (2026-11-28)

Snapshot build/ltcgfull_f42 + HEAD copies of the 32 changed src TUs and of the two target TUs (null relink
f42m_null). Report: docs/research/batches/f42m.md. Scratch: build/agent_f42m/ (relink.sh, v/, t/). Nothing landed.

- **UpdateOnlineScreen 0x8A730 (harness MATCH, link 80: an `and esp,-8; push ecx` provider frame only in ours).**
  Its two callers are virtuals with no direct caller: C_vt_003ABEA4::Slot0 0x88CC0 (plain, `push edi; call`) and
  COnlineScreen3ABF84::Slot0 0x96A90 (the game's `and esp,-8` provider). Eight relinks against f42m_null:
  - the marker in the target (`CONV_ALIGN_NEED()`, f41e's placement), `CONV_ALIGN_OBJ()` in 0x96A90's esc682
    wrapper, or 0x96A90 calling it directly: 0x8A730 stays 80 (the direct call also loses 24: WStrFormat
    0x1B2FF0's EBX, esc682);
  - `CONV_ALIGN_NEED()` in 0x88CC0, or in a forceinline wrapper around its call: 0x8A730 MATCH, 0x88CC0 0 -> 30
    (it takes the frame). Zero-sum: the first function on the path that is not entered aligned realigns;
  - **no source change**, one extra object linked right after the first object, whose exported function calls
    `s->COnlineScreen3ABF84::Slot0()` (build/agent_f42m/v/root_r9.cpp, relink f42m_r11): 0x8A730 MATCH, 0x88CC0
    and 0x96A90 still MATCH, 0 lost (the link-order flipper SetupMultiRace 0x5F4A0 is gained too).
  So esc698's first-visitor rule decides here, and the game's first visitor of 0x8A730 was the aligned 0x96A90,
  although 0x88CC0 has the lower address. In ltcgfull every virtual is kept by an /EXPORT and is a root in link
  order; in the game a virtual is reached through its vtable's references. Recipe lead: give the walk the game's
  order for such pairs (an early object that references the provider first, generated from a config list like
  config/ltcgfull_native_refs.txt, or real vtable references from the constructors), then re-check the esc568 /
  esc682 wrappers: each of them hides the same kind of wrong first visitor (the game calls those paths directly
  from aligned code and keeps the register; with the early root and no wrapper WStrFormat's EBX is still lost,
  f42m_r10, so WStrFormat's own first visitor is another such pair).
- **C_vt_003AC0D8::Slot0 0x74C60 (harness MATCH, link 85).** Two independent differences.
  - `mov [edi+0xc],ebx` three rows late: our link hoists the `g_fe_411BE4` load above the member store. The TU
    declares the music mode as `extern int g_fe_411BE4` (0x411BE4 = g_soundMgr+0x68D4); in the link that alias is
    its own object and nothing escapes it, while the game's field belongs to an object whose address is taken
    everywhere (the harness driver escapes the alias by hand, esc326). Read through g_soundMgr
    (`*(int *)((char *)&g_soundMgr + 0x68D4)`; +0x6905 for g_fe_411C15) the store is in the game's place: 85 -> 77
    (relink f42m_r1). Held back: no MATCH gained, and the relink flipped CXNetLink::UpdateUsers 0x1B64E0. The
    faithful form is two CSoundMgr members in include/audio/soundmgr.h (m_pad63A8 split at +0x68D4 / +0x6905).
  - the game re-reads `m_08` after the IsRegionAvailable 0x158920 loops (`cmp esi,[edi+8]`), ours keeps it in
    EBX. The callee tree is the game's code (scores 0 / 6 address-only), so the same compiler must have seen a
    writing callee there. Micro-tests (build/agent_f42m/t/) rule out: writes to own locals through a sub-callee's
    pointer parameter, `__aulldvrm` (unresolved or native), another call site with a global or unknown buffer
    (also relink f42m_r2 with the real CgsIDToString), definition order, COMDAT at any level, an unused
    pointer-to-local parameter (LTCG drops the argument and the caller's store). Open.

## f42o: the game's root order is neither address order nor its reverse; an opt-in root-order object (2026-11-28)

Snapshot build/ltcgfull_f42 + HEAD copies of 38 src TUs (null relink f42o_null). Report:
docs/research/batches/f42o.md. Scratch: build/agent_f42o/ (toy/ = the walk toys, models.py = order models on the
game's call graph, relink.sh, list_*.txt). Tool: tools/rootorder.py, config/ltcgfull_root_order.txt.

- **What moves a root (toys, build/agent_f42o/toy; C = provider-capable callee, PA = `and esp` provider, U = plain
  virtual; verdict = C realigns or not).** Only the position of the function's DEFINITION and a real call edge:

  | toy | variation | result |
  |---|---|---|
  | b1 / b2 | objects ku,ka / ka,ku | the earlier definition visits first (esc698) |
  | m1-m5 | the constructors (first vtable reference) in an object in front, behind, in either order, reached from an exported entry point | no effect: a virtual is a root at its definition |
  | i1-i5, i3a-e | U defined in the class body (COMDAT): one copy, two copies, copies in front of and behind PA's object | the FIRST object that emits the copy holds it, for the layout and for the walk alike; inside its object the inline copy is laid out and visited in front of the non-inline functions |
  | q1-q8 | PA calls the base's virtual with a qualified call (0x96A90 expands 0x88CC0's body in the game), base in the vtable only, exported, or both; base defined in the class body | no effect: an address-taken function is a root at its own position although it is called (esc698's v4b holds for vtables too) |
  | r1 / r4 | an object in front whose function reaches PA through a linker `/alternatename` (compiled /GL or native) | no effect: no call edge in the compiler's graph |
  | r2 / r3 | an object in front that calls PA through a FAKE class of the same name (same decorated name) | PA visits first (r2); behind U's object it does not (r3) |

  So layout order and walk order cannot be told apart by anything a source file does: every lever tested moves
  both or neither.
- **The game contradicts address order in three places and reversed order in two** (models.py: preorder walk of
  the game's direct call graph, roots = functions without a direct caller; callees that trust their entry
  (alignscan: no `and esp`, mode ALIGNED, >= 4 call sites that need alignment) and are first reached along a chain
  with no realigning function although another caller's chain realigns):

  | order | contradictions | decided right |
  |---|---|---|
  | address | 0x61FC0 (first chain 0x24BB0 -> 0x26D30, a misaligned call; realigning callers 0x23BD0 0x26050 0x26C20 0x76270), 0x8A730 (0x88CC0; 0x96A90), 0xAA2F0 (0xA9A90, a misaligned call; 0xAA4D0 `and esp,-16`) | 8 |
  | reversed address | 0x95430, 0x141D20 | 9 |

  In all three address-order cases the realigning caller lies BEHIND the plain one. No whole-program order of
  the surviving functions reproduces the image, so the original walk had visitors the image no longer shows
  (functions the link removed, or calls that were folded away after the walk), or the per-callee test is finer
  than esc698's toy rule. Not resolved; the three are facts to reproduce, not a model.
- **Recipe (opt-in): `B3_LTCGFULL_ROOT_ORDER=1` (or a list file) for tools/ltcgfull.py and tools/relink.py.**
  tools/rootorder.py writes one /GL object, linked as the SECOND object, whose exported function calls the
  functions of config/ltcgfull_root_order.txt in file order. The object knows them by decorated name only, taken
  from the first link's map, and declares each again in a fake class of the same name (a small decorated-name
  reader: members, statics, free functions, scalars / pointers / references, back references; class values,
  enums, nested scopes and special members are reported and skipped). `python tools/rootorder.py --candidates`
  lists the game's contradictions above as leads (build/reports/rootorder.tsv). Relinks against f42o_null:

  | relink | list | gained | lost |
  |---|---|---|---|
  | f42o_r1 | 0x96A90, object first on the line | 0x8A730 | 0x1B64E0 (lowprio flipper: one `mov` swapped) |
  | f42o_r2 / r4 / r5 | 0x96A90, object second (with a data symbol / without / without `inline_depth(0)`) | 0x8A730 | 0x1B64E0 |
  | f42o_r3 | 0x96A90, 0xAA4D0, 0x26050 (all three candidates) | 0x8A730 | 0x1B64E0 (the two extra rows are neutral: 0xAA2F0 and 0x61FC0 already match) |
  | f42o_ctl | 0x11000 only (the object present, no order change) | 0 | 0 |
  | f42o_rw1 | 0x1B2FF0, 0x96A90 + 0x96A90 calling UpdateOnlineScreen without esc682's BoardUpdate wrapper | 0x8A730 | 23 (WStrFormat 0x1B2FF0's EBX and its callers, as f42m_r10) |

  The control shows the flip of CXNetLink::UpdateUsers 0x1B64E0 comes from the changed walk, not from the extra
  object; f42m_r11's hand-written root (real headers) gained the other flipper 0x5F4A0 instead. Both are
  load-order ties (esc593). esc682's wrapper is NOT a first-visitor patch: with WStrFormat visited first from
  the unaligned root object and no wrapper, the same 23 functions are lost, so the wrappers stay.
- **Full run** (clean HEAD 2c7f779e in the junction-free worktree, `B3_SRC_ROOT`, about 6 minutes at --jobs 8):
  build/ltcgfull_f42o with the recipe 3551 / 4253; the same objects relinked with `B3_LTCGFULL_ROOT_ORDER=0`
  (f42o_full_ctl) 3550: exactly -0x8A730; a null relink of the run 0 / 0. 0x1B64E0 does not move there, so
  the flip is a property of the f42 snapshot's relinks. Baselines build/f42o_ltcgfull_rootorder.json (3551) and
  build/f42o_ltcgfull.json (3550). The switch stays opt-in: the list is a set of first-visitor facts, not a
  model of the original link.
- **g_soundMgr.m_musicMode (+0x68D4, 0x411BE4) and m_6905 (+0x6905, 0x411C15)** replace the externs g_fe_411BE4 /
  g_fe_411C15 in screens/worldmap.cpp and screens/carselect.cpp (f42m's merge item 1): C_vt_003AC0D8::Slot0 0x74C60
  link 85 -> 77, harness MATCH kept. In the harness the driver backs g_soundMgr with raw storage through
  /alternatename; the escape array must name `&g_soundMgr` itself (the storage alone: 0 -> 8, the m_0C store
  late again, because the alias target is another object for LTCG). Relinks: f42 snapshot, AC0D8 alone in the
  raw-offset form (f42o_t2a) 0 / 0; both TUs in the member form (f42o_t2b) 0 gained, -0x1B64E0 (the flipper);
  the same two TUs on the clean full run's objects (f42o_t2full, default recipe, base build/f42o_ltcgfull.json)
  0 / 0. So the flipper's move is again snapshot-specific.

## f43f: a compare three rows early in the game = the stores behind it belong to both arms (2026-11-28)

Batch report: docs/research/batches/f43f.md. Base build/ltcgfull_f42o (`B3_LTCGFULL_ROOT_ORDER=1`), null
build/relink/f43f_null (HEAD 8c87a727's copies of the 22 src TUs changed since 2c7f779e: 3948, +0x163A90 /
-0x160080 against the snapshot, f43c's open cameratuning pair).

- **Evidence.** C_vt_003AC06C::Slot0 0x871D0 and C_vt_003ABEFC::Slot0 0x787C0 (harness MATCH since f43d) scored
  8 each in the link: the game emits `cmp [ebx+4],esi` (the `step == 3` test of the close arm), then `xorps`, the
  four leave stores (g_feScreenPhase, g_feFlag_55927F, g_fe_557A60, g_feScreenTimer), then the `jne`; our link put
  the compare behind the stores. The source had the four stores once, in front of the `if`. The harness moved the
  member load above them (its globals do not escape); the link cannot (a store to an escaped global may write
  `this->step`), so it keeps the compare where the source has it.
- **Fix.** f42l's rule 1 applied to a compare: the four stores are written at the head of EACH arm
  (`if (step == 3) { flag; phase; 557A60; timer; 557A68 = 2; .. } else { the same; 557A68 = 0; .. }`). VC hoists
  the common head of both arms above the `jne`, behind the compare. The hoisted run is not emitted in source
  order: with phase, flag in the arms the byte store came out first (score 6, harness and link alike); with the
  FLAG first in both arms the game's phase, flag. Relink f43f_r2 (the two TUs) against f43f_null: gained
  0x787C0, 0x871D0, lost 0; f43f_r3 (plus the two NONMATCHING edits of this batch) the same.
- **Reading the diff.** A `cmp [this+d],reg` (or `test`) that sits N rows EARLY in the game, in front of a run of
  global stores that ends in its `jcc`, is this case; a store that sits late behind a hoisted load is f42l's or
  f42m's (alias of a field). Here the harness MATCH with the single copy of the stores was luck, and the
  both-arms form matches in the harness too, so the harness check stays meaningful after the fix.
- `tools/fullwhy.py build/relink/f43f_r2`: the non-online front end has three link-only differences left, all
  known: 0x6EEE0 / 0x6E730 (the folded flow twins, f42l) and 0x74C60 (f42m).

## m9l: sehprolg.obj and swizzler.obj, LoadWaterTextures 0x40820 in the default recipe (2026-12-25)

Batch report: docs/research/batches/m9l.md. New baseline build/ltcgfull_i17: 4063 of 4257.

- **Recipe.** `B3_LTCGFULL_LIBCMT` (default 1; 0 = the recipe up to ltcgfull_i16, another baseline) links libcmt's
  sehprolg.obj first and xgraphicsltcg's swizzler.obj in front of globals.obj (config/ltcgfull_lib_members.txt) and
  defines B3_LINK_LIBCMT. The LNK1000 "Internal error during BuildImage" that XGSwizzleRect used to cause was only the
  missing `__SEH_prolog` / `__SEH_epilog`. 0x40820: 418 -> MATCH in the link. relink.py follows the snapshot's setting.
- **False native references.** tools/nativerefs.py no longer counts `.XTLID` (a table of address and id) or unaligned
  dwords in data. Five library functions were wrongly pinned to their declared convention: XGBytesPerPixelFromFormat,
  D3DResource_GetType 0x34C8F0, SwapFlip 0x350DB0, SetRenderState_DoNotCullUncompressed 0x355000,
  CommonSetTextureBumpEnv 0x355700. The game passes each of them a register argument.
- **0x14B600** differed in the link only because its callee BuildLangDir 0x1CC130 had two registers exchanged; the
  match of 0x1CC130 (ltcg-matching: one more use of a pointer inside the loop, by equal arms) cures both.

## b4x: start values of our data, D3D shadow copies, callbacks that close a call cycle (2026-12-25)

- **Static vectors.** (p9x: right bytes, wrong block; new ones are `CVec2 g(a, b)` / `CVec4F g(a, b, c, d)`, see "p9x" below.) `CVec4` has a
  constructor, so `CVec4 g = CVec4(..)` is made by start-up code; where the game has static bytes the
  object is `SVec4Init gData = {..}` behind the macro `((CVec4 &)gData)` (include/core/vec4init.h): 13 objects (g_unitX 0x408F10,
  g_netWorldMargin 0x40A200, g_skidLift 0x3FBD10, kTagOrange 0x416830 ..). `tools/initcheck.py LINKDIR` compares the start value of every
  data object of a finished link with the XBE. Open: 1307 rows STANDIN (globals and tables with no definition in src).
- **Hand-written D3D state copies.** `if (!(dirty & 0x10)) memcpy(shadow, k, n); D3D..NotInlineFast(reg, k, n)` is d3d8ltcg's body of
  `D3DDevice_SetVertexShaderConstant`, `mov [0x3609FC],..; mov [0x360A00],..` that of `Direct3D_SetPushBufferSize`. Write the call:
  LTCG expands it, and the library's own globals are used instead of a second set (0x3AAD0, 0x1C6B30, 0x156400).
- **A callback under its real name can cost matches.** connecting.cpp and online/joingame.cpp store 0xFD710 / 0xFD720. With the real names
  (Func_FD710 / NotifyLobbyEvent) there, 29 session functions lose their register parameters in the link (NetPlayerAddSlot 0x1B7160 takes
  `player` on the stack): each of the two files alone does it. With a second name tied by `#pragma comment(linker, "/alternatename:A=B")`
  (netsession.cpp) LTCG does not see the edge, and the address in the image is the right one (relinks b4x1: 29 lost, b4x2: 0 of them).
  An extra first-visited root (tools/rootorder.py; four functions tried) does not help. tools/undefobj.py leaves aliased names alone.
- **Sublinks.** Such a loss shows in a link of the net, cg1, frontend, gamemodes, assets, app, core and online objects alone (330 objects,
  30 s) with single objects exchanged for the snapshot's: 7 links found the two files.
- **`--name-undefined` is neutral.** A null relink of ltcgfull_i22 with the stub object: 0 gained; lost only 0x6FDA0 and 0x7A1C0, whose
  slots were named the wrong way round in i22 (corrected since). 0x5F4A0 and 0xBA6A0 in b3x's links came from the replaced objects.
- **`cmp reg, imm32` against a data address** is the loop end of the object in FRONT: 0x3EB058 (0x979AE) and 0x3F7368 (0x18BB07) are not
  second names of what starts there. addrcheck.py knows this now.

## b5x: the globals src/ used but never defined (2026-12-25)

- **The list.** `python tools/undefdata.py build/ltcgfull_i23` classes every name the link had to invent: a library, b zero, s written at
  start-up, c scalar, d table, e pointers, f part of / second name of another object, g left on purpose, n no address. 2402 were ours to
  define. `python tools/defdata.py DIR --apply` writes them in ONE block at the END of the owner file (the code above keeps its order),
  with the value from the XBE, and turns the harness's own definition into `extern`. 1480 are written; 0 harness matches lost.
- **Evidence.** A whole-program link of a scratch tree with 1542 of them: 4197 of 4257 (i23: 4192; other agents' new matches are in it).
  tools/initcheck.py on it: 1426 objects hold the game's value (225 before), 335 stand-ins left (1159 before).
- **A linker alias is no way to define an object.** `/alternatename:?g_x@@..=?g_xData@@..` leaves g_x defined by no object file; LTCG then
  takes its loads out of the memory order and keeps them across stores. 195 vectors done that way cost about ten functions (0xBC4F0,
  0xC1630, 0xD2020, 0x103150, 0x12C860 ..). One-object link of 0x103150: alias 51, alias with /EXPORT of either name 51, the macro form
  `((CVec4 &)g_xData)` 4. So: SVec2Init / SVec4Init behind a macro (include/core/vec2init.h, vec4init.h).
- **Start-up values.** About 400 floats in .bss are written by .CRT$XCU code: `StartValue(1.5f)` (include/core/startvalue.h) or the sum over other
  globals, in the order of the game's table. Some .data objects get only ONE field written: `{ StartValue(320.0f), 168.0f }` (0x4053B0).
  Such a sum must not name a global that is itself still undefined, nor one another file sets at start-up: it reads zero.
- **Bounds.** The next known name is not the end of a table: in .rdata each file's header constants (2.2369363, 0.44704, pi/180 ..) follow its
  tables, and other ints or texts follow without a name. config/undefdata_hints.csv holds the counts found by reading the bytes. The
  harness's address map catches a bound that is too long (`new X <- orig A and B`).
- **Names one entry in front of their table**: g_positionPoints 0x3F74F0 (table 0x3F74F4), g_awardRows 0x38915C, g_comboRepeatMsg / Points and
  their Slam twins (five entries in front). Defining them would overlap the object before; they need a new index first.
- **Escapes.** ltcgfull.export_data must treat a new definition as it treated the stand-in: datadefs.block_unexported() leaves out the objects
  only .cpp files declare.

## p2x: where the final link stands (2026-12-26)

Tree: main c60933818. The image is still a hybrid: RenderWare, EA, the start-up code and all data the game was built with come from the XBE as
blobs. Its SHA-1 is not the original's. "Equal" below means tools/finaldiff.py found the same bytes at the function's place in OUR image; that is
a count, not a proof. Everything is measured unless it says *guess*.

### How to repeat it

```sh
python tools/ltcgfull.py                      # with B3_LTCGFULL_OUT=build/ltcgfull_NAME
python tools/finallink.py --snapshot build/ltcgfull_NAME --out build/finallink_NAME --data-at-orig --data-redirect --blob-libs --init-cut 0xA00
python tools/finaldiff.py --dir build/finallink_NAME
```

`--snapshot` links the objects, object order, library members and native references of that finished run, so both links measure the same code.
`--data-redirect` is a measuring aid: it points our code at the original's copy of each object we can name. It shows what would be equal IF
our data lay where the game's lies. It hides wrong placement, it does not repair it.

### Numbers

| run | what changed | equal bytes | equal but for addresses | differ | not emitted |
|---|---|---|---|---|---|
| old | last figures in this file | 1,006 | 1,623 | | |
| p2a | the present ltcgfull recipe (4,246 functions known) | 785 | 3,415 | 38 | 8 |
| p2b | 11 function starts, false blob references dropped, folded names in /ORDER (4,257 functions) | 816 | 3,410 | 21 | 10 |
| p2d | our .rdata at the original address, data blob first behind the import table | 1,424 | 2,802 | 21 | 10 |
| p2f | a float literal goes to the address the game reads that value from | **1,727** (340,224 B) | 2,499 (1,452,302 B) | 21 (32,896 B) | 10 (1,488 B) |

4,226 of 4,257 functions have the game's instructions. 4,250 of 4,257 match in ltcgfull on the same objects.

| what still moves in the 2,499 (p2f) | functions | bytes |
|---|---|---|
| only code addresses (a callee or a library function lies elsewhere) | 1,972 | 1,013,504 |
| .bss objects | 136 | 109,520 |
| const block (0x383000-0x3AA000) | 120 | 114,752 |
| nothing at a relocation (padding or own jump table; not looked into) | 109 | 32,430 |
| .data objects | 45 | 35,504 |
| strings and vtables | 26 | 16,352 |
| float pool | 25 | 26,720 |
| several of these, or other | 66 | 103,520 |

Sections (p2f, size against the original): .text +0x880, XMV +0x88, DSOUND -0x2C, WMADEC 0, XONLINE +0xFC, XNET -0x118, D3D -0x338, XGRPH -0x10,
XPP -0x554, XON_RD +0x58, .XTLID -0x20. DOLBY and .data1 equal. XNET comes before XONLINE in ours, behind it in the game.

### What the numbers mean

- **Function order is solved by /ORDER**: 4,247 of 4,247 emitted functions are in the game's order, 579 of them at the game's address. The drift
  starts at 0x33740 and has 17 steps, all but one (0x68620: 16 bytes of padding) at functions that differ or are missing. Without /ORDER only 2,760 are in order, because 151 of 522
  source files do not define their functions in address order (1,367 functions). .text does not mind; strings, float pool and
  function-local statics follow the source order, so they do.
- **One float value, one address.** The game's functions read 795 float values from .rdata, and each value from exactly one address (7,986 reads):
  597 in the float pool, 186 in the const block, 12 behind the strings. So a literal and a named constant of the same value are one object to the
  code. Of the 186, 77 are the only copy in the block, 37 the last, 17 the first and 55 some copy in between. (q1x: the first function LTCG compiles
  that reads the value decides, [header-constants.md](header-constants.md) "q1x". Three more values, 64, 0.53125 and -8, are read in D3D's part, 0x35BF1C ff.)
- **The const block is mostly one header, repeated.** 108,560 of its 159,744 bytes are the same float runs in about 519 files (2.236936, 0.44704,
  3.28084, .. 22, 27, 36, 0.125, 0.875). The same headers give 13,151 of the 13,958 entries of the initialiser table.
- **Which header constants leave a copy per file** (experiment build/agent_p2x/hc, vc71, /GL): a plain `const float` stays in .rdata once per
  including file if another header variable's start value reads it, or an inline function in the header does, even one nobody calls. One that
  nothing in the header reads leaves nothing; nor do static const, selectany, products, quotients, int or double literals. So the repeated run
  lists the inputs of the header's other constants and inline functions, in definition order.
- **Initialisers.** The game has 13,958 bodies but only 416 different ones (addresses masked). Ours: 76 bodies; 27 equal some body of the game, 16
  the one for the same object. Many of ours fill a table in one body where the game has one per element.
- **EA.** Compiled plain, 449 of 450 functions of src/eaonline equal the XBE outside relocations (90,235 bytes; 0x213280 open on that tree). Not
  in the link yet: tools/finallink.py still uses the extracted b3ea blob.
- **Libraries.** Placed from the real .lib files, but in another member order: XMV has 3 runs of constant shift, WMADEC 5, D3D 9, XPP 33, XNET 37,
  XONLINE 40, DSOUND 73, the .text part 198. All known functions of XMV, WMADEC, D3D and XGRPH are there; the 33 names missing elsewhere are
  mostly second names of folded bodies.

### Functions that differ or are missing (31)

| functions | state | cause |
|---|---|---|
| 0x5C380 0x5CA10 0x5F4A0 0x8A730 0xF2010 0xF31E0 | differ | open in ltcgfull too |
| 0xA66A0 | not emitted | its caller names it `Activate@C_vt_003ABFA4`, the body is `Activate@COnlineScreen3ABFA4` |
| 0x43EC0 0x16C370 0x16C390 | not emitted | the only callers, 0x2C640 and 0x16C4B0, use a second body (DrawRoadStrip in roaddebug.cpp, GetFreeSpace / GetCoverValue in aiavoidance.cpp) |
| 0xFC3D0 0x1A9930 0x1A99F0 | not emitted | constructors; the start-up blob calls the first two, 0x1A9930 the third; they come with item 5 |
| 0x10FC30 0x11A7B0 0x11A7E0 | not emitted | expanded in their callers 0x113960, 0x11ECF0, 0x11FFA0, which therefore differ; found: /ENTRY on our command line, see "p6x" |
| 0x33130 0x33740 0x3C390 0x3D500 0x3D620 0x3D890 0x42BC0 0x1891F0 0x151D0 0x1C9200 0x1C92C0 | differ | found: two unfaithful options of the link, see "p6x". Right in ltcgfull, and still right in a relink of it with /OPT:REF. Defining the RenderWare globals in the blob object instead of through a linker alias changed nothing |
| 0xA59A0 | differs | two addresses of the game (0x56ED58, 0x405660) are one object in ours |

The relink with /OPT:REF alone (tools/relink.py; 4,242 of 4,257 match) no longer emits nine functions: 0xA66A0, the six above that no call
reaches, and 0x1ADA40, which viewrender.cpp calls under the name Mvp_RenderStreamCube_1ADA40, with 0x1AD5E0, which only 0x1ADA40 calls.

**p5x (2026-12-26), items 1 (second names), 8 and 9:** 0xA66A0, 0x43EC0, 0x16C370, 0x16C390, 0x1ADA40 and 0x1AD5E0 are emitted in a relink with
/OPT:REF; only 0xFC3D0, 0x1A9930 and 0x1A99F0 (start-up code calls them) are still missing there. All 342 slots of the screen, widget, camera and
child-group vtables that build/agent_p5x/vtcheck.py can pair have a function with the game's code. 32 texts are const arrays. 0xA59A0: its two objects
are defined as in the game now; whether the final link keeps them apart is not measured. No final link was made. Details: batches/p5x.md.

### Work list, by yield

| # | item | evidence | blocks | first step | one agent, in parallel? |
|---|---|---|---|---|---|
| 1 | Close the 31 functions above | table above; 17 drift steps | their 34,384 B, and the drift of the 1,972 functions that differ only in code addresses | the second names (0xA66A0, 0x43EC0, 0x16C370, 0x16C390); then bisect 0x3D620 (112 B) between relink.py and finallink.py, one input at a time | yes: names, and bisecting, are two jobs |
| 2 | The shared header: constants, inline readers, derived constants | 108,560 B of the const block; 13,151 initialisers, about 420 KB of .text$yc; 52.6 KB table; 52.6 KB .bss | no function's instructions; the largest part of the blobs | **written by p7x** (include/core/consts, config/xcu/header_profiles.csv), **switched on and measured by q1x** (`B3_HEADER_CONSTS=1`, `finallink.py --own-inits`): 12,486 of the 13,958 initialisers come from our objects, no function lost; left are the files' own constants | [header-constants.md](header-constants.md) "Batches": one agent first, then one per folder |
| 3 (mostly done: q4x) | Library placement | the first XAPI function (0x1CF537) lies 0x498 late in p2f; 634 functions use moved addresses in the library part of .text, 208 in the library sections | part of the 1,972 | /ORDER the library members of XMV (3 runs) and D3D (9 runs) as a trial; then why XPP lacks 0x554 B and D3D 0x338 B | yes |
| 4 | Data without an original address | 129 globals (about 14 of them the D3D library's C names) could not be tied to an address, 35 strings are ambiguous; .bss moves in 167 functions, .data in 61 | up to 228 functions | many names carry the address (g_ps3E8288, g_vsDecl38756C): teach tools/finaldata.py to read it; then symbols.csv rows | yes |
| 5 | File-local initialisers | 807 bodies of the game, 16 of our 76 right | the start-up blob; 0xFC3D0, 0x1A9930, 0x1A99F0 | split the table fills into one variable per element, one file at a time | yes, per file |
| 6 | Definition order | 1,367 functions in 151 files (ai/aiplanner 63, gamemodes/crashmode 59, audioengine 58, score 50) | string order (1,050 of 1,334 in order), float pool (346 of 812 in order) | move functions in one file, check with ltcgfull (order can turn register ties) | yes, per file; not while others edit the file |
| 7 | Tables src/ does not define | our objects cover 30 KB of the 160 KB const block and 82 KB of the 371 KB .data; the largest gap in .data is about 82 KB of fonts (0x3C9BB8, 0x3DA2B8, 0x3E3A98) | no function; blob bytes | tools/gentables.py for the fonts | yes |
| 8 | Second names and vtable placeholders | 27 aliases to another src name, 194 traps without an address, 44 vtables with unmapped slots | vtable order (47 of 184 in order), vtable bytes | the list below | yes |
| 9 | Texts the game keeps as `const char x[]` | 36 texts, 31 functions, 178 moved reads; 156 of them the Score.cfg path in 0x190430 (0x3A4990), 7 in 0x17A0F0 (0x3A2E48) | 14 functions | turn the literal into a file-level const array at the game's place in the block | yes, small |
| 10 (done: q4x) | EA objects instead of the b3ea blob | 449 of 450 equal | 90 KB of blob | add the plain objects as a library behind xonlines in tools/finallink.py; `_ProtoPingResponse` must be the function at 0x2268C0 (calls at 0x2225FA, 0x2226F6) | yes |

Items 1, 3 and 4 raise the count of equal functions; 2, 5, 7 and 10 replace blobs. *Guess*: with 1 and 3 done, the 1,972 functions follow without
further work, since nothing else in them moves.

**Second names (item 8).** `Slot0` / `Slot1` / `Release` of C_vt_003AB4B8, 003ABE2C, 003ABEFC, 003ABFFC, 003AC084 = NullFunction 0x20CD0; `Slot0` of
C_vt_003AB498, 003AB528, 003AB548, 003AB568, 003AB580, 003AB5B0 and CB3ChatDisplayComponent = 0x249B0; C_vt_003A9AEC::* = CChildGroup
0x1C8720-0x1C8850; Slot0 of C_vt_003AC084 / 003AC094 = 0x968F0 / 0xAE320; CStatusTable::V00 = 0x22F60; LobbyRequestGetId = DvdFTell 0x1B35F0 (*guess*:
folded in the game, two bodies in the source); CHddFile::Cancel = 0x24B90. Written twice and folded by the linker (the game's address): FlowStepDEnter
0x6C720, RejoinResult 0x6E060, FlowState130_PromptResult2 0x6F0C0, ShowMenuMode2 0x8D490, CRaceTaskBase::Slot6 0x2D300, LengthOf / CrashLengthOf /
ResultLengthOf 0x13C10.

### Repairs in the tools

- tools/finallink.py: `--snapshot`, `--init-cut`, 11 function starts taken from src/ annotations, data pointers and start-up calls of the blobs
  to functions with register arguments dropped (each made LTCG keep the declared convention; the data words that look like 0x300A0, 0x40310,
  0x60EE0 and 0x142910 are in no vtable and taken for plain numbers; `dropped_blob_references` in summary.json lists all 16), folded second
  names in the order file, one run of trap bytes. It also stopped on the MVP's initialiser overlay since esc655; that overlay is off here.
- tools/finaldata.py: float literals by the address the game reads (`float_reads`).
- `--init-cut 0xA00` drops the end of the start-up blob, because our own 76 initialisers stand in front of it. Without it .rdata starts 0x8A0
  bytes late and no data address is right.

## p4x: the EA SDK objects in the place of their blob (2026-12-26)

`python tools/ealink.py` compiles the 26 files of src/eaonline, leaves the SDK's ranges out of the delinked blobs (.text 0x210710-0x2276E9, .rdata
0x36F7E8-0x3710D4, .data 0x3C5DA0-0x3C5ED0, .bss 0x41CD30-0x41D160) and links the objects there (/OPT:REF /OPT:ICF, imagebld, xbe_finalize). No byte
of the image differs and the SHA-1 is the target's. Everything outside those ranges is still the game's own bytes. Work list item 10 above is open only
in tools/finallink.py. What it needs: the objects in address order, and these facts about VC7.1 / Link 7.10 (native objects, /Gy):

1. **Order of functions.** An object's functions stand in source order, except that a function that calls one defined further down in the same file
   is written behind it. So a caller that stands in FRONT of its callee in the game is in another object: SocketLookupPoll 0x214910 / SocketHtonl
   0x214BF0 (dirtynet.cpp split off), NetConnStartup 0x2151D0 and NetConnShutdown 0x215790 / the idle functions 0x215910.. (netconnidle.cpp split off).
2. **Order of data.** Zero data without an initialiser gets the compiler's own order; with `= 0` / `= { 0 }` it stands in definition order
   (build/agent_p4x/bss.py, C and C++ alike). A public C variable without an initialiser is COMMON, not .bss of its object.
3. **Order of strings.** An object's initialised tables stand in front of all its literals, and one function's literals stand in reverse order of
   their first use. That gave the third split (CryptStrCmpI 0x222E60: its table 0x370A78 stands behind cryptarc4's literals).
4. **Traces of removed functions.** /OPT:REF removes a function nobody calls, but its literals stay where the function stood: "EA::CrossGame"
   0x37101C and a run in buddyclient.cpp. BuddyXboxAnnounce and BuddyClientXboxText are reconstructions that only give these literals; their
   bodies are guesses.
5. **Folding (/OPT:ICF).** Two functions fold only if section flags (with the alignment), size and the CheckSum field of the section's aux record
   agree; the compiler writes a CRC-32 there, and a blob with 0 is never folded. WHICH copy keeps the code depends on every other function in the
   link, not on object order alone. The one case is LobbyListTotal, which shares 0x1B35F0 with the game's getters of a field at +0x18: check it in each new
   link.
6. imagebld reads a `default.map` next to the exe and then makes an .XTLID section of its own; name the map otherwise when one is inserted.

**Uncertain owners** (no code refers to them, so the byte order leaves a choice; the image is the same for each): g_acXnHexDigits 0x36FFEC
(dirtynetxbox, dirtynet or netconnxbox), g_aLobbyErr 0x3C5DA8 (any object of 0x2147A0-0x21C3E0), g_aSslUnused 0x41D110 (protossl or eaonline/cryptstrcmp).

## p9x: how far our own data is from the game's order (2026-12-26)

Question: what if the final link placed our .rdata / .data / .bss objects themselves, without the blobs and without `--data-redirect`? Then every
object must stand where the game has it. Tools: `tools/dataaddr.py` (which game address is each of our objects), `tools/datalayout.py` (how far
each file is from the right order), `tools/datafix.py` (rewrites the clear cases). None of them links; they read a finished link.

### The form of a definition decides its block

LTCG puts all `/GL` data into a few blocks. Each block runs through ALL files in link order. Which block an object goes to depends on how it is
written, so **the game's address says how the original line looked**. Measured in small links (build/agent_p9x/exp1.py, exp2.py, exp3.py; the first
start-up function registers a destructor, as g_game's constructor does in the game); the game shows the same blocks in the same order:

| block | game address | the definition | order inside a file |
|---|---|---|---|
| K | 0x383000-0x3AA000 | `extern const T x = ..` | as defined |
| A | 0x3C7F70-0x3F7C9F | `T x = constant;` without a constructor: number, pointer, plain struct | as defined |
| B | 0x3F7CA0-0x41829F | an inline constructor and at least one constant part that is not 0: `CVec2 x(64.0f, 112.0f)`, `CVec2 x(StartValue(64.0f), 1.0f)`, locks, the header's unit vectors (header-constants.md) | as defined |
| L | 0x41A4A4-0x41A7AB | (q29x) `static T x = constant;` INSIDE a function: 43 objects, each read by one function only | the last written first |
| C | 0x4182A0-0x41A4A3 (q29x) | a plain struct or array of them with a start-up part in the braces, and a value that is not 0 in front of that part: `S x[] = { { 1, 2.0f }, { 3, krA } }`. With nothing or 0 in front, `SVec2Init x = { StartValue(1.5f), 1.0f }`, it is the second half of each file's part of G | as G |
| D | 0x41A7AC-0x4A1C6F | `T x;` | hash of the name (bss-order.md 2) |
| E | 0x4A1C70-0x4A1F6F | `T x = 0;`, `T x[8] = { 0 };` | as defined |
| F | 0x4A1F70-0x4A438F | an inline constructor whose constant parts are all 0: `CVec2 x(0.0f, 0.0f)` | as defined |
| G | 0x4A4390-0x754797 | written by start-up code: a sum of other globals, `StartValue(..)`, a constructor LTCG cannot run, `CVec2 x;` | hash with the compiler's own numbers (bss-order.md 3) |
| H | 0x754798-0x754C77 | zero statics of functions | code generation |
| I | from 0x754C80 | (q26x) COMMON symbols of the libraries' C objects, first `_OHCD_GlobalPool` | the linker's |

What follows from it:

1. **`= 0` or nothing is a fact, not a taste.** g_numVehicleCfgs 0x4A1DC0 has `= 0` in the original, g_boostVolume 0x47A024 has no initialiser.
2. **Static vectors are real constructors.** `CVec2 g(a, b)` and a four-number vector class leave static bytes in block B. The `SVec2Init` /
   `SVec4Init` form of b4x and b5x has the right bytes but lands in block A. Our CVec4 has only an `__m128` constructor, which LTCG leaves to
   start-up code; `CVec4F` (core/vec4init.h) has the missing one. It is a class of its own because one more member in vec4.h renumbers every file.
   So the game's CVec4 itself has a constructor from four floats.
3. **Two floats side by side in block B are one CVec2.** (q29x: its example, g_lightGlowSide / g_lightGlowUp 0x41A79C, lies in block L: two statics of one function.)
4. A float at a block G address written as a plain constant in our source (149 of them, block A) needs `StartValue` or its real formula.
5. In our whole-program link LTCG still folds many StartValue floats into .data: no start-up function in front of them calls `atexit` or native
   code. That ends when g_game's constructor is the first start-up function of our link too (header-constants.md says the same of the header's constants).

### Which object is which (tools/dataaddr.py)

A MATCH reads its globals in the game's order, so our operand and the game's at the same place are one object. On i30: 5,387 data symbols, 49,471
operands paired. 1,937 addresses are declared, 1,283 come from the code, 444 from strings the game holds once, 102 from the name, 45 from pointers,
7 from the distance of a library object file; 709 have none (590 of them are strings of the D3D library's own error texts).

- The final link's rows without an address (finallink_p2f): **86 of 143 globals now have one** (61 by name, 25 by pairing), as do **32 of the 35
  ambiguous strings**, 12 of the 29 absent ones and 45 of the 47 vtables. `tools/finaldata.py` reads the name and build/reports/dataaddr.tsv itself; run
  dataaddr.py on the snapshot first. This was counted from the old link's table; no final link has run with it yet.
- Left: about 35 D3D library objects that the matched code never names, `standin_end_*` marks, second names of one object (list in the batch report
  p9x), g_trafficLights.
- **An address read only from an inner offset is weak**: a constant behind `D3DPRIMITIVETOVERTEXCOUNT` that the map does not list gave that table a
  wrong address with 30 votes. Such rows must agree in their first bytes; if both are zero they are marked `inner` and nobody uses them.
  tools/xcuvals.py found the error: run it after adding data rows to symbols.csv.
- Rows of the source `dataaddr` in config/symbols.csv do not reach the link's `/EXPORT` list (datadefs.data_address_map).

### Where our data stands (tools/datalayout.py)

Table per file, closest first: build/reports/datalayout.tsv; per object: datalayout_objects.tsv. Defined objects, before and after this batch's edits,
same tool, no link read:

| | objects | right | wrong form | wrong order in the file | another file's | hash, not judged |
|---|---|---|---|---|---|---|
| before | 2,389 | 659 | 634 | 99 | 618 | 370 |
| after | 2,389 | 757 | 553 | 82 | 618 | 370 |

With the objects only the link has: 2,538, of them 776 right. In 49 of 275 files nothing is open. "Another file's" is mostly the four collecting files
(core/gamedata, zerodata, vecdata, objdata) and render/shaderdata.

**First batch, 29 files, 0 harness matches lost** (81 definitions rewritten, about 20 moved): measured in the relink's map over those files, block E went
from 28 to 45 of 45 objects in the game's order, block A from 185 to 202 of 204, and 26 of 28 vectors stand in order in block B (2 before). Relinks
p9x_1 and p9x_2 on i30: 4,255 -> 4,256 each, 0x5CA10 and 0xF31E0 gained.
- p9x_1 lost 0x5C380, the known symbol-count tie of stylisedtext2d.cpp; with o1x's two pad objects (p9x_2) it matches.
- p9x_2 lost 0x13F610 for a reason worth knowing: **a definition moved out of the block `// ==== data this file owns` gets an /EXPORT**
  (`datadefs.block_unexported`), so it escapes. g_streamNearDist has a config/data_noescape.csv row now. The harness gives the same 38 with the
  export and 0 without; no third relink was made. Check the `/EXPORT` lines of link.rsp after moving such a definition.

### The rest, in the order that pays

1. Forms, file by file with `datafix.py --tu X` (dry run first, then the harness): 189 constants that belong in B, 149 that need StartValue, 26 `= 0`,
   28 for F. Biggest: C_vt_003AB4D0 (58), fx/effectsmanager (31), hud/hudmanager (26), render/eatrax (21). Declarations in headers and harness copies have to change
   with them; datafix lists them.
2. Pixel and vertex shader tables g_ps3E8xxx / g_vs3E8xxx: `const` in ours (block K), initialised and NOT const in the game (block A). 54 objects.
3. The 618 objects in the wrong file. The owner column names the file or the two files it lies between.
4. Order in block D (57 objects): the hash of the real name decides, so each wrong place is a wrong name (bss-order.md).
5. Block G last: its order needs the header constants of every file right first (header-constants.md) and g_game's constructor in front.

## p6x: why 14 functions matched in ltcgfull and not in the final link (2026-12-26)

This closes the two "cause open" rows of p2x's table: 0x33130 0x33740 0x3C390 0x3D500 0x3D620 0x3D890 0x42BC0 0x1891F0 0x151D0 0x1C9200 0x1C92C0,
the not emitted 0x10FC30 0x11A7B0 0x11A7E0 and their callers 0x113960 0x11ECF0 0x11FFA0. Both causes were in tools/finallink.py, none in src/.
Method: relink.py's response file, with finallink.py's inputs put in one at a time (libraries, aliases, order file, initialiser blob, native references, output kind).

### Cause 1: `/ENTRY:mainCRTStartup` on the command line (all but three)

| link of the same objects | result |
|---|---|
| DLL, relink's options | right |
| DLL + `/ENTRY:mainCRTStartup` or `/ENTRY:main` | wrong |
| DLL + `/INCLUDE:_mainCRTStartup` + /NOENTRY | right |
| DLL + `/ENTRY` + `/OPT:NOREF` | right |
| EXE, `/SUBSYSTEM:XBOX`, no /ENTRY (the default is the same symbol) | right |

With an explicit entry and /OPT:REF, a function nobody reaches no longer counts as a caller when LTCG decides about inlining and conventions; with the
default entry it does. (That the linker removes them before code generation is inferred from this table, not observed.) In the game 0x10FC30, 0x11A7B0 and
0x11A7E0 have one call site each and still stand out of line, which agrees with the default entry. **Never give /ENTRY to the final link.**
`mvplink.ENTRY` holds the option for the MVP link; finallink.py empties it.

### Cause 2: exports are ignored under `/SUBSYSTEM:XBOX` (0x33740 0x42BC0 0x1891F0)

17 data stand-ins export themselves with `#pragma comment(linker, "/EXPORT:..,DATA")`. In a DLL that makes them escape; under /SUBSYSTEM:XBOX it does
nothing, and LTCG moved a load above the store to 0x75DB70. `read_snapshot` now puts the objects' own data exports into the native reference object.
ltcgfull.py and relink.py must stay DLL links without that subsystem: relinking i30 as a DLL with it lost 605 functions.

**Which scalar globals escape** (sublinks of the real objects): one that CIL defines does when CIL takes its address or a native object references it. One
that only native code defines, that is undefined or that is reached through /ALTERNATENAME does NOT, even if native code takes its address. An element
of an extern array keeps the store in front of later loads.

### Measured on ltcgfull_i30 (4,257 functions)

| run | equal bytes | equal but for addresses | differ | not emitted | at the original address |
|---|---|---|---|---|---|
| p6a: before | 1,725 | 2,505 | 17 | 10 | not noted |
| p6f: after | 1,786 | 2,461 | 3 | 7 | 666 |
| p6h: after, `--fill-missing` (measuring aid) | 3,006 | 1,241 | 3 | 7 | 4,149 |

- p6h is not a better link. It puts int3 bytes in the place of the 7 functions that are not emitted, so the functions behind them are compared at their own
  addresses. It says what is left once those 7 exist: 4,149 of 4,257 in place, and one stretch of 101 functions at +0x10 (0x5DD40-0x68980, behind 0x5CA10).
- p6a used an older tools/finaldata.py than the others, so its equal-byte count is not exactly comparable.
- Differ: 0x5CA10 (matched since by o1x, after this snapshot), 0xF31E0 (the known tie), 0xA59A0 (0x56ED58 and 0x405660 are one object for us).
- Not emitted: 0x43EC0 0xA66A0 0x16C370 0x16C390 (second names, p5x), 0xFC3D0 0x1A9930 0x1A99F0 (constructors that start-up code calls).
- Behind the last game function (FillRing 0x1CEFC0) our link has functions /ORDER does not name. DrawRoadStrip, GetFreeSpace and GetCoverValue are the known
  second bodies; four are not explained: CUVRect's constructor (C_vt_003AB368, 0x40), GetQuatOf (carstats, 0x280), RunHitStep (physics/partdamage, 0x10) and
  CallFixupLoadedModel (vehiclemodel, 0x10). `build/agent_p6x/extras.py LINKDIR` lists them.

### Libraries

- `/OPT:ICF` has to be written out. /OPT:REF alone folded functions but not equal read-only data: XMV had two copies of the inverse DCT constants (0x2D46E0)
  and was 0x88 too long. Now XMV's size is exact. The switch folded four more groups in this link; one is ours, the vtables of C_vt_003AC084 and _2.
- D3D: shadersnapshot.obj comes before mphal.obj. Four `_D3DDevice_SetTextureState_*` functions (0x3553F0 0x355500 0x355570 0x3555C0) keep stdcall because
  D3D8.h's inline SetTextureStageState, compiled into RenderWare, names them (`LIBRARY_REFS`). All 89 located functions now have one shift; the section
  is still 0x28 short, in data (around 0x35BE90).
- XPP's missing 0x554 bytes: `_XVoiceCreateMediaObjectEx@28` (0x369C87) and its callees, called by localtalker.obj of XVOICE **QFE 4**. The XBE names XVOICE QFE 4
  and XONLINES QFE 7, our XDK has QFE 1 of both. **Those parts cannot come from our .lib files and stay blobs.** With the reference added XPP's size is exact;
  its order is not (xapilib members, 29 runs).
- Section order: XONLINE before XNET. Empty sections in the first object fix it, `.text` first in the list.
- Not looked into: DSOUND (75 runs), XONLINE +0xFC, XNET -0x118, .text's library part (194 runs).

### Other changes in finallink.py

The initialiser blob is shortened by itself when .rdata would start too late (`--init-cut` is only a first value). The trap bytes stand in `.text$yb`, behind the code.

    python tools/finallink.py --snapshot build/ltcgfull_i30 --out build/finallink_x --data-at-orig --data-redirect --blob-libs --init-cut 0xA00 [--fill-missing]
    python tools/finaldiff.py --dir build/finallink_x

Tried and not kept: 0x75DB70 as one object (`g_rwXbStageTexture[0]` for `g_2dBoundTexture`). A full run gained 0xF31E0 and lost 0x303D0 0x33740 0x5C380
0x5F4A0 0xF2570. The final link needs one object there in the end, so those five have to be repaired together with it.

## q3x: wrong and missing values in our data (2026-12-26)

A MATCH says nothing about the values a function reads: the harness masks addresses. Eighteen objects or reads were wrong in the source, all repaired, 0 matches lost.
Two views are needed, because each is blind to half of the errors:

- **Definitions**: `python tools/xcuvals.py --check` (whole tree, ~2.5 min, no link) compares every defined object with the game's image after start-up and
  exits 1 on a difference that `config/xcuvals_ignore.txt` does not explain. New class UNDEF: a name the source uses and no file defines *with that type*
  (the link makes a zero stand-in: g_fe_406C60 as `CVec2 [4]`, g_feUnitUV5576B0, g_fe_56FD98, g_minusSign).
- **Reads**: `python tools/linkvals.py LINKDIR` (a finished link, ~1 min) follows every memory operand of the matching functions and compares the four bytes.
  Only this one sees a read past the end of an object or through a neighbour: 0x85B95 `g_fe_391C8C[.. + 10]` (the next table, 0x391CB4), 0xAAD00
  `g_onlineRowTexts[11 + col]` with 11 elements, 0xB8850 `g_trailDefs[6]`, 0xBF5F0 / 0xBF7F0 `g_feTune[..]` over seven separate objects.
  Allow list `config/linkvals_ignore.txt`. In a harmless row the tables agree from the smallest index on: compare them before you believe it.

How the values got lost: a stand-in struct in core/gamedata.cpp or trails.h with `char _pad58[8]` / `unsigned f5C[4]` where the game has floats and a string
(g_streakDefs, g_trailDefs: the initialiser stops at the pad, and the records behind the first are zero), a table cut after its first row
(g_fe_419B90, g_fe_41A360, g_trafficHornTimes), and a count taken from the harness driver's array. Neither /W4 nor any other option of this compiler reports
an initialiser that is shorter than its array. Struct tables now come from the XBE: `RECORDS` in tools/gentables.py.

Open: the constructors of g_world (0x1A9930, start-up 0x2CB2E0) and g_netSession (0xFC3D0, 0x2B7CD0) are not called by our start-up code, so the vtable
pointers of their members are zero. The byte-exact link takes them from the initialiser blob; a build from source alone needs the calls.

## q4x: the XDK libraries and the EA SDK at their places (2026-12-26)

The final link now takes the EA SDK from `src/eaonline` and loads the XDK library files in the game's order. On the i31 snapshot
(`--data-at-orig --data-redirect --blob-libs`):

| | i30, p6f / p6h (with fillers) | i31, q4b (with fillers) |
|---|---|---|
| code bytes equal | 1,786 / 3,006 | 2,253 |
| equal but for addresses | 2,461 / 1,241 | 1,996 |
| differ / not emitted | 3 / 7 | 5 / 3 |
| game functions at the original address | 666 / 4,149 | 937; the other 3,317 in one run at -0x10 |
| XONLINE / XNET size against the game's | +0xFC / -0x118 | 0 / -8 |
| DSOUND / XPP | -0x44 / 0 | -0xE8 / -4 |
| runs of library names in .text (1 = all in the game's order without a gap) | 176 | 48 |

The two "equal" columns are not comparable between p6h and q4b: from 0x68980 on every function of q4b is 0x10 early, which changes every call into the
libraries' fixed places. The cause is repaired since (below), after this link.

**How the order was found.** `python tools/libplace.py` (6 s, no link) places every section of every native library object in the XBE: by its bytes, then by the
relocation targets of the sections already placed. All library parts are unbroken runs of single object files in *one* order, the same in every output
section. `--sections XPP,.text -v` lists files and addresses, `--link DIR -v` compares a finished link (gaps, missing names), `--write` writes
`config/library_order.txt` (458 files: library, member, one symbol, round, first address).

| Part | Addresses | Files | Contents in order |
|---|---|---|---|
| .text | 0x1CF537-0x1D6AD0 | 70 with XPP | xapilib |
| .text | 0x1D6AD1- | 32 with DSOUND, WMADEC | dsound (dsapi, mcpapu, float helpers), then RenderWare (extracted code) |
| .text | 0x20F9AE-0x21070F | 48 with XONLINE, XNET | xonlines (xnet, xcontent) |
| .text | 0x210710-0x2276E9 | 26 | EA SDK, from source |
| .text | 0x2276F0-0x241FDD | 135 | xvoice codec, then the XHV wrapper 0x241FE0-0x243214 (blob) |
| .text | 0x243215-0x24D1CE | 157 | libcmt |
| .text | 0x24D1CF-0x24D2D6 | 4 | libc: hooks, lowhelpr, unhandld, validate |
| .text | 0x24D2D7-0x25757B | (second round) | xapilib cancelio, muldiv, process; RenderWare; xvoice XHV engine and WMA voice; libcmt llshr, acos |
| XMV / DSOUND / WMADEC | whole sections | 11 / - / - | xmv; dsound |

**What the linker does by itself, and what a list has to say.** The linker searches the libraries in command line order and loads a member when an undefined
name asks for it, in the order those names were first met; after the last library it starts again at the first ("round 2" above: three xapilib files that only
xvoice and libcmt need). So the list does not name a place, only the order of the first references. The real build got it from its own objects, which we do not
have in the same shape (one LTCG module, blobs), so a first object `library_order.obj` names one symbol of each member in the game's order. The names stand in a COMDAT
section nobody refers to: /OPT:REF drops it, the image does not grow. Functions stay in or go by reference as before, which is why the sizes are the game's.

**Other versions.** Ten object files are not the ones of XDK 5849, QFE 7 of xonlines and QFE 4 of xvoice; `libplace.py --qfe` lists them. They explain
all of XONLINE +0xFC and most of XNET -0x118. finallink.py takes them out of a copy of the library and puts the game's bytes in as objects `qfe_<member>_<address>`:

| Library | Object files (address range) |
|---|---|
| xonlines | logon (0x31BB1D-0x3201E1), presence (0x320D21-0x32501F), kerberos (0x32D0A7-0x32FAA7, version string only), messaging (0x32FAA7-0x331CF8), storul (0x333E81-0x335CD1), msasn1 (0x3362E4-0x33834B), ip (0x33BF9E-0x3410ED, 0x34BFF8), ipqos (0x3430F4-0x3453C6), sockudp (0x34B15E-0x34B8DC) |
| xvoice | localtalker (0x24F200-0x24FAAF) |

**EA SDK.** The 26 objects stand in the blob's place as `b3ea.lib`, compiled without /GL. No game function changed its convention. 0x1B35F0 (`DvdFTell`) and
`_LobbyListTotal` are the same code; the linker keeps the game's copy and gives both names its address, as in the XBE.

**p6x's merge items.** The four `SetTextureState` names are in `config/ltcgfull_native_refs.txt` (`UNSEEN` in tools/nativerefs.py), mphal.obj stands behind shadersnapshot.obj in
`config/ltcgfull_lib_members.txt`. One relink of i31 with both: 0 gained, 0 lost.

**Functions the game does not have.** `python tools/extrafuncs.py --dir LINKDIR` lists them with their callers and what the game calls at the same place, and reports a
callee that is another function than the game's (0 rows over 3,852 functions). Of the last ones:

- `GetQuatOf` (0x280 bytes, 20 call sites; the game calls `CMatrix::GetQuat` 0x11B10): the second body read array elements, so its sums came out in another order.
  Written with the accessors, as 0x11B10 is, the two should fold (the harness has 0 lost; the next whole-program link has to show the fold).
- `RunHitStep`: the wrapper was needed at one of its two calls only; the other one calls `Func_12E4D0` directly (relink: gone, 0 lost).
- `CUVRect::CUVRect`: start-up segment 93 calls `MakeUVRect` 0x4D990 with the object's address, so the source does now too.
- `CallFixupLoadedModel` stays: a direct call costs 0x18D0E0, 0x1A4260, 0x31010 and 0x310F0 (`FixupLoadedModel` 0x310F0 loses its register parameter).
- `CXNetLink::Vfn09` comes from a generated stand-in object and goes with it.
- A folded function whose kept copy is `static` cannot be placed by /ORDER: `WheelDot` (playercarphysics.cpp) held the place of `CVec4::Dot` 0x13C60, which stood at the
  end of .text and moved all functions behind it by 0x40. It is `inline` without `static` now.

**Why 0x68980 began 0x10 early.** 0x68620 is a MATCH, but its two switches had one jump table entry less each than the game's: `case 0x19` of the outer one and
`case 2 / 6 / 14` of the inner one do nothing, and the game's source names them. The code is the same either way (the entry points at the default's target), so neither the harness
nor `switchcheck.py` (it compares targets) sees it; only the slot size does: `slot` columns of finaldiff_funcs.csv, 864 against 848. The cases are in the source now
and both index tables stand in the harness build byte for byte; the final link with them has not been made yet.

Open: the D3D section is 8 bytes longer; `CVoiceChatMode` and all that hangs on it (0x24E30D-0x24EE87, 0x24FC79-0x2573B7) is dropped, because no
symbol leads to `_xhv_voicechat_mode`: find the game's reference and give it the name. `SetMixBinHeadroom` (0x2F55C8, called at 0x24E7E8) goes with it. In XPP the order of
17 runs differs by a few functions. (Most of this is solved: "q12x".)

## q12x: the addresses that still move (2026-12-26)

i34on had 1,002 functions equal except for relocated operands. `python tools/finalops.py LINKDIR` lists every such operand by what it points at. Two causes gave nearly all:

**1. Functions behind the last game function.** The libraries' code begins where the game's ends (0x1CF05E). One extra function there moves all of XAPILIB, RenderWare, EA, XHV and
libcmt, and 720 game functions call into those. So each extra costs hundreds of functions, not one:

- An inline body in two copies folds only if every byte agrees. `GetQuatOf` and `CMatrix::GetQuat` 0x11B10 differed in one sum of two floats (+0x17B): with the rows
  read through a local pointer `row` VC loads `row[2].z` first, with `mat.row[..]` written at each place `row[0].x` (harness: 2 of 5 forms match, both without the local; the
  order in which the sum is written does not matter).
- `#pragma inline_depth(0)` stops a `__forceinline` helper as well, so the helper itself is emitted. `#pragma inline_depth(1)` around the one call statement expands it
  (`CallFixupLoadedModel`; esc681 did the same for `ModelVehiclePath`).
- Placeholder virtual functions with invented bodies, written so that vtables do not fold, are functions the game does not have. Empty bodies fold with NullFunction 0x20CD0; a
  different NUMBER of slots per class keeps the tables apart (entitymgr.h; 0x1A9930 stays a MATCH, an external table array loses it).
- RenderWare's `return 4` 0x1F30D0 is also slot 9 of CXNetLink's vtable 0x3AC7CC: folded by the game's linker. `FOLDED` in finallink.py makes it a COMDAT section with the compiler's checksum.

**2. Where our data objects belong.** A function with the game's instructions reads the same objects in the same order, so the operand pairs of all such functions prove an address for each
object (`tools/finalpairs.py`). finaldata.py uses that before names and comments. Three details made half the gain:

- An object of unknown size must not reach to the next name: file statics stand behind it (`g_fe_56FD70`, 8 bytes, had claimed 0x800 with 30 other objects).
- Two names of ours for one object of the game may both take its address, if the code proves both.
- The start-up pairing (hdrlink.py) guesses between start-up functions of one shape; the readers decide.

`python tools/finaldata.py LINKDIR` repeats the step on a finished link (about 1.5 min) from `default.unplaced.exe`.

**What a masked MATCH hides.** `finalpairs.py LINKDIR -v` also shows objects of ours that stand for two of the game's. These are wrong or merged globals in functions the harness calls MATCH:
0xD2020 reads the two fields +0x194 / +0x198 of `g_calculatedData` crossed (0x44D15C / 0x44D160); the full list is in the q12x report.

**Libraries.**

- The linker went over the libraries twice, and the kernel jumps show it: `jmp [thunk]` six times at 0x1D7012 and eight times at 0x24D564 (from `XcBlockCryptCBC`, table order). Our
  imports.obj named the whole table at once, so all 15 stood at the first place (+0x30 for RenderWare and EA). Now a member of a library behind xboxkrnl.lib names the second part.
- The compiler's vector destructor iterator `??_I` stands alone at 0x2276E9, in front of XVOICE. `vecdtor_object()` compiles it; /O1 gives the game's 0x2A bytes.
- 0x1CFF7A, called three times by g_game's code, is `XPhysicalFree` of xapilib, not an import jump of `MmFreeContiguousMemory` (which our source named, and which then stood in the image as well).
- A second file of the same name in a library (xapilib xmem.obj), and members without a name of their own (crt0.obj, bitmapa.obj), need a line in `SAME_FILE_NAME`.
- `_xhv_voicechat_mode` 0x374DE0 is read by the XHV blob (0x242563, 0x24258B); blobs now refer to library data by the library's names, and CVoiceChatMode is loaded.
- A literal's name (`__real@..`) is no good in the library order: another library may define it first, and then the name loads nothing.

**Measured** (functions with equal bytes, of 4,257): 3,247 given; 3,366 with the constructors of g_world and g_netSession called and the first data pairs; 3,478 with the data step as it is now, all
4,257 at their address. A second link without any function behind the game's last one took the moved addresses of RenderWare from 123 functions (nothing else moved) to 0 and of the EA SDK from 119 to
3, but is worse as a whole (2,434): 0xB4B10, a load-order tie, came out 0x10 shorter and moved the 2,629 functions behind it. Replaced objects change the symbol numbers in front of such ties;
`finallink.py --pad N` puts a symbol pad there (not used in a link yet). 0x18D0E0 loses two registers with the `inline_depth(1)` form at pads 0 and 16, although it matches in a two-object link: that form is not settled.

## q20x: every library section at its place (2026-12-26)

XMV, DSOUND, WMADEC, XONLINE, XNET, D3D, XGRPH and XPP have the original's start and size in the final link (`finallink_q20a`), and `.XTLID` its size. In `.text` every library
lies at one distance, +0x290, which is our extra game functions in front of them (q12x, cause 1). What was wrong:

**1. /OPT:ICF keeps the copy that its sort puts first, not the first one loaded.** Read from Link.Exe 7.10.3077 (routine 0x448F00) and compared with its link log: for every section
group the linker makes one list of ALL COMDAT sections in load order, the ones /OPT:REF will drop included; a COMDAT name counts once in the program, static COMDATs once per object,
`_$E` functions and empty sections not at all. It sorts the list with the CRT's `qsort`, which does not keep the order of equal elements, by **number of relocations, then size**, and
keeps the first referenced section of each run of equal ones. So which of two equal functions survives, and where it stands, depends on the number of ALL functions of the group.
`python tools/linkicf.py LINK.rsp OUT.tsv` writes the lists of a real link (debug API) with the sorted place; `order()` in it repeats the sort (tools/test_linkicf.py).

**2. Do not name every library file.** A file that is loaded and leaves no byte (dsound's wavexmo, ac97xmo, dsoundi, main) still stands in those lists. With all other files named in
the first object it was loaded last, and DSOUND and WMADEC kept other copies (14 and 7 runs of distances). dsound.lib gets one name, `dsapi.obj`; the linker's own order is then the
game's (`NATURAL` in tools/libplace.py, round 0 in config/library_order.txt). The same change makes xapilib, xonlines, xvoice and libcmt worse: their roots are needed.

**3. A file behind a file of a later library is of the linker's second round.** xapilib's mountmu, mu, disk and mrb stand behind xvoice's hawk2 in XPP; they were named in the first.

**4. Wrong names for equal functions.** `tools/libplace.py` now follows the calls when bytes are equal, reads section names above eight characters, and places small functions into
the gaps between their neighbours. References of the RenderWare and XHV code had gone to the wrong library function: `_fwrite` 0x245861 (we called `_fread`), `__fsopen` 0x245A8E,
`_fopen` 0x245AEA, `_XHVEngine_UnregisterRemoteTalker@16` 0x24E020 (we called Register..), `_XHVEngine_SetMixBinMapping@24` 0x24E060 and `_XHVEngine_SetPlaybackPriority@24` 0x24E084
(we called SubmitIncomingVoicePacket for both), `_IDirectSoundBuffer_SetMixBinVolumes@8` 0x2F5658. These were 0xD0 bytes of libcmt and 0x70 of DSOUND. `___crtTlsAlloc@4` 0x24847E and
`IpConfigProbe` 0x3419F0 were never missing: their bytes occur inside other functions.

**5. Files of another version.** xnetp.obj is one as well (xbox-platform.md), so it is linked as the game's bytes like the other ten. A blob keeps its input section's name (`XNET_RD`),
and a literal that a later file of ours also has is given its own name (presence.obj's 0x772D00), so that the later copy is dropped.

**6. `.XTLID`** is made by imagebld from the map by library name: the patched copies are written to `libs/xonlines.lib` instead of `b3_xonlines.lib`.

| | before (q12a) | after (q20a) | |
|---|---|---|---|
| DSOUND | -0x70, 14 runs | 0 | causes 2 and 4 |
| WMADEC | +4, 7 runs | 0 | 2 |
| XPP | -4, 19 runs | 0 | 1, 3 |
| XNET | -8, 8 runs | 0 | 5; HTONS and HTONL (24 bytes) in another order |
| XONLINE | 0 (four pairs crossed) | the same | 1, see below |
| XON_RD | +0x44, 16 runs | +0x40, 12 runs | five literals, see below |
| .XTLID | -0x2E0 | 0, 290 of 292 rows | 6 |
| libcmt | five distances, 0xD0 apart | one | 4 |
| xcalcsig.obj | +0x1A / -0x98 | 0 | 1, came right with the rest |

**Left, and why.**
- XONLINE (DownloadCleanupThrottleSettings 0x32515F, three pairs in krb5.obj), HTONS / HTONL 0x33A271, and in `.text` 0x24B2C3 (3 bytes), 0x24FC8C (1 byte), 0x251036 (0x18 bytes): another
  copy of equal functions is kept. The lists of these groups contain functions of files we do not have in the game's version (XONLINE, XNET) or the game's own dropped functions
  (`.text`), so the sort cannot be made to agree except by chance. Nothing behind them moves, apart from alignment.
- XON_RD +0x40: `CONTENT-LENGTH`, `serviceType`, `errorDescription`, `errorCode` (0x3B1340-0x3B1379) and `" "` 0x3AC8D8 are read only by upnpnat.obj but stand in the game's `.rdata`: a file
  linked before xonlines.lib had the same literals, and nothing else of it is left. The first four stand between the strings of 0x1B6023 (`NUMUSR`) and 0x1BD7E3 (`<html>`), so it was a game file.
- `_strtol` 0x246111: our `NetConnServiceId` calls `strtoul` (src/eaonline/netconnxbox.cpp), the game `strtol` (0x214DEC).

**A link of an older snapshot.** `finallink.py --snapshot DIR --src-va OLDLINK/src_va.csv` takes the list of defined functions from an earlier link when source files have been renamed since.
Start-up code of the renamed files is then carried over from the original (4,830 functions of ours instead of 12,185), so only code addresses are comparable with q12a.

## q23x: a final link in which no game function differs (2026-12-26)

`finallink_q23b`, made from the relink folder q23_auto2 (i39on's objects in the game's file order, one changed source file, two symbol pads; ltcg-matching.md "q23x"): 4,257 of 4,257 at the original address, 3,382 with equal
bytes, 875 equal but for addresses, 0 that differ (i39on: 3,344 / 903 / 10). 0x5F4A0 and 0x5FD30 are equal to the byte. A link before it (`finallink_q23`, one object under another name, data step repeated by hand) also had 0 that
differ, but 3,530 equal: 154 functions read 32.0, 40.0, 60.0, 28.0, 128, 27.0, -0.3 and 0.707 elsewhere in q23b. Why the step placed these values better there was not traced; they are the values of q24x's point 3 below.

1. **The snapshot may be a relink folder.** finallink.py finds the objects of the sources through the folder's link.rsp now (`relink.source_objects`), so a setting proven by `tiepads.py auto` or a replaced object goes into a
   final link without a new whole-program compile. `--pad` takes the same setting text as linkpad.py. A replaced object keeps relink.py's name (`rep_<file>__<object>`), or hdrlink.py does not find its row and carries
   its start-up functions over from the original.
2. **An address comment read wrong (0xEB5E0).** The code was equal; two constants had one address. tools/datadefs.py took the last name of `extern const float krSecondX = krTrackBoxWidth + krFirstX; // 0x00571B94` for the name of
   the object, so krFirstX got krSecondX's address, and the data step sent both reads to one place. Initialisers are cut off now: 611 constants get an address
   they did not have, 60 another one, and 303 words that are no names (`f` of `1.0f`, words of strings) lose theirs. The list of data exports does not change by it.
3. **A read must keep its value.** The data step moves whole windows (an object whose size is only the way to the next name, a run of a file's statics with a proven distance). Where such a window is too long or shifted in part, a
   read gets the neighbour's number: a start-up function of i39on's final link reads 57.2958 for 0.0 (`_$E23`), and in q23 257 reads of 64.0 went to 96.0 (0x395BE4), among them 0x63050. finaldiff.py masks data addresses, so
   nothing shows it. `python tools/redirvalues.py LINKDIR` compares the value at the old and the new place of every constant read; finallink.py puts such reads back to our own constant.

## q24x: what still moved in i39on's final link, by cause (2026-12-26)

1. **One extra function moved every library.** Behind the game's last function stood `CTexRect::OfPicture` (0xBD bytes), called out of line by the start-up function 0x2647B0; the game has it expanded. `__forceinline` in
   include/render/texrect.h. `build/agent_q12x/extras.py LINKDIR lo hi`-style check: list the map's symbols behind 0x1CEFC0 before looking at library offsets.
2. **A proven run of a file's statics ended at the first start-up constant inside it** (tools/finaldata.py `windows()`): everything behind it kept our address. A run goes on behind a smaller window now, but only from the next
   address that the code proves (going on without proof lost 39 functions): 466 moved data operands -> 305 on the same link.
3. **A float value has one address in the program, that of the first reader LTCG compiles** (its file's named constant, or the pool for a literal). Even a load that is folded away counts (0xF2010 reads no 128, but its named
   128 gave the value its address). So when a whole group of functions reads a value at the wrong place, change the FIRST reader, not the group:
   - the game reads the pool, we a named constant: write the literal there and keep the constant in the file's run with `UnplacedConstantsN` (32.0 HelpDropY, 40.0 0x197EA0, 60.0 TruncateTimeToHundredths, 1/2pi EnvDirToAngle 0x189660,
     -0.3 0x12EBA0, 0.707 0x1868A0, 8000 0x10ED30, 170 0xB5770: 181 functions);
   - the game reads another file's constant: an inline function's constant is that of the first file that USES the function (not of one that only includes it). 180/pi is carview.cpp's through AtanDeg, so roadsidecamera.cpp's
     conversions go through the same function, core/anglesdeg.h (19 functions).
   Still open, homes in files whose known code does not read the value first: 28.0 (C_vt_003AB4C0, 13 functions), 27.0 (hud/hudscore, 11), 0.0254 (render/blursetup, 4), 0.45 (score/boostfx, 3), 330, 148, 56, 44, 380, 2.4 (1 or 2 each).
4. **Two `extern const` tables of one name in two files are one object in the link** (LNK4006 in link.log: kBoardRankIds, kEllipsisText). `static` in one of them. A wide literal that the game has once per file is a constant of
   the file, and hdrconsts.py `file` shows its hole in the const run ("not there: 388678+2"): L" ", L"+ ", L"\x2026".
5. **Our own object for an empty string.** g_lobbyRequestData (0x3830E0) was the literal "", which the game has once for the program (16 functions).
6. **A jump table one entry short** (0x66310, 0x68980, 0x6C920: byte table 4 bytes early). A case that does nothing has an entry of its own when it says `return` and another one says `break`; with `break` alone it is the default.
7. **Reads the harness masks:** CB3CarouselComponent 0xBDD90 took 594 (krMenuPromptRightEdgeOnScreen) for 96 (krItemMove, 0x56FFCC), the distance a list moves in the modes that are not 0: a behaviour bug; 0xBD180 the first
   of two equal 224s.
8. **What the data step cannot say.** ((q26x) It can now, for all but 0x8A0E0, 0x18A170 and 0x1AC430: each function is asked by itself.) An end address (`cmp eax, table + n`) or a negative offset (`g_2dScratch - 0x20`) is the address of our neighbour object; the linked value has no name, so the step sends it where most
   readers of that address go: 0x33740 0x43350 0x43570 0x8A0E0 0x8A2B0 0xB5770 0xF9CE0 0x18A170 0x19A050 0x1AC430. No source is wrong there; they become right when our own .data stands in the game's order.
   `&krUnitScale` in a file's own copy of Normalise (0x367C0 0x16D420 0x178E10 0x1AF280 0x1B1780, and 0x128A20) is the header's constant in the game (0x3832AC): the copies would have to be one inline function.
9. **An empty section still has its alignment.** The first library function 0x1CF537 stood at 0x1CF540 because mvp_stubs.obj had an empty 16-aligned .text in front of it (tools/mvplink.py: alignment 1 now), and dsapi.obj left the odd
   0x1D6AD1 because of xapiatls.obj's empty 2-aligned .text (`__tls_array` named earlier in finallink.py). That place was wrong too: 0x1D3E4A-0x1D68B7 stood one byte low; the file belongs behind support.obj ("q26x" 5). Open: the RenderWare part follows the imports at
   0x1D7036, but code_1d7036.obj is 16-aligned with 6 bytes of lead and lands at 0x1D7046, which moves RenderWare, the EA SDK, XHV and libcmt by 0x10 and more (465 functions).
10. **`// 0x..` behind a definition is the address of the NAME for the data step**, program-wide (tools/datadefs.py `data_address_map`). A file's own copy of a table that another file also has must not carry one: write `// at 0x..`
   (0x89330, 0x8A340 were sent to the other copy).

Final link q24f (relink of i39on's objects with the q24x files): 3,741 equal, 512 equal but for addresses, 4 differ (i39on: 3,344 / 903 / 10). Part of the gain is q23x's data step.

## q25x: what is left besides the game functions' own code (2026-12-26)

**1. RenderWare, EA SDK, XHV and libcmt stood 0x10 and more too high** (465 functions with a moved code operand). The extracted RenderWare object began at 0x1D7036, six filler bytes
before the first function, but is 16-aligned, so it landed at 0x1D7046. It begins at 0x1D7040 now (tools/finallink.py).

**2. Start-up code: all 13,958 functions come from our objects.** 535 were missing, all of source files of which nothing is left but the headers' constants; 176 were too many.
- A file of the game without code is a source file with `core/consts/barrier.h` and its row's headers (config/xcu/header_profiles.csv). Two of them do not even have constants in `.rdata`
  (start-up segments 4 and 401, core/consts/frametime.h alone): config/xcu/link_order.csv has a line without a row, note `start-up segment N, behind row R, headers ..`.
- Too many: generated data stand-ins that include `core/consts/` or world/skytexture.h (tools/datadefs.py leaves both out), and second names for one object (g_fe_557740 and g_feTitleLogoUV are
  g_iconRects[9] and [11]).
- A `const float` that is no literal makes everything behind it in the same aggregate start-up code. A CVec4 of a `static __m128` has a start-up function in the whole-program link, CVec4F
  (core/vec4init.h) has none.
- `/EXPORT` or `/ALTERNATENAME` on a constant makes it escape: LTCG then moves no store across its loads (0xB9620, 0xE2D80, 0xE33B0 differed). A header constant that another file needs is made external
  under a name of its own: `extern const float X;` and `#define krHeaderName X` before the include.
- The comparison by instructions stops at 128 of them. 0x2C1870 (145) hid that g_blastTable (0x5A8D18) had 66 entries for 67 cars: the last car's wave when it is wrecked was read behind the table.
  Compare distances as well: every start-up function must stand at one distance from the game's.

**3. Room in `.text`.** With all start-up code ours, `.text` is as long as the game's, and one alignment step too much moves `.rdata` and with it every redirected data address (link q25e: 1,064
functions equal instead of 3,744, only because of 0x60 bytes). The trap bytes stand at the end of our own `.rdata` now. One byte is left: /OPT:ICF keeps libcmt's `__fpclear` 0x244DA4 (`ret`) where the
game keeps `~DLBufferList` 0x24FC8C, and alignment makes 0x10 of it. finallink.py then tries 1 to 23 unreferenced COMDATs ("q20x", 1); one was enough. Link q25g: 4,020 functions equal, 237 equal but for addresses, 0 differ (i40on: 3,744 / 513 / 0); every
start-up function at the game's address, 441,840 bytes equal, nothing copied for them.
Left of the 237: the EA SDK stands 0x10 too low (174 functions, 168 of them only for that) from 0x211320 on, because BuddyRosterName 0x211310 is folded into xvoice's equal `_GetCurrentFrameStateSC` 0x228F30 where the game keeps
buddyapi's copy: a second choice of the same kind. Compute a number of COMDATs that settles both with `order()` of tools/linkicf.py. The rest: a value of the const block (45).

**4. What xbe_finalize refuses** (exit code 1): the digests of .text, XMV, DSOUND, WMADEC, XONLINE, XNET, D3D, XPP, .rdata, .data and XON_RD; the size of .rdata (4,547,420 for 289,684) and of XON_RD
(+0x40); the addresses and raw offsets of every section behind .rdata; the file size. Not refused, but different: the list of library versions (LIBCPMT and LIBC missing, XONLINES flags 0x2001 for
0x2007, XVOICE 0x4001 for 0x4004). Equal: XGRPH, DOLBY, .data1, and the title pictures, which are copied.

**5. Why our file has 8.6 MB instead of 4.3 MB.** `--data-at-orig` puts the original's .rdata, .data and .bss into our .rdata as one run at their addresses. The .bss, 3,477,904 bytes of zeros, is stored in
the file that way. Our own .rdata (352,732) and .data (460,032) stand behind it a second time. The size goes away with that recipe, not before.

**6. Next steps by bytes** (tools/imagestatus.py on q25g; upper bounds, because pairing says nothing about the values):

| step | bytes | what is missing |
|---|---|---|
| our own .rdata / .data / .bss at the game's addresses instead of the copy | 340,507 of game data; the 4.3 MB too much | the order of the data (LTCG's hash of names, tools/placerun.py), 106,496 bytes that no object of ours covers, 8,234 with another value |
| library data | 256,980 | with the first row: the real libraries bring it |
| EA SDK 0x10 higher | 94,170, and most of the 139,360 of game code equal but for addresses | the ICF choice at 0x211310 (3 above); cheapest step |
| start-up functions | 35,744 | addresses of data |
| C runtime, voice library, other libraries | 9,652 + 8,844 + 21,735 | addresses of data, and the ICF choices of "q20x" |
| RenderWare | 233,120 | no source and no library of this build |
| library files of another version | 104,848 network, 6,884 voice | an XDK with that version |
| title pictures | 14,336 | the pictures as source files |

## q27x: the equal functions all at the game's copies; data nobody reads, and four objects declared too small (2026-12-27)

1. **The /OPT:ICF choices of one group are one question: the number of COMDATs in it.** Four choices of the `.text` group show in the game: BuddyRosterName 0x211310 (buddyapi.obj, not XVOICE's fadesc.obj 23), ~DLBufferList
   0x24FC8C (networkqueue.obj, not libcmt's fpinit.obj), 0x24B2C3 (matherr.obj, not inactivemode.obj or voicechatmode.obj) and 0x251036 (voiceencoder.obj, not voicedecoder.obj). `pads()` of tools/linkicf.py sorts the link's own
   list with k unreferenced one-byte COMDATs in front, for k = 0, 1, .., and stops where all four are right. On q25g's list that is k = 8 (also 55, 76, 81, 82, 129, ..: 15 of 400 numbers; behind the libraries 27, 45, 78, ..). The
   simulation gives what q25g's two links showed (k = 0: both wrong; k = 1: only the first), so it can be trusted without trying. tools/finallink.py takes the lists under the debugger (4 minutes) when BuddyRosterName is folded
   away and links once more with that number. The number belongs to one link: any other source gives another. Proven by link q27b (computed: 47): BuddyRosterName and ~DLBufferList are the game's copies, the EA SDK stands at its
   addresses, 4,199 game functions equal and 58 equal but for addresses (q25g: 4,020 and 237), of the EA SDK's 94,169 bytes 1,700 differ (88,079), all in address operands. **List every competitor**: link q27a used 31, computed without two
   one-byte functions of voicechatmode.obj, and one of these took ~DLBufferList's place (0x24E34F). 0x24B2C3 is still wrong in every link, and no number helps: our matherr.obj is loaded behind ldexp.obj (0x24D2D7), the game's between
   crt0msg.obj and ungetc.obj, although config/library_order.txt names it; 0x24B2C3-0x24D700 stands 3 bytes too low for it. What the game had more or less of is not known (functions that /OPT:REF dropped leave no trace), so no cause in the
   original is claimed.
2. **A definition that is too small reads right only while the original's data stands behind it.** `g_hermiteK` was one float, HermiteBasis 0x162070 reads 16 (0x414B00, the Hermite basis); the eight mix bins behind the count
   0x3F7B90 were missing; the two points tables of a repeated combo start four entries earlier (0x3F75DC, 0x3F7604); `XlUserDefaultConfig` was defined nowhere. The masked harness compare cannot see any of it. Look for game data that no
   object of ours covers directly behind a covered global whose address is pushed or passed: build/agent_q27x/short.py did that for scalars (0 left).
3. **A bare address in the source is a pointer into the original's image**: `(void *)0x3EAFD0` (0x828F0, the sound options) needs a definition like everything else.
4. **Unread data has owners too.** Debug-menu names, tuning file names and the texts of UPnP code (0x3A6A6C-0x3A7850, "User-Agent: PS2") stand in the game although nothing reads them: LTCG drops unread `static` data and the literals of
   functions the linker drops (tried on a small DLL: 0 of 5 literals left, an unread `extern const char *` with its text stays), not data with external linkage. So they were data with a name; they are defined in the file their
   neighbours belong to, `extern const` for .rdata, and the comment at each says that nothing reads it. The texts at 0x3B1340-0x3B1378 ("CONTENT-LENGTH", "serviceType", ..) are not of this kind: XONLINE reads them (xonline.lib has them).
5. **`(global)` rows of data_redirects.csv give the way to the next name as size**: a verdict "wrong value" is only good up to the next address the game's relocations or symbols.csv name. With that rule 8,234 bytes become 284, all explained
   (docs/research/batches/q27x.md).
6. **An end address is not a vote for the neighbour.** FeTextDrawA/B compare a pointer with g_feGlowOffsetsData + 8 = 0x409020; ours is the address of g_feBoxShadesData, so the data step moved that table to 0x409020 ("8 : 4"). An address
   that is the end of the object in front on both sides must not count.
7. **A body of CVec4::Normalise written out in a file needs the header's 1.0**: include/core/normaliseone.h (one inline function, first used in app/carviewer.cpp, or in roaddebug.cpp for NormaliseLength), after "q24x" 3. Link q27a: 0x367C0, 0x16D420, 0x178E10, 0x1AF280, 0x1B1780, 0x128A20 equal.
8. **Placeholder classes with empty slots need a number of slots nobody else has.** CEntTypeB (entitymgr.h, for the player car's 0x3B11A0) had two, like the two empty screens of C_vt_003ABFFC: one table after folding, and the data step
   sent the screens to the player car's table (0x63B80). With five (link q27b) 0x63B80 is equal, but the table folded with SEntCarBase's and the constructor 0x1A9930 got 0x3B1188. Lengths 1-11 are taken (world/entitytypes.h), so it has
   12 now: alone in relink q27c, not yet shown by a final link.
9. **A relink made on a relink folder** names an object `rep_x__rep_x__..` or `rep_x__add_x__..`. relink.source_objects did not know these, and finallink.py took 183 functions from the original without a word. Fixed; the line
   "game functions: 4257; annotated in compiled src: N" must say 4257 twice.

## q26x: our own data at the game's addresses, without the copy in front (2026-12-27)

Not the target SHA-1. The link that this section measures is build/finallink_q26a (snapshot i40on), placed again with the finished tools.

**1. The recipe.**

    B3_HEADER_CONSTS=1 python tools/finallink.py --snapshot SNAP --out OUT --own-data --blob-libs --fill-missing --own-inits
    B3_HEADER_CONSTS=1 python tools/placerun.py OUT        # the last step again on a finished link, one minute; --measure, --runs BLOCK
    python tools/finaldiff.py --dir OUT; python tools/imagestatus.py --dir OUT

`--own-data` takes the place of `--data-at-orig --data-redirect`. The copy of the game's data lies in two sections imagebld drops (B3COPY, B3ZERO). Then tools/placerun.py moves every object of ours to the
address of its counterpart, rewrites the addresses, and takes from the original only what no object of ours has. **The placing is the tool's work, not the linker's.** Of the game's own data only the
start-up table (55,832 bytes) stands in place by itself; behind the first shift nothing else does. default.xbe has the original's size, 4,308,992 bytes.

**2. What lies where, and what decides it.** Blocks A to I are those of "p9x", rows H and I corrected there now: 0x754C74 is the last function static (a guard, read by CB3HUDManager::Setup 0x52AB0), and 0x754C80 is
`_OHCD_GlobalPool`, a COMMON symbol of xapilib's USB driver (operand at 0x3635BF).

| section | from - to | what | order |
|---|---|---|---|
| .rdata | 0x36B7C0-0x36BA10 | import table | |
| | 0x36BA10-0x3830E0 | libraries, RenderWare, EA SDK, native objects | the order in which the linker loaded them |
| | K 0x3830E8-0x3A8304 | constants | files in link order, in a file as defined |
| | S 0x3A8304-0x3B1684 | strings and vtables | files in link order, in a file the last made first; a literal belongs to the first file that has it |
| | P 0x3B1684-0x3B2354 | the compiler's float literals | order of code generation, files in reverse link order |
| .data | 0x3B2360-0x3BFDA8 | start-up table | |
| | 0x3BFDA8-0x3C7F70 | libraries | load order |
| | A 0x3C7F70-0x3F7CA0 | data without a constructor | files in link order, as defined |
| | B 0x3F7CA0-0x41A7AC | data with an inline constructor, among it 1,522 times the three axis vectors of the maths header | the same |
| .bss | 0x41A7AC-0x420AD8, then D to I | libraries, then "p9x"'s blocks | D: key16 & 0x3FF of the name, rising; G: the smaller hash of the name and its `$S<n>`, falling |

- **A library loses a literal that a game file has too.** `__real@` and `??_C@` are COMDATs, and the game's files stand in front of the libraries. So a library's own 0.1f at 0x371118 says that the first
  reader LTCG compiles has no literal: it reads pad.cpp's named constant 0x3A69C4, and later literals go there too ("q24x"). 22 values are like that (list in batches/q26x.md). The other way round, "\n" at 0x3B12BC is read by D3D alone (0x357156, 0x357439, 0x357522): a game file has it in code the linker dropped.
- **D3D's objects are compiler output like the game's**, so the tables of their header stand in block K (0x3A8088-0x3A8300). XHV's localtalker.obj has equal tables; tools/libplace.py cannot tell them apart.

**3. How the tool finds a place**, strongest first: the object's name and the code that reads it (tools/finaldata.py); the same field of the same instruction in the game; a library section that libplace.py finds unchanged; equal
stretches in the same order between two objects in place (nobody reads the axis vectors, but the linker keeps their order); equal bytes next to a placed object. Rules that cost bytes until they were there:
- An object ends at its first difference, unless code reads on behind it. The map says only where the next name begins: 22,240 bytes of nameless axis vectors stood behind physics/partdamage's last vector and went where it went.
- The end of an object is no vote for its neighbour (q27x): g_feBoxShadesData goes to 0x4094A0, not to g_feGlowOffsetsData + 8 = 0x409020. One address of ours is then two of the game's, and each function says which one it means
  (tools/finaldata.py `edges`, also for a table's start less a few elements: g_vehicleIds - 8 in 0x74640). In the old recipe too: q25g's data step repeated on a copy has 4,030 equal functions (before 4,020), none lost.
- Reads of a constant whose value stands at a second address in ours get the game's address (93, all in library code). That steers; the cause is the missing named constant above. imagestatus.py counts them as "todo".

**4. Counting.** data_places.csv has a state for each stretch: `linker` (ours, in place by itself), `tool` (ours, moved), `library`, `copied`, `wrong`, `zero`. The image is made of OUR bytes for the first three, so a wrong count would show as a
wrong byte. imagestatus.py counts `linker` and `tool` as done only where the finished file is equal, prints how much the tool moved, and never counts a copy. The EA SDK's code counts now (src/eaonline). A `global` row's
"wrong" ends at the next address the game names (q27x): 8,234 bytes of q25g become 339.

| bytes | done | library | todo | wrong | copied | other |
|---|---|---|---|---|---|---|
| q25g, today's rules | 2,129,390 | 754,036 | 650,012 | 339 | 729,738 | 45,477 |
| q26a | 2,826,395 | 848,650 | 45,241 | 2,681 | 545,046 | 40,979 |

394,355 of the done bytes were moved by the tool. Copied: RenderWare 233,112 of code, 128,704 of fonts (0x3C84D8-0x3E7B98, game artwork: from the user's own default.xbe at build time, never a tracked file), library files of another version 111,795, the title pictures
14,336, the rest data. Game functions: 4,240 equal, 16 equal but for an address, 1 differs (0xD6D20, one address). Per block:

| block | bytes | ours | library | copied | wrong |
|---|---|---|---|---|---|
| libraries' .rdata | 96,544 | 8,960 (EA SDK) | 66,899 | 20,648 | 12 |
| K | 152,100 | 147,059 | 12 | 5,013 | 0 |
| S | 37,760 | 29,845 | 64 | 7,540 | 288 |
| P | 3,280 | 3,276 | 0 | 0 | 0 |
| start-up table | 55,880 | 55,832 | 48 | 0 | 0 |
| libraries' .data | 33,224 | 568 | 13,112 | 19,500 | 28 |
| A | 195,888 | 65,828 | 0 | 129,994 | 33 |
| B | 142,092 | 138,819 | 0 | 3,108 | 0 |
| XON_RD | 5,416 | 0 | 4,239 | 1,143 | 32 |

**5. Faults in the tools and tables, repaired.** q26a was linked before these repairs, and two links after it failed on the last two points. Each repair is checked by itself; a complete link with all of them has not been made yet.
- xapiatls.obj belongs behind support.obj (`__tls_array`), not where "q24x" 9 put it: 0x1D3E4A-0x1D68B7 stood one byte too low.
- build/map/relocs.csv has 121 "certain" addresses of game code in library code that are none (member offsets such as `lea eax, [ebx + 0x21BF4]` in storul.obj, flag masks, D3D methods). Library code never names the middle of a game
  function, and the sections XMV to XPP do not name the game at all.
- The EA objects call `NetTick` 0x243210, a jump to GetTickCount, not 0x1D2238. 0x24DDB3 calls ~CLocalTalker, folded into 0x24FC8C. `func_00011000` is the compiler's vector constructor.
- A part cut out of the original can lie inside another one; looking up "the last part that begins in front" then finds nothing behind the inner part. 727 names got a zero stand-in of 16 KB each that way.
- A library section that is found but `differs` says nothing about its inside: _JumpTable + 0x3694 stood for the voice chat mode 0x374DE0, and /OPT:REF dropped the whole mode.

**6. What only steers**, and says nothing about the original: tools/placerun.py as a whole; the two copy sections; unreferenced one-byte COMDATs that choose between equal functions (.text: linkicf.pads(); XNET 1, XONLINE 64: LIBRARY_PADS);
the section names .rdata$z / .data$z of core/pooldata.cpp; the reads sent to an equal constant.

**7. Left**, by yield: the merge lists of docs/research/batches/q26x.md (named constants, vtables of the flow states at 0x3A9044-0x3AA344 that game/gameobj.cpp only names, data nobody reads, fourteen start-up sums whose operands stand the other way round although the source has the game's order: cause not known). When the source has them,
the next question is the linker's own order: the hash blocks D and G need every name, K and S one file order.

## q28x: start-up sums, tables that only stood as addresses, and a constant that must stay a number (2026-12-27)

**1. The start-up sums are no tie, and "q26x" 7 read their order the wrong way round.** VC loads the SECOND term of a sum of two constants first in a start-up function: `krA = krB + krC` gives
`movss xmm0, [krC]; addss xmm0, [krB]`, also in `a + b - c` and `(a + b) * k`. Evidence: the seven functions of widgets/recordlist come out crossed with its object alone behind 0 to 63 pad symbols, and exchanging
the operands put all 15 right in one relink (0x267C00 0x298D00 0x29B860 0x2A2960 0x2A7860 0x2A7890 0x2AC980 0x2AD860 0x2B15F0 0x2B1740 0x2B1780 0x2B1800 0x2B1840 0x2B19C0 0x2B1A00). 0x267C00 was listed as a wrong
variable; it is a crossed sum too.

**2. A vtable we only name hides what its slots are.** The table 0x3AC6F8 of CLobbyClient stood in our netsession.obj with 21 `VfnNN` slots nobody defined, next to plain members with the real bodies. The harness masks the
call `[eax + 8]` at 0xFC914, so CNetSession's frame function matched, while in a linked game the lobby's per-frame poll went to a stub. Check a table of ours slot by slot against the game's (names from the map).
- The constructors run in place: `((T *)(self + off))->T::T()` compiles to the one store the game has (the base's store is dead). ConstructRaceObj 0x15790, CPlayerFlowStorage::Construct 0x15900 and CNetSession's 0xFC3D0 match with it.
- A member that becomes virtual keeps its direct calls on an object (`g_netSession.m_lobby.F()`); through a pointer write `lobby->CLobbyClient::F()`.
- The new empty, `return true` and forwarding slots are equal to functions elsewhere. Look in the link which copy the linker kept: defined in lobbyclient.cpp and championshipchallenge.cpp, the lobby's slots 7 and 14 and CSingleRace's slot 1 displaced the
  game's copies 0x24BA0, 0x1213A0 and 0x29800; two equal slots of one class (CTournament 0 and 2) must stand next to each other.
- In the harness a virtual callee no longer counts towards the four aligned callees of a provider (0xA4CB0: 0 -> 187, back to 0 with two other stand-ins aligned). Seen once.

**3. A named constant in the first reader is not always right.** pad.cpp's CXInputPad::Init is the first reader of 0.2, 0.05, 0.9 and 0.1, and the game reads all four at pad.cpp's 0x3A69B4 to 0x3A69C4. With the names in it, about 20 functions
of other files lose in the relink (0x132950, 0x13FE10, 0x14A710, 0x14B3D0, 0x16AFD0, 0x1B5000 itself), probably because a named value is ordered among the loads by its symbol's number and not as a literal (not traced). So
our Init keeps numbers, and how the game's readers get that address is open. Test such a change with a relink; the harness shows nothing.
**Solved in "q37x" (rule 9): the names were `extern const float`. With `const float` (internal linkage) the same reads change no function, and Init has them now.**

## q30x: every virtual slot of our linked game against the original's (2026-12-27)

**1. tools/slotcmp.py** compares the tables of a finished final link with the game's slot by slot, by function address (`python -X utf8 tools/slotcmp.py LINKDIR [--va 0x..] [--all]` -> build/reports/slotcmp.tsv, below a second). A slot
that holds an undefined name, an empty placeholder or another function is a hit. On finallink_i42own: 1,712 slots right, and all real hits in eleven tables, 0x3B1108-0x3B1240: the cars of the entity manager.
- include/world/entitymgr.h had placeholder types (CEntTypeA, CEntTypeC) with one empty virtual, so that the constructors 0x1A9930 and 0x1A99F0 match: the harness masks the table address. In a linked game no car (local, AI, network, wrecked
  traffic, props, car model objects) had a working virtual function, and the Crash Breaker's Init 0x17D790 never ran. The PC port repairs the same tables by hand (port/platform/xcu.cpp), which confirms the reading.
- One false hit is left: 0x3F76B8 (g_2dVSProgram, not a class).

**2. How a table gets the real functions without costing the constructor's match.**
- Real classes with virtuals where the bodies exist: 0x1A9930 (4 tables, include/world/entitylayout.h), camera, CBootTask, CB3FrontEnd, CValueRegistry.
- Two single members of one class make the constructor load the table's address into a register for both stores; an ARRAY member of two gives two immediate stores, as the game has (CSE runs before the unrolling).
- A class whose bodies are plain members of other classes: a table written out as a `const` array of `reinterpret_cast<Slot>(&C::F)` (include/vehicle/cartables.h, 0x1A99F0). VC 7.1 makes that a constant in .rdata as long as C has single
  inheritance and no virtual functions, where a member pointer is 4 bytes. A class that adds a vptr over a base without one has 8-byte member pointers (C2440), and `&C::VirtualF` is a vcall thunk, not the function.
- Deriving from a base that holds only the vptr moves the paddings: they start at +4.
- An object held by value that needs a virtual face: a class of its own with the slots, each `return ((X *)this)->F(..)` with F `__forceinline` in the same file (CFlowTimerCamera 0x15D170 / 0x15D340 over CFlowTimer).
- Three undefined tables in one harness function are one address (the image base) and the function differs; give the harness distinct stand-ins.

**3. The sixteen mode tables** (0x3A9048 .. 0x3AA240, 67 slots each) are still only named by game/gameobj.cpp. All 174 different game functions in them have a body in src/, and `CB3GameMode` (gamemodes/gamemode.h) declares all 67 slots with the
right signatures, so the tables can be made real classes: give the base's slots their default bodies, make each override virtual in its class, and declare the four missing classes (0x3A9650, 0x3A9C40, 0x3A9FB8, 0x3AA130). `return 1` and
`return 4` slots (20 of them) are the library functions 0x1E8760 / 0x1F30D0 in the game, folded with ours; the final link has to place ours there. A table written out as in 2 does not work here: the functions are virtual.

**4. One object under two names can be needed.** g_flow47A134 is g_replayCameraBase 0x47A134. Read as that name, EntityMgr_ResetPlayerFlow 0x1674B0 loads it in front of its byte stores (0 -> 112 rows). It keeps the second name.

## q29x: what decides the place of our data, and the last library bytes (2026-12-27)

**1. The order is LTCG's, and names decide .bss and one small block of .data, nothing else.** The linker gets one finished .rdata, .data and .bss from LTCG. Every block of "p9x" runs through all `/GL` files in link order; what differs is the order
inside a file:

| block | order inside a file | how sure |
|---|---|---|
| K const, A values, B constructors, E `= 0`, F constructors with zeros | the order of the DEFINITIONS. Name, type, size, `static` and an earlier `extern` do not matter | proven |
| C a brace list `T x[] = { .. }` of which start-up code fills a part, the part in front of that not 0 (0x4182A0-0x41A4A3: g_streakDefs, g_trailDefs, g_streamGroupDefs, 0x419A20, 0x419B90, 0x41A360) | as G: min(bucket(name), bucket(`$S<n>`)) falling | proven |
| L `static T x = constant` inside a function (0x41A4A4-0x41A7AB) | the last written first | proven |
| S vtables, then strings and `static const` inside a function | strings: the last written first; a literal belongs to the first file in link order that has it, also in code the linker drops. Vtables: 5 below | proven but for the vtables |
| D plain globals | bucket(name) rising, 10 bits of a hash of the plain identifier (bss-order.md), for a static member of a class of its whole decorated name ("pb3"); equal ones: the last declared first | proven |
| G values from start-up code | min(bucket(name), bucket(`$S<n>`)) falling; aggregates with a computed initialiser list behind all others of the file; ties as in bss-order.md 3 | proven |
| P float literals, H function statics without a value | order of code generation | ltcg-data-layout.md 5; H's order fits the game's readers (4 of 4 neighbours) |

Alignment: 1 for objects of one byte, 4 from two bytes on, 8 from 64 bytes on and for double / `__int64`, 16 if declared. So the "hash of names" that q26x's list of next steps gives for .rdata and .data is refuted, but for block C.
- Evidence 1: build/agent_q29x/ordexp.py, 100 random programs of three files with 277 objects each: no object off its predicted place. aggexp2.py, block C: 12 random programs, all 36 files in the predicted order, the block always behind B.
- Evidence 2: `tools/dataplan.py --check` on finallink_q29z with its own sources: 378 constants (0 off), 616 of A (2), 63 of B (0), 50 of E (0), 3 of F (0), 299 of D (0), 1,329 strings (35: literals that a header or macro writes first, as far
  as looked at). Files in link order: 5 of 3,436 objects off (g_feIconRemap, g_fe_39F530, g_defaultRecordName, g_uiItems3ECA68, g_uiItems3ECAE0; not looked into).
- Evidence 3, block L: in locexp.py the statics stand behind B, files in link order, the last written first; in the game each of the 43 objects there is read by one function (two extents run into the next object), and the readers' addresses fall in
  all 25 pairs of neighbours of one file. Ours are globals. The same for the floats between the strings at 0x3B03E4-0x3B0438 (corona, environment): `static const float` inside a function.

**2. `python tools/dataplan.py LINKDIR`** turns that into the work list, object by object (build/reports/dataplan.tsv): what stays, what needs another form, another place or another name, between which two neighbours, in which file, and for block D
the buckets that fit. On finallink_q29z (sources of q28x; objects with a name in the linker's map; file statics have none):

| block | objects | stay | other form | other place | other name |
|---|---|---|---|---|---|
| K | 406 | 297 | 86 (81: the game reads a named constant, ours a literal) | 23 | |
| S | 1,781 | 1,367 | 26 | 388 | |
| P | 784 | 494 | 6 | 284, follows from the code | |
| A | 609 | 420 | 68 (60: ours is const) | 121 | |
| B | 200 | 78 | 105 (96: a plain struct for a constructor, 38 of them in core/vecdata) | 17 | |
| C | 6 | 6 | | | |
| L | 43 | 0 | 43 | | |
| D | 184 | 87 | 1 | 42 | 54 |
| E | 100 | 47 | 52 (48: `= 0` missing) | 1 | |
| F | 30 | 4 | 26 | | |
| G | 172 | 115 | 56 (48: no value at all in ours) | 1 | not judged: tools/hdrconsts.py, ownconsts.py |
| H | 13 | 2 | 11 | | |

**3. What the order says about the original's names: almost nothing.** The order of the 184 names in D holds 270 bits (1.5 per name; 33 names are alone in their file), a name has 10 bits. A candidate that fits proves nothing: it fits by chance in
(room / 1024) of all cases. Our names are at chance level: 64 of 121 neighbours in one file rise (chance: 60 +- 6). So no name of ours is confirmed, and none can be found from the order alone; only the header constants, whose 524 files bind one
set of names, narrow a bucket enough to refute a name (header-constants.md). Names chosen to fit are workarounds.

**4. Which of several equal functions stays (/OPT:ICF).** The linker sorts each section group's COMDATs with an unstable sort by (relocations, size) and keeps the first referenced one of a set of equal ones ("q20x"), so every function more or
less in the link can change the choice. A kept copy at another place than the game's moves everything between the two. finallink_i43own showed it: CXNetLink's slot 9 got a real body (`return 4`), the linker kept ours at the end of the game's
code and dropped RenderWare's 0x1F30D0, and all behind that stood 0x10 low (830,599 bytes differed). The rule the tools follow now:
- **Where the game keeps RenderWare's copy, ours must fold into it.** These are the RenderWare functions without relocations that a class table of the game names, and there are two: 0x1E8760 `return 1` (15 slots) and 0x1F30D0 `return 4`
  (6 slots). finallink.py `folded_functions()` finds them and gives each a COMDAT section of its own, with 48 copies behind it (**steers only**): whichever of them is kept, the image is the same, and one of ours seldom comes first.
  A body `return 1` or `return 4` in the source is therefore safe.
- LTCG writes the checksum of a function's bytes into its section, as the compiler does. `linkicf.py` records it, so equal functions of ours show in the list although they have no name there (`EQUAL` in `CHOICES`).
- `CHOICES` holds every set of equal functions of the libraries of which the game's addresses show the kept copy (19). A link compares the places in its own map with it; if one is wrong it records its lists (icf.tsv), works out numbers of
  unreferenced COMDATs that give all of them (`pads()`, steers only) and links once more.
- **Every link now prints the runs of code that stand at another place than the game's** (`code at another place than the game's: ..`). It must say 0 before a byte count means anything.
- Our own equal functions need nothing: the order file names all twins side by side.

**5. The class tables of one file** stand in front of its strings, in an order that is neither the names' nor the constructors'. In experiments (build/agent_q29x/vtexp.py, vtexp2.py) the order turns with the NUMBER of declarations in front,
whatever they are, and jumps where the compiler's memory begins a new piece; most likely it follows the addresses of the compiler's own records. So it can be steered with declarations, but not derived. Of our eight files with class tables
seven have several (238 tables, 91 of them in frontend/screenmgr), and in none of them our order is the game's.
**The rule (dp round, pc1; replaces "most likely" above).** The front end (C1xx.Dll 13.10.3077) writes the class tables of a file sorted, falling, by the address of
each class's type record modulo 16 KB: the generic pointer hash `(p >> 2) & 0xFFF`, at C1xx 0x10451E14, the key of the walk at 0x10453D54. The order is fixed in the
object; other files and the link do not matter. Read out of the running compiler, it gave 199 of 199 neighbours right in a file of 200 classes and 30 of 30 in three
other files. A record gets its place where the class is first MENTIONED (a forward declaration counts), in memory where every declaration in front takes its room:
148 bytes a forward declaration, about 160 an `extern int` or a typedef, 960 a class with one virtual function; comments, names, constructors and their order take none
that counts. So the source does decide it, but only as the exact byte sum of everything declared in front, that is the original's exact headers. The game's order does not
say what those were: alphabet, addresses of the functions and of the slots, tried on its five largest groups (91, 58, 49, 45 and 18 tables), fit no better than chance,
so there was no recognisable list of forward declarations. About 220 rows can be steered, but not derived.

**A border between two files shows in block S** (dp round, pc1). Within a file the texts stand last written first, while the data in A stands first written first and its
texts, if the data stands at the top of the file, come last. So where the texts of a range of functions go up again, a new file begins. Checked by the files' own
constants in K: `SetMixVolumes(1, 0.83, 0, 0.14)` in the songs of the music player are the four constants of row 409, and the two rumble scales those of row 30.

**6. Sections cannot stand in for the order.** `#pragma const_seg(".rdata$x")` / `data_seg` / `bss_seg` and `__declspec(allocate)` work under LTCG and sort by the part behind the `$`: a pragma around a definition moves constants, values, strings
and plain .bss. They do not move class tables and float literals, and in the one case tried an object with a constant constructor went to .bss with them, to be filled at start-up (build/agent_q29x/allocexp.py, allocexp2.py). The game's order
shows no use of them; they would be a workaround in every file.

**7. The sample: 54 names and 46 forms in one relink** (build/agent_q29x/mksample.py on a copy of the sources of i41on, relink q29s, 70 files compiled again). The 54 `rename` rows of block D got names whose buckets fit (**workarounds**, chosen
from word lists; they say nothing about the original), 33 plain globals got `= 0`, 13 `CVec2 x;` became `CVec2 x(0.0f, 0.0f);`. Counted in the relink's map, before -> after:

| block | neighbours of one file in the game's order | .. and at the game's distance | whole block: objects at the game's distance to the one in front |
|---|---|---|---|
| D | 54 -> 94 of 98 | 10 -> 76 | 18 -> 92 of 184 |
| E | 42 -> 48 of 55 | 34 -> 42 | 40 -> 56 of 100 |
| F | 1 -> 3 of 3 | 0 -> 2 | 1 -> 9 of 30 |

In D all 121 neighbours of one of our files stand as the buckets say; the 16 that are not in the game's order belong to other files (`move`), or are g_debugVertexCount, which needs another form. So the plan does what it says. The cost: 4,255 of 4,257 functions
(0x30150 and 0x33740 lost, not looked into). Eight `CVec4 x;` of block F could not get their form: our CVec4 has no constructor with four numbers. Nothing of the sample is in src/.

**8. The library bytes.** What each run of finallink_i42own came from, and what tools/finallink.py does now:

| run in i42own | cause | fix |
|---|---|---|
| libcmt 0x24B2C3-0x24D700, 8,003 bytes | matherr.obj loaded too late: its row in config/library_order.txt was `__matherr_flag`, which is a COMMON of 87cdisp.obj, fpexcept.obj and 87except.obj too, and a name that is satisfied loads nothing | `SAME_FILE_NAME`: `__matherr` behind crt0msg.obj |
| 0x24D1DB-0x24D20A, 47 | hooks, lowhelpr, unhandld, validate and ehprolog are the single-threaded libc.lib's in the game (its `terminate()` has 0x34 bytes, libcmt.lib's 0x3C): a file of libcpmt.lib asked for them and was dropped again | b3cxx.lib in front of libcpmt.lib asks for the two names; the objects then come in the game's order |
| voice library 5,102, XONLINE 726, XNET 18 | other copies of equal functions kept (4 above) | `LIBRARY_PADS` (steers only) |
| htons, ntohl | ours were named ?HTONS@@.. / ?HTONL@@.. of sock.obj; the original's .XTLID lists htonl, htons, ntohl and ntohs | `BYTE_ORDER`, `EA_NAMES` |
| 0x3553C4; 0x33E5C 0x8A180 0x18A14D 0x18A8A9 0x1AC4DF | an address in front of or at the end of an object | placerun.py `edge()` |
| the call at 0xFC40A | `func_00011000`, netsession.cpp's name for `??_H` 0x11000, went to a trap byte | `compiler_helper()` |

A row of library_order.txt must not be a name that is COMMON in another file of the library.

**9. The result: finallink_q29z** (snapshot i43on, sources of d780e144a, from nothing with the tool alone): 4,308,992 bytes, 1,749 differ, 1,442 of them in the first 0x1000 (the header with its digests and the signature; tools/xbe_finalize.py puts the original's there once all
sections are equal). 14 of the 17 sections are equal, .rdata and .data among them; 4,255 game functions equal, 2 differ in operands. finallink_i43own had 830,599, finallink_i42own 17,344. The 307 bytes behind the header:

| bytes | where | cause |
|---|---|---|
| 281 | .XTLID | include/eaonline/netconnxbox.h declares XOnlineCleanup and XNetCleanup without `__stdcall`: two rows too many. Shown by running imagebld without the two names: 2 bytes are left, rows 237 and 238, two names of one folded function (0x33A271) in the other order; cause not known |
| 10 | D3D 0x357156 0x357439 0x357522 0x35C744 | the library reads the string "\n" at 0x3B12BC, in the game's part of .rdata: a file of the game has it, none of ours |
| 2 + 2 | 0xD25A3 (in 0xD2020), 0x1BDEC8 (in 0x1BDE00) | crossed addends (its source is changed since, "q31x" 6); the known switch row |
| 8 | 0x23E1E8 | zero bytes in the game between psdp32fa6w7as.obj and psdp16sa6as.obj of the voice library, int3 in ours: probably another build of the object |
| 4 | 0x35BD74 | int3 in the game, 0 in ours, in front of D3D_RD: cause not known |

**10. What a link without tools/placerun.py would need.** That step puts 402,293 bytes into place after the link: K 151,106, S 32,668, P 3,272, A 67,050, B 129,489, C 8,708, L 768, libraries 9,232. The linker itself puts only the start-up table there (55,832), because the blocks lie one behind the other
and one missing byte moves all behind it. So no part of the way pays by itself: every block must be complete, from the front.
1. The libraries' part in front of the game's (.rdata 0x36B7C0-0x3830E0, .data 0x3BFDA8-0x3C7F70): the data of RenderWare and of library files in another version are cut from the original (39,940 bytes) and would have to stand in load order between the real objects'.
2. In the source, by the list of 2: 480 definitions in another form (81 named constants for literals, 96 constructors, 60 without `const`, 43 statics into their functions, 48 `= 0`, 23 zero constructors, 48 start-up values, ..), 593 objects at another place or in another file (388 of them
   strings and class tables), and the file statics, which the list does not hold. P's 284 follow from the code.
3. 54 names in D, and names in G where tools/hdrconsts.py and ownconsts.py say so: chosen to fit, not found.
4. Objects for what is still a copy: 982 bytes of K, 4,764 of S, 2,966 of B, and in A 128,704 bytes of fonts, which are artwork and stay a copy of the user's own file, as the title pictures do.
5. The class tables of seven files: steered with declarations, tried one by one (5 above).

Not possible: to prove a name in .bss, or to know which dropped function held a literal nobody reads. A wrong order in .bss shows only in the addresses in the code; the file has no bytes for it.

**11. What only steers our tools and says nothing about the original:** the numbers in `LIBRARY_PADS`, the 48 copies of the two RenderWare functions, b3cxx.lib, placerun.py itself, the snapshot's tie pads, the names of the sample.

## q31x: the mode tables, and data moved into the game's block

**1. The sixteen mode tables** (0x3A9048-0x3AA240, 67 slots each) come out of the real constructors now. CB3GameMode has the default bodies, each mode its overrides; four modes had no class at all (0x3A9650, 0x3A9C40, 0x3A9FB8, 0x3AA130). Until
then the tables were names whose bytes came from the copy of the game's data: without that copy every virtual call of a mode went nowhere. `tools/slotcmp.py --va 0x<table> --all` on a relink: every slot right or an equal body.

**2. A vector with numbers in the file.** `SVec2Init g_x = { 1.0f, 2.0f };` is an aggregate and lands among the plain values (block A). SVec2Init and SVec4Init have constructors since q31x, so `SVec2Init g_x(1.0f, 2.0f);` lands in the block of the
constant vectors (B) while every reader keeps its macro and its type. 24 files changed, none lost a match. A plain `CVec2 g_x(1.0f, 2.0f);` does the same (two floats need no `__m128`), also as an array `CVec2 a[2] = { CVec2(..), CVec2(..) };`.

**3. Which file a table belongs to** follows from its neighbours in the block, not from its readers: the shaders of graphicsmgr.cpp are not const and lie between the data of skids.cpp and timewidget.cpp; the spark effects' table of effectsmanager.cpp lies in
front of hud/timewidget's (scrapes.cpp); the UI paths stand on both sides of g_eventGroups (events.cpp). A const definition in core/ put them into .rdata, where nothing of the game looks for them.

**4. Fields that were globals of their own.** g_blendFrom1 and g_blendFrom3 (0x3F7174, 0x3F71D4) are `g_blendWaves[2].m_duration` and `[6].m_duration`. The harness cannot tell; the plan of the data blocks shows it, because two objects claim one address.

**5. Two names for one table.** CGraphicsManager::Construct 0x3C8A0 reads nine font words as an array of three records; written with the six names it keeps one crossed `[base + index]` (about 280 forms). `#pragma comment(linker, "/alternatename:array=first
word")` gives the array its place without a second object. The words must then stand in one file, in this order. **Wrong, see "q36x" 1**: it cost InitBlurEffects 0x2EF90 in every link.

**6. A commutative sum that only the whole-program link crosses** (0xD2020: `a.m_events + a.m_crashes`): written as `int n = a.m_events; n += a.m_crashes;` both links load them in the game's order. **Wrong, see "q36x" 2**: that form is the same tie.

**7. In a harness, a constant can lie exactly at `table[-4]`.** 0xF8B90 reads `g_2dCorners[count - 4]`; when the object in front of the table ends 0x14 bytes later, the comparison says "addresses map inconsistently" although the instructions agree. Put
an unused object of the same size in front (the .bss order is large ones last, then the hash of the name).

## q33x: the form of a definition decides its block, and objects that are parts of a bigger one

**1. Which form lands in which block** (one small program with every form, linked with /LTCG, and the relinks of q33x):

| definition | block |
|---|---|
| `CVec4F x(1, 2, 3, 4);`, `CVec4F a[] = { CVec4F(..), .. };`, `CVec2 x(7, 0);`, a struct with a constructor of floats | B, constant vectors (0x3F7CA0) |
| `CVec4F x(0, 0, 0, 0);`, `CVec2 x(0, 0);` | F, zero constructors (0x4A1F70) |
| `int x = 0;`, `T *p = 0;` | E (0x4A1C70) |
| `CVec4 x = CVec4F(..);`, `T x = StartValue(..);`, and any object whose class has an EMPTY default constructor (`CMatrix m;`, `CVec4 v;`, an array of vertices) | G, start-up (0x4A4390) |
| `static T s = value;` inside a function | L, function statics (0x41A4A4) |
| no initialiser, no constructor | D, plain .bss (0x420AD8) |

So an array that lies in G needs `T() {}` in its struct, even when nothing constructs one: SDomeVert, CFeUvRect, CHullVec (B: with the four-float form too). CVec4F has a decorated name of its own, so every extern of the object in headers, files and
drivers changes with the definition. A matrix with numbers is `CVec4F xRows[4]` and a macro.

**2. Several "globals" are parts of one object.** The save flow (0x44BD5C.., `g_saveFlow`, 0xA8 bytes) and the profile's save flow (`g_saveFlowMaster`, 0xD0) are whole objects with their five and six states inside; the states, the pending flag and the
two results had been objects of their own. Two texts were cells of tables (`g_fe_4682E8` = `g_feBoardTexts[6][2]`, `g_fe_56D250` = `g_feBoardRecords[6][2]`). The harness cannot tell; the plan shows two objects that want one address, or a gap of the missing size.

**3. A number that a file's own `kr` constant has at that address.** Each float value has one place among the constants; the file whose row holds the address usually has it under its own name (0x38875C hud/crashstyle's krBreakerWidth, 0x395BF0 C_vt_003AB4E0's
krFirstRowY, 0x395D54 / 58 C_vt_003AB578's, 0x39697C C_vt_003AB490's krRowIconWidth, 0x399654 render_008's krTabLeftWidth, 0x3A1234 C_vt_003A975C's krShotFovWidest). Another file's `extern const float g_k..` with the same value is then a second
object: the reader has a plain number.

**4. core/objdata.cpp and core/vecdata.cpp are empty** (comments only); core/zerodata.cpp keeps the four objects that some 40 harness drivers define beside batch2d.cpp, and g_appCallback, whose file is not known.

## q34x: objects that were too small or members of another one, and the constants' files (2026-12-27)

**1. Nine objects of ours were wrong in the running game while every function that uses them "matched"**, because both comparisons mask addresses. Two static checks of a relink's map against the plan found them: an object whose game address lies inside
another object of ours, and an object with less room up to the next one than the game's.

| object | was | is |
|---|---|---|
| g_vehicleAudioMgr 0x40E120 | an object of 4,424 bytes | `g_soundMgr.m_vehicleAudio` (+0x2E10); its Func_13EF40 looks for the music player at this + 0x34C8, outside itself |
| g_5B93A4 .. g_5E3D6C | ten ints | fields of g_effectsManager's four spark pools and six trails, cleared when the world is released |
| g_fxEpoch 0x60DF78 | a float that stayed 0 | a field of g_effectsManager |
| g_fxFireSys 0x60E200 | an empty struct, 1 byte | five sparks and the generator g_fxRng, 0xF8 bytes |
| g_fxShapeParticles 0x549FE0 | 170 particles | 200 (four pools of 40, 60, 40, 60) |
| g_trailMemory 0x47A270 | 16,384 bytes | 0x1AC00 bytes (g_trailMemorySize) |
| g_streakVerts 0x4D9430 | 256 vertices | the room up to 0x5492B0: a list of up to 540 segments, four vertices each, no limit in DrawList |
| g_contactScratch 0x5A62D0 | one vector | a CManifoldWork, 0x1390 bytes: every contact of two hulls wrote behind the vector |
| g_raceKfsLoad 0x47A0D0 | six of its fields globals of their own | CPlayerFlow::Setup resets the loader's file and state |

**2. Function statics have no line in the linker's map** (block L 36 of 41, H 10 of 11): their order shows only in tools/dataplan.py --check or at the operands in the linked code.

**3. A constant's one copy** stands in the first file of the link order that defines it, and often no reader is known there (0x384208 in front of padbuttons.cpp's own 0.15, 0x3A2808 in aituning.cpp, 0x39D074 in carscrape.cpp). The definition moved there with a
comment; the readers keep the extern. 0x3925A4 had two names (g_k3925A4, krBoardTextScale) and was in the program twice.

## q32x: the last bytes behind the header, and a header of our own (2026-12-27)

**1. The 307 bytes of finallink_q29z** and what each came from:

| bytes | where | cause | fix |
|---|---|---|---|
| 281 | .XTLID | XOnlineCleanup and XNetCleanup declared without `__stdcall`: two undecorated names more in the map | include/eaonline/netconnxbox.h, two stand-in files |
| (2 of them) | rows 237 / 238, _ntohs and _htons of 0x33A271 | imagebld takes the map's order; the linker sorts its table of names by address with an unstable sort, so the order of two names of one address depends on all names of the program | finallink.py `imagebld_map()` exchanges the two lines in imagebld's copy of the map (**steers only**) |
| 10 | D3D 0x357156 0x357439 0x357522 0x35C744 | `"\n"` at 0x3B12BC. It stands right in front of `"GtCommVa%04d"` of CValueRegistry::Register, and strings of a file stand last written first: a function of valuedb.cpp behind Register had it (or an early one of cgsid.cpp), and the linker dropped that function | src/cg1/valuedb/valuedb.cpp `ValueDBEndLine`, which **stands in** for it; what it did is not known |
| 2 | 0x1BDEC8 | cases 1 and 2 of BuddyStateCallback have an error code of their own (0); the compiler then leads the table's two entries past the tests behind the switch | src/cg1/online/lobbyclient.cpp |
| 8 | 0x23E1E8 | 3 below: psdppxm6ca.obj, of which nothing is used, was loaded between psdp32fa6w7as.obj and psdp16sa6as.obj, in the order psdpca.obj names them | finallink.py `SAME_FILE_NAME` |
| 4 | 0x35BD74 | 3 below: our own empty D3D section in the first object | finallink.py `SECTION_ALIGN` |
| 2 | 0xD25A3 | q31x's | source |

**2. libcpmt.lib's file is string.obj**, the errors of std::string. (q29x) knew only that a file of that library asked for `__CxxFrameHandler` and `__EH_prolog`. Following the linker's search for each of its 76 files (cpsim.py), string.obj is
the only one that brings the five runtime files in the game's order without iostream or locale objects, which have start-up functions. It also throws, so throw.obj comes with it, and its one variable is in the image: a pointer to
`__CxxUnhandledExceptionFilter` (0x24D25C) at 0x3C6F3C, in front of frame.obj's own one at 0x3C6F40. So some function the linker dropped used a std::string. b3cxx.lib is gone.

**3. When Link.Exe leaves padding at 0.** Code padding is int3, but the bytes behind an EMPTY contribution of small alignment stay 0 (padexp.py: an empty .text of alignment 1 or 4 between two functions gives 00, of alignment 16 int3). So 00 between
two library files in code says that a third file stands there whose functions were all dropped; the undefined names of the file that asked for the neighbours tell which. In a section with code from LTCG an empty native contribution stands behind that
code, whatever object it is in.

**4. The header.** What a build gives, once it is made the same way, and what only the original has:

| field | from |
|---|---|
| list of libraries: LIBCPMT between LIBCMT and LIBC | string.obj (2) |
| XONLINES flags 0x2007, XVOICE 0x4004 | the build record (.XBLD$V) in the files of the copies of the two libraries, `LIBRARY_QFE`: the low 13 bits are the QFE number. The two numbers are read off the original's header, as the files of the other version are |
| certificate: online service 0 | imagebld `/TESTSERVICE:PROD`; the default is PART |
| file name in the debug path, twice | the PE file is called Burnout3_External.exe for imagebld |
| number of libraries, the addresses behind the list, image size, section headers and digests | follow |
| entry point and import table with the retail keys | worked out (Microsoft's signing tool changes them) |
| **copied**: signature (256), 16 other signature keys (256), security flags, code encryption key, certificate's time | Microsoft's, made when the title was signed |
| **copied**: time stamps of image and PE file | the two seconds at Criterion, one apart |
| **copied**: PE base address, PE image size | 0x11000 less the PE headers' size (0x4E0; ours, without the tool's own sections, would be 0x4C0: one to four compiler versions fewer in the "Rich" list, which RenderWare's extracted objects do not carry), and the size with everything imagebld drops |
| **copied**: folder of the debug path (70) | Criterion's disk |

tools/xbe_finalize.py keeps the built header, puts in these fields (`COPIED`, 552 bytes, and the folder), prints them with their reasons, and writes nothing if one other byte of the file differs, in the header, a section or between two sections.
Until then it had put the original's whole header on any body with the right digests.

## q35x: every global's extent against the game's code, and names nothing defines (2026-12-27)

`python -X utf8 tools/objextent.py RELINKDIR` compares all 2,200 globals of ours with the game: declared size (from clang-cl) against how far the game's code reads or writes from the address (block copies, fields through callees, loops with a constant
end, bounded indices), one object inside another, two objects at one address, `IN_OBJECT` members behind the end, operands of matching functions that lie in another object of ours than the game's (APART), and variables the link found nowhere (UNDEF). Its
text explains the false rows; config/objextent_ignore.txt names the ones that stay.

**1. What was wrong in the linked program**, again in functions that all "match":

| object | was | is | in the running game |
|---|---|---|---|
| g_vecX, g_vecY, g_vecZ 0x3F8110 | aliases to g_vecXData .. spelled `VCVec4` since q33x; CVec4 is a struct, `UCVec4` | src/app/setstate.cpp | undefined, so every reader took the first bytes of the image as an axis: all identity matrices (0x1871E0, 0x1A8C90, 0x1C8770 ..) |
| g_uiFadeTable 0x49FAC8 | an object of 8 bytes | `g_2dCorners[n - 1]`: g_2dScratch begins at 0x49FAD0 and the "table" starts one entry before it | CHudSprite::SetPromptText and its inline copies take a text's width from its last corner; they read memory nobody writes, so each text counted as one character wide: anchored wrongly, never shrunk to its field |
| g_flow47A134 0x47A134 | defined nowhere | `/alternatename` to g_replayCameraBase | the race's camera records came from the image's header |
| g_streamGroupLevels 0x4A1BE8 | 13 groups; g_musicVolumeScale 0x4A1C54 a float of its own | 16 groups (0x1CD490 sets 16), the scale is `[13].volume` | the music's volume was multiplied with a 0 nothing ever wrote: silent; 24 bytes behind the array overwritten |
| g_netSession 0x572980 | 0x30DF0 bytes | 0x30E28 | session start and the peer look-up wrote up to 56 bytes behind it |
| audio/layeredloop's ten tables 0x40F798 | arrays of their own | members of g_soundMgr (+0x4488) | none: zeros on both sides |
| g_streakVerts, CAITuning, g_feTitleIconIdx | 14,324 vertices, 0x180 bytes, ten entries from 0x3EBC52 | 14,320, 0x130, four from 0x3EBC58 | none: too big, over start-up constants, g_trailMemory and the end of g_c518Table |

**2. An `/alternatename` whose left side is misspelled fails silently.** The name stays undefined, /FORCE gives it the image's base, and masked comparisons agree. After writing one, look for the name in the relink's link.log (`unresolved external symbol`)
or for an UNDEF row. The letter in front of the class name is U for struct, V for class; the map shows the right spelling.

**3. No class of ours is too small where memory is made for it**: the game's own code has no `new`; of the 35 class names with two sizes in our files (views of the front part of a class) none defines an object with the smaller one
(`objextent.py --classes`).

**4. progress.py and stale DLLs.** Its include scan is complete (against CL's /showIncludes on every file). The hole was the cache: a build that failed, or a run stopped before it wrote its cache, left another DLL under the old entry; with the old text
back the TU was "cached" while datacheck, argroles and the like read the other build. An entry now names its DLL's size and time, and a failed build drops the entry.

**5. A start-up constant that other files read under a second name.** An alias needs the constant `extern`, and LTCG holds only a constant no other file can see in a register over a store. So it works for some
(g_aiRiskScale = ai/aiavoidance's krInvMoveTime; g_fe_571A54, g_fe_57198C, g_fe_5719D4 = C_vt_003AB500's krLabelPlace, krPulseRowOutAnchorX, krLeftRowsLeftX) and costs matches elsewhere (krRandomIntToUnit: 0x48C00, 0x4C390; krScreenBottomY / krScreenRight:
0x53700, 39; relink q35b). There the second copy stays until the readers get the inline function that reads the constant. Same values, no effect in the game.

## q36x: the fonts are three objects, a sum read through `this`, and a tie in a start-up function (2026-12-27)

**1. When VC moves the load of a global in front of stores through pointers** (InitBlurEffects 0x2EF90, 39 in every link since q31x). The game loads four font words early, between the first stores into the manager. The nine words at 0x3E7B98 were tried as

| form | 0x2EF90 harness | whole-program link |
|---|---|---|
| nine plain variables, one with an `/alternatename` array on top (q31x) | 0 | 39 |
| an array of three records | 39 | 39 (q36a) |
| one struct with three records as members | 39 | |
| three struct objects, a function elsewhere takes `const SBitmapFont &` | 0 | 39 |
| three struct objects, nobody takes an address | 0 | **0** (q36b) |

So a load moves only when it is a member of a plain struct object (or a plain variable) AND no function of the program takes the object's address. A reference parameter of a `__forceinline` function counts as taking it, although the generated code has no
address; so does an alias to an array. The harness of 0x2EF90 cannot show it, because the other function (0x3C8A0) is in another file: a function that matches in its harness and loses rows of early loads in the link is a question to every OTHER user of
that global. include/render/bitmapfonts.h; `python tools/dllcmp.py 0x2EF90 InitBlurEffects RELINKDIR --game --mask`.

CGraphicsManager::Construct 0x3C8A0 then has to take the words by value. The order inside `[base + index]` follows the numbers of the address temporaries, so it depends on forms far from the row: the null test inside the copy helper with a flag, a
`CPackedTable *const &` on the copy and `const int &k = i;` in the second register loop (2 of 192 combinations of the last grid; about 2,500 forms in all).

**2. A sum of two members of a global is a load-order tie; the same sum in a member function is none** (0xD2020: +0x194 and +0x198 of g_calculatedData). `g.a + g.b` and `int n = g.a; n += g.b;` are the same tie: crossed at 25 of 64 pads of the harness, and
in two of the last links. `int NumAllEventsUnlocked() const { return m_numEventsUnlocked + m_numCrashesUnlocked; }` is right at all 64: read through a pointer the two loads are placed in the order written. The masked score is 0 either way; the operands have
to be compared (final link, or the offsets of the relocations). The game probably had this function. Use it before any pad when a tie is between two members of one object.

**3. The tie of start-up function 0x2BF270** (the table g_fe_419B90 of assets/vehiclelist.cpp: 0x49B or `&g_uiItems3EDE38` in EBP). 46 constants of three uses each compete for one register, the list goes through an unstable sort, and the function is right at
6 of 64 harness pads. About 18 forms of the table do not change that. Start-up functions stand in no score, and the old start-up comparison pairs only the first 128 instructions, so every relink called such a setting proven.
- `python tools/hdrlink.py startup DIR` compares every start-up function of a link whole, addresses masked (8 s, exit 1 on a difference).
- tools/tiepads.py: rule `startup TU` in config/ties.csv. `auto` and `link` run that comparison after each relink, for ALL start-up functions, and a setting is proven only when it is empty.
- Prediction: such a function depends on the chains of its 64 symbols alone. In the link they are first named by two objects, in the harness by others, so the harness row at 64 pads does not carry over. `learn_startup` rebuilds the link's distances in the
  harness (one object per symbol, a pad of the right size in front of each) and tries all 64 chains, 11 s. For four finished links the prediction was the real state (two right, two wrong). No pad goes between its two objects.
- Traces were kept under the folder's last name, so the links of two trees named `tiepads` shared one. A trace now names its folder.

## q37x: strings and float literals: what the source decides and what only the link line can set (2026-12-27)

Question: can the linker place the blocks of .rdata that LTCG makes itself, S (class tables, strings, `static const` of functions; 0x3A8300-0x3B1684) and P (float literals; 0x3B1684-0x3B2354), without tools/placerun.py?
**Answer.** K (named constants) and the strings of S follow from the source: which file holds a definition, in which order, in which form. The order of the class tables of ONE file does not (a hash of the compiler's own addresses), and P does not follow from
S, K or the order in a file either, but from the order in which LTCG generates the functions, so from the call graph. Both can be set from outside by files whose code nobody calls (tools/steerdata.py; **steers only, no fact about the original**).
What keeps the whole block from standing in place is in front of ours: the library constants 0x36B7C0-0x3830E0 (5).

Objects that the linker sets right by itself (tools/dataplan.py on final links from nothing; i46own = the sources without this batch):

| block | i45own | i46own | q37t | of these still `form` / `move` |
|---|---|---|---|---|
| K | 306 of 403 | 307 of 402 | 339 of 408 | 68 / 1 (i46own: 88 / 7) |
| S | 1,378 of 1,821 | 1,384 of 1,821 | 1,426 of 1,809 | 19 / 364 (i46own: 33 / 404) |
| P | 494 of 788 | 494 of 788 | 494 of 788 | 6 / 288 |

A constant with internal linkage has no name in the map and so no row: 29 rows of i46own's K are gone for that reason (22 were not in place), 19 are new (all in place). One row was in place and is not now: 0x3A3408 (rule 9b).
The rows of all other blocks are the same in i46own and q37t. The first block is still set by tools/placerun.py as a whole (about 503,000 bytes in all blocks, 502,000 in i46own), and will be until 5 is done. The final link `build/finallink_q37t` has the original's SHA-1,
with the parts that are copied from the original as in i46own (its log lists them).

**1. Rules** (each measured on small programs, `/GL /LTCG`, VC 7.1; the generation order is ltcg-data-layout.md 5's, confirmed)

| # | rule | consequence |
|---|---|---|
| 1 | A file with one function that nobody calls still decides order and leaves nothing behind under `/OPT:REF`. Texts: a file in FRONT of the owner, written in reverse. Class tables: one file per table in front. Float literals: a file at the END of the link line, in reverse | the mechanism of steerdata.py |
| 2 | `/ORDER` moves data COMDATs (`??_C@`, `??_7`, `__real@`) but to the front of all of .rdata, and never a plain named constant (LNK4065) | unusable for S and P |
| 3 | `#pragma const_seg` moves strings and named constants, not class tables or float literals | likewise |
| 4 | A number among the strings is always a `static const` INSIDE a function. No other form writes one there | eleven floats and two tables of S (corona, environment, BoostFlameSide0, 0x3B03C0) |
| 5 | A text belongs to the file that has the function's definition, also when the function is expanded in another one | a text in the wrong file = a function (or header) in the wrong file |
| 6 | Class tables of one file: order of a hash of the compiler's record addresses | not derivable from the source: 215 rows |
| 7 | Generation order = order of P: functions without callees left to generate first, the last file to the first, in a file the last function first; then their callers, again from the end. Where a call stands in its caller, and where the caller stands, does not matter. Exported functions and those in tables come last. A function nobody calls is generated too | P depends on the call graph of the WHOLE program |
| 8 | One address per value: the first generated function that reads a value decides for all. It read a named constant: every literal of that value in the program uses the constant. It read a literal: the pool's | why P holds values that the game reads from K, and K's readers sit in the wrong place |
| 9 | **The constant must have INTERNAL linkage** (`const float krX = 0.1f;`, own or a header's) and the function of ITS OWN file that needs the number must read it by name. With an `extern const float` the same reads move loads in other functions | **the form for "needs a named constant" that changes no other function**; it settles p576 and q28x |
| 9b | A name for other files: `extern __declspec(selectany) const float g_kADDR = 0.1f;` in the owner's file. Reads of it are reads of the value (rule 8), and the linker drops an object whose address nobody takes: in q37t 5 of 7. The volatile reads `*(const MATCH_VOLATILE float *)&g_kADDR` of 0x122500 (src/traffic/carbody.cpp) take it, so g_k3A3408 and g_k3A69B4 stay as 4 bytes outside K and 0x122500 reads those: open. (The older way, `#define krX g_kADDR` and `extern const float g_kADDR;` in front of the includes, keeps the file's run too, but makes the constant external) | |
| 10 | Under rule 8 a `static const float` at FILE scope that nobody reads stays in K all the same; inside a function it leaves nothing | a name that only a match needs and that the game's K does not have belongs inside the function |
| 11 | An array or struct of 64 bytes or more stands on 8 bytes in K, a smaller one on 4 (measured 16-260 bytes) | a run of numbers that starts at 4 mod 8 is not one big object: 0x3973C4 (ten pairs), 0x3A0A64, 0x3A0B5C |
| 12 | `selectany` tables of a header (D3D8.h) stand with the first file that includes it. COMDATs of the FIRST object stand in front of K | D3D8.h is not in core/vectorconstructor.cpp |
| 13 | `struct __declspec(novtable) C;` in front of a header holds for the class defined there | a dead class table can be emitted without its base's |
| 14 | 0.0f comes from the pool in `*f > 0.0f`, -0.0f in `*f > -1.0f * 0.0f`; an assignment makes no literal of either | |

**2. S: 443 of 1,821 objects were not in place. Causes**

| cause | rows | state |
|---|---|---|
| Class tables: rule 6, and behind them everything of the file that needs its tables first | 215 | steered only |
| Definitions with texts at the bottom of our file that stood at the top: feloadtask, worldtime, audio/trackaudio (41 texts), C_vt_003AD130, vehicleaudiomgr, trackbloom, `"D:\\"` (0x3A69B0, now cg1/input/pad.cpp) | 47 | source repaired |
| One file of ours is several of the game's: audio/vehicleaudio.cpp (rows 389-391), trafficaudio.cpp (397), camera/cameratuning.cpp (443-445), profile/profiles.cpp (31), musicplayer.cpp (411) | 97 | open: tools/filesplit.py |
| Two files of ours are one: row 544 (cg1/online/rankresults, 006, 008 with C_vt_003AC6F8), row 543 (online_001 with C_vt_003AC7CC) | with the next two | open: tools/filemerge.py |
| A text also stands in an earlier file: an inline function of a header, or a function that was dropped: `%s/%s` 0x3AA4F4, `None` 0x3AAE64, `.cfg` 0x3AAEDC, VehicleMaterial's 0x3AAEE4/0x3AAF14, COMPCAR1 0x3AB404, `%s` 0x3AB410, `Normal` 0x3AC8DC, ` ` 0x3AC8D8, `%s%s%s%s` 0x3AF1A0, `%d,` 0x3B12F8 | ~14 | evidence for a function there, not written |
| A text that only the EA libraries of ours read and a game file had first: `F` 0x3AC3EC, `l*` 0x3B1454, CPAT 0x3B1500, DUPL 0x3B1644, `unknown` 0x3B167C, four of the UPnP client | 9 | open; they also stand in the library block now |
| Our text stands in an earlier file than the game's: `%d.%d.%d.%d` (0xFBDD0), `0.0.0.0` (0x102470), `GtCommVa%04d` (0x10C5B0), TOS (0xA5AA0), PERS (0x97EE0), Offline (0xBBB10), .. | ~20 | open: those functions stand in the wrong file or their text comes from another function |
| Form: function statics, plain texts (`"|"`, `"Ghost car"`), car class tables written as const structs (0x3B1108-0x3B1240) | 33 | source repaired but for the 8 car tables |

**3. P: 294 of 788 not in place.** The game's functions are all ours and equal, so the order differs only where the call graph does: functions the game dropped, our file cuts, and rule 8 (86 values of our pool that the game reads from K or S: gone when the
constants are named at their place). A right S, K and file order alone cannot give P. With one function per literal at the end of the link line 766 of 781 stood right; the 15 others were zeros and doubles (rule 14, now handled).

**4. K: 97 of 403 not in place.** The rows "needs a named constant" (88) are rule 8, not a missing definition: the constant is there, but every reader uses the pool's copy, because the owner's function has a number in the source. p576 and q28x had named such constants and lost
about 20 functions elsewhere; the cause is the linkage (rule 9). Whole-program relinks:

| relink | constants read by name | functions lost besides ties |
|---|---|---|
| q37n | all 92 that were wrong, through external constants (a function at the end of the link line) | 21 (0x19900, 0x54D90, 0x56300, 0x56570, 0x63050, 0xC24E0, 0xE7C40, 0x11AC30, 0x11ECF0, 0x1239C0, 0x132950, 0x13FE10, 0x1434E0, 0x14A710, 0x14B3D0, 0x16AFD0, 0x16D420, 0x176AF0, 0x1A03F0, 0x1A7210, 0x1B5000) |
| q37p | the same, with a pad of 20 symbols in front of cg1/input/pad.cpp | the same 21, so it is no load-order tie |
| q37b | 5000 (0x3A3408) through an external constant, read in CBreakerState::AwardTotal | 3 (0x132950, 0x14A710, 0x176AF0) |
| q37i | the five of cg1/input/pad.cpp in CXInputPad::Init and 5000 / 10000 in AwardTotal, internal | 0; 0x132950 and 0x1B5000 read the constants, as in the game |
| q37j | 24 more in 15 files (radialblur's irradiance, world/trafficcars, corona, hud/hudscore, hud/scorelist, hud/stylisedtext2d, C_vt_003AB4F0 / 4E0 / 5B8 / 5D8, C_vt_003AB368, playercarrumble, vehicle/hullcollision, audio/trackaudio, score/boostfx), internal | 0 |

`python -X utf8 tools/namedconsts.py SNAP` lists what is left with the source lines to change. Of 73 values after q37j: 18 stand as numbers in the owner's function (extern constants of older batches, and render/eatrax.cpp: in DrawEATrax 0x2DF00 all 28 pairs of its eight texture coordinates can be read by
name, but none of the 33 larger sets tried, of 219; reason unknown); 21 are read by name but not by the first function (not traced which one); 34 are read by no function of their file in the game: the original's reader was dropped or expanded elsewhere.
A leaf function nobody calls that reads them by name would set the address (rule 1); that is a stand-in and must be called one.
20 files were added for rows that had none (app/cpumonitors, render/partmode, ..; their constants only). `python -X utf8 tools/krows.py SNAP` compares every file's constants with its row, dword by dword (seconds; `--src` compiles the files again, minutes): 519 of 621 files
right before, 591 of 641 after.

**5. The library block 0x36B7C0-0x3830E0 (697 objects, 96,544 bytes): what is missing before OUR first byte can stand in place by the linker alone.** 613 objects follow in the game's order, but only the first 2,624 bytes are at their address. In order of effort:
1. five native floats of core/pooldata.cpp stand among the libraries' (g_k386EF4, g_k3B168C, g_k3B172C, g_k3B1A20, g_k3B1A54): matches need their values hidden, so they must go behind the last library object;
2. ~24 holes of 4 bytes (0x36C2B0 0.8, 0x36C2B4 2.5, .. 0x3731FC, 0x373BB8): library copies of a value that the game's libraries share with K under rule 8;
3. the five EA texts of the table above;
4. a 0x10-byte table that ours keeps in dsapi.obj, the game in mcpvoice.obj (0x36C17C); xvoice's hawk2 (0x3710D4) and networkqueue (0x3710F0) in front of nciscmr3200 (config/library_order.txt);
5. xvoice is another QFE in the game: com_wmsrom.obj, wmsdecrom.obj and com_wmsapf.obj have single sections with the tables in reverse order, 9,536 bytes of other content (0x374CDC, 0x374ECF, 0x376068, 0x37E058). `libplace.qfe_parts()` takes only objects whose
   code differs; it would have to take these. 21,534 bytes are copied from the original there today.

## q38x: what the equal SHA-1 covers up (2026-12-27)

The final file has the original's SHA-1, but tools/finallink.py and tools/placerun.py take some bytes from the original and choose addresses with its help. The tables below are the whole list; the tool writes them, nobody edits them by hand:

    python -X utf8 tools/finaldiff.py --dir LINKDIR; python -X utf8 tools/imagestatus.py --dir LINKDIR --covered docs/research/final-link.md

**What was found and repaired**

1. *Wrong values* (18 bytes in i46own, 12 in q37t): none was an error of ours. 12 are the three pointers to the fonts' pictures (0x3E7B98, 0x3E7BA4, 0x3E7BB0): the pictures are artwork that no source defines, and placerun.py had no place for their zero-filled stand-in,
   so the pointer had nothing to be compared with. The stand-in now gets the address of config/symbols.csv. The other six bytes were pairings of i46own (one of two copies of the text "None", 0x3EC098; a stretch that began two bytes late, 0x3F817E).
2. *Shaders* (0x3E7D58-0x3EAD54, 12,284 bytes) counted as copies although render/graphicsmgr.cpp has them: tools/datadefs.py copied the file's `#include "shaderdata.inc"` into a stand-in file, so every shader had a second definition and the map named that one.
   Tables in `.inc` files are left out of the stand-ins now.
3. *Nine names of literals* (g_k3B1684 .. g_k3B1B68) that several files read and nobody defined: core/gamedata.cpp.
4. *Data that nothing reads* (2,064 bytes, 27 files): vectors and one table of 18 function pointers. Unread data is dropped neither by the original's linker nor by ours, as long as it has external linkage, so its place says which file it belongs to: behind that file's
   header constants, in front of the next file's (config/xcu/header_profiles.csv). Four files showed that a header or an own constant was missing: assets/hull and string/utf8checked (a third set of axes), world/trafficdraw (0x4175F0-0x417670 stood in trafficsystem.cpp), timer/datetime (2^32 in front of the maths constants).
5. *A second object for one of the game's*: DrawHelpBox read a copy of the help bar's 1 / size (0x407300) of its own; it reads the file's constant now. What is left of this kind is table 4.
6. *Eleven constants of 4 bytes* (330 in render/eatrax at 0x3865D4, ..): two files have a constant of one value, and our code reads the other one of the two than the game's (27 of C_vt_003AB510 instead of hud/hudscore's, at 429 places; "q37x", rule 8). placerun.py put the
   one that is read at the place the game reads, and left its own place empty. The two change places now, so that both are there; the owner that the place names is then the wrong one of two equal numbers. build/reports/namedconsts.tsv has the list and what is left to do in the source.
7. *The last slot of g_vtAICar* (0x3B1264) was right in ours and not recognised: placerun.py ended the table one slot early.

**Still copied though ours has it.** Three stretches of the maths header's axis vectors, 266 bytes (0x3F8210, 0x3FB412, 0x40A912): our files have such vectors (2,037 sets in the whole-program link, the game 2,034), but placerun.py finds no pairing for these.

**The choice among equal functions moved.** With these sources the numbers of q37t no longer made the linker keep the game's copy of xvoice's CallEncoderWithStack (0x251036): 470 bytes of .text differed in the first link of q38x. No numbers of two kinds of unreferenced COMDATs do it
(48 x 48, ten sizes), three kinds do: 36 of 1 byte, 26 of 0x1000, 51 of 0x30 (LIBRARY_PADS in tools/finallink.py; tools/linkicf.py `pads()` searches three kinds by itself now). This only steers the linker's sort and says nothing about the original's files.

**What the tables say in short.** What can still become ours is table 2's rows in the game's own code (rule 8), RenderWare's graphics part (in work, src/renderware/) and the library files of other versions, if their files turn up. The fonts and pictures stay in the original.
The 39 traps of table 3 are methods of two library classes whose files exist only in other versions; the linker needs a name for them while it reads those libraries, and no instruction of the program refers to one.

<!-- covered: begin (written by tools/imagestatus.py --covered) -->

Link: `finallink_i51own`. Every number is read from that folder.

**1. Bytes of the original in the file: 272,253 of 4,308,992.**

| where | bytes | what | kind |
|---|---|---|---|
| header 0x004 | 256 | signature: Microsoft's RSA signature of the header: needs their private key | cannot be made |
| header 0x114 | 4 | time stamp of the image: the second imagebld ran at Criterion | cannot be made |
| header 0x13c | 4 | PE base address: 0x11000 less the size of the PE file's headers (the original's 0x4E0): depends on the sections and on the list of compiler versions in a PE file nobody has; RenderWare's objects are among them | cannot be made |
| header 0x140 | 4 | PE image size: counts the parts of that PE file which imagebld throws away (relocations, start-up code, import names) | cannot be made |
| header 0x148 | 4 | time stamp of the PE file: the second the linker ran at Criterion | cannot be made |
| header 0x188 | 4 | certificate: time stamp: when Microsoft made the certificate | cannot be made |
| header 0x254 | 256 | certificate: 16 other signature keys: written when Microsoft signed the title | cannot be made |
| header 0x35c | 4 | certificate: security flags: written when Microsoft signed the title | cannot be made |
| header 0x360 | 16 | certificate: code encryption key: written when Microsoft signed the title | cannot be made |
| header 0x898 | 70 | debug path: folder: where the PE file lay on Criterion's machine | cannot be made |
| 0x31BB1D-0x3201E1, 0x320D21-0x32501F, 0x32D0A7-0x331CF8 and 6 more | 103,768 | Network libraries | code |
| 0x7740E0-0x7778E0 | 14,336 | Title pictures | artwork |
| 0x241FE0-0x243215, 0x24F200-0x24FAAF | 6,884 | Voice library | code |
| 0x1D7D85-0x1D7D90, 0x1D9632-0x1D9640, 0x1DABF2-0x1DAC00 and 120 more | 946 | RenderWare | code |
| 0x3C84D8-0x3E7B98 | 128,704 | game: fonts (artwork) | data |
| 0x374ECF-0x375EF8, 0x376068-0x376548, 0x37E058-0x37EF94 and 9 more | 13,169 | data of library files of another version | data |
| 0x36C38C-0x36C390, 0x36C41C-0x36C420, 0x36C5D4-0x36C600 and 45 more | 2,122 | RenderWare's data | data |
| 0x773BA8-0x773BAC, 0x773C30-0x773EFA | 718 | data of xonlines.lib:storul.obj | data |
| 0x3C5C58-0x3C5CD8, 0x773408-0x7734E6 | 350 | data of xonlines.lib:kerberos.obj | data |
| 0x3AAE64-0x3AAE6C, 0x3B1818-0x3B181C, 0x3F8210-0x3F823C and 2 more | 278 | game: data without an object of ours | data |
| 0x3C4488-0x3C44C8, 0x772C58-0x772CE0 | 200 | data of xonlines.lib:logon.obj | data |
| 0x373FF8-0x374010, 0x3C60C0-0x3C60F8 | 80 | data of the XHV voice wrapper | data |
| 0x36C2B0-0x36C2B8, 0x36C2C8-0x36C2CC, 0x36C2F0-0x36C2F4 and 8 more | 60 | literals of libraries | data |
| 0x3C5D88-0x3C5D90, 0x773EFA-0x773EFC | 10 | data of xonlines.lib:msasn1.obj | data |
| 0x7734E6-0x7734E8 | 2 | data of xonlines.lib:messaging.obj | data |
| 0x3EC098-0x3EC09C | 4 | data of ours with another value (`wrong`) | data |

The game's data without an object of ours, piece by piece:

| where | bytes | names in config/symbols.csv |
|---|---|---|
| 0x3AAE64-0x3AAE6C | 8 | - |
| 0x3B1818-0x3B181C | 4 | - |
| 0x3F8210-0x3F823C | 44 | - |
| 0x3FB412-0x3FB4B2 | 160 | - |
| 0x40A912-0x40A950 | 62 | - |

**2. Operands: 46 read another object of equal value in our link** (their 4 bytes are the game's address all the same; `todo` in imagestatus.py). 447 more are at the edge of an object, where the address alone does not say which of the two neighbours is meant; there the game's distance decides.

| in | operands | which |
|---|---|---|
| game | 1 | 0x12260E (0x372B20 for 0x3A69B4) |
| xvoice.lib | 35 | 0x2282F0 (0x39CC00 for 0x371120), 0x2282F6 (0x3A2D54 for 0x36C2F0), 0x2282FC (0x3A2D54 for 0x36C2F0) .. |
| Xbox libraries (section DSOUND) | 4 | 0x2FC9EA (0x3A2D50 for 0x36C2B4), 0x2FC9FA (0x3A5600 for 0x36C2B0), 0x2FD0E6 (0x3A7ED8 for 0x36C2C8) .. |
| Xbox libraries (section WMADEC) | 4 | 0x30AA32 (0x3A5600 for 0x36C2B0), 0x30AA48 (0x3A55F8 for 0x36C2F8), 0x30AACF (0x3A55F8 for 0x36C2F8) .. |
| RenderWare | 2 | 0x1E08A8 (0x3A7ED8 for 0x36C2C8), 0x1F0B13 (0x39A25C for 0x36D6B8) |

**3. Symbols our link lacks: 39, used at 0 places of the finished program.** /OPT:REF drops the functions that name them.

| class | named by | symbols | uses |
|---|---|---|---|
| - | b3ea.lib(vecdtor.obj) | 1SVecDtor | 0 |
| CLocalTalker@XHVNamespace | xvoice.lib(xhvengine.obj) | AssignUSRInfoToLocalTalkers, ClearUSRInfo, GetLocalTalkerStatus, GetProcessingMode, SelectVocabulary | 0 |
| CXnIp | xonlines.lib(xnet.obj) | IpCreateKey, IpGetBroadcastVersionStatus, IpInAddrToServer, IpInAddrToXnAddr, IpTsAddrToInAddr, IpXnAddrToMachineId | 0 |
| CXo | xonlines.lib(accounts.obj) | ClearAllTicketCache | 0 |
| CXo | xonlines.lib(contenum.obj), xonlines.lib(xonline.obj) | _XOnlineIsLoggedOn | 0 |
| CXo | xonlines.lib(match.obj) | XOnlineGetNatType | 0 |
| CXo | xonlines.lib(presmsg.obj) | MessagingGetMessageContext, MessagingGetUnusedProperties, XOnlineMessageDetailsGetResultsProperty, XOnlineMessageSetProperty, _XOnlineMessageGetProperty | 0 |
| CXo | xonlines.lib(presmsg.obj), xonlines.lib(teams.obj) | MessagingEnumerateInternal | 0 |
| CXo | xonlines.lib(stats.obj) | IsUserLoggedOn, StatsContinueUpload | 0 |
| CXo | xonlines.lib(xonline.obj) | XOnlineChangeLogonUsers, XOnlineChangeLogonUsersTaskGetResults, XOnlineFriendsGetLatestByFocus, XOnlineFriendsRequest, XOnlineGetNotification, XOnlineGetNotificationEx, XOnlineMutelistRemove, XOnlineMutelistStartup, XOnlineRetrieveLogonState, XOnlineSilentLogon, XOnlineTitleIdIsSamePublisher, _XOnlineClearServiceTicketCache, _XOnlineDontUseTicketCacheOnNextLogon, _XOnlineGetLogonUserPrivateFlags, _XOnlineLogonTaskGetStatus, _XOnlineReadAcceptedGameInvite | 0 |

**4. Names that no source file defines: 30, 28 of them used.** tools/ltcgfull.py defines them in stand-in files, so our link has a second object where the game has a part of another one (or RenderWare's variable); in the file they coincide only because tools/placerun.py writes the game's address.

| name | game address | operands |
|---|---|---|
| g_globalFontData | 0x3C84D8 | 1 |
| g_fontTexDictGlobal | 0x3C9BB8 | 1 |
| g_headFontData | 0x3D9CB8 | 1 |
| g_fontTexDict2 | 0x3DA2B8 | 1 |
| g_smallFontData | 0x3E23B8 | 1 |
| g_fontTexDict1 | 0x3E3A98 | 1 |
| g_feArrowTexture | 0x464654 | 5 |
| g_feFlagBoxTexture | 0x464688 | 1 |
| g_textBank | 0x4D532C | 15 |
| g_snapshot | 0x64B288 | 22 |
| g_slotCars | 0x64B380 | 3 |
| g_localSlotA | 0x667E90 | 3 |
| g_fxContactCount | 0x734FA0 | 3 |
| g_pickupState | 0x73A164 | 74 |
| standin_end_g_pickupState_0073a164_57db4cf8 | 0x73A164 | 10 |
| g_rasterExtOffset | 0x759288 | 1 |
| g_glowViewBlock | 0x7592A0 | 1 |
| g_blurSlotList | 0x75D2A0 | 22 |
| g_rsValueTab | 0x75D4A0 | 35 |
| g_blurSlotValue | 0x75D740 | 22 |
| g_blurSlotCount | 0x75D940 | 31 |
| g_blurSlotQueued | 0x75D960 | 43 |
| g_rsCount | 0x75DB60 | 45 |
| g_2dBoundTexture | 0x75DB70 | 76 |
| g_rwBoundTexture | 0x75DB70 | 3 |
| g_rwXbStageTexture1 | 0x75DB74 | 4 |
| g_rsQueuedTab | 0x75DB80 | 69 |
| g_rsList | 0x75DE20 | 35 |

**5. What only steers.** No byte of it is in the file; none of it is a fact about the original.

| what | how much | where |
|---|---|---|
| our data put at the game's address after the link | 433,784 bytes (56,276 stand there by the linker alone) | tools/placerun.py |
| library data put at the game's address after the link | 81,994 bytes (5,890 by the linker) | tools/placerun.py |
| address of the TLS directory | 24 bytes set anew | tools/placerun.py |
| order of the functions | 4,257 functions by /ORDER, 279 second names of folded ones | tools/finallink.py order.txt |
| order of the library files | 466 names in a first object | config/library_order.txt |
| which copy of equal functions is kept | dummy COMDATs: .text 36 + 26 + 51, XONLINE 14 + 14, XNET 6 | finallink.LIBRARY_PADS, tools/linkicf.py CHOICES |
| load-order ties | 2 pads of dummy symbols | config/ltcgfull_pad.txt (made for each link by tools/tiepads.py auto), config/ties.csv |
| first visitors of the call graph | 2 functions called from the first object | config/ltcgfull_root_order.txt |
| addresses taken by native code | 64 names | config/ltcgfull_native_refs.txt |
| globals defined where LTCG cannot see their values | 0 in a stand-in file, and one source file compiled without /GL | config/data_native.csv; core/pooldata.cpp |
| names tied to another name | lib-data 1, src-other-name 12, blob-func 10, libhits 328, library-use 1, blob-data 6, src 749, ea 55 | aliases.csv of the link |
| title data of the certificate (id, name, region, ratings, media, version, two keys) and the stack size | given to imagebld as options, the values read from the original's header | tools/blobrelink.py imagebld_args |
| names for functions of equal code in a library | 2 + 2 | finallink.BYTE_ORDER, EA_NAMES, MAP_TIES |

<!-- covered: end -->

## rwl: RenderWare's own objects in the final link (2026-12-27)

`finallink.py --own-rw` puts the complete files of `src/renderware/` in the place of their part of `b3rw.lib`. The link of snapshot q37t with 84 files has
the original's SHA-1 (`build/finallink_rwl`):

    B3_HEADER_CONSTS=1 python -X utf8 tools/finallink.py --snapshot SNAP --src-va SRC_VA --out OUT --own-data --blob-libs --fill-missing --own-inits --own-rw

`tools/imagestatus.py` counts them as done: 117,783 bytes of RenderWare, before 0. How the objects find their places, and what went wrong on the way, is in
renderware-matching.md "Into the final link". The table of q38x above was made without `--own-rw`.

## dp1: distances show which file a vector belongs to (2026-12-27)

dataplan.py asks for each object "right block, right form, right file?". Most of the plain and filled data had passed that before this batch (A 602 of 605, B
228 of 235). What it does not ask is whether an object stands at the game's DISTANCE from its neighbour. Taking the objects of a block in the game's order
and comparing `address - address of the one in front` with our link shows every surplus and every missing byte as one step, and each step was a fact about
the source. Block B had 21 such steps and has 1 now.

Measured on `relink.py` of snapshot i51on with the 45 changed or affected files (objects at the game's distance to the one in front, and their bytes):

| block | before | after |
|---|---|---|
| K constants | 279 of 405, 80,700 | 280, 80,704 |
| S strings, vtables | 1,406 of 1,808, 28,813 | 1,406, 28,501 |
| P literals | 458 of 786, 1,900 | the same |
| A plain values | 582 of 604, 63,789 | 589, 64,105 |
| B filled by a constructor | 208 of 234, 106,819 | 230, 114,789 |
| C, L | 5 of 5 and 4 of 4 | the same |
| D plain .bss | 29 of 174, 118,250 | 30, 118,266 |
| E `= 0` | 87 of 99, 469 | 90, 478 |
| F zero constructors | 17 of 29, 2,256 | 18, 2,960 |
| G start-up objects | 72 of 155, 51,608 | 77, 243,652 (g_game alone is 188,960) |
| H function statics | 2 of 2, 20 | 1, 12 (a 4-byte rounding) |

A distance is not an address: one step moves everything behind it, so tools/placerun.py still has to move nearly all of these bytes in a final link.

**1. The file of a constant vector is in its address.** The vectors of the shared headers come first in a file (0x30, 0x70 or 0xA0 bytes: worldaxes.h 3,
matrixaxes.h 4, objectaxes.h 3), the file's own right behind them, and `config/xcu/header_profiles.csv` gives each file's range (`data_va`). So 0x415EC0,
behind the 0xA0 bytes of row 477, belongs to row 477's file whoever reads it. Moved for that reason: g_gravity4 (vehicle/networkcarphysics), g_boxClipMin/Max
(vehicle/rigidbody), g_feGlowOffsets (frontend/render/textwidth), the debug models' vectors (fx/crashpickups, fx/crashramps), g_hudAnchors / g_hudSlideDirs
(hud/hudmanager). g_statusTable 0x3F9CC0 is the first object behind row 34's headers: that file, until then only constants, now holds the table and its eight
functions 0x22EF0-0x23B00.

**2. Some "globals" are a header's axis in one particular file.** Rows 6 and 370 have nothing behind their header vectors, and what other files read as
g_vecX/Y/Z (0x3F8110-0x3F8130) and g_vecUp (0x40A8C0) are kXAxis, kYAxis, kZAxis of these two files. Every reader of g_vecUp stands behind row 370 in the
link order. An inline function of a header that returns the axis would do that (LTCG keeps the first copy, which reads the axis of its own file); that is a
guess, so ours gives these axes external linkage in the two files and ties the names to them. The two need different names: two public `kYAxis` are
LNK4006 under /FORCE, and all readers silently go to the first.

**3. An object with a real constructor.** CNetSession had an implicit constructor, which LTCG ran itself: it filled in one vtable (m_lobby's) and put the
200 KB object among the filled vectors. 0xFC3D0 returns `this` and is called by a start-up function that does nothing else, so it is `CNetSession::CNetSession()`;
with CXNetLink as a member at +0x92A8 (its size, 0xD4, ends exactly where m_lobby starts) both members are constructed in front of the body in the game's
order, and the function still matches. A constructor LTCG cannot run at link time is what puts an object into G.

**4. A type that has vectors has their constructor.** g_fxFireSys (five sparks of two CVec4), the board's layout SFeGrid 0x56D810 (a CVec2 in front) and the
2D vertices were `char` or `float` arrays and lay in the plain .bss. Their real members put them into G without an artificial constructor. g_game and the
debug line buffer have an empty one, because their real types are not known.

**5. A pair of which one half is computed at start-up** lies among the zero vectors: 0x4A3624, which start-up code writes and nothing reads, is the y of
`CVec2(0.0f, krIconCycleRate)` at 0x4A3620.

**6. An array whose address stands in an earlier file's filled table is laid out before that file's own data.** g_uiItems3ECA68 (row 418) stands in front of
everything vehiclelist.cpp (row 416) defines, because the first row of g_uiPaths419A20 there holds its address. Seen in our links: the race types' event ids
0x3EC978 came out behind it when defined in rows 418, 417 and 416, and in front of it from row 414. So they belong to a file of rows 411-415; which one is
not known (ours: main.cpp).

Known contradictions, not solved:
- Row 362's vectors are 0x110 bytes, 0x70 for its headers and 0xA0 more, a whole second header group with no constants and no start-up code of its own. Row 365
  has only the three world axes, but the order of its .bss constants counts matrixaxes.h's numbers too. Together they are B's last step (-96 bytes).
  (pa2) The step is gone: net/voicemode.cpp has the second group (it includes the three vector headers itself), rigidbody.cpp only the world axes. The
  remark about row 365's .bss order stays open.
- The zero vectors in hudscore.cpp (18), C_vt_003ABE9C and four other files were written to use up compiler numbers and "leave nothing in the image". That is true for
  .data only: in .bss they take 144 and 64 bytes the game does not have (F's first two steps). No construct tried uses two numbers and leaves no byte.

**Where this stops saying anything about the original.** What is left of dataplan's list, by block: D's 57 renames (only a name whose hash fits), the order inside
G and D (names again), S's vtable order (the front end's memory) and P's order (link line), 4-byte roundings in A, gaps in E that no code reads (0x4A1D18, 0x4A1D90,
0x4A1E98, ..), and second copies that exist because an alias costs a match (g_hudSafeBottom/Right, g_breakerRandScale, g_feBackgroundWidth, g_minusSign). Of the
objects still in a wrong form or file, those worth a look are g_snapshot, g_slotCars, g_localSlotA, g_fxContactCount and g_pickupState (parts of g_world), g_textBank
(part of g_game), g_blurSlotTable's type, and about 20 `move` rows of D and G, which name a range of files at best.

## pa2: what still moved .data, and the voice library's tables (2026-12-30)

**1. A constant that another file reads: a small function of the owner's file.** The menus set the screen's area from the constants 0x54FA94 and 0x54FA98 of
hudmanager.cpp. Exported copies of them stood in .data. Now `CB3HUDManager::SetFullScreenArea` is an `extern inline` function in hudmanager.cpp: 0x1A000 and
0x1A930 have it expanded and read hudmanager.cpp's constants, and .data has no copy. A plain `inline` in a .cpp is not emitted and stays unresolved.

**2. An array of 28 ints is put on a multiple of 8** (from which size on was not tried). 0x3EBDCC is none, and the code (0x110429-0x1105B4) reads each of the 28 numbers at an address of its
own: they are 28 variables. The array pushed everything behind it by 4 and then 8 bytes. An array of 4 pointers (0x3EBF3C) stands on a multiple of 4.

**3. Voice library files of another version may have the same tables in another order.** com_wmsrom.obj and wmsdecrom.obj have them the other way round in the
game, wmsconfig.obj lacks two of 22, com_wmsapf.obj has another order; every table the game has is equal to ours. `tools/libtables.py` moves the tables of our file and
checks the result against the game's bytes, so nothing is copied from the original. **It is steering all the same:** the order is read off the game. com_wmsfft.obj's two tables
are not in the game (`QFE_WITHOUT`).

**4. hawk2.obj is the first file of xvoice.lib**, and behind it comes the file with `??_I` (0x2276E9) and the doubles 0x3710F0, 0x3710F8. That file is not known;
`vecdtor_object()` writes a stand-in for it. That networkqueue.obj, which has the function and both numbers too, is not this file follows from its code, which
stands in the second round (0x24FC79).

**5. A library keeps its own copy of a number only if no file of the game puts that number into the float pool** (0x36C2B0 0.8, 0x36C2B4 2.5 ..; list in batches/pb1.md).
These few 4-byte steps stay: which of our functions has a number too many cannot be read from the binary for most of them. (pa3, below: it can.)

## pa3: the function that owns a float value, and how all sixteen library floats came back (2026-12-30)

The game's libraries keep their own copy of 16 numbers (0x36C2B0 0.8, 2.5, 0.01, 0.65, 0.75, pi/2, 0.85, 160, 0.0125, 1.15, 96, 0.999999, 1.25, 30, 0.35, 0.375) that stood
in our float pool. In each case the game reads the number at some file's named constant in block K, and that file's function was generated first in the game, but not in ours.

**1. A named value that is folded away still decides the address of the number for the whole program.** Small programs (24, `build/agent_pa3/exp.py`): b.cpp is generated
first and has `const float kB = 2.4f`; a.cpp has the plain number 2.4. a.cpp reads b.cpp's constant when b.cpp's function has `x * (kB - 1.0f)`, `1.0f / kB`, `-kB`, `(int)kB`,
`kB > 1.0f ? ..`, a local that nobody reads, `if (0) x * kB`, or a function that uses kB and is emitted, also when nobody calls it. It does not when kB is only passed to an inline
function as an argument, only stands in another constant's initialiser (`const float kD = kB - 1.0f;`), or in an inline function that nobody uses. So **a number in the code that is the
product, quotient or difference of the file's constants is worth writing out**, and an odd last bit proves it:
  - UnpackLight (0x19C640): 1.6, 0.6, 0.4 = krLightScale, krLightHigh, krLightMiddle times krLightLimit. This gives 0.75 and 0.8 (0x3A55F8, 0x3A5600).
  - AwardMessageSquashOut (0x56570): 23.333336 = (krSquashWidthStart - 1) / krSquashFlashTime (23.333334 is the nearest float to 1.4 / 0.06); the burst's 0.25 = krPopOvershoot - 1.
  - UpdateTakeDownStats (0x197430): 25600 = 160 * 160 (0x3A49FC). GetEntryPosition (0xBDD90): 144 = krPicturesPanelX + krSlideDistance / 2 (0x395BE4).

**2. A small function of the owner's file, when several places have the same step.** Functions that call nothing are generated in the first round, whatever their caller's place. trackaudio.cpp's
`CrashEventVolume` (15 places had `volume * krCrashEventVolumeShare`), boostfx.cpp's `HeldFlame` and `BoostBlurStrength` give 0.85, 2.5 and 0.65. The last is used by another file (BlurSetup 0x459C0):
`extern __forceinline` in the .cpp, a plain declaration in the header; LTCG expands it there. The opposite as well: a helper with a number that the game does not take from there gets the
number as a parameter (`SteerOutGoesToSlam(b, 2.5f, dur)`).

**3. An external constant (`extern const float g_k..`) read by name** does the same from any file, but it is a load, so the code can change: `gain * kPoint85` loads the constant first
(0x135740, 0x135500, 0x13EA20 lost), `* krFlameLevel` in BlurSetup too. It cost nothing for pi/2 (0x39A25C), 0.375, 0.01, 0.35, 0.0125, 0.999999 and 30.

**4. Game code that reads a library's copy of a number** (0x4A0C3, 0xF12B9, 0x186FE0 read 1.15 at 0x372B18): its first reader has a `static const float` inside the function. That is a COMDAT, which
`/OPT:ICF` folds with the library's `__real@`; a file's constant is never folded, and a plain number makes a copy of LTCG's own (16 small programs, `exp2.py`). Which of the two equal copies the linker
keeps is not certain: the library's in the small programs, ours in the final link f1 (1.15, and 500 too, which i88 had the right way round); see tools/linkicf.py.

**5. Two files or one: count the header constants.** Block K had 4 bytes too many at 0x3A3FEC: world/vehiclefire.cpp needs a krUnitScale for `Normalise` (0x18ADA2), and the game has none between
environment.cpp's constants and eventdata.cpp's. Merging the fire effects (0x189D50-0x18B14B) into environment.cpp mended that step but brought a new one in .data: `g_reflectedSunLift` (0x41A55C) of
DrawReflectedSun came 0x234 bytes too late, behind the .data of the fire effects (link g1), because statics in functions stand in reverse source order. **Undone.** Two forms put both blocks right, with
every function matching (relinks ex_one, ex_two of g2, 2026-12-30): (a) one file with DrawReflectedSun behind the fire functions, (b) two files, the fire effects without a krUnitScale of their own.
Nothing found decides between them (for (a): the call graph, and that nearly every game file has the header constants). The source has (b), the smaller change: vehiclefire.cpp includes unitscale.h
only for the harness (`B3_WHOLE_PROGRAM`). Before you merge two files, compare both blocks.
The second step, 0x3A4610, was the padding of an 8-byte table behind it.

## pb2: what decides the place of a .bss object (2026-12-30)

Table, moved definitions and what is left: `batches/pb2_bss.md`. The blocks are those of "q26x".

1. **An empty constructor moves an object from D to G**, also one that only a member has (CVec2 in g_2dScratch 0x49FAD0). The definition decides, not the readers: batch2d.cpp sees plain floats
   (`TWOD_PLAIN_SCRATCH`), the other files CVec2. The other way round, g_modelDrawState (0x4D6C90) lies in G in the game and needs `SModelDrawState() {}`.
2. **A distance that changes between two files is the size of a missing or surplus object there.** Before adding padding, look for a neighbour that is really one object with it: g_reflectionTune is the end of
   g_modelDrawState, g_carMeshTex a member of g_graphicsManager. The PS2 map's sizes help: the 0x3000 bytes at 0x49C148 are the three buffers of GtNATDataManager.
3. **In D the bucket of the name orders a file's objects**, so PS2 names can be tested: the ten of audio/vehicleaudio come out in the game's order. No name was changed for it.
4. **COMMON**: libraries in link order, in a library the modules in reverse load order, in a module the symbol table backwards (xonline, libcmt, xapilib).
5. Definitions that only our tools add (`extra/standin_*`, `linkpad_*`) stand in `.bss$x..` and `.bss$zpad..`, behind the game's data. They are still in the program.
6. **A section name takes a symbol number, once in the program**, however many objects have it. With one name for all pads the first pad was one too big and tools/tiepads.py was one off: build i89 of
   82abee35d matched all 4,257 functions but not the start-up function 0x2BF270, so it was not the original. Every pad has a section name of its own now, which counts as one of its symbols.

## pb3: class statics, zero vectors of the headers (2026-12-30)

Table, evidence for each name and what is left: `batches/pb3_bss.md`.

1. **A static data member of a class is ordered by the hash of its whole decorated name**, `?name@Class@@<0 private, 1 protected, 2 public><type>A`, a plain global by its plain identifier (this
   corrects bss-order.md). Ten small programs (`build/agent_pb3/exp1.py` to `exp3.py`): the order follows the class's name, the member's type and its access, not the declaration or the definition.
   In the game: the 12 textures at 0x460770-0x460940 with the PS2 names, as private `CGtTexture *` of CB3HUDComponent, come out 12 of 12 in order (chance: 1 in 479 million); with a public member, a
   `struct` or our old class name CTexture they do not. Link h1 has them in this order. So a member in the right place confirms name, type and access together, and one that is out of order says that one of the three is wrong.
2. **An external "zero vector" may be a header's constant of the file that defines it.** g_carVecZero 0x4A3830 stands in the row of the files' `kZeroVector`s (core/consts/worldaxes.h, 16 bytes per file, in
   link order), in the slot of vehicle/contactimpulse.cpp, whose kYAxis is g_vecUp. An object of its own would be one unit too many. Count the slots before you define a vector of zeros.
3. **Do not fill a gap in the compiler's numbers with a definition.** Every kind tried (zero vectors, derived constants nothing reads, copies, objects with an empty constructor) takes two numbers and leaves
   4 to 8 bytes; 26 zero vectors written for that made block F 0xD0 bytes too long. No function needed them.
4. **An array of 64 bytes or more stands on a multiple of 8.** One that does not is several objects (0x4A1DDC: three CBlendWave).
5. **"In place" can fall when a mistake goes.** Two wrong lengths can cancel each other: D had 141,085 bytes in place in i90 and has 428 in h1, with 116 runs instead of 161. Compare the runs and the objects in order, not the bytes alone.
6. A changed number of globals moves the load-order ties: h1 lost 0x2AEA0 and 0x5C380 with i90's symbol pads and has both again with the pads that tiepads.py finds.

## pb4: which file an object belongs to, and alignments (2026-12-30)

Table, evidence and what is left: `batches/pb4_bss.md`.

1. **A file's start-up constants enclose its other objects of block G.** The derived header constants stand at both ends of a file's part, so an object between two groups of one row belongs to that row. This decided
   g_trailCamHist (0x5492B0, row 71) and g_streakVerts (0x4D9430, row 69) against the files we had them in. Check K (who reads the file's own constants), D (do the sizes add up) and the order of the functions too.
2. **`__declspec(align(n))` must stand on the first declaration.** After a plain `extern char x[];` in the same file the one at the definition had no effect in the whole-program link, without a warning: the scene
   buffers of hud/timewidget.cpp stood at 0x460948 in link l1 and at 0x460950 in l2, where only the `extern` line had changed.
3. **A step of 8 or more in front of a large buffer is often its alignment:** look whether the game's address is a multiple of 16 or 32 before you look for a missing object.
4. **A plain global is ordered by its bare identifier, a class static by the decorated name** (pb3, 1). Do not mix the two up when you predict a place: g_cameraLoadStep is in bucket 381, not in the 132 of its decorated name.
5. **Count the header slots by row** (`build/agent_pb4/slots.py`): in block F the game's 540 zero vectors of worldaxes.h and ours agree row by row, so what is missing there are the files' own objects.

## pk1: the bytes in front of block K, and texts that nobody seems to read (2026-12-30)

The sum byte by byte, and what is left: `batches/pk1.md`.

1. **A text keeps its place with the first file that names it, also when the compiler has expanded the use.** `strcpy(s, "F")` is one 2-byte store, but the text stays that file's, and a library's use of it then
   goes there. So a text of a library that stands among the texts of a game file says: that file had it. Look there for a store or a comparison of its letters ("F" 0x3AC3EC, accountdetails.cpp).
2. **A text that the program first meets in a data initialiser is not folded.** With `static const char *s = "";` (or an external pointer, or a struct) in the first file, `char b[N] = "";` in later files loads its
   first byte from the text; with a function as its first user it writes 0. Ten small programs, and four functions of the game that were lost that way (relink pk1a). The harness does not show it.
3. **Open: which copy of a header's constant the program reads.** All readers of 500 use aiavoidance.cpp's copy in the game (0x3A2808). With the name in seven files the link took trafficaudio.cpp's copy (0x39C8DC,
   relink pk1b); with the name in aiavoidance.cpp only and the literal in the six others it made a COMDAT and all 31 reads went there (pk1c), although functions of aiavoidance.cpp are generated before
   those of the file that won. So "the first generated reader decides" (pa3) is not the whole rule.
4. **A small distance can be a sum of errors.** K stood 8 bytes too late in i91 as +32 - 8 - 8 - 8; mending one of them makes the distance larger.


