// Phase 1.5b data-placement test, unit a
int a_init1 = 0xa1;           // .data
int a_bss1;                       // .bss
const int a_const1[4] = {1, 2, 3, 0xa0};   // .rdata
static int a_static_init = 0xa2;
int a_init2 = 0xa3;
int a_bss2[8];
const char *a_str = "string_from_a";
float a_flt(float x) { return x * 1.75f + 2.5f; }   // float literal pool
__declspec(noinline) int a_use(int i) { a_bss1 += i; a_bss2[i & 7] = a_static_init + a_const1[i & 3]; return a_init1 + a_init2 + a_str[i]; }
