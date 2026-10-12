// esc49_setcc lab1: what keeps `m_0e = style2 > 1 ? 0 : 1` as a jle diamond (game 0x79880/0x79A00/0x8D490)
// instead of `cmp; setle`?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc49_setcc/lab1.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct COpt
{
    const unsigned short *label;
    int m_04;
    const void *m_08;
    char count;
    char kind;
    char m_0e;
    int m_10;
};
struct CObj
{
    char pad[0x3c];
    COpt o2;
    char pad2[0x190 - 0x50];
    char vals[0x50];
    int style2;
};
__declspec(noinline) void Sink(COpt *o, float f) { o->m_04 = (int)f; }
extern const unsigned short *volatile g_label;

static __forceinline void InitC(COpt *o, const unsigned short *label, const void *choices, char count, char b, int c)
{
    o->label = label; o->m_08 = choices; o->count = count; o->kind = 4; o->m_0e = b; o->m_10 = c; o->m_04 = 0;
}

// A: if/else stores (current source)
__declspec(noinline) void LabA(CObj *p)
{
    COpt *o = &p->o2;
    o->label = g_label;
    int s = p->style2;
    o->m_04 = 0; o->m_10 = 0; o->kind = 4; o->count = (char)s; o->m_08 = p->vals;
    if (s > 1) o->m_0e = 0; else o->m_0e = 1;
    Sink(o, 240.0f);
}
// B: inline helper with ternary arg
__declspec(noinline) void LabB(CObj *p)
{
    int s = p->style2;
    InitC(&p->o2, g_label, p->vals, (char)s, s > 1 ? 0 : 1, 0);
    Sink(&p->o2, 240.0f);
}
// C: char local set in if/else, then passed to the helper
__declspec(noinline) void LabC(CObj *p)
{
    int s = p->style2;
    char b;
    if (s > 1) b = 0; else b = 1;
    InitC(&p->o2, g_label, p->vals, (char)s, b, 0);
    Sink(&p->o2, 240.0f);
}
// D: helper first, then overwrite in one arm only
__declspec(noinline) void LabD(CObj *p)
{
    int s = p->style2;
    InitC(&p->o2, g_label, p->vals, (char)s, 1, 0);
    if (s > 1) p->o2.m_0e = 0;
    Sink(&p->o2, 240.0f);
}
// E: two full helper calls in the arms
__declspec(noinline) void LabE(CObj *p)
{
    int s = p->style2;
    if (s > 1) InitC(&p->o2, g_label, p->vals, (char)s, 0, 0);
    else InitC(&p->o2, g_label, p->vals, (char)s, 1, 0);
    Sink(&p->o2, 240.0f);
}
// F: bool expression
__declspec(noinline) void LabF(CObj *p)
{
    int s = p->style2;
    InitC(&p->o2, g_label, p->vals, (char)s, s <= 1, 0);
    Sink(&p->o2, 240.0f);
}
// G: store through different access paths in the arms
__declspec(noinline) void LabG(CObj *p)
{
    COpt *o = &p->o2;
    o->label = g_label;
    int s = p->style2;
    o->m_04 = 0; o->m_10 = 0; o->kind = 4; o->count = (char)s; o->m_08 = p->vals;
    if (s > 1) o->m_0e = 0; else ((char *)p)[0x4a] = 1;
    Sink(o, 240.0f);
}
// H: unsigned char field via int compare of the char count
__declspec(noinline) void LabH(CObj *p)
{
    COpt *o = &p->o2;
    o->label = g_label;
    int s = p->style2;
    o->m_04 = 0; o->m_10 = 0; o->kind = 4; o->count = (char)s; o->m_08 = p->vals;
    o->m_0e = 1;
    if (s > 1) o->m_0e = 0;
    Sink(o, 240.0f);
}

CObj *volatile g_p;
const unsigned short *volatile g_label;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabA(g_p); break;
    case 1: LabB(g_p); break;
    case 2: LabC(g_p); break;
    case 3: LabD(g_p); break;
    case 4: LabE(g_p); break;
    case 5: LabF(g_p); break;
    case 6: LabG(g_p); break;
    case 7: LabH(g_p); break;
    }
}
