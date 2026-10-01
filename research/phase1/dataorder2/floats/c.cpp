// floats/c. 2.0f? (avoid: x*2 becomes x+x). Use 9.0f (41100000), 0.75f (3f400000), 0.5f (shared)
__declspec(noinline) float c_f(float x) { return x * 9.0f + 0.75f; }
__declspec(noinline) float c_g(float x) { return x - 0.5f; }
