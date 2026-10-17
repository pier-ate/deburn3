// WStrFormat (0x1B2FF0, arg4 in EBX) as a stand-in: the real body gives the real convention
// (esc153: the ONL_WSTRFORMAT stand-in took dst/fmt/arg1 in EAX/ECX/ESI; ShowJoinProgress 0xAA2F0 pushes five).
#include "../../../src/cg1/string/string_001.cpp"

// Other game callers of WStrFormat (0x2C0B8 style, as in C_vt_003ABF34.drv.cpp) pass real %1..%4
// args; without them LTCG folds the constant args and arg4 leaves EBX (esc50, esc155).
static const UTF16 *volatile g_wfText[6];
static UTF16 g_wfBuf[2][8];
static volatile int g_wfSink;
extern "C" __declspec(dllexport) void HarnessFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *a)
{
    WStrFormat(dst, fmt, g_wfText[0], a, 0, 0);
    WStrFormat(g_wfBuf[0], fmt, a, 0, 0, 0);
    g_wfSink += *WStrFormat(g_wfBuf[1], g_wfText[1], g_wfText[2], g_wfText[3], g_wfText[4], g_wfText[5]);
}