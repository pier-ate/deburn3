// Can a stand-in callee be pinned to the standard convention by taking its address?
// TARGET 0x0 ?dummy  (no real target; inspect with --show via the map)
struct CObj { int a, b; void SetStateFree(int s); void SetStatePinned(int s); };
CObj g_obj;
extern volatile int g_sink; volatile int g_sink;
__declspec(noinline) void CObj::SetStateFree(int s)   { a = s; g_sink = b; }
__declspec(noinline) void CObj::SetStatePinned(int s) { a = s; g_sink = b; }
// Taking the address forces LTCG to keep the declared (standard thiscall) convention.
typedef void (CObj::*PFN)(int);
PFN volatile g_pinSetState = &CObj::SetStatePinned;
extern "C" __declspec(dllexport) void HarnessEntry(int s)
{
    g_obj.SetStateFree(s);
    g_obj.SetStatePinned(s + 1);
}
