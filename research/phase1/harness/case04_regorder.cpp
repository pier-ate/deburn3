// Phase 1.4 harness case 4: what decides LTCG's register assignment? Same body, varied signature/callers.
// TARGET 0x000185c0 ?MemberSlot@CSave@@
// TARGET 0x000185c0 ?FreeSaveSlot@@
// TARGET 0x000185c0 ?FreeSlotSave@@
// TARGET 0x000185c0 ?MemberMulti@CSave@@
struct CSlot { int words[0x3a04]; int checksum; char pad[0xea00 - 0x3a05 * 4]; };
struct CQuad { int a, b, c, d; };
struct CSave { char pad[0x1c]; CSlot slots[2];
    int MemberSlot(int slot); int MemberMulti(int slot);
    int V1(int slot); int V2(int slot); int V3(int slot); int V4(int slot); int V5(int slot); };

#define BODY(base, slot) int sum = 0; CQuad *q = (CQuad *)(base)->slots[slot].words; \
    for (int i = 0; i < 0xe81; i++) sum += q[i].a + q[i].b + q[i].c + q[i].d; return sum;
int CSave::MemberSlot(int slot) { BODY(this, slot) }
int CSave::MemberMulti(int slot) { BODY(this, slot) }
int FreeSaveSlot(CSave *s, int slot) { BODY(s, slot) }
int FreeSlotSave(int slot, CSave *s) { BODY(s, slot) }

extern volatile int g_sink; volatile int g_sink;
// Callers shaped like the original validator: this in ecx, slot in eax, check header word first.
int CSave::V1(int slot) { if (slots[slot].words[0] != 0x10 || MemberSlot(slot) != slots[slot].checksum) return 2; return 0; }
int CSave::V2(int slot) { if (slots[slot].words[0] != 0x10 || FreeSaveSlot(this, slot) != slots[slot].checksum) return 2; return 0; }
int CSave::V3(int slot) { if (slots[slot].words[0] != 0x10 || FreeSlotSave(slot, this) != slots[slot].checksum) return 2; return 0; }
// MemberMulti gets several distinct callers.
int CSave::V4(int slot) { if (slots[slot].words[0] != 0x10 || MemberMulti(slot) != slots[slot].checksum) return 2; return 0; }
int CSave::V5(int slot) { slots[slot].checksum = MemberMulti(slot); return 0; }
CSave g_save;
extern "C" __declspec(dllexport) void HarnessEntry(int slot)
{
    g_sink = g_save.V1(slot); g_sink = g_save.V2(slot); g_sink = g_save.V3(slot);
    g_sink = g_save.V4(slot); g_sink = g_save.V5(slot); g_sink = g_save.V5(slot + 1);
}
