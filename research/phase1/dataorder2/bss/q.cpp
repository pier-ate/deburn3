// bss/q: same shapes as p (names zq_k), but defined in order 8..1.
int zq_8[8]; int zq_7[7]; int zq_6[6]; int zq_5[5]; int zq_4[4]; int zq_3[3]; int zq_2[2]; int zq_1[1];
__declspec(noinline) int q_use(int i) { return zq_1[0] + zq_2[i] + zq_3[i] + zq_4[i] + zq_5[i] + zq_6[i] + zq_7[i] + zq_8[i]; }
