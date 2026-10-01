// libs/n2: NON-/GL unit with code, const, string, float, .data, .bss (marker 0x80).
const int n2_k[2] = {0x81, 0x81};
int n2_rw = 0x82;
int n2_z[3];
__declspec(noinline) float n2_f(int i) { n2_z[i] = i; return "n2_str"[i] * 8.5f + n2_k[i] + n2_rw; }
