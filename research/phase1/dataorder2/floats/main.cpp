// floats/main: calls a, b, c in link order; uses 0.5f and 11.0f (41300000).
float a_f(float); float a_g(float); double a_d(double); float b_f(float); float b_g(float); float c_f(float); float c_g(float);
extern "C" __declspec(dllexport) float HarnessEntry(float x)
{
    return a_f(x) + a_g(x) + (float)a_d(x) + b_f(x) + b_g(x) + c_f(x) + c_g(x) + x * 11.0f + 0.5f;
}
