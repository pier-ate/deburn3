// Harness driver for src/frontend/online/C_vt_003ABE34.cpp.
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "../fe_standins.h"
#include "online_globals.h"
CTextBank *g_textBank;
#define ONL_ALIGNED_CALLEE
#define ONL_WIDGETMGR
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#include "online_standins.h"

void COnlineScreen3ABE34::Slot0() {}
void COnlineScreen3ABE34::Slot1() {}

// The prompt callee holds an aligned local, so LTCG keeps the stack aligned in its callers; it needs
// two or more aligned callers (wave3-frontend-2 rule 4).
int AlignedCaller(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    OnlineShowBackPrompt();
    return OnlineMessageGroup(kind);
}
int AlignedCaller2(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    FeSetPrompt(2, g_textBank->strings[kind], 0, false);     // another caller of SetPromptTexts
    OnlineShowBackPrompt();
    return kind + 1;
}
extern "C" __declspec(dllexport) int HarnessEntry(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    return AlignedCaller(kind) + AlignedCaller2(kind);
}
