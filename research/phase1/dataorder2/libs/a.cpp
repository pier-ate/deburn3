// libs/a: /GL unit with code, const, string, float, .data, .bss (marker 0xA0).
const int a_k[2] = {0xA1, 0xA1};
int a_rw = 0xA2;
int a_z[3];
__declspec(noinline) float a_f(int i) { a_z[i] = i; return "a_str"[i] * 10.5f + a_k[i] + a_rw; }
