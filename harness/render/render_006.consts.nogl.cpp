// 1.0f at 0x003B168C and -1.0f at 0x003B16C0 (LTCG pool), compiled without /GL; read as opaque objects
// (core/rdataconst.h, esc240) so LTCG keeps them as loads (w49o: MatrixInverse 0x32930 loads both at entry).
extern const float g_k3B168C[1] = { 1.0f };
extern const float g_k3B16C0 = -1.0f;
extern const float g_k3A69C0 = 0.9f;        // the ghost corners' z in FlushFlareC 0x33740 (m9r)
