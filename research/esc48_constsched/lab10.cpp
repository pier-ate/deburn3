// esc48_constsched lab10: 0x18D020 ResetModelState with fully unrolled loops in the store run.
// Game: ... mov [eax+0x1348],ecx; mov edx,1; mov byte [eax+0x19aa],dl ... (edx loaded at its first use).
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab10.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct CModelFlat
{
    char    pad0000[0x50];
    int     m_50;
    char    pad54[0x390 - 0x54];
    int     m_390, m_394;
    int     m_pad398;
    char    pad39C[0x3A4 - 0x39C];
    int     m_3a4, m_3a8;
    char    pad3AC[0x3D4 - 0x3AC];
    char    m_3d4;
    char    pad3D5[0x42C - 0x3D5];
    float   m_42c;
    char    pad430[0x45C - 0x430];
    float   m_45c;
    char    pad460[0x48C - 0x460];
    float   m_48c;
    char    pad490[0x4BC - 0x490];
    float   m_4bc;
    char    pad4C0[0x133C - 0x4C0];
    int     m_133c;
    char    pad1340[0x1348 - 0x1340];
    int     m_1348;
    char    pad134C[0x1360 - 0x134C];
    int     m_1360, m_1364;
    char    pad1368[0x13B0 - 0x1368];
    int     m_13b0, m_13b4;
    char    pad13B8[0x18A0 - 0x13B8];
    int     m_18a0;
    char    pad18A4[0x1924 - 0x18A4];
    int     m_1924;
    char    pad1928[0x1970 - 0x1928];
    int     m_1970, m_1974, m_1978, m_197c, m_1980;
    char    pad1984[0x19A4 - 0x19A4 + 0x19A4 - 0x1984];
    int     m_19a4;
    char    pad19A8[0x19AA - 0x19A8];
    bool    m_19aa;
};
#define HEAD(m) \
    m->m_1970 = 0; m->m_1974 = 0; m->m_1980 = 8; m->m_50 = 0; m->m_3d4 = 0; m->m_3a4 = 0; m->m_3a8 = 0;
#define TAIL(m) \
    m->m_19aa = true; m->m_19a4 = 0; m->m_18a0 = 0; m->m_197c = 0; m->m_1978 = 1;

// v1: the four wheel floats (stride 0x30) as a loop
__declspec(noinline) void Lab1(CModelFlat *m)
{
    HEAD(m)
    for (int i = 0; i < 4; i++)
        (&m->m_42c)[i * 12] = 0.0f;
    m->m_394 = 0x02B9D6F8; m->m_390 = 0xFD462907;
    m->m_1924 = 0; m->m_1360 = 0; m->m_1364 = 0; m->m_13b0 = 0; m->m_13b4 = 0; m->m_133c = 0; m->m_1348 = 0;
    TAIL(m)
}
// v2: 1360/1364 + 13b0/13b4 (stride 0x50) as a loop
__declspec(noinline) void Lab2(CModelFlat *m)
{
    HEAD(m)
    m->m_42c = 0.0f; m->m_45c = 0.0f; m->m_48c = 0.0f; m->m_4bc = 0.0f;
    m->m_394 = 0x02B9D6F8; m->m_390 = 0xFD462907;
    m->m_1924 = 0;
    for (int i = 0; i < 2; i++) {
        (&m->m_1360)[i * 20] = 0;
        (&m->m_1364)[i * 20] = 0;
    }
    m->m_133c = 0; m->m_1348 = 0;
    TAIL(m)
}
// v3: 133c/1348 (stride 0xC) as a loop
__declspec(noinline) void Lab3(CModelFlat *m)
{
    HEAD(m)
    m->m_42c = 0.0f; m->m_45c = 0.0f; m->m_48c = 0.0f; m->m_4bc = 0.0f;
    m->m_394 = 0x02B9D6F8; m->m_390 = 0xFD462907;
    m->m_1924 = 0; m->m_1360 = 0; m->m_1364 = 0; m->m_13b0 = 0; m->m_13b4 = 0;
    for (int i = 0; i < 2; i++)
        (&m->m_133c)[i * 3] = 0;
    TAIL(m)
}
// v4: v1 + v2
__declspec(noinline) void Lab4(CModelFlat *m)
{
    HEAD(m)
    for (int i = 0; i < 4; i++)
        (&m->m_42c)[i * 12] = 0.0f;
    m->m_394 = 0x02B9D6F8; m->m_390 = 0xFD462907;
    m->m_1924 = 0;
    for (int i = 0; i < 2; i++) {
        (&m->m_1360)[i * 20] = 0;
        (&m->m_1364)[i * 20] = 0;
    }
    m->m_133c = 0; m->m_1348 = 0;
    TAIL(m)
}

CModelFlat *volatile g_m;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 1: Lab1(g_m); break;
    case 2: Lab2(g_m); break;
    case 3: Lab3(g_m); break;
    case 4: Lab4(g_m); break;
    }
}
