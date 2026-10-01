// bss/p: eight zero globals zp_1..zp_8 (size k ints) defined in order 1..8.
int zp_1[1]; int zp_2[2]; int zp_3[3]; int zp_4[4]; int zp_5[5]; int zp_6[6]; int zp_7[7]; int zp_8[8];
__declspec(noinline) int p_use(int i) { return zp_1[0] + zp_2[i] + zp_3[i] + zp_4[i] + zp_5[i] + zp_6[i] + zp_7[i] + zp_8[i]; }
