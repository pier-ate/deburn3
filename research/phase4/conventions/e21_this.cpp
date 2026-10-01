// E21: when does `this` go to the stack? Member with two int params, this used immediately.
volatile int g0, g1;
void (*volatile g_fp)();
struct CObj;
CObj *volatile g_self;
struct CObj {
    int pad[0x37];
    int vals[16];
    char flag;
    float f;
    int Check(int idx, int val);
};
inline int ReadFlag(const CObj &o) { return o.flag; }
int CObj::Check(int idx, int val)
{
#if V == 1   // this used only after a call
    g_fp();
    if (!flag) return 0;
    return vals[idx] == val;
#elif V == 2 // this stored into a global (escapes)
    g_self = this;
    if (!flag) return 0;
    return vals[idx] == val;
#elif V == 3 // inline asm naming this
    CObj *p;
    __asm mov eax, this
    __asm mov p, eax
    if (!p->flag) return 0;
    return p->vals[idx] == val;
#elif V == 4 // local reference to *this
    CObj &self = *this;
    if (!self.flag) return 0;
    return self.vals[idx] == val;
#elif V == 5 // pointer to a local copy of this
    CObj *self = this;
    CObj **pp = &self;
    if (!(*pp)->flag) return 0;
    return (*pp)->vals[idx] == val;
#else
    if (!flag) return 0;
    return vals[idx] == val;
#endif
}
CObj g_obj;
extern "C" __declspec(dllexport) int HarnessEntry(int i, int v) { return g_obj.Check(i, v) + (&g_obj + 1)->Check(v, i); }
