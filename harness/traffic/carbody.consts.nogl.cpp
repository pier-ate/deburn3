// Pool float at 0x003B1A20 (0.707f), compiled without /GL; read through an incomplete array (core/rdataconst.h,
// esc240) so LTCG cannot fold it: ApplyRamp 0x125490 loads it into a register once (w49o, 245 -> 229).
extern const float g_k3B1A20[1] = { 0.7070000172f };
// m8s: read by ConstructVehiclePhysics 0x122500
extern const float g_k3A69B4 = 0.2f;        // 0x003A69B4
extern const float g_k3A3408 = 5000.0f;     // 0x003A3408
extern const float g_k3B174C = 60000.0f;    // 0x003B174C
