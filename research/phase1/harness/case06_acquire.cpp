// Phase 1.4 harness case 6: a two-register-argument method (this in ecx, id in edx in the original).
// TARGET 0x00018bb0 ?TryAcquire@CLock@@
struct CLock
{
    int busy;       // 0x0
    int owner;      // 0x4
    int pad;        // 0x8
    int value;      // 0xc
    int TryAcquire(int id);
};

int CLock::TryAcquire(int id)
{
    if ((owner < 0 || owner == id) && busy == 0) {
        busy = -1;
        return value;
    }
    return 0;
}

CLock g_locks[4];
extern volatile int g_sink; volatile int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(int i, int id)
{
    g_sink = g_locks[i].TryAcquire(id);
    g_sink = g_locks[i + 1].TryAcquire(id + 1);
}
