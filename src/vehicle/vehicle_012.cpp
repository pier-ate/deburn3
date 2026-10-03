// Vehicle models / entity classes, HUD car tags (provisional; config/tu_split.csv tu 492, 0x18EA50-0x18FE20).
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"

void HudBeginBatch();                   // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30
void Set2DMode(int mode);               // 0x001C82E0 (mode=ESI; render2d_006.cpp)

// The cars drawn in the HUD (0x00731E90, count 0x00731F9C): the player car class (carentity.h).
struct CHudCar
{
    // 0x0018EF10 (this=ESI, idx=EAX, rest on the stack, ret 0x10): draws one car's tag.
    void DrawTag(int idx, void *arg, int id, float scale, int zero);
};
extern int      g_hudCarCount;          // 0x00731F9C
extern CHudCar *g_hudCars[];            // 0x00731E90
extern bool     s_2dState8F;            // 0x004A1B98 (static in render2d_007.cpp)

// Set2DState8F(false) as it is expanded in this module (render2d_007.cpp:0x1C8690).
static __forceinline void Set2DState8FOff()
{
    if (s_2dState8F) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 0);
        s_2dState8F = false;
    }
}

// FUNCTION: 0x0018ee10 (NONMATCHING only the prologue/epilogue: original pushes ebx/ebp/esi/edi before the first branch, ours shrink-wraps and duplicates the epilogue; tried: early return, do-while, begun declared inside, no local count)
void __stdcall DrawHudCarTags(void *arg)
{
    bool begun = false;
    if ((void *)g_session != (void *)&g_tracker) {
        int n = g_hudCarCount;
        for (int i = 0; i < n; i++) {
            CHudCar *car = g_hudCars[i];
            int id = BreakerId(&g_breakerState, (int)car);
            if (!begun) {
                begun = true;
                HudBeginBatch();
                Set2DMode(0);
                Set2DStateB(0);
                Set2DState8FOff();
            }
            car->DrawTag(i, arg, id, 0.5f, 0);
        }
        if (begun) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}
