# Wave 3: front end, part 1 (`W3A_frontend_1`)

Results, rules, names and friction from the wave-3 agent that owned the 32 front-end TUs listed under
`W3A_frontend_1` in `config/waves/wave3.json`. Every harness run used `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

`python tools/progress.py frontend`: **81 / 102** for the whole subsystem (wave-2 end state was 28 / 38;
W3B's TUs are in the same count). Nothing that matched before regressed (screenmgr, widgetmgr, menuflow,
flow_001/013/020, render_007/008/010, C_vt_003AB528/5D8 1/2, ... unchanged).

This agent's TUs: **38 functions matched of 44 attempted** (17 of 32 TUs touched).

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `flow/C_vt_003AC1BC.cpp` | `0x691D0` OnMessage | **1/1** | |
| `flow/C_vt_003AC1D0.cpp` | `0x69160` OnMessage | **1/1** | `switch (b)` instead of an if-chain |
| `flow/C_vt_003AC1DC.cpp` | `0x68C50` OnMessage | 0/1 | NONMATCHING: game has a 3..0x1B jump table with an explicit do-nothing `case 0x19` and an 8-aligned frame; the empty case folds away here |
| `flow/flow_002.cpp` | `0x64490` CMenuFlow::EnterFromGame | **1/1** | `this`=ESI; true branch of `g_752D33` first |
| `screens/C_vt_003AC054.cpp` | `0x72500` Slot0 | **1/1** | first try (pause menu screen) |
| `screens/C_vt_003ABEC4.cpp` | `0x7BC60` Slot0 | **1/1** | pick list; CFeListPos |
| `screens/screens_010.cpp` | 16 functions `0x76C90`-`0x77400` | **16/16** | debug/cheat menu screen C_vt_003ABF74 and its I15 entries (rules 3-5). Activate `0x769F0` and the callback `0x76FD0` not attempted |
| `widgets/C_vt_003AB4F8.cpp` | `0xCB380` Slot0, `0xCB450` Release | **2/2** | caption widget; 0x1C1B20 SetupFontText stand-in (real body) |
| `widgets/C_vt_003AB4D8.cpp` | `0xD06B0`, `0xD06D0`, `0xD06F0` Init, `0xD0820` Release | **4/4** | masked entry box; rules 1, 2, 6 |
| `widgets/C_vt_003AB5C0.cpp` | `0xCB9D0` Release, `0xCBDA0` CFeListPos::Prev, `0xCBDC0` CFeListPos::Next | **3/3** | others not attempted |
| `widgets/C_vt_003AB570.cpp` | `0xD65B0` Release | **1/1** | others not attempted |
| `widgets/C_vt_003AB4A0.cpp` | `0xD3E40` Release | **1/1** | others not attempted (0xD3CB0 is an out-of-line CFeSpriteDef copy) |
| `widgets/C_vt_003AB490.cpp` | `0xC97F0` Release | **1/1** | others not attempted |
| `widgets/C_vt_003AB508.cpp` | `0xBC9C0` Release | **1/1** | `0xBC4F0` not attempted |
| `widgets/C_vt_003AB510.cpp` | `0xEEEA0` Release | **1/1** | others not attempted |
| `widgets/C_vt_003AB4F0.cpp` | `0xBA980` Release | **1/1** | tail-jumps into Close (0xBA990, this EAX) |
| `widgets/widgets_006.cpp` | `0xE2780`, `0xE27E0`, `0xE2840`, `0xE2880`, `0xE2A60` | 0/5 | all NONMATCHING (see split corrections; register-level differences) |
| `frontend_001`, `widgets/widgets_001`, `render/render_004`, `widgets/widgets_005`, `widgets/C_vt_003AB568`, `widgets/C_vt_003AB5C8`, `widgets/C_vt_003AB4B8`, `widgets/C_vt_003AB588`, `widgets/C_vt_003AB5D0`, `render/fe3d`, `screens/C_vt_003ABE2C`, `widgets/C_vt_003AB5A0`, `widgets/C_vt_003AB4C8`, `online/password`, `widgets/C_vt_003AB558` | — | not attempted | out of time; notes below |

No row's evidence column said "not a TU" or "header-inline copies".

### Notes on the unattempted TUs

- `C_vt_003ABE2C` 0x7A1C0 (menu screen, same layout as C_vt_003ABE1C) is blocked on `0xF1160`
  (CB3VSelectComponent::SetItem: this + index on the stack, selected in CL, item height in **XMM5**, ret 8). Do
  CB3VSelectComponent first.
- `widgets_005` 0xE2480 is CB3SatNavComponent::NextEntry (event/vehicle picker); it needs the CgsID<->string
  stand-ins 0x1AECC0 (out=EDI) / 0x1AEAA0.
- Several Releases (C_vt_003AB568 0xCAEF0, CB3ScrollVSelectComponent 0xE3980, ...) **inline** FeFree (`CFeTexDict::Free`)
  while the ones matched here call it out of line. Their harnesses need W3B's `W3B_INLINE_FEFREE` approach.
- `online/password` 0x991F0 talks to the EA online SDK (0x1BAD70, 0x2116D0...). `0x99360` in the row is not a
  real function start (Ghidra mis-split; it is the tail of 0x991F0's case).

## New matching rules

1. **A caller's 8-aligned frame removes the callee's `and esp,-8`.** 0xD06F0 (CVec2 locals) has an EBP
   frame *without* `and esp` in the game; the harness added `and esp,-8` until `HarnessEntry` itself had an
   aligned local (`CVec2 v; sink = &v;`). Its real caller (0xB4xxx) has an aligned frame. This is
   flags-investigation rule 9 made concrete: alignment is propagated from callers under LTCG.
2. **A 4-iteration loop storing a constant `unsigned short` becomes two dword stores.**
   `for (i = 0; i < 4; i++) m_text.c[i] = '*';` gives `mov eax,0x2A002A; mov [ecx],eax; mov [ecx+4],eax`
   (0xD06F0). A struct copy from a `static const` gives memory loads, not immediates.
3. **Partial inlining with clobber-aware callers means hand-written code, not an `inline` function.**
   In 0x76E80 the 0x76E10 AddItem body appears inline five times and is called eight times (all in a
   `switch`), and the caller relies on the callee preserving EAX. Declaring AddItem `inline` reproduces
   *which* sites inline, but the out-of-line copy is then compiled after its caller, so the caller saves
   `this` in ESI. Writing the five sites out by hand and calling a plain AddItem matches.
4. **A loop over an embedded array picks its pointer IVs from a local pointer:** `CMenuItem *item =
   &m_menu[i]; item->text = ...;` matched 0x76E30 (direct `m_menu[i].field` swapped ESI/EDI).
5. **`rest = t; rest -= (int)(rest / 60.0f) * 60.0f;`** keeps `t` reloaded and the product in XMM2 (0x77340);
   `rest = t - (int)(t * k) * 60` lets VC CSE the two products. `/ 60.0f` and `* (1.0f / 60.0f)` both compile
   to the same multiply.
6. **Hoist `int layer = m_layer;` / `int textLayer = m_layer + 1;` when the game computes them once.** Without the
   local, VC reloads `movsx [this+8]` after every `Free` call (0xD06F0, 0xD3E40, 0xCB9D0, 0xC97F0).
7. **`CVec4 c; c = g;` gives `movaps`; `CVec4 c = g;` copies through integer registers** (0xE2A60).
8. **The text-scale store `(2/size.x, 2/size.y)` through integer registers** is an 8-byte POD struct
   assignment (`CFeTextScale scale = {a, b}; spr->textScale = scale;`); separate float stores give `movss`.

## Layouts and names

- **`0x1C1B20`** = `CFeSpriteDef::SetupFontText(font=EAX, anchor, pivot, colour, text, draw [stack], height=XMM2)`,
  `this`=ESI, ret 0x14. It is the HUD's `CHudSprite::SetFontText` (hud_text_standins.h) — same function.
  Text sprites keep font at +0x20, string at +0x24, 1/width at +0x28; widgets then store 2/size at +0x30.
- `0x1C0F50`: the font's text width (font=EDI, text=EDX, XMM0), a leaf that keeps XMM2.
- `0x3A7ADC` / `0x3A7B80`: two `.rdata` tables of text draw callbacks (`g_2dTextDraw`, `g_2dTextDrawB`).
- `0x1C6850` is `CFeTexDict::Alloc(layer=EAX, root [stack])`, `this`=ECX, ret 4 (feheap.h's `Find` and
  W3B's `FeAllocSprite` are the same function).
- `0x1C19A0` = `CFeSprite::SetImage` (= `CHudSprite::SetImage`). Its stand-in still gets pivot in ESI (game: EDI);
  that blocks 0xE2880/0xE2A60.
- `CFeListPos` (`include/frontend/felist.h`): `{pos, count}`; Prev 0xCBDA0 (ECX), Next 0xCBDC0 (EAX).
- **C_vt_003ABF74** (g_screenMgr+0xC0) is the debug/cheat menu. Its I15 entries implement
  Slot0 = decrease, Slot1 = increase, Slot2 = activate, Slot3 = format into a UTF16 buffer:
  C_vt_003AC074 int (`%s: %d`), C_vt_003ABF64 time (`%s: %02d:%02d:%02d`, FLT_MAX = none), C_vt_003AC01C YES/NO,
  C_vt_003ABF24 action (`m_func(m_arg)`, e.g. 0x76FD0). Layout +0xBC list, +0xC0 CMenuItem[9], +0x108 shown
  entries[9], +0x12C count, +0x130 text buffers[9]. Apply (0x771D0) writes 0x4A1D47..49 and 0x4D4C74.
- **CB3SatNavComponent** (g_widgetMgr+0x70, new `include/frontend/C_vt_003AB4D0.h`): the event / vehicle picker
  (+0x250 selection, +0x254 region, +0x25C index, +0x8E6 "vehicle list").
- **C_vt_003AB4D8** (g_widgetMgr+0x7634): a masked four-character entry box ("****"), Init 0xD06F0 (this EDI).
- **C_vt_003AB4F8** (g_widgetMgr+0xCE8): caption showing the selected entry of a list at (320, 120); its TU's
  `.CRT$XCU` tu-local is `s_captionX = kScreenWidth * 0.5f` (0x5709D4).
- **CMenuFlow::EnterFromGame** 0x64490 (this ESI): picks the first menu state on return from a race.
- C_vt_003ABF44 +4 is a selection (cleared by state C_vt_003AC1D0); C_vt_003AC09C has Show (0x7EB60) and two
  argument-less handlers 0x7EF80/0x7EE90.

### Proposed `config/symbols.csv` rows

```
0x000691D0,C_vt_003AC1BC::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC1BC.cpp,
0x00069160,C_vt_003AC1D0::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC1D0.cpp,
0x00068C50,C_vt_003AC1DC::OnMessage,func,thiscall,guess,src/frontend/flow/C_vt_003AC1DC.cpp,"NONMATCHING"
0x00064490,CMenuFlow::EnterFromGame,func,"this=esi",matched,src/frontend/flow/flow_002.cpp,
0x00072500,C_vt_003AC054::Slot0,func,thiscall,matched,src/frontend/screens/C_vt_003AC054.cpp,
0x0007BC60,C_vt_003ABEC4::Slot0,func,thiscall,matched,src/frontend/screens/C_vt_003ABEC4.cpp,
0x000769F0,C_vt_003ABF74::Activate,func,"this=eax",likely,,"head of screens_010"
0x00076C90,C_vt_003ABF74::Slot0,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x00076E10,C_vt_003ABF74::AddItem,func,"this=eax item=edx",matched,src/frontend/screens/screens_010.cpp,
0x00076E30,C_vt_003ABF74::RefreshTexts,func,"this=ebx",matched,src/frontend/screens/screens_010.cpp,
0x00076E80,C_vt_003ABF74::BuildList,func,"this=eax",matched,src/frontend/screens/screens_010.cpp,
0x00076FD0,DebugMenuAction,func,cdecl,guess,,"C_vt_003ABF24 callback"
0x000771D0,C_vt_003ABF74::Apply,func,"this=eax",matched,src/frontend/screens/screens_010.cpp,
0x00077220,C_vt_003AC074::Slot0,func,thiscall,matched,src/frontend/screens/screens_010.cpp,decrease
0x00077240,C_vt_003AC074::Slot1,func,thiscall,matched,src/frontend/screens/screens_010.cpp,increase
0x00077260,C_vt_003AC074::Slot3,func,thiscall,matched,src/frontend/screens/screens_010.cpp,format
0x000772A0,C_vt_003AC01C::Slot0,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x000772B0,C_vt_003AC01C::Slot1,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x000772C0,C_vt_003AC01C::Slot3,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x00077300,C_vt_003ABF64::Slot0,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x00077320,C_vt_003ABF64::Slot1,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x00077340,C_vt_003ABF64::Slot3,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x000773F0,C_vt_003ABF24::Slot2,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x00077400,C_vt_003ABF24::Slot3,func,thiscall,matched,src/frontend/screens/screens_010.cpp,
0x000CB380,C_vt_003AB4F8::Slot0,func,"thiscall ret 4",matched,src/frontend/widgets/C_vt_003AB4F8.cpp,
0x000CB450,C_vt_003AB4F8::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB4F8.cpp,
0x000D06B0,C_vt_003AB4D8::FreeExtra,func,"this=esi",matched,src/frontend/widgets/C_vt_003AB4D8.cpp,
0x000D06D0,C_vt_003AB4D8::NumRows,func,"this=eax",matched,src/frontend/widgets/C_vt_003AB4D8.cpp,
0x000D06F0,C_vt_003AB4D8::Init,func,"this=edi",matched,src/frontend/widgets/C_vt_003AB4D8.cpp,
0x000D0820,C_vt_003AB4D8::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB4D8.cpp,
0x000CB9D0,C_vt_003AB5C0::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB5C0.cpp,
0x000CBDA0,CFeListPos::Prev,func,"this=ecx",matched,src/frontend/widgets/C_vt_003AB5C0.cpp,
0x000CBDC0,CFeListPos::Next,func,"this=eax",matched,src/frontend/widgets/C_vt_003AB5C0.cpp,
0x000D65B0,C_vt_003AB570::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB570.cpp,
0x000D3E40,C_vt_003AB4A0::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB4A0.cpp,
0x000C97F0,CB3HeadingComponent::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB490.cpp,
0x000BC9C0,C_vt_003AB508::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB508.cpp,
0x000EEEA0,C_vt_003AB510::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB510.cpp,
0x000BA980,CB3BackgroundComponent::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB4F0.cpp,"tail-jumps to Close 0xBA990"
0x000E2480,CB3SatNavComponent::NextEntry,func,"this=stack ret 4",guess,,
0x000E2780,CB3SatNavComponent::CurrentTrack,func,"this=eax",guess,src/frontend/widgets/widgets_006.cpp,NONMATCHING
0x000E27E0,CB3SatNavComponent::SelectedId,func,"this=eax ret edx:eax",guess,src/frontend/widgets/widgets_006.cpp,NONMATCHING
0x000E2840,CB3SatNavComponent::IsSelectedLocked,func,"this=ecx",guess,src/frontend/widgets/widgets_006.cpp,NONMATCHING
0x000E2880,C_vt_003AB5D8::Init,func,"this=stack list=eax pivot=ecx anchor=stack height=xmm0 ret 8",likely,src/frontend/widgets/widgets_006.cpp,NONMATCHING
0x000E2A60,C_vt_003AB5D8::SetupArrow,func,"this=ecx which=esi",likely,src/frontend/widgets/widgets_006.cpp,NONMATCHING
0x000818F0,C_vt_003ABEB4::Show,func,"this=eax",likely,,
0x00080290,C_vt_003ABF44::Show,func,"this=stack ret 4",likely,,
0x0007EB60,C_vt_003AC09C::Show,func,"this=stack ret 4",likely,,
0x001C1B20,CFeSpriteDef::SetupFontText,func,"this=esi font=eax height=xmm2 ret 0x14",likely,,"= CHudSprite::SetFontText"
0x001C0F50,FontTextWidth,func,"font=edi text=edx ret xmm0",likely,,
0x001C19A0,CFeSprite::SetImage,func,"this=stack size=ecx pivot=edi uv1=edx ret 0x18",likely,,"= CHudSprite::SetImage"
0x001C1930,Draw2DSprite,func,cdecl,guess,,
0x003A7ADC,g_2dTextDraw,data,,likely,,"draw callbacks"
0x003A7B80,g_2dTextDrawB,data,,likely,,"draw callbacks"
0x005709D4,s_captionX,data,,likely,src/frontend/widgets/C_vt_003AB4F8.cpp,"kScreenWidth*0.5"
0x00557A00,g_feCaptionColour,data,,guess,,g_feFade+0x180
0x005576B0,g_feIconUVs,data,,guess,,"16-byte UV rects"
0x00464654,g_feArrowTexture,data,,guess,,
0x00463AF0,g_fe_463AF0,data,,guess,,"3 = race result to show"
0x004D5220,g_seriesStage,data,,likely,,"CSeries::m_stage of g_game.sub"
0x004A1D47,g_debugSwitch_4A1D47,data,,guess,,
0x004D4C28,g_mode_4D4C28,data,,guess,,"a CLink::mode object"
```

## Split corrections

- **`screens_010.cpp` starts at `0x769F0`, not `0x76A10`.** 0x76A10 is inside C_vt_003ABF74::Activate
  (0x769F0-0x76C85). `cheats.cpp` (tu 196, unowned) should end at 0x769F0.
- **`0xE2880` (C_vt_003AB5D8::Init) and `0xE2A60` (its SetupArrow) belong to the scroll bar's TU.** By the
  "Init heads its widget's TU" pattern (0xE2D30, 0xEF060), `C_vt_003AB5D8.cpp` should start at 0xE2880 and
  `widgets_006.cpp` should end there. They are in `widgets_006.cpp` for now (the row as given).
- **`widgets_006` 0xE2780-0xE2840 and `widgets_005` 0xE2480 are CB3SatNavComponent (g_widgetMgr+0x70) methods**;
  together they are probably one TU (the picker's helpers).
- `C_vt_003AB5C0.cpp` ends with two CFeListPos methods (0xCBDA0 Prev, 0xCBDC0 Next), used by 26+10 callers.
- `online/password.cpp`: 0x99360 is not a function start.

## Merge items

- **`include/frontend/feheap.h`:** `CFeTexDict::Find` (0x1C6850) is `Alloc(layer, root)`; I added `Alloc` next to
  it and W3B added `FeAllocSprite` in `fesprite.h`. Keep one.
- **Sprite types:** `CHudSprite` (hud), `CFeSpriteDef` (feicons.h) and `CFeSprite` (C_vt_003AB5D8.h) are the
  same 2D-library node. `SetupFontText`/`SetFontText` (0x1C1B20) and `SetImage` (0x1C19A0) are declared twice.
- **`include/frontend/fecommon.h`/`hudwidget.h`:** `g_hudFont` (hudwidget.h) and `g_font` (render/eatrax.h) are
  both 0x4D6180; feicons.h now forward-declares `g_font` too.
- **`include/game/raceobj.h`:** `CSub` at g_game+0x2E070 is `CSeries` (track/series.h); its `m_stage`
  (0x4D5220) is declared as `g_seriesStage` in screens_010.cpp.
- **`include/frontend/randomunlock.h` vs `assets/vehicledb.h`:** 0x39D870 is `g_unlockableIds` and
  `g_vehicleIds`.
- **screenmgr.h I15 slot names:** the debug-menu entries' slots are decrease/increase/activate/format; renaming
  needs `harness/frontend/screenmgr.drv.cpp`.
- **Header edits (all `include/frontend/`, owned):** screenmgr.h (Show methods, C_vt_003ABF44 m_selection,
  C_vt_003ABEC4 / C_vt_003ABF74 / debug-entry layouts, includes felist.h), menuflow.h (EnterFromGame),
  flow.h (g_fe_463AF0), widgetmgr.h (layouts of AB4D8, AB4F8, AB490, AB4A0, AB508, AB510, AB570, AB5C0; includes
  the new C_vt_003AB4D0.h), C_vt_003AB5D8.h (CFeSprite gains draw/Place/SetImage; m_left/m_width, Init,
  SetupArrow; CFeListPos moved to felist.h), feicons.h (SetupFontText, text-scale union over m_30/m_31,
  g_2dTextDraw tables), feheap.h (Alloc). New: felist.h, C_vt_003AB4D0.h.
- **Other agents' harness file touched:** `harness/frontend/screens/screens_009.drv.cpp` line 62
  (`m_data[0]` → `*(char *)&m_0c`), because C_vt_003AB4A0 now has named fields. Its target is unchanged (still
  NONMATCHING, compiles again).

## Friction

1. `tools/variants.py` writes `_variant_N.cpp` next to the source; two agents running it in the same
   directory would collide. I used a copy (`build/agent_w3a/variants.py`) writing `_w3a_variant_N.cpp`.
2. `convprobe.py xbe` takes ~25 s per address (it scans the whole XBE for callers even without `--callers`).
3. Stand-ins for 2D-library functions whose game convention uses EDI/ESI for a pointer (0x1C19A0 pivot=EDI)
   are hard to reproduce: copying the real body gave ESI. A way to pin a parameter to a specific callee-saved
   register would unblock many widget Init functions.
4. The widget TUs mostly need the same handful of stand-ins (Free, Alloc, FreeRoot, SetupText, SetupFontText,
   SetImage). They are in `harness/frontend/widgets/w3a_standins.h` (`W3A_*` macros); W3B has a parallel
   `w3b_standins.h`. They should be merged into one shared header.

Scratch: `build/agent_w3a/` (`h.sh` runs a TU's harness; `variants.py`; variant files `v*.txt`).
