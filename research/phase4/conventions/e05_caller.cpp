typedef unsigned short UTF16;
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size);
struct CWideSlot { UTF16 s[0x20]; };
CWideSlot g_w[32];
const UTF16 *g_text[8];
extern "C" __declspec(dllexport) void HarnessEntry() { WStrNCpy(g_w[1].s, g_text[2], 9); WStrNCpy(g_w[3].s, g_text[4], 0x40); }
