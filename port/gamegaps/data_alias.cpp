// PC port: game globals that src/ declares without an address the port's data tools can read, placed at their Xbox
// address here. tools/portdata.py turns every single-line `extern` with an address comment under port/ into an
// absolute symbol, so the game code's name shares the XBE's storage (filled by the image and the replayed .CRT$XCU
// initialisers) instead of getting a zero port-side stand-in. tools/portbuild.py reads the same lines for src
// DEFINITIONS without an address (they become externs too), and `// PORT-STATIC <src path> <ident> 0x<addr>` lines
// for file-scope statics without one (they become references to the Xbox storage). tools/portdatacheck.py lists the
// candidates (build/reports/portdatacheck.tsv).
//
// g_feBarUV: the front-end selection bar's UV table (DrawFeBar 0xFB900 reads 0x57284C..0x572874; src/net/net_005.cpp
// declares it with the address on the comment line above). As a zero stand-in every menu's selection bar sampled
// texel (0, 0) of the arrow texture and was invisible: no highlight on the main menu, the profile list, the Crash Nav
// event list, ...
extern float g_feBarUV[12];  // 0x0057284C

// g_bfSignStyle: DrawBoostGlow 0x4B4D0's text-shadow style (src/render/C_vt_003AB368.cpp; the game reads
// 0x54F510..0x54F52C) is the first entry of src/hud/hudsigns.cpp's `s_signStyle[3]` (0x54F510), which the HUD fills at
// run time. As a zero stand-in the boost pop-up's shadow offsets, size and colour were all 0.
extern float g_bfSignStyle[8];  // 0x0054F510

// C_vt_003AB5A0::Slot0 0xCC440's prompt-row stagger: the game reads 0x570D04 (0.1, built by .CRT$XCU) and 0x570CD4
// (its inverse, ~10); src defines them as `static float kRowWindow = 0.4f;` / `1.0f / 0.4f` without addresses (values
// inferred), so the rows slid in four times slower. 0x570C88 (2.5) is the hold pulse's scale.
// PORT-STATIC frontend/widgets/C_vt_003AB5A0.cpp kRowWindow 0x00570D04
// PORT-STATIC frontend/widgets/C_vt_003AB5A0.cpp kRowWindowInv 0x00570CD4
// PORT-STATIC frontend/widgets/C_vt_003AB5A0.cpp kHoldInv 0x00570C88
