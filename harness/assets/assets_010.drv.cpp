// Harness driver for src/assets/assets_010.cpp: call sites shaped like the originals.
#include "assets/idlist.h"

struct SProfileRecord;
char IsInRegion(int entry, int region);
bool IsOnCourse(int region, int entry, int course);
int  GetCourse(int region, int entry);
int  GetCourseStatus(SProfileRecord *profile, int region, int course);

volatile int g_sink;
struct CMenu { char pad[0x254]; int region; char pad2[0x57c - 0x258]; int courses[0x100]; };

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(int entry, int region, CMenu *m, SProfileRecord *profile)
{
    // 0x1e3f3: push ebp; mov eax,esi; call; add esp,4; test al,al
    for (int i = 0; i < entry; i++)
        if (IsInRegion(i, region))
            g_sink++;
    // 0xd7154: push ebx; mov ecx,esi; mov eax,edi; call
    if (IsOnCourse(m->region, entry, region))
        g_sink = 2;
    // 0xd88da: mov eax,[ebx+0x254]; mov ecx,esi; call
    g_sink = GetCourse(m->region, entry);
    // 0xd84ab: push ecx; push eax; call (ebx = profile)
    g_sink = GetCourseStatus(profile, m->region, m->courses[entry]);
    g_sink = (int)profile;
}
#pragma inline_depth()
