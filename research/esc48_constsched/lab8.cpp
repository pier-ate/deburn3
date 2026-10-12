// esc48_constsched lab8: matched 0x29B40 CModeCOnline::ResetState keeps `or edx,-1` at its first use (after the
// xor eax,eax byte stores). Is it the (fully unrolled) loop that follows?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab8.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    char m_04, m_05, m_48, m_49, m_4a, m_50, m_51, pad;
    float m_54, m_58;
    int m_slot[9];
};
unsigned char g_playerOrder[8];
int g_playerScore[8];

// a: as the matched source
__declspec(noinline) void Laba(S *s)
{
    s->m_54 = -1.0f; s->m_58 = -1.0f;
    s->m_04 = false; s->m_50 = false; s->m_51 = false;
    s->m_slot[0] = -1;
    for (int i = 0; i < 8; i++) {
        s->m_slot[i + 1] = -1;
        g_playerOrder[i] = (unsigned char)i;
        g_playerScore[i] = 0;
    }
    s->m_48 = false; s->m_49 = false; s->m_4a = false; s->m_05 = false;
}
// b: no loop
__declspec(noinline) void Labb(S *s)
{
    s->m_54 = -1.0f; s->m_58 = -1.0f;
    s->m_04 = false; s->m_50 = false; s->m_51 = false;
    s->m_slot[0] = -1; s->m_slot[1] = -1; s->m_slot[2] = -1; s->m_slot[3] = -1;
    s->m_48 = false; s->m_49 = false; s->m_4a = false; s->m_05 = false;
}
// c: the -1 only inside the loop, plus one use after it
__declspec(noinline) void Labc(S *s)
{
    s->m_54 = -1.0f; s->m_58 = -1.0f;
    s->m_04 = false; s->m_50 = false; s->m_51 = false;
    for (int i = 0; i < 2; i++)
        s->m_slot[i + 1] = -1;
    s->m_48 = false; s->m_49 = false; s->m_4a = false; s->m_05 = false;
    s->m_slot[0] = -1;
}
// d: an empty one-trip loop as a block boundary before the first -1 use
__declspec(noinline) void Labd(S *s)
{
    s->m_54 = -1.0f; s->m_58 = -1.0f;
    s->m_04 = false; s->m_50 = false; s->m_51 = false;
    for (int i = 0; i < 1; i++)
        s->m_slot[0] = -1;
    s->m_slot[1] = -1;
    s->m_48 = false; s->m_49 = false; s->m_4a = false; s->m_05 = false;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: Laba(g_s); break;
    case 1: Labb(g_s); break;
    case 2: Labc(g_s); break;
    case 3: Labd(g_s); break;
    }
}
