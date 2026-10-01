// vtables: HdrCls has all virtuals inline in the header (vtable is a COMDAT in every user TU);
// KeyCls has out-of-line virtuals defined in b.cpp (key function).
struct HdrCls {
    int v;
    HdrCls() : v(0x11) {}
    virtual int f(int i) { return v + i; }
    virtual int g(int i) { return v * i; }
};
struct KeyCls {
    int v;
    KeyCls();
    virtual int f(int i);
    virtual int g(int i);
};
__declspec(noinline) int call_hdr(HdrCls *p, int i);
__declspec(noinline) int call_key(KeyCls *p, int i);
