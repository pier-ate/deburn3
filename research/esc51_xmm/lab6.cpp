// esc51_xmm lab 6: two cross-block values (loaded field vs zero constant): what decides XMM0.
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

// lab2 Lab_D (cur XMM0, zero XMM1)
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
// zero used more (extra compare)
__declspec(noinline) void Lab_D1(S *s)
{
    if (s->m_cur > 0.0f) {
        float t = 1.0f - s->m_cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 0.0f;
        else if (s->m_a > 0.0f)
            k = t * t;
        else
            k = t;
        s->m_out = s->m_a * k;
    }
}
// cur not used in the arm (reloaded)
__declspec(noinline) void Lab_D2(S *s)
{
    if (s->m_cur > 0.0f) {
        s->m_timer = 3.0f;
        float t = 1.0f - s->m_cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 0.0f;
        else
            k = t * t;
        s->m_out = s->m_a * k;
    }
}
// zero first use is a store before the cur load
__declspec(noinline) void Lab_D3(S *s)
{
    s->m_b = 0.0f;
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
// cur loaded into a local before (copy)
__declspec(noinline) void Lab_D4(S *s)
{
    float cur = s->m_cur;
    if (cur > 0.0f) {
        float t = 1.0f - cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 0.0f;
        else
            k = t * t;
        s->m_out = s->m_a * k;
    }
}
// k not merged with zero
__declspec(noinline) void Lab_D5(S *s)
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
// a loop around it (zero hoisted out of a loop)
__declspec(noinline) void Lab_D6(S *s, int n)
{
    for (int i = 0; i < n; i++, s++) {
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
}

// many zero uses in the entry block
__declspec(noinline) void Lab_D7(S *s)
{
    float *z = (float *)&g_recs[7];
    if (s->m_cur > 0.0f) {
        z[0] = 0.0f; z[1] = 0.0f; z[2] = 0.0f; z[3] = 0.0f; z[4] = 0.0f; z[5] = 0.0f;
        float t = 1.0f - s->m_cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 0.0f;
        else
            k = t * t;
        s->m_out = s->m_a * k;
    }
}
// many t uses
__declspec(noinline) void Lab_D8(S *s)
{
    if (s->m_cur > 0.0f) {
        float t = 1.0f - s->m_cur / s->m_dur;
        float k;
        if (0.0f > t)
            k = 0.0f;
        else
            k = t * t * t * t * t * t;
        s->m_out = s->m_a * k;
    }
}

void Func_104890(S *s) { Lab_D(s); Lab_D7(s); Lab_D8(s); }

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    S *s = &g_recs[g_idx];
    Lab_D(s); Lab_D1(s + 1); Lab_D2(s + 2); Lab_D3(s + 3); Lab_D4(s + 4); Lab_D5(s + 5); Lab_D6(s + 6, n);
    Func_104890(s);
}
