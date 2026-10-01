// Phase 1.4 harness case 5: does the caller's own convention drive the callee's register assignment?
// TARGET 0x000185c0 ?SumA@CSave@@
// TARGET 0x000185c0 ?SumB@CSave@@
// TARGET 0x000185c0 ?SumC@CSave@@
struct CSlot { int words[0x3a04]; int checksum; char pad[0xea00 - 0x3a05 * 4]; };
struct CQuad { int a, b, c, d; };
struct CSave { char pad[0x1c]; CSlot slots[2];
    int SumA(int slot); int SumB(int slot); int SumC(int slot);
    int VA(int slot); int VB(int slot); int VC(int slot); };
#define BODY(base, slot) int sum = 0; CQuad *q = (CQuad *)(base)->slots[slot].words; \
    for (int i = 0; i < 0xe81; i++) sum += q[i].a + q[i].b + q[i].c + q[i].d; return sum;
int CSave::SumA(int slot) { BODY(this, slot) }
int CSave::SumB(int slot) { BODY(this, slot) }
int CSave::SumC(int slot) { BODY(this, slot) }
#define VALIDATE(F) if (slots[slot].words[0] != 0x10 || F(slot) != slots[slot].checksum) return 2; return 0;
int CSave::VA(int slot) { VALIDATE(SumA) }   // address taken below -> standard thiscall
int CSave::VB(int slot) { VALIDATE(SumB) }   // called directly from a thiscall caller
int CSave::VC(int slot) { VALIDATE(SumC) }   // called from a caller that has slot in a register
typedef int (CSave::*PV)(int);
extern volatile int g_sink; volatile int g_sink;
CSave g_save;
PV g_pv = &CSave::VA;
struct COwner { CSave *save; int slot; int Run(); };
int COwner::Run() { return save->VB(slot) + save->VC(slot * 2); }
COwner g_owner;
extern "C" __declspec(dllexport) void HarnessEntry(int slot)
{
    g_sink = (g_save.*g_pv)(slot);
    g_sink = g_owner.Run();
}
