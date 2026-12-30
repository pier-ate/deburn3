// `vector constructor iterator' (??_H, 0x11000) keeps the standard stdcall convention in the game (it has
// non-LTCG callers); a native (non-/GL) caller gives the harness the same, so DrawBoostFlames 0x4AE40 keeps
// its two `CVec2 corners[2], uvs[2]` iterator calls (recipe: harness/render/lensflare.vctor.nogl.cpp, match_m13).
#pragma inline_depth(0)
struct SVctorPinAB368 { int a; SVctorPinAB368() { a = 0; } };
extern "C" void *volatile g_vctorPinSinkAB368;
void *volatile g_vctorPinSinkAB368;
extern "C" void VctorPinAB368()
{
    SVctorPinAB368 p[3];
    g_vctorPinSinkAB368 = p;
}

// .rdata const objects DrawBoostFlames 0x4AE40 reads (core/rdataconst.h; native so /GL can't fold them, esc203).
extern const float g_k388380 = 0.130859375f;   // 0x00388380
extern const float g_k388384 = 0.244140625f;   // 0x00388384
// DrawBoostMessage 0x4B4D0's pip texture corner (undefined before h16b: both read one address).
extern const float g_k388458 = 0.4921875f;     // 0x00388458
extern const float g_k38845C = 0.984375f;      // 0x0038845C
