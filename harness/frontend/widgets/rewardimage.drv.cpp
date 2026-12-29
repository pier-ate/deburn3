// Harness driver for src/frontend/widgets/rewardimage.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#include "widget_standins.h"

void CB3RewardImageComponent::UpdateFrame(int arg) { g_feClob(); }   // elsewhere in the TU
CB3RewardImageComponent g_widget;
#include "core/textbank.h"
extern const int g_headlineTextIds[], g_postcardTextIds[], g_postcardHelpTextIds[], g_signatureHelpTextIds[], g_takedownTargetTextIds[], g_signatureTextIds[];
const int g_headlineTextIds[16] = { 1, 2 };
const int g_postcardTextIds[10] = { 1773, 1764, 1771, 1765, 1768, 1767, 2464, 2465, 1770, 2467 };      // q18x: camera/specialevents.cpp has these two
const int g_postcardHelpTextIds[10] = { 1818, 1820, 1821, 1822, 2460, 2461, 1824, 1825, 1819, 1827 };
const int g_signatureHelpTextIds[20] = { 1778, 1779, 1780, 1781, 1782, 1783, 1784, 1785, 1786, 1787, 1788, 1789, 1790, 1791, 1792, 1793, 1794, 1795, 1796, 1797 };  // camera/tracklookup.cpp
const int g_takedownTargetTextIds[16] = { 9, 10 };
const int g_signatureTextIds[16] = { 11, 12 };
extern const unsigned g_headlineCrashDamage[10] = { 2 };typedef void (CB3RewardImageComponent::*PFN_BuildMilestoneTexts)();
PIN_METHOD(CB3RewardImageComponent, BuildMilestoneTexts, PFN_BuildMilestoneTexts);
int g_modeArg[2];
const unsigned short *volatile g_modeOut[2];
void *volatile g_textEscape[] = { &g_textBank, &g_widget, &g_frontEndShared.m_strings.m_next };
const unsigned short *RewardTextWon(int index, int mode);
const unsigned short * __stdcall RewardTextNotWon(int index, int mode, CB3RewardImageComponent *widget);

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widget.BuildMilestoneTexts();
    g_modeOut[0] = (const unsigned short *)(int)g_widget.ShowReward(g_modeArg[0], g_modeArg[1], g_modeArg[0], g_modeArg[1]);
    g_modeOut[0] = RewardTextWon(g_modeArg[0], g_modeArg[1]);
    g_modeOut[1] = RewardTextNotWon(g_modeArg[0], g_modeArg[1], &g_widget);
}
