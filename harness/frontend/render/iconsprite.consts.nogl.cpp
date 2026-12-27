// 1.0f at 0x003B168C (LTCG pool), compiled without /GL. SetupVehicleIcon (0xF9320) matches only when its
// invSize = (1,1)/size reads the constant through the incomplete array g_k3B168C[] (core/rdataconst.h);
// a scalar object or the literal moves the pos.x store after the pos.y spill (score 8; esc240).
extern const float g_k3B168C[1] = { 1.0f };
