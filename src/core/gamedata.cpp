// Constants and one global that could not be defined beside the code that uses them. Data only. No header of the project may be
// included here: with another declaration the names in the object file would change.
struct CHudSprite;
typedef void (*HudDrawFn)(CHudSprite *spr, void *ctx);
void HudDrawFontText(CHudSprite *spr, void *ctx);                           // 0x1C5330 cg1/render2d/render2d_005.cpp

// ==== data this file owns (values and order from the XBE) ====
// ONLY-MATCHING: in the game these are plain numbers in the code; some functions must read them by a name.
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
