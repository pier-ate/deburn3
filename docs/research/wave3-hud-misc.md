# Wave 3: HUD, fx, input and app TUs (`W3F_hud_misc`)

Results of the wave-3 agent that owned `assignments.W3F_hud_misc` in `config/waves/wave3.json`,
plus the retries of the still-NONMATCHING pilot HUD functions. Flags as always:
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. Scratch: `build/agent_w3f/` (`h.py` runs one TU and counts
diff lines per target, `show.sh <src> <symbol>` prints one target's diff, `v*.txt` variant files).

None of the 15 rows is marked "not a TU" or "header-inline copies" in `config/tu_split.csv`.

## Results

**16 new matching functions** (31 attempted in the assigned TUs); the HUD pilot set went from 5/11 to
5/11 matches, with two Init functions much closer. `python tools/progress.py` at the end: 622 / 805
over the whole tree. No file I own lost a match. The baseline taken at the start was itself broken
(other agents' header edits had several drivers failing to compile), so the comparison was made per
file; the only files whose counts dropped against it are `cg1/valuedb/valuedb.cpp` (12 → 0) and
`frontend/screens/modeselect.cpp` (0/1 → 0/0). Both fail to compile because of other agents' current
header edits (`CFileDevice::OpenFile` return type; `screens/modeselect`'s `m_data`), not because of mine.

| TU | Matched | What it is |
|---|---|---|
| input/options | **3/3** | `CGameOptions` (g_game+0x7000): `Reset`, `Apply`, `ApplySound` |
| app/appstate | **2/2** of 8 | `CAppState::Init` (0x13EB0), `ApplyPauseRequests` (0x13F10). 6 functions not attempted |
| fx/crashtags | **2/2** of 4 | `CRacerTags::Render` (0x17E100), `CompareTagDistance` (qsort callback). `AddHit` 0x17E150 and `Draw` 0x17E2F0 not attempted |
| hud/crashtimer | **2/2** of 3 | countdown widget `Init`, `Update`. `Refresh` 0x4FA10 not attempted (stand-in in the driver) |
| hud/scorelist | **1/1** of 4 | `CPlayerCar::GetSpeed` (0x59840). The widget 0x58AD0/0x58F70/0x58F80 (3.4 KB) not attempted |
| hud/hud_010 | 2/7 | `CB3HUD::GetAlignPos`, `PivotPos` match; `SetState` 52, `Register` 59 (convention only), position widget drafts |
| hud/hudcomponent | 2/5 of 7 | `CB3HUDComponent::Slot2`, `SetPoolLayers` match; `Init` 41, `SetFade` 44, `SetVisible` 19 (register names only). The sign-texture reset/load 0x4DA90/0x4DD00 not attempted |
| hud/timer | 1/4 | `FormatTitleText` (0x5A920) matches; timer `Init` 22, `Refresh` 2 (one store), `Update` 2 (only via its tail jump) |
| hud/takedowns | 1/4 | `CBlankWidget::Init` (0x5A390) matches; awards `Init` 40, `Update`/`Refresh` 193 (Refresh is a draft) |
| hud/messagewidget, C_vt_003AB374, hud/crashstyle, C_vt_003AB32C, hud/timewidget | — | not attempted (time) |
| app/discerror | — | not attempted: 0x218A0 is a `CInput` member and 0x1B5000 a `CPadDevice` member, and `include/game/input.h` is not mine (merge item) |

### Retries of the pilot HUD functions

| Function | Before | After | Note |
|---|---|---|---|
| hud/laptimer `0x51650` `CB3HUDLapTimer::Init` | 56 | 19 | the AllocSprite loop now matches (rule 1); stack-slot packing left |
| hud/escapedistance `0x50200` `CB3HUDEscapeDistance::Init` | 51 | 20 | same fix; text-argument scheduling left |
| hud/buttonprompt `0x51230` `CB3HUDLap::Update` | 165 | 165 | no change |
| hud/speedo `0x59850` `CB3HUDSpeedo::Init` | 24 | 24 | already used the root local; u/v/pos store scheduling left |

## Matching rules learned

1. **AllocSprite loops: read `m_root` into a local inside the loop.**
   `for (...) { CHudSprite *root = m_root; m_sprites[i] = view->AllocSprite(pool, root); }` makes the
   game's order (pool loaded before the parent push, m_root re-read after the previous store). Plain
   `AllocSprite(pool, m_root)` hoists the load. This fixed hud/timer Init's loop and took hud/laptimer Init
   56 → 19 and hud/escapedistance Init 51 → 20. It is not about argument order: swapping the declaration to
   `(parent, pool)` changed nothing anywhere.
2. **`CVec4` initialised one component per statement.** `c.x = c.y = c.z = 1.0f` stores z first (the
   chain evaluates right to left); the game's base widget stores x, y, z, w in order (0x4E100,
   0x4E1B0).
3. **`x / 60.0f` and `x * (1.0f / 60.0f)` are not CSE'd with each other.** The front end keeps a
   division until code generation turns it into a reciprocal multiply, so 0x5A640's minutes, computed
   twice, come from one `/ 60.0f` and one `* (1.0f / 60.0f)`. Two identical expressions are CSE'd.
4. **`CVec4 colour; colour = g;`** (assignment, movaps) versus `CVec4 colour = g;` (copy, four dword
   moves) again decided a timer-widget block (pilot rule 6).
5. **Address-taken globals and statement order.** With the options' output globals escaped (they live
   in `g_game` and the 0x411560 sound block), `float y = ...; float x = ...; g_x = x; g_y = y;`
   reproduced 0x20800's load/store order exactly; the stores are not reordered across the loads.
6. **A non-unrolled four-iteration copy loop** (0x20860) came from
   `int n = 4; for (int i = 0; n; n--, i++)`. `i < 4`, `unsigned`, pointer walks, `do/while` and
   `while (n--)` all unroll or change the loop.
7. **`bool` virtual arguments are pushed from a 32-bit reload.** `CB3HUD::SetState` stores the
   flag byte to the stack and reloads it with `mov ebx,[esp+x]`; that only happens when the callee's
   parameter is `bool` (an `int` parameter gives `movzx`). So vtable slot 2 is `Slot2(bool, int, int)`.
8. **Byte-wide flag test.** `!((unsigned char)XGetVideoFlags() & 0x40)` gives `shr al,6`; without the
   cast the compiler shifts EAX.
9. **Comparators.** `if (a < b) return -1; if (a > b) return 1;` matched 0x17E2C0; the mirrored
   `b > a` form swaps the two pointer registers.
10. **Stand-in tricks.** `this` in EBX for a stand-in (hud/crashtimer Refresh): two nested loops whose
    counters take ESI/EDI, `this` used only after them. A parameter in EDX: second argument of a
    pinned `__fastcall` sink, with the first parameter stored to a global before it (else it takes
    ECX).

## Names, layouts and evidence

- **`CB3HUDManager` / `CB3HUD` (`include/hud/hudwidget.h`, restructured).** The HUD object is at
  0x54F900 and holds three 0x70-byte per-player records at `owner + player * 0x70`
  (`AnchorPos`/`Register`/`SetState` all address them that way). Record fields: fade +0x00, state +0x04,
  prevState +0x08, pending +0x0C, player +0x10, the sprite pools (`CHudView`, the 2D library's sprite
  view) at +0x14, the view rectangle `rectMin`/`rectMax` at +0x48/+0x50, pool/sprite/text counts
  +0x58/+0x5C/+0x60, +0x64 (copied into pool records by `SetPoolLayers`), the widget list +0x68.
  `CB3HUDManager::views[3]` became `players[3]`, so widget code reads `m_owner->players[m_player].view`; the
  generated code is unchanged (all six earlier HUD files keep their counts).
- `CHudPoolRec` (16 bytes): flags +0 (bit 0 hides the pool), layer +0xC. `CHudView::pools` is typed.
- `CSpriteLayer` moved from the HUD stand-ins into `hudwidget.h` (0x1C15A0 `CreateNode`, this=EDX; the
  node's sprite is at node+8).
- `CB3HUDComponent::Register` takes `(player, owner, ...)`: in the game player=EAX, owner=EDX.
- `g_hudStateMasks` 0x388F78 = {0, 1, 2, 4, 8, 0xF, 0}: the widget flag mask shown per HUD state.
- `g_hudSlideDirs` 0x3FD458 follows `g_hudAnchors` 0x3FD410 (9 CVec2 each). hudsigns' only TU-local
  initialiser is `kSlideDistance = 80.0f` (0x54F4E4, seg 85).
- Widgets: timer 0x3FDFA8 (vtable 0x3AB320), awards 0x3FDE70/0x3FEEE8 (0x3AB344), empty widget
  0x3FE460 (0x3AB2FC), position 0x3FD4A0/0x3FE5F0 (0x3AB3B0), countdown 0x3FDF70 (0x3AB350).
- `CGameOptions` is `g_game+0x7000` (0x4AE1A0, 0x40 bytes): 0x2C bytes reset to 0x0F, rumble[4] at
  +0x2C (copied to `g_game.input.rumbleOn`), screen offset +0x30/+0x31 (× ±0.0075), music/sfx volume
  +0x34/+0x35 (0..100, default 90), stereo +0x39.
- `CRacerTags` is world+0x12B260 (fx/crashtags): eight recently scoring cars at +0x468 with times at +0x488.
- 0x4A4B90 is an application object whose first four bytes are pause/display flags; requests in
  0x4A1C74-0x4A1C79 are applied once per frame by 0x13F10.

## Proposed `config/symbols.csv` rows

```
0x00020760,CGameOptions::Reset,func,this=esi,matched,src/input/options.cpp,"g_game+0x7000"
0x00020800,CGameOptions::Apply,func,this=eax,matched,src/input/options.cpp,
0x00020860,CGameOptions::ApplySound,func,this=edi,matched,src/input/options.cpp,
0x004AE1A0,g_gameOptions,data,,likely,src/input/options.cpp,"g_game+0x7000"
0x00135740,CSoundMgr::SetMusicVolume,func,"this=esi ret 4",likely,harness/input/options.standins.cpp,
0x00013EB0,CAppState::Init,func,this=esi,matched,src/app/appstate.cpp,"object 0x4A4B90"
0x00013F10,ApplyPauseRequests,func,app=eax,matched,src/app/appstate.cpp,
0x0017E100,CRacerTags::Render,func,"this=stack ret 4",matched,src/fx/crashtags.cpp,"world+0x12B260"
0x0017E2C0,CompareTagDistance,func,cdecl,matched,src/fx/crashtags.cpp,"qsort callback of 0x17E2F0"
0x0017E2F0,CRacerTags::Draw,func,"this=eax ret=al",guess,harness/fx/crashtags.drv.cpp,
0x0004E100,CB3HUDComponent::Init,func,"this+4 stack nPools=cx player=al ret 0x14",guess,src/hud/hudcomponent.cpp,NONMATCHING
0x0004E1B0,CB3HUDComponent::UpdateTransition,func,"virtual slot 1",guess,src/hud/hudcomponent.cpp,NONMATCHING
0x0004E2F0,CB3HUDComponent::Slot2,func,"virtual slot 2 (bool,int,int)",matched,src/hud/hudcomponent.cpp,
0x0004E300,CB3HUDComponent::SetVisible,func,"this=edi ret 4",guess,src/hud/hudcomponent.cpp,NONMATCHING
0x0004E360,CB3HUDComponent::AdjustScalingForSplitScreen,func,this=eax,matched,src/hud/hudcomponent.cpp,
0x0004F990,CB3HUDCrashTimer::Init,func,"this=esi player=edi ret 4",matched,src/hud/crashtimer.cpp,
0x0004F9E0,CB3HUDCrashTimer::Update,func,"slot 0",matched,src/hud/crashtimer.cpp,
0x0004FA10,CB3HUDCrashTimer::Refresh,func,this=ebx,guess,harness/hud/crashtimer.drv.cpp,
0x00053BE0,CB3HUD::GetAlignPos,func,"this=stack ret=eax anchor=edx ret 4",matched,src/hud/hud_010.cpp,
0x00053C90,CB3HUD::PivotPos,func,"this=stack ret=eax pivot=edx ret 4",matched,src/hud/hud_010.cpp,
0x00053D20,CB3HUD::SetState,func,"this=edi state=eax",guess,src/hud/hud_010.cpp,NONMATCHING
0x00053DE0,CB3HUDComponent::Register,func,"this=ecx player=eax owner=edx ret 0xc",guess,src/hud/hud_010.cpp,NONMATCHING
0x00053ED0,CB3HUDPos::Init,func,"this=ebx ret 0x10",guess,src/hud/hud_010.cpp,NONMATCHING
0x00054240,CB3HUDPos::Update,func,"slot 0",guess,src/hud/hud_010.cpp,NONMATCHING
0x000542D0,CB3HUDPos::Refresh,func,"this=stack ret 4",guess,src/hud/hud_010.cpp,NONMATCHING
0x00059840,CPlayerCar::GetSpeed,func,"this=eax ret=xmm0",matched,src/hud/scorelist.cpp,
0x00059D20,CB3HUDTakedowns::Init,func,"this=esi ret 4",guess,src/hud/takedowns.cpp,NONMATCHING
0x00059F80,CB3HUDTakedowns::Update,func,"slot 0",guess,src/hud/takedowns.cpp,NONMATCHING
0x0005A010,CB3HUDTakedowns::Refresh,func,"this=stack ret 4",guess,src/hud/takedowns.cpp,NONMATCHING
0x0005A390,CBlankWidget::Init,func,"this=esi ret 4",matched,src/hud/takedowns.cpp,"widget 0x3FE460"
0x0005A3F0,CB3HUDTimer::Init,func,"this=esi ret 4",guess,src/hud/timer.cpp,NONMATCHING
0x0005A5D0,CB3HUDTimer::Update,func,"slot 0",guess,src/hud/timer.cpp,NONMATCHING
0x0005A640,CB3HUDTimer::Refresh,func,"this=stack ret 4",guess,src/hud/timer.cpp,NONMATCHING
0x0005A920,FormatTitleText,func,"dst=eax src=ecx 2 stack",matched,src/hud/timer.cpp,"14 callers"
0x001C0F50,HudFontTextWidth,func,"font=edi text=edx ret=xmm0",likely,harness/hud/hud_text_standins.h,
0x001C1B20,CHudSprite::SetFontText,func,"this=esi font=eax height=xmm2 ret 0x14",likely,harness/hud/hud_text_standins.h,
0x000340E0,Lerp,func,"ret=eax cdecl",likely,disasm,"out-of-line copy of core Lerp (0x5440x)"
0x0054F900,g_hudManager,data,,likely,harness/hud/hud_010.drv.cpp,CB3HUDManager
0x00388F78,g_hudStateMasks,data,,likely,src/hud/hud_010.cpp,
0x003FD458,g_hudSlideDirs,data,,likely,src/hud/hudcomponent.cpp,
0x004A1D38,g_hudMaxTexts,data,,likely,src/hud/hud_010.cpp,
0x004A1D3C,g_hudMaxSprites,data,,likely,src/hud/hud_010.cpp,
0x004A1D40,g_hudMaxPools,data,,likely,src/hud/hud_010.cpp,
0x0054F4E4,kSlideDistance,data,,likely,src/hud/hudcomponent.cpp,"TU-local 80.0"
```

## Split corrections

- **input/options is game options, not rumble tuning.** It resets and applies `CGameOptions`
  (video standard, language, screen offset, volumes, mono, rumble).
- **hudsigns holds the CB3HUDComponent base class** (0x4E100-0x4E3AF) after the two sign-texture functions.
- **hud_010 holds the HUD per-player view code** (AnchorPos, PivotPos, SetState, Register) before the
  position widget.
- **awards holds two classes**: the award widget and the empty widget 0x3FE460's `Init` (0x5A390).
- **hud/scorelist's last function** (0x59840) is a car speed accessor called from vehicle code (0x16CE12);
  it may be a header-inline copy of a vehicle class's getter.
- **fx/crashtags is HUD score tags**, not a visual effect.

## Merge items

- `include/game/b3game.h`: `padSwitch[0x40]` at +0x702C is `CGameOptions::rumble` (options at
  +0x7000, `include/input/options.h`); 0x4D075C/0x4D13AC are `g_game` members.
- `include/game/input.h`: declare `CInput` member 0x218A0 (device reset; this=ESI) and
  `CPadDevice` member 0x1B5000 (this=EDX) so discerror can be written.
- `include/game/racers.h`: `CRaceProgress` +0x68 award count, +0x74 award level, +0x80 thresholds
  pointer (`CAwardProgress` view in `hud/takedownswidget.h`); +0x04 position slot (hud_010).
- `include/audio/soundmgr.h`: `CSoundMgr::SetMusicVolume(float)` (0x135740, this=ESI, ret 4);
  input/options uses a `__stdcall` free stand-in `SoundMgrSetMusicVolume`.
- `include/audio/sfxplayer.h`: the volume/mono globals 0x4115E8, 0x4115F4, 0x411B20, 0x411B4C,
  0x4116B4, 0x411C08-0x411C14 are inside the 0x411560 block (`input/options.h` declares them).
- `include/cg1/wstring.h`: `WStrCpy` (0x1B2DF0) returns the end of the copy (0x5A225 writes through
  it); `hud/takedownswidget.h` declares `WStrCpyEnd` until then.
- `include/core/vec4.h`: `Lerp` has an out-of-line copy at 0x340E0 (cdecl, return slot in EAX),
  called by 0x542D0 where the first Lerp is inlined and the next two are not.
- `include/frontend/feicons.h`: `CFeSpriteDef` and `CHudSprite` are the same 2D-library sprite;
  0x1C1B20 is declared on both.
- 0x4A4B90 has three names (`g_paused`, `g_debugFont`, `CAppState` here).
- `include/hud/hudwidget.h` changed shape (`CB3HUDManager::players`, `CB3HUD`, `CSpriteLayer`,
  `Register(player, owner, ...)`, `Slot2(bool, int, int)`); `src/track/texdict.cpp` includes it and
  still compiles.

## Friction

- The baseline `progress.py` run was taken while other agents' header edits broke several drivers,
  so it was not a reliable regression reference; per-file re-runs were needed.
- Bash heredocs containing apostrophes failed again (wave2-misc friction); the Write tool is reliable.
- `tools/variants.py` reports `ERR` for a variant block that adds a declaration before the
  function; such variants have to be applied to the source.
- Many HUD functions call one shared base (`CB3HUDComponent::Init`) with a custom convention; the
  `HUD_REAL_WIDGET_BASE` / `HUD_REAL_HUD_010` guards in `harness/hud/hud_standins.h` let the TUs that
  define the real base methods drop the stand-ins.
