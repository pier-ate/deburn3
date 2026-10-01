// bss/s: p's names and order, but zp_4 referenced only via an unrelated function first
// (identical names in another module are impossible, so names get prefix zs_).
int zs_1[1]; int zs_2[2]; int zs_3[3]; int zs_4[4]; int zs_5[5]; int zs_6[6]; int zs_7[7]; int zs_8[8];
static int zs_s9[9]; static int zs_s10[10];
int zs_c11[11] = {0};      // explicitly zero
int zs_i12[12] = {1};      // initialised (.data) -- control
__declspec(noinline) int s_use(int i) { return zs_8[i] + zs_7[i] + zs_1[0] + zs_2[i] + zs_3[i] + zs_4[i] + zs_5[i] + zs_6[i] + zs_s9[i] + zs_s10[i] + zs_c11[i] + zs_i12[i]; }
