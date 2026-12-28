# Wave 4: HUD, app, fx and render TUs (`W4I_hud_misc_render`)

Partial run: the first five TUs of the task list were worked; the rest are not started. Flags as always.
Scratch: `build/agent_w4s_hud-misc-render/` (`run.sh <tu>` runs a TU with `HARNESS_STOP_AT_END=1`, `blk.py` prints one
target's diff block, `xcuseg.py <seg>` dumps a `.CRT$XCU` segment's initialisers, `conv/t1.cpp` is the SetPromptText
convention experiment). Per-TU diffs counted by `progress.py`: hud 14/34 -> 17/46 matched, app 34/41 -> 35/42; no previously
matching function lost.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x509B0 | 180 | NONMATCHING | 3 | letterbox Init: gets an EBP frame with `and esp,-8` once Rebuild calls SetImage/Setup; game has none |
| 0x50A70 | 1264 | NONMATCHING | 3 | Rebuild (start list says 319; 0x50BB0 is its middle, not a function) |
| 0x50F60 | 603 | NONMATCHING | 4 | SetFade: register allocation (fadeIn EBX, view spilled in game) |
| 0x4F7F0 | 142 | NONMATCHING | 3 | conventions/slots match, store scheduling differs |
| 0x4F880 | 258 | NONMATCHING | 2 | same |
| 0x4F520 | 263 | NONMATCHING | 4 | SetLabel |
| 0x4F630 | 436 | **MATCH** | 4 | SetCount: `int slot = ProgressRacer(m_progress)->progress.slot;` |
| 0x4F020 | 504 | NONMATCHING | 3 | Init (85 lines) |
| 0x4F220 | 756 | NONMATCHING | 3 | Update (103 -> 80) |
| 0x508B0 | 246 | **MATCH** (with `HARNESS_STOP_AT_END=1`) | 4 | switch on layout; kind read twice |
| 0x50790 | 283 | NONMATCHING | 4 | 23 lines: game reloads m_sprite after storing it |
| 0x218A0 | 119 | **MATCH** | 2 | `CInput::InitDevices` |
| 0x21790 | 268 | not-attempted | 0 | DVD/RW file-system re-init state function; needs ~8 stand-ins |
| 0x214B0 | 724 | not-attempted | 0 | ShowDiscError (noreturn loop) |

Not started: C_vt_003AB32C (only surveyed), hud/timewidget, hud/hudmanager, hud/hudscore, worldtime, fx/crashrecorder, strikeout, feloadtask, boottask,
C_vt_003B122C, render_010, radialblur, water, render/lensflare. Deferred as >= 0x600: none reached.

## New matching rules

1. **`this` in EDI for a stand-in** (0x5AA60): a later-declared parameter must outrank `this` for ESI. Use `font` first (so it
   arrives EAX, text ECX), five times after an opaque call, with the loop reusing ESI: font is copied to ESI, `this` stays
   in EDI. `harness/hud/hud_prompt_standins.h`. `this` always took ESI when it had the most uses.
2. **SetImage declaration order** `(pos, pivot, size, colour, texture, uv0, uv1, flags)` (as the front end's) gives size=ECX,
   pivot=EDI, uv1=EDX in the HUD too; the old order put pivot in ESI. hud/buttonprompt's Update went 165 -> 144 lines.
3. **Address-taken global**: taking `&g_timeStep` in the driver made the game's reload after a call appear (hud/messagewidget Update
   54 -> 21 lines).
4. **A `jmp` backward as the last instruction** (shared tail placed last) never ends the harness's scan: it runs into padding
   and the next function. `HARNESS_STOP_AT_END=1` (new, opt-in, tools/harness.py) stops at the next known start. 0x508B0 matches
   only with it. Without it such functions can never report MATCH.
5. **`switch (x) { case 2: ... case 8: ... default: return }`** compiles to `sub ecx,2 / je / sub ecx,6 / je`; an if/else chain does not.
6. Reading a member twice (`strings[m_info->kind + 0x318]` then `switch (m_info->kind)`) instead of through a local reproduced
   the game's reload.
7. Per-branch multiply (`s = (mid - (t - mid)) * 0.4f; else s = t * 0.4f;`) instead of one multiply after the merge.
8. `x * 0.0f` and `1 - t` slide maths are not folded; `0.0f` is loaded from the pool.

## Names and evidence

- 0x3AB374 is the **letterbox widget** (two black bars sliding in with a gradient edge line each, plus a prompt string over the
  bottom bar; instance 0x3FF2C8). TU locals (seg 92): `s_topPos` 0x4A2570, `s_bottomPos` 0x4A2580, `s_topSize` 0x54F7C8,
  `s_bottomSize` 0x54F7B0, `s_promptPos` 0x54F7A0, `s_lineSize` 0x3FD170. Lines are `CFeBarSprite::Setup` (0xB52A0):
  centre colour (0.47, 0.72, 1, 1) fading to black.
- 0x3AB308 is the **Crash Breaker widget** (instances 0x3FDF10/0x3FEF88): count of Crash Breakers left (0x17E030, slot in ESI,
  state at 0x739C60), "HUD_crash_breaker" and "B_Button" textures. TU locals (seg 87): `s_pulseMid` 0.175 at 0x54F5E4, white
  CVec4 at 0x3FCDE0.
- 0x3AB338 is a **message widget** (0x3FE4B8/0x3FF190): picks a title line by `CB3HUDManager::m_174` (2 or 8) and formats it with
  FormatTitleText into `m_text` (+0x30, 128 wchar); 0x5AA60 is the prompt-text routine
  (`CHudSprite::SetPromptText`: font=EAX, text=ECX, this=EDI, 9 stack, ret 0x24). 0x508B0 really ends at 0x509B0.
- `CB3HUDManager+0xE0` is a flag byte (set by the letterbox Init, cleared in hud/hudmanager); it lies inside `players[2]`.
- 0x0017E030 (fx/crashcount TU) takes the state pushed and the racer slot in ESI; stand-in in crashstyle.standins.cpp.
- 0x218A0 resets CInput (XInitDevices, four `CPadDevice::Reset` = 0x1B5000, then Init); 0x1B5000 is `CXInputPad::Init`.

## Split corrections

- 0x50BB0 (letterbox) is the middle of 0x50A70; 0x50A70 is 0x4F0 bytes, not 0x13F. 0x508B0 ends at 0x509B0 (harness size 0x1B4 is wrong).
- 0x4E840 and 0x4EE40 (C_vt_003AB32C) are fragments of 0x4E450 (0x506 bytes) and 0x4EDC0 (0x112 bytes), not functions.

## Merge items

- `include/game/racers.h`: CRaceProgress +0x08, +0xC8 (racer back pointer), +0x250 (message id), +0x608; accessors live in
  hud/letterboxwidget.h, crashbreakerwidget.h, messagewidget.h.
- `include/game/input.h` (additions made): `CPadDevice::Reset()` (0x1B5000), `CInput::InitDevices()` (0x218A0).
- `tools/harness.py`: opt-in `HARNESS_STOP_AT_END=1` (see rule 4); consider making it the default for the vetted start list.
- Changed (owned): `hud/hudwidget.h` SetImage order, `CHudSprite::SetPromptText`; buttonprompt.cpp's call updated.
- harness: `hud_standins.h` SetImage body now the front end's; new `hud_prompt_standins.h`, `hud_title_standins.h`.

## Proposed config/symbols.csv rows

```
0x000509B0,CLetterboxWidget::Init,func,"this=esi flags=eax anchor=ecx player=stack ret 4",guess,src/hud/letterbox.cpp,NONMATCHING
0x00050A70,CLetterboxWidget::Rebuild,func,"this+mode on stack ret 8",guess,src/hud/letterbox.cpp,NONMATCHING
0x00050F60,CLetterboxWidget::UpdateTransition,func,"this=ecx ret 0x10",guess,src/hud/letterbox.cpp,NONMATCHING
0x0004F020,CB3HUDCrashStyle::Init,func,"this=stack flags=eax anchor=ecx player=edx ret 4",guess,src/hud/crashstyle.cpp,NONMATCHING
0x0004F220,CB3HUDCrashStyle::Update,func,"slot 0",guess,src/hud/crashstyle.cpp,NONMATCHING
0x0004F520,CB3HUDCrashStyle::SetLabel,func,"this=ecx ret 4",guess,src/hud/crashstyle.cpp,NONMATCHING
0x0004F630,CB3HUDCrashStyle::SetCount,func,"this=stack ret 4",matched,src/hud/crashstyle.cpp,
0x0004F7F0,CB3HUDCrashStyle::SetIcon,func,this=eax,guess,src/hud/crashstyle.cpp,NONMATCHING
0x0004F880,CB3HUDCrashStyle::SetButton,func,this=esi,guess,src/hud/crashstyle.cpp,NONMATCHING
0x00050790,CMessageWidget::Update,func,"slot 0",guess,src/hud/messagewidget.cpp,NONMATCHING
0x000508B0,CMessageWidget::ChooseMessage,func,"this=eax ret=al",matched,src/hud/messagewidget.cpp,"needs HARNESS_STOP_AT_END=1"
0x0005AA60,CHudSprite::SetPromptText,func,"this=edi font=eax text=ecx 9 stack ret 0x24",likely,harness/hud/hud_prompt_standins.h,
0x000218A0,CInput::InitDevices,func,this=esi,matched,src/app/discerror.cpp,
0x001B5000,CPadDevice::Reset,func,this=edx,matched,src/cg1/input/pad.cpp,"= CXInputPad::Init"
0x004A2570,s_letterboxTopPos,data,,likely,src/hud/letterbox.cpp,
0x0054F5E4,s_pulseMid,data,,likely,src/hud/crashstyle.cpp,"0.175"
```
