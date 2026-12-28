# pc1: readable names for the constants named by address

**Numbers** (`tools/qualitymap.py`): names 1531 lines in 245 files -> 794 in 127; files with nothing found 707 -> 752. Part of the drop is the changed check
(below): declarations and alias lines, about 180, no longer count. 554 uses in 124 files were rewritten; no bare `g_kADDR` is left in the code of src/ and include/.

**How**
- `include/core/rdataconst.h` ends with the aliases (`#define kDegToRad g_k3A1248`), `include/game/input.h` has two (`kPadPressThreshold`, `kMenuRepeatDelay`), and
  three constants used by one file have theirs there (`kSqrtHalf`, `kMinusThousandth`, `kFortyMph`). The objects keep their names; the compiler sees the same tokens.
- Names by value: words up to a hundred (`kTenth`, `kTwentyFour`, `kHundred`), digits above (`k240`, `k5000`), `kPoint85` for 0.85. By meaning: `kNearZero`
  (2^-16; nearly all its uses are `Abs(x) <= kNearZero`), `kMpsToMph`, `kFloatMax`. Pi is `kPiRadians` and 1.0 `kUnity`, because `kPi` and `kOne` exist in
  crashrecorder.cpp and port/.
- `krTenth`, `krDegToRad` .. of core/consts are other objects of the same value: the header and docs/CONTRIBUTING.md say so.
- A file's own `#define krRowEndIndent g_k398378` stays. Constants that nothing in src/ uses by the address name (`g_k38875C`, `g_k395D54` ..) got no alias.
- `g_k3925A4` was itself a macro for `krBoardTextScale`; it is gone, `kOnePoint4` stands for that object.
- driverdetails.cpp, heading.cpp and hudboostbar.cpp now include rdataconst.h where they had their own `extern` lines. Other files still have such lines beside the
  include (lensflare, satnav, vehiclesoundset, carviewcamera, partfit; buddydisplay's is `extern "C"` and unused): harmless, could go.

**Tools**
- `tools/constalias.py` (test_constalias.py): rewrites the uses, reads the aliases from the #define lines; `expand()` gives a text with the address names back.
  constdiff, namedconsts, floatlits, fullgap, linkctx and ltcgfull (the STRICT experiment) search source text for `g_k..` and call it now.
- `tools/qualitymap.py`: a declaration, a definition with a number, or a plain alias line of a `g_kADDR` constant is no fault; a use is (test_srctext.py).

**Other names**: slot 7 `V07` -> `OnQuit`, 43 `GetBoostEarnScale`, 46 `CanRestart` in the partial classes of the game mode's rules (names of gamemodes/gamemode.h), 8 to 14 in
modellights.cpp; the car's slots in crashpickups.cpp after vehicle/playercar.h (`StartCrashing`, `DoCrashBreaker`); four size checks named after their class.

**Left**
- render, camera, fx: globals (`g_549280`, `g_4A1D10`, `g_progressiveScan`, `g_3EAD54` ..: no renames of globals), `func_00011000` (finallink.py knows it by name), unread tables
  (`g_unread413CC0`), the macros for `g_raceKfsLoad`'s fields in cameratuning.h (meaning not certain), car slot 5 (`V05`: playercar.h has no name either).
- port/web/f2u_fixes.json finds its places by source text: the four of fe3d.cpp and the one of networkplayer.cpp name `g_k..`. Run `python tools/webscan.py --write-fixes`
  before the next web build (the table was behind already: its networkplayer row has a name that is gone).

**Checks**: `build/coord/clall.py`: 3269 files, 1 with errors (harness/core/verify_maths.cpp: its `IsNearZero` is also in core/maths.h; that file was not touched here).
Full `progress.py --no-map`, nothing cached: 4254 of 4254 game and 433 of 433 EA functions match.
With the aliases put back to the address names, 137 of the 157 changed files have the same tokens as before; the other 20 are those changed by hand above or whose alias
stands in the file itself. `datacheck.py --report` has no row with a `g_k` constant that the report of 27 December did not have.
No whole-program link was made here; the changed includes in the three files named above are what it could notice.
