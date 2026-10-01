// libs/x: NON-/GL unit with code, const, string, float, .data, .bss (marker 0x90).
const int x_k[2] = {0x91, 0x91};
int x_rw = 0x92;
int x_z[3];
__declspec(noinline) float x_f(int i) { x_z[i] = i; return "x_str"[i] * 9.5f + x_k[i] + x_rw; }
