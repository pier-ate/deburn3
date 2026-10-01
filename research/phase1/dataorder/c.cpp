// Phase 1.5b data-placement test, unit c
int c_init1 = 0xc1;           // .data
int c_bss1;                       // .bss
const int c_const1[4] = {1, 2, 3, 0xc0};   // .rdata
static int c_static_init = 0xc2;
int c_init2 = 0xc3;
int c_bss2[8];
const char *c_str = "string_from_c";
float c_flt(float x) { return x * 1.125f + 2.5f; }   // float literal pool
__declspec(noinline) int c_use(int i) { c_bss1 += i; c_bss2[i & 7] = c_static_init + c_const1[i & 3]; return c_init1 + c_init2 + c_str[i]; }
