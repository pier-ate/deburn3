# Wave 3: front end, part 2 (`W3B_frontend_2`)

Results, rules, names and friction from the wave-3 agent that owned the 32 TUs under
`W3B_frontend_2` in `config/waves/wave3.json`. Every harness run used
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

`python tools/progress.py frontend`: **72 / 94** for the whole subsystem (W3A's work included).
Nothing that matched before regressed. This agent's share: **17 matched / 24 attempted** in 20 TUs.

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `flow/C_vt_003AC184.cpp` | `0x69660` OnMessage | **1/1** | rule 3 (two identical `case`s) |
| `flow/C_vt_003AC1AC.cpp` | `0x696D0` OnMessage | **1/1** | cursor read before the inner switch |
| `flow/C_vt_003AC128.cpp` | `0x6EBF0` OnMessage | **1/1** | `0x6EBE0` is not a function (split correction) |
| `flow/C_vt_003AC114.cpp` | `0x69060` OnMessage | **1/1** | |
| `screens/C_vt_003ABDE4.cpp` | `0x75EA0` Slot0 | **1/1** | `0x75F40` is not a function |
| `screens/screens_006.cpp` | `0x73AE0` (C_vt_003AC00C activation) | 0/1 | NONMATCHING: the game's `and esp,-8` frame |
| `widgets/C_vt_003AB5B0.cpp` | `0xCB560` Release | **1/1** | FeFree inline form (rule 1) |
| `widgets/C_vt_003AB498.cpp` | `0xD03D0` Release, `0xD0440` ScrollDown, `0xD0560` ScrollUp, `0xD0610` PlaceCursor | 2/4 | ScrollDown: block layout; PlaceCursor: hoisted load |
| `widgets/C_vt_003AB540.cpp` | `0xC1E60` Release | **1/1** | |
| `widgets/C_vt_003AB598.cpp` | `0xD60F0` Release | **1/1** | `&g_game` escapes |
| `widgets/C_vt_003AB580.cpp` | `0xCD560` Release | 0/1 | NONMATCHING: `layer*16+4` hoisted (same as 0xEEFD0) |
| `widgets/C_vt_003AB4B0.cpp` | `0xC43C0` Slot0, `0xC45D0` Release | **2/2** | |
| `widgets/C_vt_003AB480.cpp` | `0xC4620` Init, `0xC5610` Slot0 | 1/2 | Init: register allocation only |
| `widgets/C_vt_003AB5A8.cpp` | `0xCDD80` Release | **1/1** | |
| `widgets/C_vt_003AB4E0.cpp` | `0xBD9A0` Slot0 | 0/1 | identical code; harness tail-jump artefact (friction 1) |
| `widgets/C_vt_003AB478.cpp` | `0xB89E0` Slot0 | **1/1** | |
| `widgets/C_vt_003AB4C0.cpp` | `0xCAD90` Release | **1/1** | |
| `widgets/C_vt_003AB560.cpp` | `0xBBB10` Release | **1/1** | |
| `render/render_006.cpp`, `render/render_005.cpp`, `render/render_003.cpp`, `widgets/widgets_004/007/009/010/011.cpp`, `widgets/C_vt_003AB578.cpp`, `widgets/C_vt_003AB488.cpp`, `widgets/C_vt_003AB5B8.cpp`, `widgets/C_vt_003AB518.cpp`, `flow/C_vt_003AC1B8.cpp`, `online/C_vt_003ABDFC.cpp`, `screens/...` | — | not attempted | big CVec2/sprite set-up code, online screen with many callees |

The remaining functions of the partly done widget TUs (Init/set-up/layout routines of
0x200–0xB00 bytes) are not attempted; each TU's header comment lists them.

No assigned row's evidence column says "not a TU" or "header-inline copies".

## New matching rules

1. **The game's inlined FeFree computes the block-list pointer after the block pointer.**
   `CFeBlock *block = (CFeBlock *)mem - 1; CFeBlockList *list = &m_layers[layer].blocks;` and then
   all accesses through `list` reproduce the inline copies (`add eax,-8; lea esi,[edx+esi+4]`) and
   0xCB560 matches. The form is in `harness/frontend/widgets/w3b_feheap.h`. With the layer
   cached in a local outside a loop (0xCD560, 0xEEFD0), LTCG still hoists `layer*16+4` where the
   game hoists only `layer*16`. That is unsolved: five list-address spellings, `short` and `int`
   locals, and count-down vs indexed loops all give the same result.
2. **Some widgets call FeFree out of line and others inline it.** Releases that free several
   members one by one (0xD03D0, 0xC1E60, 0xD60F0, 0xC45D0, 0xCAD90, 0xBBB10, 0xCDD80) call
   0x1C68C0. Loops (0xCB560, 0xCD560) inline it. A non-inline stand-in with
   `mem=EAX, layer=ECX, this on the stack, ret 4` (`w3b_standins.h`) matches all seven call-out
   cases. Its body must use `mem` and `layer` before anything else.
3. **Two identical `case` bodies give a hoisted `push edi`.** In 0x69660, `case 1: case 3:`
   shares one block, and the save of EDI moves below the first test. Writing the two cases out
   separately, with the same `SetState` call, lets VC cross-jump them, and the game's
   `push edi` above both tests appears.
4. **Stack alignment comes from the callers: name your CVec2 locals.** A function with an
   8-aligned local gets `push ebp; mov ebp,esp; sub esp,N` with **no** `and esp,-8` only when
   LTCG knows the caller passes an aligned stack. Two conditions are needed (0xD0560, 0xD0610):
   - the harness calls the target from at least two callers with aligned frames
     (`W3B_ALIGNED_FRAME()` in `w3b_standins.h`); HarnessEntry then gets the `and esp` itself;
   - the aligned local is a **named** `CVec2` (`CVec2 p(x, y); s->pos = p;` or
     `CVec2 p = s->pos; p.y = ...; s->pos = p;`), not a temporary (`s->pos = CVec2(x, y)`).
     Temporaries still get `and esp,-8` in a leaf even with aligned callers.

   The two forms also differ in code: the constructor form copies x through a stack slot, and
   the copy form moves the whole pair with integer moves. Mix them as the original does.
   This explains flags-investigation rule 9 ("depends on its call sites").
5. **`and esp,-8` with no visible aligned local** (0x73AE0, and the activations 0x7E960, 0xA66A0,
   0x85170 and 0x85440) is still unexplained. A named CgsID local, an inline helper taking a
   CgsID, a double local and a too-big inline FindVehicleIndex were all tried.
6. **Slot 0 of the I11 widgets takes a float.** 0xB89E0 does `addss xmm0,[esp+4]`. `CFeWidget`
   declares `Slot0(int)`, so the source reinterprets the argument (merge item).
7. **Escaping `g_game`** (DECOMP_WORKFLOW recipe 7) fixed 0xD60F0: without it LTCG loads
   `g_game.current` before the preceding member store.
8. **An item pair cleared with its own zero register** (0xC4620: `xor edi,edi` for `+4/+8` of each
   0x14-byte record) is an 8-byte sub-struct. It was modelled as one, but the allocation still
   differs.

## Layouts and names

- **`0x1C6850` is `CFeTexDict::Alloc(int layer, parent)`**, not `Find(int id)`:
  - `layer=EAX`, `this=ECX`, the parent node on the stack, `ret 4`;
  - it pops a node from the layer's free list and stores the parent at node+0x38.

  `g_feTextureId` (0x557A34) is passed as the parent, so it is really the front end's **root
  sprite node**. It is the HUD's `CHudView::AllocSprite`.
- **`0x1C1610`** frees a root/clip node (`node=EAX`). It is declared as `FeFreeRootSprite` in
  `include/frontend/fesprite.h`.
- **`CFeHeapLayer::m_0C` is the layer's clip/root node.** Set-up code stores the root there and
  Release clears it.
- **0xCD2A0** is `C_vt_003AB5A0`'s prompt poll, `PollPromptBar(player, accept)`:
  - `this=EDI` (`g_widgetMgr+0xE70`), `ret 8`;
  - up/down move the cursor at `+0xC` within the count at `+0xE`;
  - the result comes from `g_promptButtons[cursor + 2*m_94]`, or `cursor+6` when `m_94 == 8`;
    15 means nothing was chosen.
- **Screen activations:** 0x83500 C_vt_003ABED4 (`this=EBX`), 0x85170 C_vt_003AC0C8 (`this=EAX`),
  0xA66A0 C_vt_003ABFA4 and 0x7E960 C_vt_003ABE5C (`this` on the stack, `ret 4`), and
  0x73AE0 C_vt_003AC00C (`this` on the stack, returns true).
- **CLink `+0x70`** is a vehicle CgsID (0x73AE0 passes it to FindVehicleIndex).
- **Widgets:**
  - `C_vt_003AB498` is a scrolling text box: line height `static float` 0x570FA0 = 27, border
    CVec2 0x407B00 = (16,16), and a text window struct at 0x570F10 with the first visible line
    at +0x14;
  - `CB3EventSummaryComponent::Init` registers **3** heap layers, not 5.
- **New headers** (W3B), all under `include/frontend/`:
  - `screenext.h`, `fesprite.h`, `femisc.h`;
  - `C_vt_003AB478.h`, `C_vt_003AB480.h`, `C_vt_003AB498.h`, `C_vt_003AB4B0.h`, `C_vt_003AB4C0.h`,
    `C_vt_003AB4E0.h`, `C_vt_003AB540.h`, `C_vt_003AB560.h`, `C_vt_003AB580.h`, `C_vt_003AB598.h`,
    `C_vt_003AB5A8.h`, `C_vt_003AB5B0.h`.

### Proposed `config/symbols.csv` rows

```
0x00069660,C_vt_003AC184::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC184.cpp,
0x000696D0,C_vt_003AC1AC::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC1AC.cpp,
0x0006EBF0,C_vt_003AC128::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC128.cpp,
0x00069060,C_vt_003AC114::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC114.cpp,
0x00075EA0,C_vt_003ABDE4::Slot0,func,thiscall,matched,src/frontend/screens/C_vt_003ABDE4.cpp,
0x00073AE0,C_vt_003AC00C::Activate,func,"this=stack ret 4",guess,src/frontend/screens/screens_006.cpp,"NONMATCHING: and esp frame"
0x00083500,C_vt_003ABED4::Activate,func,"this=ebx",likely,,
0x00085170,C_vt_003AC0C8::Activate,func,"this=eax",likely,,
0x000A66A0,C_vt_003ABFA4::Activate,func,"this=stack ret 4",likely,,
0x0007E960,C_vt_003ABE5C::Activate,func,"this=stack ret 4",likely,,
0x000CD2A0,C_vt_003AB5A0::Poll,func,"this=edi player/accept=stack ret 8",likely,,"returns prompt result, 15 = none"
0x000CB560,C_vt_003AB5B0::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB5B0.cpp,
0x000D03D0,C_vt_003AB498::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB498.cpp,
0x000D0440,C_vt_003AB498::ScrollDown,func,"this=eax",guess,src/frontend/widgets/C_vt_003AB498.cpp,"NONMATCHING: block layout"
0x000D0560,C_vt_003AB498::ScrollUp,func,"this=ecx",matched,src/frontend/widgets/C_vt_003AB498.cpp,
0x000D0610,C_vt_003AB498::PlaceCursor,func,"this=eax",guess,src/frontend/widgets/C_vt_003AB498.cpp,"NONMATCHING: hoisted load"
0x000C1E60,CB3ChatDisplayComponent::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB540.cpp,
0x000D60F0,C_vt_003AB598::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB598.cpp,
0x000D5F30,C_vt_003AB598::SlideBars,func,"this=ecx t=xmm4",likely,,
0x000CD560,C_vt_003AB580::Release,func,thiscall,guess,src/frontend/widgets/C_vt_003AB580.cpp,"NONMATCHING: +4 hoisted"
0x000C43C0,C_vt_003AB4B0::Slot0,func,"thiscall ret 4",matched,src/frontend/widgets/C_vt_003AB4B0.cpp,
0x000C45D0,C_vt_003AB4B0::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB4B0.cpp,
0x000C4450,C_vt_003AB4B0::Animate,func,"this=eax dt=stack ret 4",likely,,
0x000C4620,CB3EventSummaryComponent::Init,func,"this=ecx",guess,src/frontend/widgets/C_vt_003AB480.cpp,"NONMATCHING: regalloc"
0x000C5610,CB3EventSummaryComponent::Slot0,func,"thiscall ret 4",matched,src/frontend/widgets/C_vt_003AB480.cpp,
0x000CDD80,CB3OnScreenKeyboardComponent::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB5A8.cpp,
0x000BD9A0,CB3CarouselComponent::Slot0,func,"thiscall ret 4",guess,src/frontend/widgets/C_vt_003AB4E0.cpp,"identical; harness tail-jump artefact"
0x000BD850,CB3CarouselComponent::Update,func,"this=eax dt=stack ret 4",likely,,
0x000B89E0,C_vt_003AB478::Slot0,func,"thiscall ret 4",matched,src/frontend/widgets/C_vt_003AB478.cpp,
0x000B9180,C_vt_003AB478::Layout,func,"this=edi",likely,,
0x000CAD90,CB3HelpBarComponent::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB4C0.cpp,
0x000BBB10,CB3BuddyDisplayComponent::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB560.cpp,
0x001C6850,CFeTexDict::Alloc,func,"layer=eax this=ecx parent=stack ret 4",likely,,"was Find(int id)"
0x001C1610,FeFreeRootSprite,func,"node=eax",likely,,
0x00557A34,g_feRootNode,data,,likely,,"was g_feTextureId; parent passed to 0x1C6850"
0x00570FA0,s_lineHeight,data,,likely,,"C_vt_003AB498 TU; 27.0 dynamic init"
0x00570F10,s_textWindow,data,,guess,,"C_vt_003AB498 TU; +0x14 first line"
0x00407B00,s_textBoxBorder,data,,guess,,"C_vt_003AB498 TU; {16,16}"
0x003EAF34,s_itemArg,data,,likely,,"C_vt_003AC1AC TU; {0,1,3,4}"
```

## Split corrections

- **`flow/C_vt_003AC128.cpp`** starts at `0x6EBF0`. `0x6EBE0` is the tail of `0x6EBA0`
  (`add eax,[eax]` is mis-decoded padding; `pop edi; pop ecx; ret 4` ends 0x6EBA0).
- **`screens/C_vt_003ABDE4.cpp`:** `0x75F40` is inside `0x75EA0`, not a function.
- **`0xCD2A0`** belongs to `C_vt_003AB5A0.cpp`, which should end at `0xCD350`. `C_vt_003AB580.cpp`
  starts at `0xCD350` (its set-up, `this=ESI`).
- **`0xC4620`** is `CB3EventSummaryComponent::Init` and heads `C_vt_003AB480.cpp`. `C_vt_003AB4B0.cpp` ends
  at `0xC4620`. This is the wave-2 pattern: a widget's Init heads its TU.

## Merge items

- **`include/frontend/widgetmgr.h` (W3A):** replace the opaque declarations of C_vt_003AB478,
  480, 498, 4B0, 4C0, 4E0, 540, 560, 580, 598, 5A8 and 5B0 with `#include`s of the new
  per-class headers. Until then, those TUs avoid widgetmgr.h: it redefines the classes.
- **`include/frontend/screenmgr.h` (W3A):** turn `screenext.h`'s free functions into members:
  - `ActivateScreen_003ABED4`, `ActivateScreen_003AC0C8`, `ActivateScreen_003ABFA4`,
    `ActivateScreen_003ABE5C` and `ActivateScreen_003AC00C` become `Activate()`;
  - the `g_fe_55B5BC/55B5C0/55B638/55B63C/55B640` globals become C_vt_003ABED4 fields
    `+0x93C/+0x940/+0x9B8/+0x9BC/+0x9C0`;
  - `g_fe_55ABC8` becomes C_vt_003AC0C8 `+4` (cursor);
  - `g_fe_55AB64` becomes C_vt_003ABE5C `+4` (selection).
- **`C_vt_003AB5A0`:**
  - `PollPromptBar` becomes a member (`this=EDI`, `ret 8`);
  - C_vt_003ABDE4's harness stand-in can then be replaced by the real function.
- **`feheap.h`:**
  - `CFeTexDict::Find(int)` becomes `Alloc(int layer, int parent)`; drop `fesprite.h`'s
    `FeAllocSprite`;
  - add the `0x1C1610` free;
  - `CFeWidget::Slot0` takes `float dt` (rule 6);
  - consider the FeFree inline form of rule 1 for `harness/frontend/widgets/feheap.standins.h`.
    It doesn't fix 0xEEFD0 on its own: same `+4` hoist.
- **`audio/sfxplayer.h`:** add `CSfxPlayer::Func_141480` (`this=EAX`), now `SfxFunc_141480`.
- **`game/raceobj.h`:** CLink `+0x70` vehicle CgsID (`FeLinkVehicleId` in `screenext.h`).
- **`femisc.h`:** `g_fe_411C18` (music player `+0x630`) and `g_fe_4D4244` (`g_frontEnd+0x23C`)
  need owners.

## Friction

1. **`harness.py` misreads a tail jump that a `jne` skips.** In 0xBD9A0 the code is
   `jne L; jmp Update; L: ret 4`. When the stand-in lies after the target in our image, `reach`
   extends to the jump target and the comparison runs into the next function. A `jmp` to a known
   map symbol should always end the function. 0xBD9A0 is left NONMATCHING for this reason only.
2. **Ownership:** the widget and screen classes my TUs implement are declared opaquely in
   W3A-owned headers. Every new field or member needed a parallel header, a free function or a
   `g_fe_<va>` global. Owning a class's TU should include owning its declaration.
3. **Shared stand-ins:** I added `harness/frontend/widgets/w3b_standins.h` (out-of-line FeFree,
   Alloc, FreeRoot and the aligned-caller macro) and `w3b_feheap.h` (inline FeFree).
4. **`progress.py` takes several minutes for the frontend filter.** Run it in the background.

Scratch: `build/agent_w3b/`:
- `refs.py` finds code references to a VA range;
- `ff/run.py` tests FeFree body variants;
- `v*.txt` are the variant files.
