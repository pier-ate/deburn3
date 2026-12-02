# wb4: race-state parity of the web build (2026-12-02)

Details, evidence and tools: pc-port-web.md "Race-state parity (wb4)".

## Result

- Web build (`porttest run --full --against baseline --exe <web>/deburn3.js --gfx headless`):
  - before: 13 runs, 5 failed a script wait after their race (crash, world_tour, grand_prix, eliminator, face_off),
    burning_lap trapped (FeTextRectsA), race / road_rage / split state differed from the first race sample (the
    player car was NaN from race step 1).
  - after: **13/13 runs PASS** (to the end of every script); state EXACT: boot, driver_details, pc_settings_fe,
    mp_menu, **split**; the race scene identical at every 1/60 s step for the first 15.7 s of racing (steps 1..943,
    camera / cars / traffic / extra), road_rage to 5 s, the others to 9-13 s (first 1 s sample that differs).
- Native unchanged: `deburn3_wb4.exe` (this tree, `portbuild.py --link --data`) `porttest run --full --against
  baseline`: 13/13 PASS, 109 EXACT.

## Causes found and fixed (web-only: tools/webbuild.py, tools/webdata.py, port/web/)

1. fastcall functions with a dummy EDX parameter called through the XBE's vtables (Mvp_PlayerCarUpdate_117870: dt
   read 0 -> NaN player car): code-table thunks without the dummy (webdata.py, 5 functions).
2. float -> unsigned conversions of negative values (vehicle_013 `(unsigned char)(pedal * -31.0f)`: the packed
   throttle read back 0): port/web/f2u_fixes.json (79 sites, `tools/webscan.py --write-fixes`), x86's intermediate int.
3. float -> int out of range / NaN (ai_014 NaN headings): `-mno-nontrapping-fptoint` (INT_MIN as x86).
4. bool bytes with values other than 0 / 1: `-fno-strict-bool=nonzero`.
5. RSQRTSS / RCPSS estimates: bit-exact table emulation of this Intel CPU (port/web/include/xmmintrin.h,
   x86approx.h, x86approx_table.inc; exhaustive check 0 mismatches).
6. musl's float maths vs the UCRT's (powf, atan2f, ..): port/web/platform/webmath.cpp (double forms, checked).
7. qsort order of equal keys and rand(): UCRT-identical qsort / rand (port/web/platform/msvcsort.h,
   msvccrt_sort.cpp; checked on 200,000 arrays).
8. physics_002 PF_ROWS / PF_VROWS: a pointer into a returned temporary used after its full-expression (the parts'
   hinge rotations came out as the identity): web substitution copies inside the full-expression.
9. FeTextRectsA reads g_2dCorners[-1] (burning_lap trap): web substitution computes the address as an integer.

Checked, not a cause so far: argument evaluation order (webscan ORDER-*, 59 sites, none with RNG / stream draws),
DAZ / FTZ (no denormal-vs-zero differences in the dumps after the fixes), w lanes, wb1's graphicsmanager / loadQueue
/ netComms leads.

## src/ bugs proposed (not applied)

- src/physics/physics_002.cpp PF_ROWS / PF_VROWS: `const CVec4 *s_ = (src)` with `src` = `Func_129640(..).row` keeps a
  pointer into a destroyed temporary; copy the result into a local `CMatrix` first.
- src/vehicle/vehicle_013.cpp Pack / PackFull: `(unsigned char)(pedal * -31.0f)` is undefined for pedal > 0; the game
  adds `(unsigned char)(pedal * 31.0f)`.
- src/cg1/render2d/render2d_005.cpp FeTextRectsA: `g_2dCorners[n - 1]` at n == 0 reads before the array (the game's
  own bug); guard it as game_010.cpp's twin does (`if (n > 0)`), keeping the matching build's bytes in mind.
- The fastcall dummy-EDX functions (Mvp_PlayerCarUpdate_117870, Mvp_CrashParts_123000, PoolCarUpdate) are thiscall
  vtable slots; a non-x86 build needs them declared as such.
- build/reports/webscan_warn.tsv: 23 uninitialised reads clang reports (e.g. trafficmodels.cpp's `unset` default arm,
  gamemodes_013 `result`, audio_014 `i`/`k`).

## Files

New: tools/webscan.py, tools/webstate.py, tools/natdbg.py, tools/x87scan.py, tools/x86approx.py + tools/x86approx/ (gen.c, check.c,
f2i.c, libm.c, qsortcheck.c), port/web/f2u_fixes.json, port/web/include/xmmintrin.h, x86approx.h,
x86approx_table.inc, port/web/platform/webmath.cpp, msvcsort.h, msvccrt_sort.cpp, nantrace.cpp.
Changed: tools/webbuild.py (WEB_SUBST entries, F2U fixes, flags, $B3_WEB_OUT / $B3_WEB_SRC_CFLAGS /
$B3_WEB_DEBUG_SUBST), tools/webdata.py (fastcall thunks, $B3_WEB_LDFLAGS), port/render/interp.cpp (B3_STATELOG_V
prints per-car / per-traffic placement hashes; Windows behaviour otherwise unchanged), docs/research/pc-port-web.md.

## Open

1. Race from 15.73 s: AI car 4's crash-step contact torque one ulp off. Cause: x87 excess precision in the *native*
   build (VS 2022 /O1 keeps CVec4::Dot out of line and computes Func_106720's `denom` on the x87, unrounded);
   per call site, so not fixable in the web copy (tried: worse). `tools/x87scan.py`: 128 game functions use x87
   arithmetic natively. Proposal: force-inline the float-returning vec4 / matrix helpers in the native port build
   (as portnoasm did for maths.h), re-baseline, compare again.
2. The other race scenes' first differences (road_rage 5 s, others 9-13 s) not traced individually.
3. Uninitialised reads (webscan --warn).
