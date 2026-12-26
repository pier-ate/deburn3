// Tables and globals that no .cpp file can define beside its code yet (b7x): the harness of the file that owns them in the game keeps
// them under other terms (an object without /GL, storage behind a linker alias, a stand-in file several drivers share), because its
// matches need a table whose values or whose definition the compiler cannot see. The whole-program link gets them from here.
// Data only, and no project header, so that the declared names keep their decoration whatever bound a header gives them. The structs
// below are the ones of the headers named beside them. In the game each object lies in the .rdata / .data of the file that uses it.
// (q31x) The menu texts, the UI paths, the music preset, the score tables, the volume scales and two texts went to the files between whose data
// the game has them: C_vt_003AB518, assets_011, audio_020, score, vehicleaudiomgr, audio_015, playercarrumble, profile_002, C_vt_003AB5A0.
struct SFlareUVSet { float uv[8]; };                                        // render/flare.h
struct CHudSprite;
typedef void (*HudDrawFn)(CHudSprite *spr, void *ctx);
void HudDrawFontText(CHudSprite *spr, void *ctx);                           // 0x1C5330 cg1/render2d/render2d_005.cpp

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// Literals of the compiler's constant pool that src/ reads by name (their values must be visible: 0x14DDF0, 0xD6600).
extern const float g_k3879E4 = -3.0f;                    // 0x003879E4
extern const float g_k39A25C = 1.5707964f;               // 0x0039A25C
extern const float g_k3A1248 = 0.017453292f;             // 0x003A1248
HudDrawFn g_hudFontTextDraw = HudDrawFontText;           // 0x003A7B88
extern const float g_boostSideRows[10][6] = {            // 0x003AB038
    { 0.3f, 0.63f, 0.95f, 0.2f, 0.3f, 0.2f }, { 0.25f, 0.62f, 1.0f, 0.2f, 1.0f, 0.0f },
    { 0.32f, 0.7f, 0.97f, 0.0f, 0.2f, 0.9f }, { 0.28f, 0.6f, 0.99f, 0.3f, 0.0f, 0.4f },
    { 0.15f, 0.5f, 0.95f, 1.0f, 0.0f, 0.1f }, { 0.08f, 0.6f, 0.94f, 0.2f, 0.8f, 0.0f },
    { 0.02f, 0.48f, 1.0f, 0.0f, 0.4f, 0.2f }, { 0.05f, 0.57f, 0.97f, 0.7f, 0.0f, 0.0f },
    { 0.04f, 0.45f, 0.98f, 1.0f, 0.0f, 0.8f }, { 0.0f, 0.5f, 1.0f, 0.1f, 0.3f, 1.0f },
};
char g_name3B1268[10] = { "Ghost car" };                 // 0x003B1268
extern const SFlareUVSet g_flareGhostUV[8] = {           // 0x003FB9E0
    { 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.75f, 0.0f, 0.75f }, { 0.5f, 0.5f, 1.0f, 0.5f, 1.0f, 0.75f, 0.5f, 0.75f },
    { 0.0f, 0.75f, 0.5f, 0.75f, 0.5f, 1.0f, 0.0f, 1.0f }, { 0.5f, 0.75f, 1.0f, 0.75f, 1.0f, 1.0f, 0.5f, 1.0f },
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f },
};
int g_courseEventCount[18];                              // 0x0047A088
void (__cdecl *g_netTypeHook)(int);                      // 0x004A1EC0
// ==== end of data ====
