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
#include "game/racers.h"
#include "vehicle/raceresults.h"
#include "audio/sound3d.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "gamemodes/gamemode.h"

void HudBeginBatch();               // 0x001C72F0 (2D library)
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

// ---- 0x18EA50: the name tags above the rival cars in a race with results (DrawResultTags) ----
void Set2DState8F(bool enable);         // 0x001C8690 (render2d_007.cpp; one stack argument, caller-pop)
void Set2DStateB(int index);            // 0x001C83D0 (index=ESI)

// 0x18F060 (edx = position, nine stack arguments, ret 0x24): draws the tag (see DrawTag below).
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, int one, float flagScale);

// The game calls CVec4::Length (0x13C10) out of line here; a wrapper keeps it a call.
static __declspec(noinline) float ResultLengthOf(const CVec4 &v) { return v.Length(); }

// A racer as the tags read it (a CRacer: progress block at +0x10D0).
struct CResultRacer
{
    char          pad0000[0x10D0];
    CRaceProgress progress;             // +0x10D0 (rank at +0x10D0, finished at +0x1170, slot at +0x19BC)
};
// What the tags read of a racer's car: world matrix (row 3 = position) and the height above it.
struct CResultCarPart { char pad00[0xE84]; float m_E84; };
struct CResultCarDef  { char pad00[0x40]; CResultCarPart *m_40; };
struct CResultCar
{
    char           pad000[0x204];
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0xCC0 - 0x208];
    CResultCarDef *m_CC0;               // +0xCC0
};

// FUNCTION: 0x0018ea50 (NONMATCHING logic complete; the game keeps camPos in a stack slot (subps with a memory operand), n spilled to [esp+0x1c] with the rank counter in EBX, and a 0x10 larger frame; ours holds camPos in XMM3 and n in EBX; tried: _mm_sub_ps vs Vec4Sub, diff hoisted to function scope, n declared before camPos)
// Draws the "place" tag above every other racer's car for local racer `view` (EAX), nearest last:
// sorts the cars by distance from the camera, ranks each one (the session's own ranking when it
// has one, else the racer's rank) and draws the tag with the text for that place.
void __stdcall DrawResultTags(CRaceResults *results, int view)
{
    bool begun = false;
    if (results->modeValue && (void *)g_session != (void *)&g_tracker) {
        CResultRacer *self = (CResultRacer *)&g_raceState.racerPool[view];
        int selfSlot = self->progress.slot;
        if (!*((char *)self + 0x18FA) && !*(int *)((char *)self + 0x10D8)) {
            CVec4 camPos;
            camPos = *(CVec4 *)((char *)g_currentView->m_target + 0x30);
            int n = g_raceState.numRacers;
            float dist[kMaxRacers];
            int order[kMaxRacers];
            for (int i = 0; i < n; i++)
                order[i] = -1;
            for (int i = 0; i < n; i++) {
                CResultCar *car = (CResultCar *)g_slotCars[i].car;
                float d;
                if (car) {
                    CVec4 p = car->m_matrix->row[3];
                    CVec4 diff = Vec4Sub(p, camPos);
                    d = ResultLengthOf(diff);
                } else {
                    d = 0.0f;
                }
                dist[i] = d;
            }
            for (int i = 0; i < n; i++) {
                int rank = n - 1;
                for (int j = 0; j < n; j++) {
                    if (i != j && (dist[i] > dist[j] || (dist[i] == dist[j] && i < j)))
                        rank--;
                }
                order[rank] = i;
            }
            for (int s = 0; s < n; s++) {
                int idx = order[s];
                if (idx < 0 || idx == selfSlot)
                    continue;
                CResultRacer *other = (CResultRacer *)g_raceState.racers[idx];
                if (*((char *)other + 0x18FA))
                    continue;
                int place;
                CGameMode *mode = g_session ? *(CGameMode **)((char *)g_session + 0x1B8) : 0;
                if (mode && mode->Slot44()) {
                    place = 0;
                    for (int j = 0; j < n; j++) {
                        CResultRacer *r = (CResultRacer *)g_raceState.racers[j];
                        if (r != other && RaceProgressAhead(&other->progress, &r->progress) && !r->progress.finished)
                            place++;
                    }
                } else {
                    place = other->progress.rank - 1;
                }
                if (place < 0 || place >= n)
                    continue;
                CResultCar *car = (CResultCar *)g_slotCars[order[s]].car;
                CVec4 pos;
                pos = car->m_matrix->row[3];
                pos.y = car->m_CC0->m_40->m_E84 + pos.y;
                if (!begun) {
                    begun = true;
                    HudBeginBatch();
                    Set2DMode(0);
                    Set2DStateB(0);
                    Set2DState8F(true);
                }
                DrawTagSprite(&pos, results, (unsigned short *)g_textBank->strings[1993 + place], s, (int)other,
                              (int)self, 0.0f, 0, 0, 0.5f);
            }
            if (begun) {
                if (g_2dBatchCount > 0)
                    Flush2D();
                HudEndBatch();
            }
        }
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
