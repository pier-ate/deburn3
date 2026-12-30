// PC port: game globals that src/ declares without an address the port's data tools can read, placed at their Xbox
// address here. tools/portdata.py turns every single-line `extern` with an address comment under port/ into an
// absolute symbol, so the game code's name shares the XBE's storage (filled by the image and the replayed .CRT$XCU
// initialisers) instead of getting a zero port-side stand-in. tools/portbuild.py reads the same lines for src
// DEFINITIONS without an address (they become externs too), and `// PORT-STATIC <src path> <ident> 0x<addr>` lines
// for file-scope statics without one (they become references to the Xbox storage; none at present). tools/portdatacheck.py lists the
// candidates (build/reports/portdatacheck.tsv).
//
// g_feBarUV: the front-end selection bar's UV table (DrawFeBar 0xFB900 reads 0x57284C..0x572874; src/frontend/render/barsprite.cpp
// declares it with the address on the comment line above). As a zero stand-in every menu's selection bar sampled
// texel (0, 0) of the arrow texture and was invisible: no highlight on the main menu, the profile list, the Crash Nav
// event list, ...
extern float g_feBarUV[12];  // 0x0057284C
