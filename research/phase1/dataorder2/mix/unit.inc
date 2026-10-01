// mix: one module with a const array, a writable global, a string and a float literal,
// plus a const table holding a string pointer (literal referenced only from .rdata).
#define CAT2(x, y) x##y
#define CAT(x, y) CAT2(x, y)
#define V(n) CAT(P, n)
const int V(_k)[2] = {M + 1, M + 1};
int V(_rw) = M + 2;
const char *const V(_tab)[2] = {SD0, SD1};          // literals only referenced from .rdata
__declspec(noinline) float V(_f)(int i) { return SLIT[i] * FLT + V(_k)[i & 1] + V(_rw) + V(_tab)[i & 1][i]; }
