// m31w: the float literal pool as the whole-program link finds it. VC gives a pool constant its symbols when a function
// first reads the value; in the game's link the common values were all read long before a given function, in a harness the
// function under test is the first reader and gets them itself. That moves the numbers of its live ranges, so the order of reloads
// behind a call and register ties (0x54D90: harness 9 / link 0 with 13 named constants; with this header 0 in both).
// Include it once in a TU's driver, where a tie on constants scores differently in the harness and in the link.
#pragma once
static volatile float g_litPool;
extern "C" __declspec(dllexport) void HarnessLitPool()
{
    float x = g_litPool;
    g_litPool = x * 0.0f;   g_litPool = x + 0.0f;
    g_litPool = x + 1.0f;   g_litPool = x + -1.0f;  g_litPool = x * 0.5f;   g_litPool = x + -0.5f;
    g_litPool = x * 2.0f;   g_litPool = x * 3.0f;   g_litPool = x * 4.0f;   g_litPool = x * 5.0f;
    g_litPool = x * 6.0f;   g_litPool = x * 7.0f;   g_litPool = x * 8.0f;   g_litPool = x * 10.0f;
    g_litPool = x * 0.25f;  g_litPool = x * 0.75f;  g_litPool = x * 1.5f;   g_litPool = x * 2.5f;
    g_litPool = x * 0.1f;   g_litPool = x * 0.2f;   g_litPool = x * 0.3f;   g_litPool = x * 0.4f;
    g_litPool = x * 0.6f;   g_litPool = x * 0.7f;   g_litPool = x * 0.8f;   g_litPool = x * 0.9f;
    g_litPool = x * 0.05f;  g_litPool = x * 0.95f;  g_litPool = x * 1.2f;   g_litPool = x * 1.6f;
    g_litPool = x * 0.15f;  g_litPool = x * 0.01f;  g_litPool = x * 0.001f; g_litPool = x * 0.35f;
    g_litPool = x * 16.0f;  g_litPool = x * 20.0f;  g_litPool = x * 24.0f;  g_litPool = x * 32.0f;
    g_litPool = x * 40.0f;  g_litPool = x * 48.0f;  g_litPool = x * 60.0f;  g_litPool = x * 64.0f;
    g_litPool = x * 100.0f; g_litPool = x * 128.0f; g_litPool = x * 256.0f; g_litPool = x * 320.0f;
    g_litPool = x * 480.0f; g_litPool = x * 640.0f; g_litPool = x * 1000.0f; g_litPool = x * 448.0f;
    g_litPool = x * 12.0f;  g_litPool = x * 15.0f;  g_litPool = x * 30.0f;  g_litPool = x * 0.03125f;
    g_litPool = x * 18.0f;  g_litPool = x * 27.0f;  g_litPool = x * 28.0f;  g_litPool = x * 36.0f;
    g_litPool = x * 110.0f; g_litPool = x * 400.0f; g_litPool = x * 500.0f; g_litPool = x * 180.0f;
    g_litPool = x * 0.0625f; g_litPool = x * 0.125f; g_litPool = x * 3.14159274f; g_litPool = x * 6.28318548f;
}
