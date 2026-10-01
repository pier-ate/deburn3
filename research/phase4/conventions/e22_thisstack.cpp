// E22: ways to home `this` in memory while keeping the body.
struct CObj {
    int pad[0x37];
    int vals[16];
    char flag;
    int Check(int idx, int val);
};
template <class T> inline T *Addr(T &r) { return &r; }
int CObj::Check(int idx, int val)
{
#if V == 1
    CObj *const &self = this;          // reference to a temporary copy?
    if (!self->flag) return 0;
    return self->vals[idx] == val;
#elif V == 2
    CObj *self = this;
    CObj *volatile *pp = &self;         // force the copy into memory
    if (!self->flag) return 0;
    return self->vals[idx] == val;
#elif V == 3
    CObj **pp = (CObj **)&this;        // MSVC extension?
    if (!(*pp)->flag) return 0;
    return (*pp)->vals[idx] == val;
#elif V == 4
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
