// Harness driver for src/frontend/widgets/rewardtext.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/rewardtext.h"
#include "frontend/femisc.h"
#include "core/textbank.h"
#include "common/align.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"


// Data read by 0xB8BC0 (the function itself is real source now).
extern const int g_tourInviteTexts[][2];
extern const int g_tourCompletedTexts[];
extern const int g_carTextIds[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
CB3AwardTextComponent g_w478;
CB3BackgroundComponent g_w478Background;

static __declspec(noinline) void CallSetup() { ALIGN_PROVIDER(); g_w478.Setup(g_feSink[0], g_feSink[1]); }

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->UpdateFrame(dt);
    g_w478Background.Init();
    CallSetup();
}
