// 1.0f at 0x003B168C (LTCG pool), compiled without /GL so LTCG cannot fold it. The 0x109560 body and the
// inertia setup read it through the incomplete array g_k3B168C[] (core/rdataconst.h; esc240 rule).
extern const float g_k3B168C[1] = { 1.0f };
