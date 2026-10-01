// bss/p_ren: p's definition order and sizes, names zp_1..zp_8 swapped pairwise (zp_1<->zp_2 ...),
// i.e. the name zp_1 now belongs to the 2-int array.
int zp_2[1]; int zp_1[2]; int zp_4[3]; int zp_3[4]; int zp_6[5]; int zp_5[6]; int zp_8[7]; int zp_7[8];
__declspec(noinline) int p_use(int i) { return zp_2[0] + zp_1[i] + zp_4[i] + zp_3[i] + zp_6[i] + zp_5[i] + zp_8[i] + zp_7[i]; }
