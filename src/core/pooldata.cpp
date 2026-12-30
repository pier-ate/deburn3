// WHOLE-PROGRAM: native
// Constants that some functions must read by a name while the compiler may not know their value (0x380D0 and 0xC6720, for example).
// So this file must be compiled without /GL; the first line tells the build so. Constants whose value may be known are in
// core/gamedata.cpp.

// ==== data this file owns (values and order from the XBE) ====
extern const float g_k386EF4[1] = { 0.6666667f };        // 0x00386EF4
// Read in core/rdataconst.h, wreckparts.cpp, rigidbody.cpp and cameratuning.cpp.
extern const float g_k3B168C[1] = { 1.0f };              // 0x003B168C
extern const float g_k3B172C = 3.402823466e+38f;         // 0x003B172C FLT_MAX
extern const float g_k3B1A20[1] = { 0.7070000172f };     // 0x003B1A20
extern const float g_k3B1A54[1] = { -0.001f };           // 0x003B1A54
// ==== end of data ====

// Second copies of two header constants, for files whose code only comes out right with a variable of another file. The game has only the
// constants (each file's own copy, set by its start-up functions). Here they stand outside the game's data and move nothing in it.
float g_breakerRandScale = 2.32830644e-10f;              // 0x0054F46C krRandomIntToUnit (2^-32) of render/hudboostbar.cpp
float g_feBackgroundWidth = 640.0f;                      // 0x0056FD58 (initialiser 0x2A2340)
