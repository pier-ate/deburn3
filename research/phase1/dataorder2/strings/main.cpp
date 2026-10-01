// strings/main: calls c, b, a (reverse of link order).
int a_f1(int); int a_f2(int); int b_f1(int); int c_f1(int); int b_small(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i)
{
    return c_f1(i) + b_f1(i) + a_f1(i) + a_f2(i) + b_small(i) + "SHARED_CM"[i] + "M_main"[i];
}
