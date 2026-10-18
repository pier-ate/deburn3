# Wave 2: front end (`W2C_frontend`)

Results, rules, names and friction from the wave-2 agent that owned the 23 front-end TUs listed under
`W2C_frontend` in `config/waves/wave2.json`, plus the flow_013 convention-recipe patch. Every harness
run used `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

`python tools/progress.py frontend`: **28 / 38** (was 6 / 13 before this wave; nothing that matched
before regressed: screenmgr, widgetmgr, menuflow 3/3, C_vt_003AB528 1/2 are unchanged).

| TU | Functions | Matched | Notes |
|---|---|---|---|
| `flow/flow_013.cpp` (recipe patch) | `0x698E0`, `0x69B90` | **2/2** (was 0/2) | recipe ported; `0x155330` stand-in fixed; source fixes (rule 1, rule 2) |
| `flow/flow_001.cpp` | `0x63F50` FormatMoney, `0x63FD0` FormatTime, `0x640B0` FormatDistance, `0x64180` CFeStringPool::AddTime, `0x641C0` FormatArgs | **5/5** | rules 3-6 |
| `frontend_001.cpp` | `0x5FFD0`, `0x60120` | not attempted | random car pick; three vehicle-DB callees (0x157300, 0x1571C0, 0x158A60) |
| `screens/screens_032.cpp` | `0x8D6C0` C_vt_003ABE94::Slot0 | **1/1** | shared inline `BeginScreenExit` (rule 7) |
| `flow/C_vt_003AC1FC.cpp` | `0x673E0` OnMessage | **1/1** | |
| `flow/flow_020.cpp` | `0x6FC90` CScreen::MakeCurrent | **1/1** | `this` on the stack, `ret 8` |
| `widgets/widgets_003.cpp` | `0xCBDE0` C_vt_003AB5A0::SetPrompt | **1/1** | `<= 9`, not `< 10` (rule 8) |
| `screens/screens_007.cpp` | `0x73C60` FeExitScreen | **1/1** | store order found by permutation (rule 7) |
| `screens/screens_003.cpp` | `0x72480` FeExitScreenWhenIdle | **1/1** | |
| `flow/C_vt_003AC124.cpp` | `0x66B70` OnMessage | **1/1** | `0x722C0` is not a screen member (rule 9) |
| `screens/C_vt_003AC00C.cpp` | `0x73BA0` Slot0 | **1/1** | |
| `widgets/widgets_008.cpp` | `0xED530` DrawFeIconRow | 0/1 | NONMATCHING: 16-aligned 0x24 frame and temp copy order |
| `flow/C_vt_003AC178.cpp` | `0x69760` OnMessage | **1/1** | |
| `screens/screens_018.cpp` | — | **not a TU** | `0x7E490` is the tail of `0x7E230` (split correction) |
| `widgets/C_vt_003AB5D8.cpp` | `0xE2B50` Slot0, `0xE2CE0` Release | 1/2 | Slot0 NONMATCHING (one int→float conversion is CSE'd in the harness); `0xE2D30` belongs to CB3ScrollVSelectComponent |
| `render/render_006.cpp` | `0xF8F30` | not attempted | |
| `screens/C_vt_003AC0D0.cpp` | `0x83270` Slot0, `0x834F0` Slot1 | 1/2 | Slot0 is a NONMATCHING draft (allocation everywhere); `0x833A0` is not a function |
| `widgets/widgets_001.cpp` | `0xB52A0`, `0xB53F0` | not attempted | `0xB52A0` is a sprite set-up like rule 10 (8 `_ftol2` colour bytes) |
| `render/render_007.cpp` | `0xF91D0` GetFeIcon, `0xF9240` CFeSpriteDef::SetupIcon | 1/2 | SetupIcon NONMATCHING: 2 stores scheduled differently; `0xF9170`, `0xF9320`, `0xF9410` not attempted |
| `render/render_008.cpp` | `0xF9650`, `0xF96A0` | **2/2** | `0xF96F0`, `0xF9850` not attempted |
| `render/render_010.cpp` | `0xF9C00` CFeSpriteDef::SetupText | **1/1** | rule 10; `0xF9CE0` not attempted |
| `render/render_001.cpp` | `0xF2140` CFeSpriteDef::SetupButton | 0/1 | NONMATCHING: two stack temporaries swapped; others not attempted |
| `render/render_005.cpp`, `render/render_004.cpp` | — | not attempted | 2.7 KB and 7.3 KB of render code |

No row's evidence column said "not a TU", but `screens_018` is one (see split corrections).

### flow_013 recipe patch

Ported from `research/phase4/conventions/validate.py` into `harness/frontend/flow/flow_013.{state,music,drv}.cpp`:
`CONV_STACK_THIS(); CONV_STACK(id);` in SetState, `CONV_STACK_THIS()` in Restart and Func_1552E0, pins on
Show's stack parameters plus a loop that reuses EBX/ESI, and a clobbering `CScreenFade::Reset`. All four
checks went DIFF → SAME. That alone did not match either target; two more fixes did:

- **`0x155330` stand-in** (`CMusicPlayer::Func_155330`): the game takes `this` in EAX and copies it to EBX,
  because the function ends in a tail jump (`mov ecx,ebx; pop ebx; jmp 0x1553D0`) that writes EBX. The old
  stand-in got `this` directly in ESI, so 0x69B90 kept ESI live across the call. The new stand-in calls a
  pinned `Func_1553D0` and then runs a loop that reuses the callee-saved home: `this` now arrives in EAX.
  (convprobe still prints `DIFF` for it because it reads `or ecx,-1` as a use of ECX.)
- **0x698E0's source**: the language cases are listed as 10, 11, 5, 3, 4, 6, 2 (the jump-table targets
  follow that order), and `SetState(kState_490)` is written inside both selection cases. Identical tails are
  then cross-jumped, which is why the second switch jumps into the first one's tail (rule 2).

`C_vt_003ABEFC.cpp` (which `#include`s the flow_013 music stand-ins) moved from 290 to 291 diff lines.
It didn't match before or after.

## New matching rules

1. **A `push 1` / `push 0` diamond in front of a call means two calls in an `if`/`else`** that differ in
   one constant argument. The compiler merged their tails. `Play(..., m_enabled != 0, ...)` gives
   `setne`, and `? 1 : 0` gives `xor/setne`, but
   `if (m_enabled) Play(..., true, 0); else Play(..., false, 0);` gives the game's
   `test; push 0; je; push 1; jmp; push 0` (0x8D6C0, 0x73C60, 0x83270). When the calls differ in more than
   one argument, the tails stay separate (0x83270's two `0x141010` calls).
2. **Cross-jumping explains "half tail-duplicated" switches.** If two blocks end in identical calls, VC
   merges the second into the first's tail, and only the first gets tail duplication (0x698E0).
3. **Make a stand-in a leaf if the original is one.** With an opaque call inside the `IntToWStr`
   stand-in, LTCG reloaded `g_minusSign` after every call. The real 0x1B2EF0 is a leaf, so the game loads
   it once into BX (0x63FD0). A leaf stand-in with the same body shape reproduces that. This extends R6 of
   `ltcg-conventions.md`: memory side effects are part of the interface, not just registers.
4. **"Dead" spills of register parameters into the frame are stores into an aggregate whose address
   escapes.** 0x641C0 stores EAX/ECX/EDX into the last dword of three 0x40-byte frame blocks and never
   reads them back. The source is a struct `{ UTF16 empty[30]; const UTF16 *text; }` with a constructor
   that stores the pointer. `empty`'s address is passed on, so the stores can't be removed.
5. **The WStrCpy loop shape decides strength reduction.** `*dst = *src; while (*src) { src++; dst++; *dst = *src; }`
   keeps two pointers (`add ecx,2; add eax,2`), which is the game's form (0x640B0). The `*++dst = *++src`
   form in `cg1/wstring.h` turns into a `dst - src` offset (`sub ecx,eax; mov [ecx+eax],dx`). That's
   probably why 0x1B2DF0 `WStrCpy` doesn't match (cg1 merge item).
6. **The order of hoisted loads follows statement order around float maths.** In 0x63FD0 the
   `g_textBank->strings[...]` load had to come after the first `(int)(t * (1/60))` statement.
7. **Inline helpers with a `bool` parameter: find the store order by permutation.** `BeginScreenExit(flag)`
   matched all four users (flag constant 0 or 1) only with the order
   `557A68, flag, 557A6C, timer, phase`. The constant-1 form CSEs the 1 into EAX and changes scheduling,
   so test both constants. The script is `build/agent_w2c/perm07.sh`: 120 orders, about 10 minutes.
8. **Comparison constants survive.** `x <= 9` gives `cmp eax,9; jg` and `x < 10` gives `cmp eax,0xa; jge`
   (0xCBDE0).
9. **If register arguments arrive in the wrong order, check whether `this` is really the first
   parameter.** 0x722C0 takes `canRestart` in AL, the screen in ECX and a stack bool, with `ret 4`. As a
   member of the screen, LTCG gave `this`=EAX. The working form is
   `void __stdcall OpenPauseMenu(C_vt_003AC054 *screen, bool canRestart, bool b)`. Declared as
   `(canRestart, screen, b)`, LTCG swapped them. So for parameters that arrive in a scratch register and
   are copied to callee-saved registers, the register follows the declaration order *reversed*.
10. **Sprite set-up helpers (0xF9C00, 0xF9240, 0xF2140): pointer parameters declared first.**
    `void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a, float b)`
    gives the game's convention: `this` on the stack, anchor=ESI, pivot=EDX, size=ECX, `ret 0xC`.
    Declaring the pointers after `a`/`b` gives `this`=EAX and anchor on the stack. The permutation script is
    `build/agent_w2c/r10p/gen.py`. A parameter copied with integer moves (`mov edi,[ebp+0xc]`) is an `int`,
    not a `float`.
11. **A `switch` whose default reads an uninitialised local** (`mov eax,[esp]` from a `push ecx` slot) is
    a missing `default:` assigning the index (0xF91D0).
12. **A 16-byte value copied through `movaps xmm0,[g]; movaps [p+0x10],xmm0` on every assignment** is a
    `CVec4` *struct* assignment. An `__m128` value is CSE'd into a register, and it also loses the
    16-aligned frame (0xE2B50).

## Layouts and names

- **0x557880 is one large front-end object**, not a fade:
  - `+0x00` normal item colour;
  - `+0x20` highlight colour (0x5578A0);
  - `+0x110` white (0x557990);
  - `+0x1A0` the 0x557A20 object (`g_feTexDict`), whose `+0x2C` is `g_feHeapLayers`;
  - `+0x1D8` the widget list (0x557A58);
  - `+0x1E4` the screen phase (0x557A64);
  - `+0x1F0` the current screen (0x557A70);
  - `+0x1F8` the string pool (0x557A78; 0x1800 bytes of UTF-16, with the cursor at +0x1800).

  `0x63670` resets it: it releases the widgets and clears the pool.
- **`0x1C68C0` is FeFree out of line**: `CFeTexDict::Free(mem=EAX, layer=ECX)` with `this` on the stack.
  The layers pointer is read from `this+0x2C`. Wave 1's unsolved "FeFree folding" in 0xEEFD0/0xEE490
  should be retried with FeFree as a member of that object (`this->layers[layer]`).
- **The I11 widget slot 0 returns `void`** (0x249B0 is a bare `ret 4`). Changed in `feheap.h` and in every
  widget declaration.
- **The menu-flow state table** (`0x38A8F0`) is now fully in `frontend/flow.h` as `kState_<offset>`
  (57 states).
- **`CFe411560`** (front-end sound, 0x411560):
  - `+0` enabled;
  - `+0x11` and `+0x12` played-once flags;
  - `+0x78`/`+0x7C` channels;
  - `Play` (0x141010): channel in EAX, `this` unused, `ret 0x18`.
- **Number formatting**:
  - `L","`, `L"."`, `L"+"`, `L"-"` sit at 0x3F7B00/04/08/0C;
  - `TEXT_TIME_FORMAT` = 0x988;
  - metres/feet are text ids 0x7C4/0x7C5.
- **The scroll bar `C_vt_003AB5D8`** (`include/frontend/C_vt_003AB5D8.h`) follows a `{pos, count}` pair
  and has thumb/up/down sprites.
- **`CFeSpriteDef`** (`include/frontend/feicons.h`): the sprite record built by the set-up helpers.
  - `+0` pos, `+8` size, `+0x10` colour, `+0x20` 1/size;
  - `+0x28` payload, `+0x2C` mode/kind/id;
  - `+0x3C` draw callback.

### Proposed `config/symbols.csv` rows

```
0x00063F50,FormatMoney,func,"out=eax value=edx",matched,src/frontend/flow/flow_001.cpp,
0x00063FD0,FormatTime,func,"seconds=xmm0 out=stack",matched,src/frontend/flow/flow_001.cpp,
0x000640B0,FormatDistance,func,"out=eax metres=stack",matched,src/frontend/flow/flow_001.cpp,
0x00064180,CFeStringPool::AddTime,func,"this=edi seconds=xmm0",matched,src/frontend/flow/flow_001.cpp,
0x000641C0,FormatArgs,func,"a=edx b=ecx c=eax dst/fmt=stack",matched,src/frontend/flow/flow_001.cpp,
0x0006FC90,CScreen::MakeCurrent,func,"this=stack ret 8",matched,src/frontend/flow/flow_020.cpp,
0x000673E0,C_vt_003AC1FC::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC1FC.cpp,
0x00066B70,C_vt_003AC124::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC124.cpp,
0x00069760,C_vt_003AC178::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC178.cpp,
0x000698E0,C_vt_003AC158::OnMessage,func,thiscall,matched,src/frontend/flow/flow_013.cpp,
0x00069B90,C_vt_003AC140::OnMessage,func,thiscall,matched,src/frontend/flow/flow_013.cpp,
0x0008D6C0,C_vt_003ABE94::Slot0,func,thiscall,matched,src/frontend/screens/screens_032.cpp,"also C_vt_003AC064 slot 0"
0x00073C60,FeExitScreen,func,,matched,src/frontend/screens/screens_007.cpp,
0x00072480,FeExitScreenWhenIdle,func,,matched,src/frontend/screens/screens_003.cpp,
0x00073BA0,C_vt_003AC00C::Slot0,func,thiscall,matched,src/frontend/screens/C_vt_003AC00C.cpp,
0x00083270,C_vt_003AC0D0::Slot0,func,thiscall,guess,src/frontend/screens/C_vt_003AC0D0.cpp,"NONMATCHING draft"
0x000834F0,C_vt_003AC0D0::Slot1,func,thiscall,matched,src/frontend/screens/C_vt_003AC0D0.cpp,
0x000CBDE0,C_vt_003AB5A0::SetPrompt,func,"this=stack prompt=esi ret 0x10",matched,src/frontend/widgets/widgets_003.cpp,
0x000CBE40,C_vt_003AB5A0::SetPromptTexts,func,"this=ecx flag=al ret 0x14",likely,,
0x000ED530,DrawFeIconRow,func,cdecl,guess,src/frontend/widgets/widgets_008.cpp,"NONMATCHING"
0x000E2B50,C_vt_003AB5D8::Slot0,func,"thiscall ret 4",guess,src/frontend/widgets/C_vt_003AB5D8.cpp,"NONMATCHING"
0x000E2CE0,C_vt_003AB5D8::Release,func,thiscall,matched,src/frontend/widgets/C_vt_003AB5D8.cpp,
0x000E2D30,CB3ScrollVSelectComponent::Init,func,"this=eax",likely,,"head of CB3ScrollVSelectComponent's TU"
0x000F91D0,GetFeIcon,func,"id=eax kind=ecx",matched,src/frontend/render/render_007.cpp,
0x000F9240,CFeSpriteDef::SetupIcon,func,"this=stack id=eax kind=ecx size=esi pivot=edi ret 0x10",guess,src/frontend/render/render_007.cpp,"NONMATCHING: scheduling"
0x000F9650,DrawFeQuadIcon90,func,cdecl,matched,src/frontend/render/render_008.cpp,
0x000F96A0,DrawFeQuadIcon92,func,cdecl,matched,src/frontend/render/render_008.cpp,
0x000F96F0,DrawFeQuad,func,"quad=eax ctx=ecx",likely,,
0x000F9C00,CFeSpriteDef::SetupText,func,"this=stack anchor=esi pivot=edx size=ecx ret 0xc",matched,src/frontend/render/render_010.cpp,
0x000F2140,CFeSpriteDef::SetupButton,func,"this=stack anchor=esi pivot=edx id=ecx ret 4",guess,src/frontend/render/render_001.cpp,"NONMATCHING: stack slots"
0x000722C0,OpenPauseMenu,func,"canRestart=al screen=ecx stack1 callee-pop",likely,,
0x0007BE00,C_vt_003ABEE4::Activate,func,"this=stack ret 4",likely,,
0x00141010,CFe411560::Play,func,"channel=eax ret 0x18",likely,,
0x001C68C0,CFeTexDict::Free,func,"mem=eax layer=ecx this=stack ret 4",likely,,FeFree out of line
0x00063670,CFrontEnd::Reset,func,"this=eax",likely,,"was CFeFade::Reset"
0x00557880,g_frontEnd,data,,likely,,"was g_feFade; see layout"
0x005578A0,g_feColourHighlight,data,,likely,,g_frontEnd+0x20
0x00557990,g_feWhite,data,,likely,,g_frontEnd+0x110
0x00557A78,g_feStrings,data,,likely,,CFeStringPool
0x003F7B00,g_thousandSep,data,,likely,,L","
0x003F7B0C,g_minusSign,data,,likely,,L"-"
0x003EBC98,g_promptButtons,data,,likely,,"{first,second} per prompt"
0x003EBC5C,g_buttonTextIds,data,,likely,,int[10]
0x00464418,g_feIconTextures,data,,likely,,C2DTexture*[]
0x0039EA68,g_feIconRemap,data,,guess,,
0x00408BA0,g_feButtonSizes,data,,likely,,CVec2[]
0x004D537C,g_fe_4D537C,data,,guess,,g_game+0x2E1DC
0x004D5384,g_fe_4D5384,data,,guess,,g_game+0x2E1E4
0x005A3759,g_fe_5A3759,data,,guess,,
```

## Split corrections

- **`screens_018.cpp` (tu 215) is not a TU.** `0x7E490` is a false function start inside `0x7E230`, which
  runs to `0x7E65F`. `screens_017.cpp` should end at `0x7E660`.
- **`0x833A0`** is inside 0x83270 (C_vt_003AC0D0), not a function.
- **`0xE2D30`** is `CB3ScrollVSelectComponent::Init`, called from 0x60779 with `g_widgetMgr+0xC8C`.
  - `C_vt_003AB5D8.cpp` should end at `0xE2D30`.
  - `C_vt_003AB588.cpp` should start there, the same pattern as wave 1's `0xEF060`.
  - So the widgets' `Init` functions head their own TUs.

## Merge items

- **`include/game/raceobj.h` (game owner):**
  - add the CB3Game fields `+0x2E1DC`/`+0x2E1E4`, declared in `flow.h` as `g_fe_4D537C`/`g_fe_4D5384`;
  - add the per-pad switch array at `+0x702C` (0x4AE1CC).
- **`include/gamemodes/gamemode.h` (gamemodes owner):** add the low CB3GameMode slots 7 (`OnQuit`),
  13 and 46 (`CanRestart`). Then drop `include/frontend/femode.h`'s `CFeModeView`.
- **`include/game/input.h`:** `CInput::AnyPressed` is `MenuAccept` (0x17790). The front end now uses
  `MenuAccept`, so the old declarations `AnyPressed` and `Func_179D0` can go.
- **`include/hud/hudwidget.h`:**
  - `g_minusSign`/`g_decimalPoint` duplicate `frontend/fetext.h`'s globals;
  - `g_textDB` is `g_textBank`;
  - `HudSetTexture` is `render/twod.h`'s `Set2DTexture`.
- **CFrontEnd:** `g_feFade` (0x557880) and the scattered `g_feScreenPhase`, `g_feCurrentScreen`,
  `g_feWidgets`, `g_feHeapLayers`, `g_feStrings` and `g_feTexDict` globals should become members of one
  `CFrontEnd` at 0x557880.
- **conv.h:** `CONV_STACK*` is still only in `harness/common/conv.h`. `src/` files can't include it, and
  two non-frontend src files that try (`cg1/fs/savedevice.cpp`, `cg1/render2d/render2d_007.cpp`) fail to
  compile in `ltcgfull.py`. Move it to `include/core/conv.h`.
- **`cg1/wstring.h` (cg1 owner):** try rule 5's WStrCpy loop for 0x1B2DF0.
- **Wave-1 widgets:** retry 0xEEFD0/0xEE490 with FeFree as `CFeTexDict::Free` (see layouts).
- **Harness drivers of other frontend TUs** were touched only for my header changes:
  - `widgetmgr.drv.cpp`, `C_vt_003AB528.drv.cpp` and `C_vt_003AB548.drv.cpp`: `Slot0` now returns `void`;
  - `screens_009.drv.cpp`: the `CFeFade` stand-in casts to `char*`, because `CFeFade` now holds a `CVec4`.

  No code they match changed.

## Friction

1. **`tools/harness.py` writes to `build/harness/<src path>/`.** Two runs on the same source in parallel
   collide (`Permission denied` on `.obj`). Variant searches need a copy of the source under another name.
2. **Another agent edited `include/game/input.h` during the wave** (the `GetPads` parameter order), and my
   stand-in broke mid-run. Shared headers need a "frozen during the wave" rule, or stand-ins shouldn't
   define other subsystems' members.
3. **`progress.py` only picks up `harness/<path>.*.cpp` extras.** Sharing a stand-in therefore takes a
   one-line `#include` file per TU (`C_vt_003AC178.state.cpp`). Shared front-end stand-ins now live in
   `harness/frontend/fe_standins.h`, selected by `FE_STANDIN_*` / `FE_DEFINE_SCREEN_GLOBALS` macros.
4. **convprobe reports false `regs[ecx]` for `or ecx,-1`** (0x155330), so `[check] DIFF` there is noise.
5. **Most of the remaining front-end render code is CVec2/`__m128` maths with 16-aligned frames and many
   by-value temporaries.** Each function needs its own permutation search, so the render TUs were left
   for later.

Scratch: `build/agent_w2c/` (`h.sh` gives per-target diff counts; `perm07.sh`, `r10p/gen.py` and
`r07p/gen.py` are the permutation searches).
