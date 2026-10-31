// .rdata const float objects Layout (0xD3060) reads from memory, compiled without /GL so LTCG cannot fold their
// values: defined in the /GL driver, g_k3A7964 was folded into `top + 12.0f` (one add of 42.0f where the game adds
// 12.0f, then 30.0f from 0x3A7964).
extern const float g_k3A7964 = 30.0f;        // 0x003A7964
extern const float g_k3A35C4 = 24.0f;        // 0x003A35C4
