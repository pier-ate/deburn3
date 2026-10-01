// floats/main_r: like main but calls c, b, a.
float a_f(float); float a_g(float); double a_d(double); float b_f(float); float b_g(float); float c_f(float); float c_g(float);
extern "C" __declspec(dllexport) float HarnessEntry(float x)
{
    return c_g(x) + c_f(x) + b_g(x) + b_f(x) + (float)a_d(x) + a_g(x) + a_f(x) + x * 11.0f + 0.5f;
}
