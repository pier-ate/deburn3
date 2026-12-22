// p289_vehi stand-in for 0x105FC0 (callee of 0x105BD0).
#include "common/pin.h"
#include "common/xmmparam.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#include "game/racers.h"
#include "vehicle/vehiclesim.h"

struct CNearResult { float a; float b; bool x; bool y; bool z; };
static volatile int g_p289;
static void (*volatile g_p289fp)();
// 0x105FC0 is real (src/vehicle/vehicle_001.cpp); its .data ranges and RacerAhead live here.
float g_nearRangeBehindA = 19600.0f;    // 0x005A39E0
float g_nearRangeBehindB = 15625.0f;    // 0x005A39FC
// 0x1942F0 (score.cpp): x=EDI, y=ESI. The game's body (a leaf using EAX/ECX/EDX and XMM0 only) with raw offsets:
// the caller keeps the distance in XMM1 across it, so the stand-in must not call out.
static int g_raSplits;
static bool g_raPointToPoint;
bool CRaceProgress::RacerAhead(CRaceProgress *y)       // esc564: a CRaceProgress member (this = x)
{
    CRaceProgress *x = this;
    const char *a = (const char *)x, *b = (const char *)y;
    int half = g_raSplits / 2;
    int d = *(const int *)(a + 0x34C) - *(const int *)(b + 0x34C);
    if (d == 0) {
        if (*(const float *)(a + 0x348) > *(const float *)(b + 0x348))
            return true;
        if (!(*(const float *)(b + 0x348) > *(const float *)(a + 0x348)))
            return *(*(const signed char *const *)(a + 0xC8) + 0x19BC) > *(*(const signed char *const *)(b + 0xC8) + 0x19BC);
        return false;
    }
    if (g_raPointToPoint)
        return d > 0;
    if (d > 0)
        return d < half;
    return d >= -half;
}
void __stdcall Func_105FC0(CPlayerCar *car, CNearResult *out, CRacer *nearest, float best);
// A second call site for 0x105FC0 (its only game caller 0x105BD0 would otherwise inline it): result block and car
// on the stack, racer in EAX, distance in XMM1.
void CallNear105FC0(CPlayerCar *car, CRacer *nearest, float best)
{
    CNearResult out;
    Func_105FC0(car, &out, nearest, best);
    g_p289 = out.x + out.y + out.z + (int)out.a + (int)out.b;
}

CWorldStream g_worldStreams[2];         // 0x007397C8
// 0x1AD4A0 (stream, pos on the stack, ret 8) and the point-in-box leaf it calls: the real bodies' shape, with raw
// offsets (h7v: 0x105BD0 -20 against the short read-only stand-in; src/world/worldstream.cpp has the source).
struct SBlockBoundsH { CVec4 x, z, offset; };
static bool BlockContainsH(const SBlockBoundsH *bounds, const CVec4 *pos)
{
    float x = pos->x;
    float z = pos->z;
    CVec4 v;
    v.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bounds->x.v, _mm_load1_ps(&x)),
                                _mm_mul_ps(bounds->z.v, _mm_load1_ps(&z))), bounds->offset.v);
    if (v.x < 0.0f || v.y < 0.0f || v.z < 0.0f || v.w < 0.0f)
        return false;
    return true;
}
template <class T> static __forceinline T &FieldH(void *p, int off) { return *(T *)((char *)p + off); }
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    if (!FieldH<char>(stream, 0x44))
        return -1;
    int first = FieldH<int>(stream, 0x4C) - 4;
    if (first < 0)
        first += FieldH<int>(stream, 0x0C);
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = FieldH<int>(stream, 0x0C);
        int i = first;
        do {
            slot = i % n;
            if (BlockContainsH((const SBlockBoundsH *)((char *)FieldH<void *>(stream, 0x17C + slot * 4) + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}
