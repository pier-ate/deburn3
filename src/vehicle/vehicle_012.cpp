// Vehicle models / entity classes, HUD car tags (provisional; config/tu_split.csv tu 492, 0x18EA50-0x18FE20).
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "core/matrix.h"
#include "camera/cartables.h"
#include "frontend/fetext.h"
#include "core/textbank.h"
#include "core/conv.h"

void HudBeginBatch();                   // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30
void Set2DMode(int mode);               // 0x001C82E0 (mode=ESI; render2d_006.cpp)

// The cars drawn in the HUD (0x00731E90, count 0x00731F9C): the player car class (carentity.h).
struct CHudCar
{
    // 0x0018EF10 (this=ESI, idx=EAX, rest on the stack, ret 0x10): draws one car's tag.
    void DrawTag(int idx, void *tags, int money, float scale, bool flag);
};
extern int      g_hudCarCount;          // 0x00731F9C
extern CHudCar *g_hudCars[];            // 0x00731E90

// Set2DState8F(false) as it is expanded in this module (render2d_007.cpp:0x1C8690).
static __forceinline void Set2DState8FOff()
{
    if (g_2dState8F) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 0);
        g_2dState8F = false;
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
            car->DrawTag(i, arg, id, 0.5f, false);
        }
        if (begun) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}

// ---- p170_veh: 0x18EF10 ----
// What DrawTag reads of the car (CCarEntity's layout, vehicle/carentity.h, plus fields it lacks).
struct CTagHeightSrc { char pad00[0xE84]; float m_E84; };       // the object at (car+0xCC0)->+0x40
struct CTagHeightHolder { char pad00[0x40]; CTagHeightSrc *m_40; };
struct CTagRacerId { char pad00[0x1970]; CgsID m_1970; };       // the racer's car id
struct CHudCarView
{
    char              pad000[0x204];
    CMatrix          *m_matrix;         // +0x204 world matrix (row 3 = position)
    char              pad208[0x215 - 0x208];
    char              m_control;        // +0x215 1 = local human player
    char              pad216[0xCC0 - 0x216];
    CTagHeightHolder *m_CC0;            // +0xCC0
    char              padCC4[0x13F4 - 0xCC4];
    CTagRacerId      *m_racer;          // +0x13F4
    char              pad13F8[0x242A - 0x13F8];
    unsigned char     m_traffic;        // +0x242A traffic model index
};
extern CgsID g_trafficCarIds[];         // 0x00647B70 (physics_001.cpp)
extern int   g_hudCarText[];            // 0x003A00C8 text ids of the player cars' tag names (per car)
extern int   g_hudTrafficText[];        // 0x003A0970 text ids of the traffic models' tag names
extern float g_hudTagHeight;            // 0x00494E70
extern unsigned short g_hudTagName[64]; // 0x00494E78 (the last character is forced to 0)

// 0x18F060 (edx = position, nine stack arguments, ret 0x24): draws the tag.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, int one, float flagScale);

// FUNCTION: 0x0018ef10 ?DrawTag@CHudCar@@QAEXHPAXHM_N@Z (NONMATCHING only the load order at entry: the game loads car+0x204 (matrix) between the height load and the store to g_hudTagHeight, ours loads it after the store; rest of the body, text loop and 0x18F060 call agree; tried: matrix local hoisted before/after the height local, height local, loop shapes (fixed), stand-in with dummy ECX param (fixed))
void CHudCar::DrawTag(int idx, void *tags, int money, float scale, bool flag)
{
    CONV_STACK(money);
    CHudCarView *car = (CHudCarView *)this;
    CTagHeightHolder *h = car->m_CC0;
    g_hudTagHeight = h->m_40->m_E84;
    CVec4 pos;
    pos = car->m_matrix->row[3];
    pos.y = h->m_40->m_E84 + pos.y;
    unsigned short *text = (unsigned short *)((char *)tags + idx * 0x80 + 0x24);
    FormatMoney(text, money);
    int nameId;
    if (car->m_control == 1) {
        int i = FindCarIndex(car->m_racer->m_1970);
        nameId = i > -1 ? g_hudCarText[i] : 0x4E9;
    } else {
        int i = FindTrafficIndex(g_trafficCarIds[car->m_traffic]);
        nameId = i > -1 ? g_hudTrafficText[i] : 0x4E9;
    }
    const unsigned short *s = g_textBank->strings[nameId];
    unsigned short *d = g_hudTagName;
    *d = *s;
    for (;;) {
        if (*s == 0)
            goto copied;
        s++;
        unsigned short c = *s;
        d++;
        *d = c;
        if (d < &g_hudTagName[63])
            continue;
        g_hudTagName[63] = 0;
        break;
    }
copied:
    float flagScale = flag ? 0.5f : 0.0f;
    DrawTagSprite(&pos, tags, text, -1, 0, 0, scale, money, 1, flagScale);
}
