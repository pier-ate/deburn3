// Harness driver for src/frontend/flow/formattext.cpp.
#include "frontend/fetext.h"
#include "common/conv.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)

int           g_language;
UTF16         g_thousandSep = ',';
UTF16         g_minusSign = '-';
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };

// 0x1B2EF0 IntToWStr stand-in: dst=EAX (copied to EBX), value=ECX, minDigits/separator on the
// stack, cdecl. A leaf like the original (callers rely on it not touching memory but dst), so
// LTCG may keep globals such as g_minusSign in registers across it.
#include "common/inttowstr_comdat.h"

UTF16 g_out[64];
UTF16 *g_strs[4];

// UpdateNumberSeparators (0x173D0) stand-in: the separators are written per language.
extern "C" __declspec(dllexport) void SetSeparators(UTF16 thousands)
{
    g_thousandSep = thousands;
}

extern "C" __declspec(dllexport) void HarnessEntry(int value, float t, float *pt)
{
    FormatMoney(g_out, value);                  // 16 callers, out in EAX, value in EDX
    FormatTime(g_out + 8, *pt);                 // 8 callers
    FormatDistance(g_out + 16, pt[1]);          // 3 callers
    g_strs[0] = g_frontEndShared.m_strings.AddTime(t);         // 0xC4DC6
    FormatTime(g_strs[1], pt[2]);
    FormatMoney(g_strs[2], value + 1);
}
