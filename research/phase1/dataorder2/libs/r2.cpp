// libs/r2: /GL unit with code, const, string, float, .data, .bss (marker 0xF0).
const int r2_k[2] = {0xF1, 0xF1};
int r2_rw = 0xF2;
int r2_z[3];
__declspec(noinline) float r2_f(int i) { r2_z[i] = i; return "r2_str"[i] * 15.5f + r2_k[i] + r2_rw; }
