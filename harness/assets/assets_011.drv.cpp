// Harness driver for src/assets/assets_011.cpp: call sites shaped like the originals.
#include "assets/events.h"

volatile int g_sink;
volatile CgsID g_id;
struct CMenu { char pad[0x254]; int region; char pad2[0x300 - 0x258]; int event; };

extern "C" __declspec(dllexport) void HarnessEntry(int a, CMenu *m, SProfileRecord *profile, CgsID id)
{
    g_sink = EventText(a);                      // 0x7482e: mov eax,edi
    CountCourseEvents();                        // 0x16196
    g_sink = FindEvent(id);                     // 0x1c3f5: push hi; push lo
    g_sink = (int)FindEventVehicle(a);          // 0x1e1e4: push esi
    g_sink = (int)FindEventClass(a);            // 0x1e290
    g_id = GetEventMember(m->event, 0);         // 0xe1e95: mov ecx,[ebx+0x300]; xor edx,edx
    if (IsEventOnCourse(a, m->region, g_sink))  // 0xd7016: push edx; push ecx; mov ecx,ebx
        g_sink = 1;
    g_sink = GetEventCourse(a, m->region);      // 0xd8836: push [ebx+0x254]; mov ecx,esi
    g_sink = EventKindText(a);                  // 0xe086e
    g_sink = GetCupType(g_eventGroups[a][0]);   // 0x1cf03
    g_id = GetEventTrack(g_eventGroups[a][0]);  // 0x1e469
    g_sink = GetEventType(m->event);            // 0xd707a: mov ecx,ebx
    g_sink = GetRegionCourseStatus(m->region, a, profile);  // 0xd849f: push ebx; push ecx; push eax
}
