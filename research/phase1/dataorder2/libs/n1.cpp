// libs/n1: NON-/GL unit with code, const, string, float, .data, .bss (marker 0x70).
const int n1_k[2] = {0x71, 0x71};
int n1_rw = 0x72;
int n1_z[3];
__declspec(noinline) float n1_f(int i) { n1_z[i] = i; return "n1_str"[i] * 7.5f + n1_k[i] + n1_rw; }
