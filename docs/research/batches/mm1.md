# mm1: one MULTIPLAYER entry in the main menu, LOCAL / ONLINE (2026-11-29)

Goal (user, pc-port-online.md plan item 6): MULTIPLAYER and XBOX LIVE become one MULTIPLAYER row that opens a LOCAL /
ONLINE choice; LOCAL and ONLINE lead into the game's existing flows exactly as the old rows did.

**Result: done.** Nothing is committed. src/ and include/ are untouched. Design and the game's main menu:
pc-port.md "MULTIPLAYER: LOCAL / ONLINE (the merged main menu)".

## Findings

- **The main menu** is screen C_vt_003ABFEC = g_screenMgr+0 (vtable 0x3ABFEC), opened by Func_77DC0 0x77DC0 from flow
  state C_vt_003AC12C (g_menuFlow+0xC0) and run by Func_78160 0x78160, which stores the picked row at g_screenMgr+4.
  The flow's RESULT hands code 0 to Func_67B40 0x67B40: row 2 MULTIPLAYER -> state +0x100 (g_gameMode 2, SELECT MODE
  0x55C460), row 3 XBOX LIVE -> state +0x610 (g_gameMode 3, SELECT GAMERTAG +0x684C), row 4 DRIVER DETAILS -> +0x138.
- **Nothing greys out a row in retail.** The five "greyed" bytes g_screenMgr+8..+0xC (the decomp's `enabled`) are
  written only by the flow's ENTER, which clears them all (no other src/ or Ghidra reference). MULTIPLAYER has no
  pad / System Link check at the main menu; XBOX LIVE has no network check there either.
- **The XBOX LIVE row's NTSC / PAL notice** (text 0xF88) comes from Func_78160 on row 3 while g_netSession+0x9A55 is
  clear (set when shown, cleared again by CNetSession). With four rows row 3 is DRIVER DETAILS, so the port holds the
  flag set while the merged menu is up and shows the notice on ONLINE instead (same prompt, text and style).
- **Every way back to the main menu is ENTER of state +0xC0** (the split-screen flow's Back, the Xbox Live flow's
  FlowState17C_6EC60 / 6ED80, quitting races), and g_screenMgr+4 still holds the picked row: that is what makes
  "Back out of either flow returns to the choice" a two-line check, no hooks in the flows themselves.
- **Game strings used**: 0xD2 MULTIPLAYER (the row), 0x1C0 ONLINE, 0xC9 SELECT OPTION (caption), help lines 0xD6
  RACE OR CRASH AGAINST ANOTHER PLAYER / 0xD7 PLAY BURNOUT 3 ONLINE, the MULTIPLAYER heading logo (FeTitleEventTextId
  0xC8710 = 4, borrowed through g_feCurrentScreen = 0x55BD98). The bank has no LOCAL / SPLIT SCREEN row text (0x8DA
  "Split screen Race and Crash action!" is a sentence), so LOCAL is a port string in the game's font.

## Changes (not committed)

| File | What |
|---|---|
| port/frontend/mpmenu.cpp (new) | The merged main menu (Func_77DC0 with four rows in the same screen object; the game's Func_78160 runs it), the LOCAL / ONLINE choice screen (CMpChoiceScreen), the notice bookkeeping, PortMainMenuOpen / PortMainMenuResult, test aids |
| port/include/port/mpmenu.h (new) | API |
| port/src/frontend/flow/C_vt_003AC12C.cpp (new whole-file override) | ENTER calls PortMainMenuOpen instead of Func_77DC0; RESULT asks PortMainMenuResult first; Func_67B40 as in src/ |
| port/include/port/settings.h, port/platform/settings.cpp | `classicMenu`: `[gameplay] classic_menu` (bool, default 0), `B3_CLASSIC_MENU`. No PC SETTINGS row: it would change the GAMEPLAY page that pc_settings_fe's baseline shot shows |
| port/platform/testscript.cpp | `screen=mpchoice`; `mpchoice` as a `<va>/<size>` (the choice's cursor word) in `cursor` / `mem:` / `peek` |
| tools/porttest.py | port_env sets `B3_CLASSIC_MENU` from the scene's `classic_menu` (default `[settings] classic_menu`, else 1) |
| config/porttest/scenes.toml | new scene `mp_menu` (full, port only, classic_menu = 0, two pads) |
| tools/onlinetest.py | BOOT path: MULTIPLAYER > `screen=mpchoice` > `cursor mpchoice 1` > A until SELECT GAMERTAG; its instances set classic_menu = 0 |
| README.md | feature bullet; Playing online step 1 "Pick MULTIPLAYER, then ONLINE" |
| port/README.md | feature row |
| docs/research/pc-port.md | section "MULTIPLAYER: LOCAL / ONLINE (the merged main menu)" |
| docs/research/pc-port-online.md | plan item 6 marked done |
| docs/research/port-testing.md | `mpchoice` script names, the classic-menu default, the mp_menu row |
| PROGRESS.md | dated line |

## Why the existing scenes run the classic menu

The 12 suite scenes are compared with the original in xemu and with baselines recorded before this change. The boot
scene's main-menu shot would show four rows against the original's five, and every scene whose path changes (DRIVER
DETAILS on row 3, MULTIPLAYER through the choice) would reach its later screens a different number of frames in, so
the menu backdrop movie and every frame-keyed shot would move against the baselines. Instead the suite runs with
`B3_CLASSIC_MENU=1` (porttest default; the setting exists for exactly this, checking the original layout against
xemu), no scene's input path changes, and the merged menu has its own scene. If the merged menu should drive the old
scenes later, change `[settings] classic_menu` / per scene, fix their cursors (DRIVER DETAILS 4 -> 3; MULTIPLAYER
then `press a until screen=mpchoice`, A for LOCAL) and re-record their baselines.

## Results

| Test | Result |
|---|---|
| `porttest.py run --scene mp_menu` (deburn3_mm1.exe) | PASS: every wait held (four rows, the choice with LOCAL, SELECT MODE 0x55C460 under flow state 0x567270 = +0x100, Back to the choice, ONLINE's notice, SELECT GAMERTAG, Back to the choice with ONLINE, B to the main menu with MULTIPLAYER, DRIVER DETAILS on row 3); shots look native (heading MULTIPLAYER / SELECT OPTION, Back / Change / Select) |
| `porttest.py baseline --scene mp_menu` | recorded build/porttest/refs/baseline/mp_menu (only that scene) |
| `porttest.py run --full --against both --exe build/port/deburn3_mm1.exe` | 13/13 PASS; the 12 old scenes: baseline 99 EXACT, xemu 58 CLOSE + 4 KNOWN, 0 FAIL (as before); mp_menu 10 EXACT vs its baseline |
| `python tools/onlinetest.py` (build/port/deburn3_online.exe, a copy of deburn3_mm1.exe) | PASS, 7/7 milestones (server, signin, peers, players, race 29 s each, clean, nat: host/prflx and host/host) |

Runs and logs: build/mm1/ (build1-2.log, mp1.log, baseline.log, full1.log + summary_full1.json, online1/ +
online1.log, tally.py). Executables built: build/port/deburn3_mm1.exe and build/port/deburn3_online.exe (same binary);
build/port/deburn3.exe untouched.

## Not done / notes

- No PC SETTINGS row for the option (ini / environment only; see above).
- Quitting a split-screen or online race to the main menu also lands on the choice (the same ENTER with
  g_screenMgr+4 = 2 / 3); picking another main-menu row afterwards resets that as in the original.
- The choice's Back prompt sits under the EA Trax pop-up while it is shown (the same place as on every other screen).
- Not run by hand with a real second pad or keyboard + gamepad; the scene covers the paths with scripted pads.
