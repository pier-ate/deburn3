// esc485: stand-ins with the game's conventions for the callees unresaudit.py listed as unresolved (opaque cdecl
// calls under /FORCE:UNRESOLVED) in this TU (esc482's lever).
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "vehicle/playercar.h"
#include "audio/trackaudio.h"
#include "common/align.h"
#include "common/leafclob.h"
#include "physics/partfx.h"
#include "gamemodes/carparts.h"         // SCarPartModel (IsRoofHit)

static void (*volatile g_pcrCalleeClob)();
static const void *volatile g_pcrCalleeSink[12];
static volatile int g_pcrCalleeInt;
static int g_pcrS;

// 0x0040F270: AddCarAlarm's `this` is pushed (0x123000), so the address is taken.
void *volatile harness_escape_pcrCallees[] = { &g_trackAudio };

// esc490: 0x0040AF40 / 0x0040AF50, pushed by UpdateSuspension (0x124776/0x12477D) for CVec4::operator*=(const CVec4 &)
// (values from the XBE: (1, 4, 1, 0) and (1, 0, 1, 0)).
#include "core/vec4init.h"
CVec4F g_dentScaleA(1.0f, 4.0f, 1.0f, 0.0f);
CVec4F g_dentScaleB(1.0f, 0.0f, 1.0f, 0.0f);

// esc493: a second caller of CVec4::operator*=(const CVec4 &) 0x328B0, shaped as ImpactVehicleDeform's site
// (0x12FD6D: push 0x40AF40, result unused). With UpdateSuspension as the only caller in this harness the COMDAT
// copy took its operand in EDX (caller-pop, no realign); the game's copy (7 sites) has it on the stack, ret 4.
#pragma inline_depth(0)
extern "C" __declspec(dllexport) __declspec(noinline) void HarnessDebrisScale(CVec4 *v)
{
    *v *= g_dentScaleA;
}
#pragma inline_depth()

// 0x00125CF0 CCarView::IsTouchingHorizontalSurface (this=ESI, flag on the stack, ret 4, leaf): the real body, a copy of
// src/traffic/carbody.cpp's. Caller 0x12335B in 0x123000.
bool CCarView::IsTouchingHorizontalSurface(bool flag)
{
    char tmp2;
    {
        int i;
        {
            if (m_touching) {
                tmp2 = m_contactSurface;
                int v = 0xFF & (unsigned) tmp2;
                if (v >= 0) {
                    if (v <= 0x20)
                        return true;
                }
            }
            if (flag) {
                i = m_numWheels;
                if (i) {
                    int w;
                    do {
                        i--;
                        if (m_wheels[i].m_onGround) {
                            if (m_damage->wheelState[i] != 3) {
                                char tmp9 = m_wheels[i].m_surface;
                                unsigned long tmp8 = tmp9;
                                w = tmp8 & 0xFF;
                                if (w >= 0) {
                                    if (w >= 0 && w <= 0x20)
                                        return true;
                                }
                            }
                        }
                    } while (i != 0);
                }
            }
        }
    }
    return false;
}

// 0x00104A90 CPlayerCar::Func_104A90 (this=ECX, arg on the stack, ret 4: declared thiscall, virtual slot 0,
// pinned). Caller 0x1178BD in 0x117870 (`push ecx; mov ecx,esi; call`). Calls out.
#include "vehicle/cartables.h"          // q30x: CAICarSlots
typedef void (CAICarSlots::*PFN_104A90)(int);
PIN_METHOD(CAICarSlots, Update, PFN_104A90);
void CAICarSlots::Update(int arg)
{
    CONV_STACK(arg);
    g_pcrCalleeSink[0] = this;
    g_pcrCalleeInt = arg;
    g_pcrCalleeClob();
}

// 0x00107950 BoxContactTriangles: ten stack arguments, caller-pop, returns AL (caller 0x109F34 in 0x109EA0).
// The real one writes point/normal/a/b/push and surf: every pointer escapes here.
bool BoxContactTriangles(void *box, CMatrix *m, void *prev, void *list, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push)
{
    CONV_STACK(box); CONV_STACK(m); CONV_STACK(prev); CONV_STACK(list); CONV_STACK(point);
    CONV_STACK(normal); CONV_STACK(surf); CONV_STACK(a); CONV_STACK(b); CONV_STACK(push);
    g_pcrCalleeSink[0] = box; g_pcrCalleeSink[1] = m; g_pcrCalleeSink[2] = prev; g_pcrCalleeSink[3] = list;
    g_pcrCalleeSink[4] = point; g_pcrCalleeSink[5] = normal; g_pcrCalleeSink[6] = surf; g_pcrCalleeSink[7] = a;
    g_pcrCalleeSink[8] = b; g_pcrCalleeSink[9] = push;
    g_pcrCalleeClob();
    return g_pcrCalleeInt != 0;
}

// w48b: the part-damage callees of 0x123FD0's landing block (partdamage.cpp has the real bodies; the game's conventions
// are what matter to the caller's register allocation).
// 0x12C670: this=EAX, a on the stack, ret 4, aligned.
void SCarPartFx::WearByHit(float a)
{
    CONV_STACK(a);
    ALIGN_NEED();
    g_pcrCalleeInt = (int)this;
    g_pcrCalleeClob();
}
// 0x12E450: this=ESI, returns AL, not aligned.
// c1x: the real body, over a read-only stand-in of its one callee 0x129770 (the game's writes nothing outside its frame either). The
// old opaque body made 0x123FD0 reload after the call: 332 with it, 475 with the real one and 479 in the whole-program link, the same
// instructions but one. Including all of partdamage.cpp gives 475 too, but costs 0x109EA0, 0x11A330 and 0x11A490 their MATCH.
__declspec(noinline) bool SCarPartFx::IsRoofDown()
{
    CLOB_EDX();                         // m43x: the real one writes EDX, so 0x12E450 keeps `this` in ESI (0x123FD0 82 -> 31)
    CMatrix pose = *(const CMatrix *)((char *)damage + 64 * 35);
    CVec4 position;
    position = pose.row[3];
    if (position.y > ((const float *)model)[5])
        return false;
    return true;
}
bool SCarPartFx::IsRoofHit()
{
    if (IsRoofDown())
        return false;
    else if (hitDir[1] >= -0.5f)
        return false;
    const SCarPartModel *undamaged = model;
    float quarter = undamaged->inputRest[1].row[3].z * 0.25f;
    if (hitPos.z > undamaged->inputRest[4].row[3].z * 0.75f + quarter)
        return false;
    if (0.75f * undamaged->inputRest[1].row[3].z + undamaged->inputRest[4].row[3].z * 0.25f > hitPos.z)
        return false;
    return true;
}
// 0x128A20: this=EDI, four stack arguments, ret 0x10, aligned.
void SCarPartFx::NearestParts(CVec4 *pos, signed char *nearA, signed char *nearB, float *t)
{
    CONV_STACK(pos); CONV_STACK(nearA); CONV_STACK(nearB); CONV_STACK(t);
    ALIGN_NEED();
    int v = g_pcrS;                     // takes ESI so `this` lands in EDI
    g_pcrCalleeClob();
    g_pcrS += (int)this + v;
    g_pcrCalleeClob();
    g_pcrS += (int)this + v;
}
// 0x12F8E0: type=EAX, this=ECX, aligned. m2v: the real body (src/physics/partdamage.cpp); it keeps ECX, so 0x123FD0 does not
// load `this` again for its second call (345 -> 338). The slot table is a stand-in for 0x003EBFAC.
extern "C" __declspec(selectany) int g_partSlots12F8E0[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
bool SCarPartFx::ClearOpposedHit(int type)
{
    if (type == 0 || type == 1 || type == 4 || type == 5) {
        int off = g_partSlots12F8E0[type] << 6;
        float d = *(float *)((char *)damage + off + 0x730) - *(float *)((char *)model + off + 0xA0);
        if (0.01f > Abs(d))
            return false;
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = d;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sd = s.f;
        s.f = hitDir[0];
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        if (!(sd == s.f)) {
            ((CVec4 *)hitDir)->v = _mm_setzero_ps();
            return true;
        }
    }
    return false;
}
// 0x12F9B0: dir=EDI, hits=ESI, pos and t on the stack, ret 8, aligned.
void __stdcall AddHit(const float *dir, SCarPartFx *hits, const CVec4 *pos, float t)
{
    CONV_STACK(pos); CONV_STACK(t);
    ALIGN_NEED();
    // w53c: the game's AddHit writes XMM0/XMM1 only (xmmclobber.py game_set): 0x123FD0 keeps `lim` in XMM2 across it.
    CLOB_XMM0(); CLOB_XMM1(); CLOB_EAX(); CLOB_ECX(); CLOB_EDX();
    g_pcrS += (int)dir;
    g_pcrS += (int)hits;
    CLOB_XMM0(); CLOB_XMM1(); CLOB_EAX(); CLOB_ECX(); CLOB_EDX();
    g_pcrS ^= (int)dir;
    g_pcrS ^= (int)hits;
}
// 0x40AE0 InvertRigid (m on the stack, ret 4, aligned): rigid inverse in place (src/render/viewrender.cpp).
#include "render/viewrender.h"
#include "../render/normaliselook_real.h"      // h18v: the real body (the stand-in stored m)
// 0x12E4D0: this=EAX, no stack arguments, aligned.
void SCarPartFx::WorkInHit()
{
    ALIGN_NEED();
    g_pcrCalleeInt = (int)this;
    g_pcrCalleeClob();
}
