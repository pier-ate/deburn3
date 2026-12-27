// Tables and globals that no .cpp file can define beside its code yet (b7x): the harness of the file that owns them in the game keeps
// them under other terms (an object without /GL, storage behind a linker alias, a stand-in file several drivers share), because its
// matches need a table whose values or whose definition the compiler cannot see. The whole-program link gets them from here.
// Data only, and no project header, so that the declared names keep their decoration whatever bound a header gives them. The structs
// below are the ones of the headers named beside them. In the game each object lies in the .rdata / .data of the file that uses it.
// (q31x) The menu texts, the UI paths, the music preset, the score tables, the volume scales and two texts went to the files between whose data
// the game has them: C_vt_003AB518, assets_011, audio_020, score, vehicleaudiomgr, audio_015, playercarrumble, profile_002, C_vt_003AB5A0.
struct CHudSprite;
typedef void (*HudDrawFn)(CHudSprite *spr, void *ctx);
void HudDrawFontText(CHudSprite *spr, void *ctx);                           // 0x1C5330 cg1/render2d/render2d_005.cpp

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// (q37x) Gone from here: the -3 and the pi/2 (headers' constants of render/shadow.cpp and net/net_016.cpp), the boost flame's rows (a static of
// BoostFlameSide0, render/C_vt_003AB368.cpp) and "Ghost car" (a plain text in debug/debug_r519.cpp).
// (q38x) In the game these are unnamed literals of the linker's pool. The files that read them by name need the read (an operand of the match) and nobody
// defined the names, so every link made a stand-in with the value; here the compiler sees the value as well.
extern const float g_k3B1684 = 0.5f;                     // 0x003B1684
extern const float g_k3B16A4 = -0.5f;                    // 0x003B16A4
extern const float g_k3B16C0 = -1.0f;                    // 0x003B16C0
extern const float g_k3B16D0 = 0.001f;                   // 0x003B16D0
extern const float g_k3B16E0 = 0.0f;                     // 0x003B16E0
extern const float g_k3B16E8 = 0.4f;                     // 0x003B16E8
extern const float g_k3B174C = 60000.0f;                 // 0x003B174C
extern const float g_k3B1B54 = 0.099999994f;             // 0x003B1B54
extern const float g_k3B1B68 = 17.8816f;                 // 0x003B1B68
HudDrawFn g_hudFontTextDraw = HudDrawFontText;           // 0x003A7B88: in the game slot 2 of g_2dTextDrawB (cg1/render2d/render2d_r563.cpp)
// ==== end of data ====
