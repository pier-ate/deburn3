// What src/assets/assets_011.cpp needs besides the d80e0 stand-ins (h12w: C_vt_003AB4D0.d80e0.cpp links its real bodies).
// Included by the drivers of widgets_004 / widgets_005; C_vt_003AB4D0.db4e0.cpp has its own copies.
#pragma once
struct SProfileRecord;
extern const signed char g_eventRank[kNumEvents] = { 1, 2 };
extern const CgsID g_courses[kNumCourses + 2] = { 1, 2 };
int g_courseEventCount[kNumCourses];
static int g_assets011Sink[3];
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event)
{
    g_assets011Sink[0] = best + event;
    g_assets011Sink[1] = (int)profile;
    g_feClob();
    return g_assets011Sink[2] != 0;
}
