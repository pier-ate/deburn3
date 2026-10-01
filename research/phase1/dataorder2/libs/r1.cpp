// libs/r1: /GL unit with code, const, string, float, .data, .bss (marker 0xE0).
const int r1_k[2] = {0xE1, 0xE1};
int r1_rw = 0xE2;
int r1_z[3];
__declspec(noinline) float r1_f(int i) { r1_z[i] = i; return "r1_str"[i] * 14.5f + r1_k[i] + r1_rw; }
