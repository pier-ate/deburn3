// p409_vehi stand-ins for 0x10D1C0 (Func_10D1C0).
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "race/flowrecord.h"
#include "audio/trackaudio.h"
#include "physics/partfx.h"

static void (*volatile g_fp409)();
static volatile int g_s409;
int g_numLocalRacers;                       // 0x0073A1C0
CFlowRecord g_flowRecords[2];               // 0x00737710
CFlowCar *g_flowCars[64];                   // 0x00731E90
CTrackAudio g_trackAudio;                   // 0x0040F270
void *volatile harness_escape_p409[] = { &g_numLocalRacers, g_flowRecords, g_flowCars, &g_trackAudio };
static __declspec(noinline) void __fastcall FSink409(int a, int b) { g_s409 = a + b; }
void (__fastcall *volatile g_pinFSink409)(int, int) = &FSink409;
// 0x164830: rec=EDX, returns the entry pointer in EAX; a leaf (copy of the real body, src/race/race_001.cpp views).
struct CFlowCarV409 { char pad00[0xBC]; float m_speed; char padC0[0x215 - 0xC0]; char m_kind; char pad216[0x2428 - 0x216]; bool m_2428; };
struct CFlowEntryV409 { char pad00[0x40]; CFlowCarV409 *m_car; char pad44[0x50 - 0x44]; float m_50, m_54, m_58, m_5C; char pad60[9]; bool m_69, m_6A; char pad6B[5]; };
struct CFlowRecordV409 { char pad000[0x2E0]; CFlowEntryV409 m_entries[30]; char pad1000[8]; float m_weights[10]; int m_numEntries; };
CFlowEntry *FlowFastestEntry(CFlowRecord *rec)
{
    FSink409(g_s409, (int)rec);
    CFlowRecordV409 *r = (CFlowRecordV409 *)rec;
    CFlowEntryV409 *best = 0;
    float bestSpeed = 20.0f;
    int n = r->m_numEntries;
    if (n > 0) {
        CFlowEntryV409 *e = r->m_entries;
        do {
            CFlowCarV409 *car = e->m_car;
            if (car->m_kind == 1 || car->m_kind == 2 || car->m_kind == 3 || car->m_kind == 4) {
                if (!(car->m_kind == 4 && car->m_2428)) {
                    if (e->m_50 > 0.0f && e->m_54 < 1.5f) {
                        float speed = car->m_speed * 2.2369363f;
                        if (speed > bestSpeed) { best = e; bestSpeed = speed; }
                    }
                }
            }
            e++;
        } while (--n);
    }
    return (CFlowEntry *)best;
}
// 0x12F820: this=EDI; holds an aligned frame.
static volatile int g_s409b, g_s409c;
void CPartDyn::Func_12F820()
{
    ALIGN_NEED();
    int n = g_s409;
    g_fp409();
    g_s409 = (int)this;
    g_s409b = n;
    g_fp409();
    g_s409c = (int)this;
    g_s409 = n;
    g_s409b = n;
}
