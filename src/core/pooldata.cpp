// WHOLE-PROGRAM: native
// A literal of the compiler's constant pool that src/ reads by name and that matches only while the compiler does not see its value
// (b7x: 0x380D0 and 0xC6720 lose their match in the whole-program link otherwise). So this file is compiled without /GL there
// (tools/ltcgfull.py tu_mark). The literals that must be visible are in core/gamedata.cpp.

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k386EF4[1] = { 0.6666667f };        // 0x00386EF4
// q31x: their readers take them from memory (core/rdataconst.h, traffic_r378.cpp, C_vt_003B1108.cpp, cameratuning.cpp); nothing defined them, so
// the final link read the original's words.
extern const float g_k3B168C[1] = { 1.0f };              // 0x003B168C
extern const float g_k3B172C = 3.402823466e+38f;         // 0x003B172C FLT_MAX
extern const float g_k3B1A20[1] = { 0.7070000172f };     // 0x003B1A20
extern const float g_k3B1A54[1] = { -0.001f };           // 0x003B1A54
// q3x: 54 loads and no store in compiled code, so its value must stay hidden too (it was a zero stand-in: no number showed its minus).
unsigned short g_minusSign = '-';                        // 0x003F7B0C
// ==== end of data ====
