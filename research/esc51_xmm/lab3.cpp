// esc51_xmm lab 3: bisect between Lab_C (zero gets XMM0) and the full 0x104890 (zero XMM1).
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

// C + else arm of on
__declspec(noinline) void Lab_C1(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f)
            s->m_cur -= g_frameTime;
        else {
            s->m_on = 0;
            s->m_cur = s->m_b;
            s->m_out = s->m_a;
        }
    } else if (s->m_cur > 0.0f) {
        s->m_out = 0.0f - s->m_a;
    }
}
// C1 + full ease-out arm
__declspec(noinline) void Lab_C2(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f)
            s->m_cur -= g_frameTime;
        else {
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
// C2 + ease-in t only (k = t)
__declspec(noinline) void Lab_C3(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f) {
            float t = 1.0f - s->m_cur / s->m_dur;
            s->m_out = s->m_a * t;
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
// C3 + clamp low only
__declspec(noinline) void Lab_C4(S *s)
{
    if (s->m_timer > 0.0f)
        s->m_timer -= g_frameTime;
    if (s->m_on) {
        if (s->m_cur > 0.0f) {
            float t = 1.0f - s->m_cur / s->m_dur;
            float k;
            if (0.0f > t)
                k = 0.0f;
            else
                k = t;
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
// full minus the timer block
__declspec(noinline) void Lab_C5(S *s)
{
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

void Func_104890(S *s) { Lab_C1(s); }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    S *s = &g_recs[g_idx];
    Lab_C1(s); Lab_C2(s + 1); Lab_C3(s + 2); Lab_C4(s + 3); Lab_C5(s + 4);
    Func_104890(s);
}
