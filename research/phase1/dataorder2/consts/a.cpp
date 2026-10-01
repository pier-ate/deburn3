// consts/a: const data with markers 0xA*. Defined in order k1, ek, unused_k, unused_ek, sk, struct;
// a_use references them in a different order (struct, sk, ek, k1).
#include "common.h"
const int a_k1[4] = {0xA1, 0xA1, 0xA1, 0xA1};                 // internal linkage (C++ const)
extern const int a_ek[4] = {0xA2, 0xA2, 0xA2, 0xA2};          // external linkage
const int a_unused_k[4] = {0xAF, 0xAF, 0xAF, 0xAF};           // internal, never used
extern const int a_unused_ek[4] = {0xAE, 0xAE, 0xAE, 0xAE};   // external, never used
static const int a_sk[4] = {0xA3, 0xA3, 0xA3, 0xA3};          // explicit static
const int a_scalar = 0xA4;                                    // folded into code
struct S { int x; const char *name; };
const S a_struct[2] = {{0xA5, "a_struct_name0"}, {0xA6, "a_struct_name1"}};  // const with relocs
int a_rw[2] = {0xA7, 0xA7};                                   // writable control (.data)
extern const int b_ek[4];
__declspec(noinline) int a_use(int i)
{
    return a_struct[i & 1].x + a_struct[i & 1].name[i] + a_sk[i] + a_ek[i] + a_k1[i] + a_scalar
         + H_TABLE[i] + H_SCALAR + b_ek[i] + a_rw[i & 1];
}
