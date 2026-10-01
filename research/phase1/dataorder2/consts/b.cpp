// consts/b: like a, markers 0xB*.
#include "common.h"
const int b_k1[4] = {0xB1, 0xB1, 0xB1, 0xB1};
extern const int b_ek[4] = {0xB2, 0xB2, 0xB2, 0xB2};
const int b_unused_k[4] = {0xBF, 0xBF, 0xBF, 0xBF};
extern const int b_unused_ek[4] = {0xBE, 0xBE, 0xBE, 0xBE};
static const int b_sk[4] = {0xB3, 0xB3, 0xB3, 0xB3};
extern const int a_ek[4];
__declspec(noinline) int b_use(int i)
{
    return b_sk[i] + b_ek[i] + b_k1[i] + H_TABLE[i] + H_SCALAR + a_ek[i];
}
