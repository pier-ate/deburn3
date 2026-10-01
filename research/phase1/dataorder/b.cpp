// Phase 1.5b data-placement test, unit b
int b_init1 = 0xb1;           // .data
int b_bss1;                       // .bss
const int b_const1[4] = {1, 2, 3, 0xb0};   // .rdata
static int b_static_init = 0xb2;
int b_init2 = 0xb3;
int b_bss2[8];
const char *b_str = "string_from_b";
float b_flt(float x) { return x * 1.25f + 2.5f; }   // float literal pool
__declspec(noinline) int b_use(int i) { b_bss1 += i; b_bss2[i & 7] = b_static_init + b_const1[i & 3]; return b_init1 + b_init2 + b_str[i]; }
