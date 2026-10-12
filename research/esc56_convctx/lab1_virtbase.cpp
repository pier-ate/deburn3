// esc56 lab 1: which register does a helper shared by several classes' overrides take for `this`?
// Shape of CModeCOnline::ResetState 0x29B40 (game: this=ECX, callers 0x27D40 0x28300 0x28890 0x2A050 0x2B5C0
// 0x2BED0 pass it in ECX; one caller, 0x2B5C0, reuses ECX after the call).
// Variants (-D):
//   (none)      Reset is a plain non-virtual member of the intermediate base
//   VIRT        Reset is the intermediate base's override of slot 51 (every concrete class overrides 51 again
//               and calls the base one qualified), so the base vtable is dead
//   OBJS        LTCG sees objects of the concrete classes (global instances: vtables in LTCG)
//   PNEW        objects created by placement new in an exported keeper
// TARGET 0x00029b40 ?Reset@CMid@@
volatile int g_sink;
unsigned char g_tabB[8];
int g_tabI[8];
float g_minus1 = -1.0f;

class CRoot
{
public:
    virtual void V00();
    virtual void V51();
    int m_04;
};
class CMid : public CRoot
{
public:
#ifdef VIRT
    virtual void V51();
#define RESET CMid::V51
#else
    void Reset();
#define RESET Reset
#endif
    int m_slot[9];
    bool m_48, m_49, m_4a;
    bool m_50, m_51;
    float m_54, m_58;
};
class CDerA : public CMid { public: virtual void V00(); virtual void V51(); int m_60, m_64, m_68; };
class CDerB : public CMid { public: virtual void V00(); virtual void V51(); int m_60, m_64, m_68, m_6c, m_70; };
class CDerC : public CMid { public: virtual void V51(); int m_60; };

void CRoot::V00() { g_sink = 1; }
void CRoot::V51() { g_sink = 2; }

#ifdef VIRT
void CMid::V51()
#else
void CMid::Reset()
#endif
{
    m_54 = g_minus1;
    m_58 = g_minus1;
    ((unsigned char *)this)[4] = 0;
    m_50 = 0;
    m_51 = 0;
    for (int i = 0; i < 9; i++) {
        m_slot[i] = -1;
        if (i < 8) { g_tabB[i] = (unsigned char)i; g_tabI[i] = 0; }
    }
    m_48 = m_49 = m_4a = 0;
    ((unsigned char *)this)[5] = 0;
}
void CDerA::V00() { m_60 = 0; RESET(); }
void CDerA::V51() { m_64 = 0; m_68 = 0; RESET(); }
void CDerB::V00() { m_68 = 0; RESET(); m_60 = 0; m_64 = 0; }
void CDerB::V51() { m_6c = 0; m_70 = 0; RESET(); }
void CDerC::V51() { RESET(); }

#if defined(OBJS)
CDerA g_a;
CDerB g_b;
CDerC g_c;
#elif defined(PNEW)
#include <new>
static char g_buf[0x100];
extern "C" __declspec(dllexport) void Keep(int w)
{
    if (w == 0) new (g_buf) CDerA;
    else if (w == 1) new (g_buf) CDerB;
    else new (g_buf) CDerC;
}
#else
#pragma comment(linker, "/include:?V00@CDerA@@UAEXXZ")
#pragma comment(linker, "/include:?V51@CDerA@@UAEXXZ")
#pragma comment(linker, "/include:?V00@CDerB@@UAEXXZ")
#pragma comment(linker, "/include:?V51@CDerB@@UAEXXZ")
#pragma comment(linker, "/include:?V51@CDerC@@UAEXXZ")
#endif

extern "C" __declspec(dllexport) int HarnessEntry(CRoot *p)
{
    p->V00();
    p->V51();
    return g_sink;
}
