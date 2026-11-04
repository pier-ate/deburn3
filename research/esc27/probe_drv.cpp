// esc419: minimal driver for the esc27 inliner probe alone (the smallest program, +15 bracket); the reference
// link of research/esc27/harnessn.py.
extern "C" void P_esc27Probe();
extern "C" __declspec(dllexport) int HarnessEntry() { P_esc27Probe(); return 0; }
