// floats/b. 7.0f (40e00000), 0.25f (3e800000), 0.5f (shared), 1.5f (shared with a)
__declspec(noinline) float b_f(float x) { return x * 7.0f + 0.25f; }
__declspec(noinline) float b_g(float x) { return x * 0.5f - 1.5f; }
