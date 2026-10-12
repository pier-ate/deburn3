// esc51_xmm lab 7: 0x104890 with the zero written as something other than the literal 0.0f.
// ZK=1: never-written global float; ZK=2: const global; ZK=3: (float)int global never written;
// ZK=4: static const float; ZK=5: double literal 0.0
// TARGET 0x00104890 ?Func_104890@@

struct CSlotEase
{
    float m_out, m_cur, m_a, m_dur, m_b, m_timer;
    char  m_on;
};
float g_frameTime;
CSlotEase g_recs[8];
int g_idx;

#if ZK == 1
float g_zero = 0.0f;
#define Z g_zero
#elif ZK == 2
extern const float g_zero = 0.0f;
#define Z g_zero
#elif ZK == 3
int g_izero = 0;
#define Z ((float)g_izero)
#elif ZK == 4
static const float kZero = 0.0f;
#define Z kZero
#else
#define Z 0.0
#endif

__declspec(noinline) void Func_104890(CSlotEase *s)
{
    if (s->m_timer > Z)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > Z) {
            float t = 1.0f - s->m_cur / s->m_dur;
            float k;
            if (Z > t)
                k = Z;
            else if (t >= 1.0f)
                k = 1.0f;
            else
                k = (3.0f - t * 2.0f) * t * t;
            s->m_out = s->m_a * k;
            s->m_cur -= g_frameTime;
        } else {
            s->m_on = 0;
            s->m_cur = s->m_b;
            s->m_out = s->m_a;
        }
    } else if (s->m_cur > Z) {
        float r = s->m_cur / s->m_b;
        float a = s->m_a;
        s->m_out = (1.0f - r) * (Z - a) + a;
        s->m_cur -= g_frameTime;
    }
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    Func_104890(&g_recs[g_idx]);
}
