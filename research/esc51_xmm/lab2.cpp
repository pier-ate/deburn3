// esc51_xmm lab 2: which of two float values gets XMM0 (zero constant vs loaded field).
// Dump with --dump Lab_
// TARGET 0x00104890 ?Func_104890@@

struct S
{
    float m_out, m_cur, m_a, m_dur, m_b, m_timer;
    char  m_on;
};
float g_frameTime;
S g_recs[8];
int g_idx;

// timer only
__declspec(noinline) void Lab_A(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
}
// timer then cur
__declspec(noinline) void Lab_B(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_cur > 0.0f)
        s->m_cur -= g_frameTime;
}
// timer then cur with flag
__declspec(noinline) void Lab_C(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f)
            s->m_cur -= g_frameTime;
    } else if (s->m_cur > 0.0f) {
        s->m_out = 0.0f - s->m_a;
    }
}
// zero used after a value is loaded, k merge
__declspec(noinline) void Lab_D(S *s)
{
    if (s->m_cur > 0.0f) {
        float t = 1.0f - s->m_cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 0.0f;
        else
            k = t * t;
        s->m_out = s->m_a * k;
    }
}
// same as D without the zero merge into k
__declspec(noinline) void Lab_E(S *s)
{
    if (s->m_cur > 0.0f) {
        float t = 1.0f - s->m_cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 2.0f;
        else
            k = t * t;
        s->m_out = s->m_a * k;
    }
}

void Func_104890(S *s) { Lab_A(s); }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    S *s = &g_recs[g_idx];
    Lab_A(s); Lab_B(s + 1); Lab_C(s + 2); Lab_D(s + 3); Lab_E(s + 4);
    Func_104890(s);
}
