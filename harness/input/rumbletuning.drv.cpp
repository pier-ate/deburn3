// Harness driver for src/input/rumbletuning.cpp: one caller each (0x16547, 0x1564BC).
void RegisterRumbleTuning();
void UnregisterRumbleTuning();
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(int x)
{
    RegisterRumbleTuning();
    g_sink = x;
    UnregisterRumbleTuning();
}
