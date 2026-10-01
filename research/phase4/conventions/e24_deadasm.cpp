// E24: dead inline asm naming `this` or a parameter.
struct CObj {
    int pad[0x37];
    int vals[16];
    char flag;
    int Check(int idx, int val);
};
int CObj::Check(int idx, int val)
{
#if V == 1
    if (0) { __asm mov eax, this }
#elif V == 2
    if (0) { __asm nop }
#elif V == 3
    if (0) { __asm mov eax, idx }
#endif
    if (!flag) return 0;
    return vals[idx] == val;
}
CObj g_obj;
extern "C" __declspec(dllexport) int HarnessEntry(int i, int v) { return g_obj.Check(i, v) + (&g_obj + 1)->Check(v, i); }
