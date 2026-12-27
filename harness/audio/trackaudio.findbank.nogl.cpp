// Non-/GL helper standing in for 0x244A20, which the real FindBankSound 0x1C99D0 calls:
// LTCG callers must treat FindBankSound as an ordinary (x87-clobbering) call.
static void (*volatile g_fbFp)();
extern "C" void __cdecl SoundcoreNoglCall()
{
    g_fbFp();
}
