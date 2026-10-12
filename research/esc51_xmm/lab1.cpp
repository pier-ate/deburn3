// esc51_xmm lab 1: 0x104890 (ease record update) alone, to see whether its XMM numbering
// depends on the surrounding program.
// TARGET 0x00104890 ?Func_104890@@

struct CSlotEase
{
    float m_out, m_cur, m_a, m_dur, m_b, m_timer;
    char  m_on;
};
float g_frameTime;
CSlotEase g_recs[8];
int g_idx;
#ifdef ESCAPE
float *volatile g_escape = &g_frameTime;   // g_frameTime address-taken somewhere in the program
#endif

__declspec(noinline) void Func_104890(CSlotEase *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f) {
            float t = 1.0f - s->m_cur / s->m_dur;
            float k;
            if (0.0f > t)
                k = 0.0f;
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
    } else if (s->m_cur > 0.0f) {
        float r = s->m_cur / s->m_b;
        float a = s->m_a;
        s->m_out = (1.0f - r) * (0.0f - a) + a;
        s->m_cur -= g_frameTime;
    }
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    Func_104890(&g_recs[g_idx]);
}
