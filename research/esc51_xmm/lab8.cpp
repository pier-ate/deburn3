// esc51_xmm lab 8: four values live together in one block (0xCB040 shape: CVec2 pivot(1, 0.5) and
// CVec2 pos(gX, gY) passed by address). Which XMM each gets, and what changes the order.
// Dump with --dump Lab_
// TARGET 0x000cb040 ?Refresh@

struct V2 { float x, y; V2() {} V2(float a, float b) : x(a), y(b) {} };
float gX, gY, gOut;
static void (*volatile g_fp)(V2 *, V2 *);

// baseline
__declspec(noinline) void Lab_1()
{
    V2 piv(1.0f, 0.5f);
    V2 pos(gX, gY);
    g_fp(&pos, &piv);
}
// pos first
__declspec(noinline) void Lab_2()
{
    V2 pos(gX, gY);
    V2 piv(1.0f, 0.5f);
    g_fp(&pos, &piv);
}
// gY used again after the call (reload)
__declspec(noinline) void Lab_3()
{
    V2 piv(1.0f, 0.5f);
    V2 pos(gX, gY);
    g_fp(&pos, &piv);
    gOut = gY;
}
// gY used twice before the call
__declspec(noinline) void Lab_4()
{
    V2 piv(1.0f, 0.5f);
    V2 pos(gX, gY);
    V2 pos2(gY, gY);
    g_fp(&pos, &pos2);
    g_fp(&pos, &piv);
}
// 1.0 used twice
__declspec(noinline) void Lab_5()
{
    V2 piv(1.0f, 0.5f);
    V2 pos(gX, gY);
    g_fp(&pos, &piv);
    V2 piv2(1.0f, 0.5f);
    g_fp(&pos, &piv2);
}
// member assignment
__declspec(noinline) void Lab_6()
{
    V2 piv, pos;
    piv.x = 1.0f; piv.y = 0.5f;
    pos.x = gX; pos.y = gY;
    g_fp(&pos, &piv);
}

void Refresh() { Lab_1(); }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    Lab_1(); Lab_2(); Lab_3(); Lab_4(); Lab_5(); Lab_6();
    Refresh();
}
