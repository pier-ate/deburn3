# xcu1: the .CRT$XCU initialisers evaluated at start-up (2026-12-04)

Goal: built files carry no value taken from the game. Done: `portdata_xcu.cpp` (16,433 values) is no longer generated
or linked; `port/platform/xcueval.cpp` decodes and evaluates the 13,958 initialisers from the loaded `default.xbe`.

## Result

| Check | Result |
|---|---|
| Runtime table vs build-time table (USA XBE) | 16,433 / 16,433 entries, **0 differences** (`B3_XCU_CHECK`, and `portxcu.py --check-against`) |
| Initialisers | 13,958: 13,950 evaluated (16,425 writes), 8 constructor markers, 0 unknown |
| Windows `deburn3_xcu1.exe`, `porttest run --full --against baseline` | 13/13 PASS, EXACT 109 (as before) |
| Web, Node link `build/web_xcu1`, `--gfx headless` | 13/13 run, 5 EXACT, race state identical until t16.000 (first differing sample race_hud t16.000; wb4/wb8/wb9: 15.7 s) |
| Web, browser link `build/web_xcu1/site`, headless Chrome (webbrowser_test.py, 30 s) | boots, 60 fps, `13950 evaluated, 0 unknown` |
| Start-up cost (native) | 12-13 ms for the evaluation |

## Files

- new: `port/platform/xcueval.cpp`, `port/include/port/xcueval.h`.
- changed: `port/platform/xbedata.cpp` (evaluate in `LoadXbeBytes`, log line), `port/platform/xcu.cpp` (replays
  `PortXcuResult()`), `tools/portxcu.py` (reference only: writes build/xcu_ref/, `--check-against`), `tools/portbuild.py`
  (no portxcu step; removes a stale portdata_xcu.cpp), `tools/portdatacheck.py` (reads build/xcu_ref/), `tools/webbuild.py`
  (docstring), docs.

## Notes

- The evaluator has to read the *file* image, not the identity image: the initialisers' code is in `.text` (below the
  identity range) and the pointer redirection rewrites data the initialisers read.
- 205 instruction shapes occur, not 72 (the integer stores of the ~600 non-float initialisers, the aligned prologue,
  moffs forms). The decoder is generic (ModRM/SIB) rather than shape-matched.
- Other generated files (portdata_relocs.cpp, portcode.asm, portcode_alt.cpp, porttraps.cpp, portdata_abs.asm,
  standin_*, native_*): addresses, names, sizes and kinds only; no game values. wb1's statement is confirmed.
- Address-level knowledge still in the source: the table range 0x3B2390..0x3BFDB0, the 8 constructor addresses and the
  vtable-constructor wrapper 0x26AED0. Not values.
- No NaN/inf in the table, so wasm NaN non-determinism cannot change a result. The wasm result was not dumped and
  compared bit by bit (`B3_XCU_CHECK` is not forwarded into the Node run by porttest); the Node state parity and the
  identical evaluator source stand for it. Open: pass the env into the Node run, or run it from the browser page.

## Commands

    python tools/portxcu.py                                  # reference -> build/xcu_ref/
    B3_XBE=orig/default.xbe B3_XCU_CHECK=build/xcu_ref/xcu_ref.bin build/port/deburn3_xcu1.exe   # exit 0 = identical
    B3_XCU_DUMP=build/xcu1/rt.bin ...; python tools/portxcu.py --check-against build/xcu1/rt.bin
