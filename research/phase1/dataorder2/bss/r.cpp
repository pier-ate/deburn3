// bss/r: same as p (order 1..8) but with unrelated names.
int apple[1]; int pear[2]; int plum[3]; int kiwi[4]; int fig[5]; int lime[6]; int date[7]; int melon[8];
__declspec(noinline) int r_use(int i) { return apple[0] + pear[i] + plum[i] + kiwi[i] + fig[i] + lime[i] + date[i] + melon[i]; }
