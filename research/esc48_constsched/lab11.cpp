// esc48_constsched lab11: 0xB95B0 C_vt_003AB478::Init shapes. Game: ... 0x58, byte 0x65 (cl); mov dl,1; 0x67, 0x66 ...
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab11.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
template <class T> inline T &R(void *p, int off) { return *(T *)((char *)p + off); }

// k1: 0x4C..0x58 loop, then 0x65; 0x24/0x38 pairs as a 5-trip loop
__declspec(noinline) void Labk1(char *p)
{
    R<int>(p, 0x20) = 0;
    for (int i = 0; i < 4; i++)
        R<int>(p, 0x4C + i * 4) = 0;
    R<bool>(p, 0x65) = false;
    R<bool>(p, 0x66) = R<bool>(p, 0x67) = true;
    for (int i = 0; i < 5; i++) {
        R<int>(p, 0x24 + i * 4) = 0;
        R<int>(p, 0x38 + i * 4) = 0;
    }
}
// k2: only the 5-trip loop
__declspec(noinline) void Labk2(char *p)
{
    R<int>(p, 0x20) = 0; R<int>(p, 0x4C) = 0; R<int>(p, 0x50) = 0; R<int>(p, 0x54) = 0; R<int>(p, 0x58) = 0;
    R<bool>(p, 0x65) = false;
    R<bool>(p, 0x66) = R<bool>(p, 0x67) = true;
    for (int i = 0; i < 5; i++) {
        R<int>(p, 0x24 + i * 4) = 0;
        R<int>(p, 0x38 + i * 4) = 0;
    }
}
// k3: a descending 2-trip loop for 0x67, 0x66
__declspec(noinline) void Labk3(char *p)
{
    R<int>(p, 0x20) = 0; R<int>(p, 0x4C) = 0; R<int>(p, 0x50) = 0; R<int>(p, 0x54) = 0; R<int>(p, 0x58) = 0;
    R<bool>(p, 0x65) = false;
    for (int i = 1; i >= 0; i--)
        R<bool>(p, 0x66 + i) = true;
    for (int i = 0; i < 5; i++) {
        R<int>(p, 0x24 + i * 4) = 0;
        R<int>(p, 0x38 + i * 4) = 0;
    }
}
// k4: 0x65..0x67 as one 3-trip byte loop? no: values differ. 0x20 + 0x4C..0x58 + 0x65 in one region ended by a loop of
// 0x4C..0x58 that also stores 0x65 last is impossible; try 0x58 alone after a loop of 0x4C..0x54
__declspec(noinline) void Labk4(char *p)
{
    R<int>(p, 0x20) = 0;
    for (int i = 0; i < 4; i++)
        R<int>(p, 0x4C + i * 4) = 0;
    R<bool>(p, 0x65) = false;
    for (int i = 1; i >= 0; i--)
        R<bool>(p, 0x66 + i) = true;
    for (int i = 0; i < 5; i++) {
        R<int>(p, 0x24 + i * 4) = 0;
        R<int>(p, 0x38 + i * 4) = 0;
    }
}

char *volatile g_p;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 1: Labk1(g_p); break;
    case 2: Labk2(g_p); break;
    case 3: Labk3(g_p); break;
    case 4: Labk4(g_p); break;
    }
}
