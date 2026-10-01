// shared/a (/GL): uses a literal string and float that x (non-/GL) also uses, plus its own.
__declspec(noinline) float a_f(int i) { return "SHARED_S"[i] * 0.5f + "A_only"[i] * 6.5f; }
