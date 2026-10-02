struct CPad { unsigned short buttons; int Plain(int b); int Marked(int b); };
CPad g_pad;
extern volatile int g_sink; volatile int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(int b)
{
    g_sink = g_pad.Plain(b);
    g_sink = g_pad.Marked(b + 1);
}
