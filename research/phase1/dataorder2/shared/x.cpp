// shared/x (never /GL): same shared string and float, plus its own.
__declspec(noinline) float x_f(int i) { return "SHARED_S"[i] * 0.5f + "X_only"[i] * 9.5f; }
