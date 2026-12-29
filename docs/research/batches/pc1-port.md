# pc1-port: the PC version builds and runs again (2026-12-29)

668 of 668 files compile (649 before), the exe links with 2 undefined functions (both were undefined before:
`GetOnlineMemHooks`, `CBuddyClient::GetMessageA`), and all 13 test scenes run to their end. `build/port/deburn3_online.exe`.

## What was broken
- **Headers:** the D3D constants that src/ names now and three XLD_ launch codes: added to `port/include/xbox/` with the Xbox values
  (compared with the XDK's headers by a script).
- **Renamed members** in pcsettings, xcu, gameobj, mainmenu, both optionsmenu; VS 2022 refuses `template <const float &X>`
  (portbuild rewrites it); `XOnlineCleanup` / `XNetCleanup` needed `__stdcall`.
- **Overrides at the wrong path, without any message:** SetView to `render/viewsetup.cpp`, the score messages to
  `fx/crashrecorder.cpp`, the disc thread's hook to `cg1/fs/dvddevice.cpp`. The tally override is gone: our `buf[4]` was a wrong reading (it is 10).
- **portcode.py:** `// FUNCTION: 0x6fda0 ?Update@CB3AutoSavePage@@` stands apart from its body, so the table got the next function,
  `OnSaveEvent`, which pops an argument: a crash at every autosave screen (scenes crash, grand_prix). The name behind the address
  counts now; no other row changed. Found by building some files with `/RTCs`, which checks ESP after each call.
- **portdata.py:** stale manifests of removed files, `/alternatename` globals, `extern const CVec2 k(..)` (a second definition), empty
  stand-ins. **portnoasm.py:** two substitutions followed the names, two went with their code, one added.

## Data check
1340 rows: SAME 728, LOCAL 440, BSS 56, DYNINIT 55, DIFFERS 28, UNKNOWN 26, PORTVAL 7. All DIFFERS read: most differ only behind the object
(the size reaches to the next symbol), the others have a wrong address or another object's address in the name list, `g_pickupNames` holds pointers.
The 26 UNKNOWN are constants without an address, and `g_trafficLights`, which nobody reads. portgaps: 2 link traps, 234 code-pointer
traps, the same kinds as in the last build before.

## Tests (hidden, muted, Vulkan)
- `--full --against both`: 13/13 PASS; 65 EXACT, 87 CLOSE, 3 KNOWN, 16 FAIL. **Against the original (xemu): 0 FAIL**, as the exe of 25 December.
  crash_score is much nearer to it (mad 32.9 -> 14.6), no other shot moved by more than 0.6.
- **The 16 FAILs are all against the port's own baseline:** 9 state rows and 7 shots (race_resumed, crash_drive, crash_score,
  crash_results, split_hud, el_finish, el_results). The exe of 25 December is still EXACT on race, so the change is real. In road_rage and
  face_off the first difference is the last bits of the player car's angular momentum in the first steps; positions stay equal for seconds.
  Likely cause, not proven by bisection: the driving forces 0x11D460 and the tyre model 0x11C7C0 were brought to the original's order of
  operations (e75064dd1, 097b2e220: 25 December, 20:59 and 22:19) after that exe was built (19:13). The first differences of the other
  scenes were not traced.
  Two runs of the new exe give the same states (road_rage).
- `options`: 7/7 EXACT (race). `saves`: 11/11. `onlinetest`: PASS (two players, 29 s of race, ICE).
- `--noasm`: 668/668, links; quick scenes 3/3 PASS, no FAIL against the original.

## Wanted in src/ or include/
Nothing. In config/symbols.csv: `kTextIdsA` is at 0x38FC00, not 0x38FBFC; `g_comboRepeatMsg` at 0x3A4AEC, not 0x3A4AF0.

## Left
- Record the baseline again (`porttest.py baseline --full`) once the new states are accepted.
- `portnoasm.py --diff` does not run: its kernels search for comments that were rewritten.
- A message for an override whose src/ file is gone. `GetMessageA` is a trap: reading a friend's message online would stop the game.
- Not run: movies, timing, pacing, determinism over all scenes, the web build, a visible window, real sound.
