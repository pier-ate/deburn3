// bss/let: 26 zero globals named a..z, letter k has k+1 ints.
int a[1];
int b[2];
int c[3];
int d[4];
int e[5];
int f[6];
int g[7];
int h[8];
int i[9];
int j[10];
int k[11];
int l[12];
int m[13];
int n[14];
int o[15];
int p[16];
int q[17];
int r[18];
int s[19];
int t[20];
int u[21];
int v[22];
int w[23];
int x[24];
int y[25];
int z[26];
__declspec(noinline) int let_use(int idx_) { return a[idx_] + b[idx_] + c[idx_] + d[idx_] + e[idx_] + f[idx_] + g[idx_] + h[idx_] + i[idx_] + j[idx_] + k[idx_] + l[idx_] + m[idx_] + n[idx_] + o[idx_] + p[idx_] + q[idx_] + r[idx_] + s[idx_] + t[idx_] + u[idx_] + v[idx_] + w[idx_] + x[idx_] + y[idx_] + z[idx_]; }
