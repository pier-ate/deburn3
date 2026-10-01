// Phase 1.4 harness case 7: source-shape variants for 0x18bb0 (block order) and 0x185c0 (register choice).
// TARGET 0x00018bb0 ?TryA@CLock@@
// TARGET 0x00018bb0 ?TryB@CLock@@
// TARGET 0x00018bb0 ?TryC@CLock@@
// TARGET 0x000185c0 ?SumU@CSave@@
// TARGET 0x000185c0 ?SumP@CSave@@
// TARGET 0x000185c0 ?SumR@CSave@@
// TARGET 0x000185c0 ?SumS@CSave@@
struct CLock { int busy, owner, pad, value;
    int TryA(int id); int TryB(int id); int TryC(int id); };
int CLock::TryA(int id)
{
    if (owner >= 0 && owner != id) return 0;
    if (busy != 0) return 0;
    busy = -1;
    return value;
}
int CLock::TryB(int id)
{
    if (owner < 0 || owner == id) {
        if (busy == 0) { busy = -1; return value; }
    }
    return 0;
}
int CLock::TryC(int id)
{
    if ((owner >= 0 && owner != id) || busy != 0) return 0;
    busy = -1;
    return value;
}

struct CSlot { int words[0x3a04]; int checksum; char pad[0xea00 - 0x3a05 * 4]; };
struct CQuad { int a, b, c, d; };
struct CQuadU { unsigned a, b, c, d; };
struct CSave { char pad[0x1c]; CSlot slots[2];
    unsigned SumU(unsigned slot); int SumP(int slot); int SumR(int slot); int SumS(int slot); };
unsigned CSave::SumU(unsigned slot)
{ unsigned sum = 0; CQuadU *q = (CQuadU *)slots[slot].words;
  for (int i = 0; i < 0xe81; i++) sum += q[i].a + q[i].b + q[i].c + q[i].d; return sum; }
int CSave::SumP(int slot)
{ CSlot *s = &slots[slot]; CQuad *q = (CQuad *)s; int sum = 0;
  for (int i = 0xe81; i != 0; i--, q++) sum += q->a + q->b + q->c + q->d; return sum; }
int CSave::SumR(int slot)
{ const CQuad *q = reinterpret_cast<const CQuad *>(&slots[slot]); int sum = 0;
  for (int i = 0; i < 0xe81; i++) { int t = q[i].a + q[i].b + q[i].c + q[i].d; sum += t; } return sum; }
int CSave::SumS(int slot)
{ int sum = 0; for (int i = 0; i < 0xe81; i++) { const CQuad &q = ((const CQuad *)slots[slot].words)[i];
  sum += q.a + q.b + q.c + q.d; } return sum; }

CLock g_locks[4]; CSave g_save;
extern volatile int g_sink; volatile int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(int i, int id)
{
    if (g_locks[i].TryA(id)) g_sink = 1;
    if (g_locks[i].TryB(id)) g_sink = 2;
    if (g_locks[i].TryC(id)) g_sink = 3;
    if (g_save.SumU(i) == (unsigned)g_save.slots[i].checksum) g_sink = 4;
    if (g_save.SumP(i) == g_save.slots[i].checksum) g_sink = 5;
    if (g_save.SumR(i) == g_save.slots[i].checksum) g_sink = 6;
    if (g_save.SumS(i) == g_save.slots[i].checksum) g_sink = 7;
}
