// Harness driver for src/camera/cartables.cpp.
#include "camera/cartables.h"
#include "camera/trackscene.h"

// g_carIds, g_carUnlockKind, g_carUnlockArg, g_trafficIds: the real tables, defined in cartables.cpp (esc682, h8p).
CTrackScene *g_trackScene;              // 0x006137E0
int   g_out[8];
CgsID g_id;

// q7x: the table's start-up function stays only when something reads the table (0x115130 does in the game).
struct SBlastTune { float force, range; };
extern SBlastTune g_blastTable[NUM_CARS];     // 0x005A8D18
float g_waveRange;

struct CLoader {char pad[0x570]; CTrackSplines *splines; };

// 0x1B820: a cdecl wrapper forwarding its 64-bit argument.
int FindCarWrapper(CgsID id) { return FindCarIndex(id); }

extern "C" __declspec(dllexport) void HarnessEntry(CgsID id, int idx, CLoader *ld, int cur, int lim)
{
    g_out[0] = FindCarWrapper(id);
    if (FindCarIndex(id + 1) == -1)
        g_out[1] = 1;
    // 0x652C6: mov ecx,eax; call; push edx
    g_id = GetCarId(idx);
    g_id += GetCarId(idx + 1);
    // 0x17A6E5: call; add esp,8; cmp eax,-1; jle
    int t = FindTrafficIndex(id);
    if (t > -1)
        g_out[2] = t;
    // 0xE7834: mov edi,[..]; mov ebx,4; push limit; call
    g_out[3] = FindNextCar(cur, lim, 4);
    g_out[4] = FindNextCar(lim, idx, cur);
    // 0x18B5E4: mov edx,[0x6137E0]; mov esi,edx; call
    CTrackScene *s = g_trackScene;
    s->Relocate((int)s);
    // 0x18B694: mov ecx,[edi+0x570]; mov edx,ecx; call
    CTrackSplines *sp = ld->splines;
    sp->Relocate((int)sp);
    g_waveRange = g_blastTable[idx].range;
}
