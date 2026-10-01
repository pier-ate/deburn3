// libs/main: /GL unit with code, const, string, float, .data, .bss (marker 0xD0).
const int main_k[2] = {0xD1, 0xD1};
int main_rw = 0xD2;
int main_z[3];
__declspec(noinline) float main_f(int i) { main_z[i] = i; return "main_str"[i] * 13.5f + main_k[i] + main_rw; }
float a_f(int); float x_f(int); float r1_f(int); float r2_f(int); float n1_f(int); float n2_f(int);
extern "C" __declspec(dllexport) float HarnessEntry(int i) { return main_f(i) + n2_f(i) + n1_f(i) + r2_f(i) + r1_f(i) + x_f(i) + a_f(i); }
