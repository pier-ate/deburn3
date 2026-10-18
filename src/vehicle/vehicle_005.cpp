// Player/race car, small members (provisional; config/tu_split.csv tu 374, 0x10EDF0-0x10F8D0).
#include <string.h>
#include "core/maths.h"
#include "render/graphicsmgr.h"
#include "vehicle/playercar.h"
#include "core/conv.h"
#include "world/worldstream.h"

// WorldSectionAt (0x001AD4A0) and g_worldStreams: vehicle/vehiclesim.h (via playercar.h).
#include "game/racers.h"
#include "audio/sound3d.h"
#include <stddef.h>

struct CEntityTable;
struct CCarMgr;
extern CCarMgr g_carMgr;                // 0x0064B310 (hud/racestate.h; only its address is used here)
struct CRacerTimer { float timeLeft; char pad04[0x3C - 0x04]; };   // as in hud/countdownwidget.h
extern CRacerTimer g_racerTimers[];     // 0x0064AE18
extern char g_64ACE8[];                 // 0x0064ACE8 (gamemodes/modes007.h)
void __stdcall Func_114D10(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)

typedef char CheckOff_PlayerInput[offsetof(CPlayerInput, m_1A28) == 0x1A28 && offsetof(CPlayerInput, m_1A24) == 0x1A24
                                  && offsetof(CPlayerInput, m_1A30) == 0x1A30 ? 1 : -1];
typedef char CheckOff_CarFields[offsetof(CCarFields, m_210) + 0x10 == 0x210 && offsetof(CCarFields, m_211) + 0x10 == 0x211 ? 1 : -1];
typedef char CheckOff_PlayerRacer[offsetof(CPlayerRacer, m_19BC) == 0x19BC ? 1 : -1];

// 0x73A1D0: the first racer (virtual slot 5 returns its position).
#define g_racerFirst ((CRacerPosSource *)&g_raceState.racerPool[0])

// FUNCTION: 0x0010edf0
bool CPlayerCar::SetInput(CPlayerInput *in)
{
    m_input = in;
    Func_11A8F0(in);
    m_217 = 0;
    m_13FC = 0;
    m_1554 = false;
    return true;
}

// FUNCTION: 0x0010ee20
void CPlayerCar::FUN_10EE20()
{
    SetVelocityRatios(m_input->m_1A00);
    m_D0 = m_input->m_1A10;
    unsigned char g = m_input->m_1A22 & 7;
    m_gear = (g == 7) ? -1 : g;
    float f = MaxF(m_wheels[2].m_0C, m_wheels[3].m_0C);
    m_149C = m_144C[m_gear] * m_1468 * f;
    if (m_input->m_1A26 && m_gear == 1)
        m_149C *= 0.25f;
}

// FUNCTION: 0x0010eef0 (esc49: SetMasterMatrix 0xFFBF0 declared (h, src) so src=ECX is set up before h=EDX, as at all three game call sites)
void CPlayerCar::FUN_10EEF0(const CMatrix *mat)
{
    CMatrix m;
    m.row[0] = mat->row[0];
    m.row[1] = mat->row[1];
    m.row[2] = mat->row[2];
    m.row[3] = mat->row[3];
    SetMasterMatrix((SMatHolder *)this, (const SMat4 *)&m);
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_10 = m_wheels[i].m_14;
    ZeroForces();
}

// FUNCTION: 0x0010ef80
void CPlayerCar::FUN_10EF80()
{
    if (m_input->m_1A25)
        m_1528 = 1;
    m_1446 = m_input->m_1A26 != 0;
}

// FUNCTION: 0x0010efb0 (NONMATCHING the game keeps the first false-return block inline after the WorldSectionAt test (jge over it) while ours merges all false returns into one tail jump; edi holds &m_matrix->row[3] instead of the matrix; tried: nested ifs, early returns, separate early returns (63), goto fail label, result variable, return-expression forms, _mm_sub_ps direct, row copies, row pointer local, forceinline dist/section/tail helpers, ref/cast matrix, int sec local, input local, disabled-check-first, speed in else-if, bool-literal tails; suspect: the game's fail blocks are source-different copies merged late, or a live mat value we lack; best score 63)
bool CPlayerCar::FUN_10EFB0()
{
    CMatrix *mat = m_matrix;
    if (WorldSectionAt(&g_worldStreams[0], &mat->row[3]) < 0)
        return false;
    if (m_1554)
        return false;
    CVec4 buf;
    const CVec4 *p = g_racerFirst->GetPos(&buf);
    CVec4 d = Vec4Sub(*p, mat->row[3]);
    float distSq = LengthSq(d);
    if (m_input->m_1AA0) {
        if (distSq > 19600.0f)
            return false;
    } else {
        if (distSq > 15625.0f)
            return false;
    }
    if (m_input->m_1A98->disabled)
        return false;
    return m_input->m_1A95 ? true : false;
}

// FUNCTION: 0x0010f080
void CPlayerCar::FUN_10F080()
{
    if (m_input->m_1AA0) {
        CMatrix *m = m_matrix;
        CVec4 pos;
        pos = m->row[3];
        CMatrix r;
        r = *m * m_input->m_1A50;
        CVec4 newPos = Vec4Add(pos, m_input->m_1A30);
        m->row[0] = r.row[0];
        m->row[1] = r.row[1];
        m->row[2] = r.row[2];
        m->row[3] = newPos;
    }
    m_input->m_1A90--;
}

// FUNCTION: 0x0010f100
bool __stdcall CPlayerCar::FUN_10F100(CPlayerCar *car, CMatrix *out)
{
    CONV_STACK(car);
    CONV_STACK(out);
    CVec4 aligned;                      // dead; gives the frame its 16-byte alignment
    car->m_input->m_1A90 = 10;
    CPlayerInput *in = car->m_input;
    Func_FFDD0(in->m_1A90, &in->m_1A50, &in->m_19C0, &in->m_1A30, car->m_matrix);
    in = car->m_input;
    const CVec4 *v = &in->m_1A30;
    bool ok = true;
    if (!(Abs(v->x) <= 5.0f) || !(Abs(v->y) <= 5.0f) || !(Abs(v->z) <= 5.0f))
        ok = false;
    *out = car->m_input->m_19C0;
    return ok;
}

// HAND-ASM: Abs (maths.h) expanded by hand; the function below is compiled with inlining off to keep Min out of line.
#if defined(_M_IX86)
#define ABS_IN_PLACE(v) __asm { __asm fld v __asm fabs __asm fstp v }
#else
#define ABS_IN_PLACE(v) ((v) = fabsf(v))
#endif

#pragma inline_depth(0)
// FUNCTION: 0x0010f200
bool __stdcall CPlayerCar::FUN_10F200(CPlayerCar *car, int arg, CMatrix *out)
{
    CONV_STACK(car);
    CONV_STACK(arg);
    CONV_STACK(out);
    CMatrix saved;
    saved.row[0].v = car->m_matrix->row[0].v;
    saved.row[1].v = car->m_matrix->row[1].v;
    saved.row[2].v = car->m_matrix->row[2].v;
    saved.row[3].v = car->m_matrix->row[3].v;
    car->FUN_10EEF0(&car->m_input->m_19C0);
    if (car->FUN_10EFB0()) {
        CPlayerInput *tmp0 = car->m_input;
        car->Func_11C490(arg, Min(*(unsigned short *)& tmp0->pad1A96[0] - 1, 8));
    }
    const CMatrix *cur = car->m_matrix;
    out->row[0].v = cur->row[0].v;
    out->row[1].v = cur->row[1].v;
    out->row[2].v = cur->row[2].v;
    out->row[3].v = cur->row[3].v;
    car->m_input->m_1A90 = 10;
    Func_FFDD0(car->m_input->m_1A90, &car->m_input->m_1A50, car->m_matrix, &car->m_input->m_1A30, &saved);
    const CVec4 &d = car->m_input->m_1A30;
    float fx = d.x;
    ABS_IN_PLACE(fx);
    if (!(fx <= 5.0f))
        return false;
    float fy = d.y;
    ABS_IN_PLACE(fy);
    if (!(fy <= 5.0f))
        return false;
    float fz = d.z;
    ABS_IN_PLACE(fz);
    if (!(fz <= 5.0f))
        return false;
    car->FUN_10EEF0(&saved);
    return true;
}
#pragma inline_depth()

// esc44-style wrapper: the aligned body calls CSlotCar::Func_10DD20 (this=EBX) through a helper with no aligned object.
static __forceinline void CallSlotCarStep(CPlayerCar *car, int slot)
{
    ((CSlotCar *)car)->Func_10DD20(0, slot, g_64ACE8, 0);
}

// FUNCTION: 0x0010f370 (NONMATCHING; the CSlotCar::Func_10DD20 call now goes through CallSlotCarStep (esc44 wrapper, this=EBX kept: 83 -> 70); left: the compiler hoists the m_210 byte load above the first mode test (mov cl,[esi+0x210]) where the game re-reads it in each branch (cmp byte [esi+0x210],bl x3), so the first branches lay out differently; tried: && chain, nested if + goto, bool active local, mode-first and mode-zero-first arm orders (145/200/132, worse), no mode local (same 83); suspect: the game's m_210 reads sit in separate arms after a re-test of mode; best score 70)
void CPlayerCar::Func_10F370(int arg)
{
    Slot7();
    if (!m_racer->m_19A8)
        return;
    m_20E = *(char *)&m_input->m_1A98->disabled != 0;
    CMatrix tmp;
    if (m_input->m_1A94) {
        m_input->m_1A94 = false;
        FUN_10EE20();
        if (m_input->m_1A25)
            m_1528 = 1;
        m_1446 = m_input->m_1A26 != 0;
        m_1524 = m_input->m_1A28;
        if (m_input->m_1A24 == 0) {
            if (m_210 != 0) {
                int slot = m_racer->m_19BC;
                g_racerTimers[slot].timeLeft = -1.0f;
                Func_114D10((CEntityTable *)&g_carMgr, slot);
                V3();
                m_1554 = false;
                FUN_10EE20();
                m_input->m_1A40 = FUN_10F200(this, arg, &tmp);
                m_input->m_1A40 = false;
                goto joined;
            }
        } else if (m_210 == 0) {
            CallSlotCarStep(this, m_racer->m_19BC);
            m_input->m_1A40 = FUN_10F100(this, &tmp);
            m_input->m_1A40 = false;
            goto joined;
        }
        if (m_210 != 0 && m_input->m_1A24 != 0)
            m_input->m_1A40 = FUN_10F100(this, &tmp);
        else
            m_input->m_1A40 = FUN_10F200(this, arg, &tmp);
    }
joined:
    CPlayerInput *in = m_input;
    if (in->m_1A40) {
        if (in->m_1AA0) {
            FUN_10F080();
        } else if (!m_1554) {
            in->m_1A90 = 0;
            FUN_10EEF0(&tmp);
        }
    } else if (in->m_1A23) {
        in->m_1A23 = false;
        FUN_10EE20();
        FUN_10EF80();
        m_1524 = m_input->m_1A28;
        m_input->m_1A40 = FUN_10F100(this, &tmp);
        in = m_input;
        if (in->m_1A40) {
            if (in->m_1AA0) {
                FUN_10F080();
            } else if (!m_1554) {
                in->m_1A90 = 0;
                FUN_10EEF0(&tmp);
            }
        } else if (in->m_1A90 > 0) {
            FUN_10F080();
        }
    } else if (in->m_1A90 > 0) {
        FUN_10F080();
    }
    bool isNear = FUN_10EFB0();
    in = m_input;
    bool active = in->m_1AA0;
    if (active && !isNear) {
        in->m_1AA0 = false;
        FUN_10F7E0();
    } else if (!active && isNear) {
        FUN_10EEF0(&in->m_19C0);
        m_input->m_1AA0 = true;
        FUN_10F8A0();
        if (m_210 == 0 && m_input->m_1A24 == 0) {
            float t = m_BC;
            Func_11F890(0, 0);
            Func_1204C0(t);
        } else {
            ((CVehicle *)this)->Refresh();
        }
    }
    if (m_input->m_1AA0)
        Func_11BE50(arg);
}

// FUNCTION: 0x0010f670
void CPlayerCar::Slot9()
{
    CPlayerInput *in = m_input;
    m_1414 = (float)(in->m_1A20 & 0x1F) * 0.032258064f;
    m_1404 = (float)(in->m_1A20 >> 5) * 0.14285715f;
    m_1408 = (float)in->m_1A21 * 0.007874016f;
    m_13FC = 0;
    if (*((char *)&g_graphicsManager + 0xC))
        m_1408 = 0.0f - m_1408;
    if ((in->m_1A22 & 8) && m_gear > 0)
        m_13FC = 4;
    if (in->m_1A22 & 0x10)
        m_13FC |= 8;
    m_1400 = m_13BC * m_1414;
    if (m_1400 > 1.0f)
        m_1400 = 1.0f;
    in->m_18FD = (m_13FC >> 3) & 1;
    Func_11ECF0();
}

// FUNCTION: 0x0010f770
void CPlayerCar::Slot7()
{
    if (!m_racer->m_19A8) {
        m_flags1353 |= 3;
        Func_104840(0, this);
    }
    if (!m_input->m_1AA0) {
        m_flags1353 |= 3;
        Func_104840(0, this);
    }
    if (m_racer->m_1171)
        m_flags1353 |= 2;
}

static __forceinline void ResetMotionF(CCarFields *f)
{
    f->m_1524 = 0;
    f->m_D0.v = _mm_setzero_ps();
    f->m_E0.v = _mm_setzero_ps();
    float *v = &f->m_B0;
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
    v[3] = 0.0f;
    f->m_C0 = f->m_matrix->row[2];
}

// FUNCTION: 0x0010f7e0 (NONMATCHING only the m_1524 store sits before `xorps xmm0` (game: after it); esc83 fixed the vptr and m_matrix loads (ZeroForcesV, B0..BC through a float pointer in a CCarFields helper); tried: m_1524 in/out of the helper, in the body after the loop, after D0, between D0/E0, after B0..BC (worse), .v zero stores, CVec4(_mm_setzero_ps()) stores, one __m128 local for D0/E0, chained D0=E0 (worse), sv67_02: brute force of all orders of {1524, D0, E0, B0..BC, C0} in the body (best 6, none match), m_1524 after ZeroForcesV, __m128/float zero locals; suspect: scheduler tie-break, the stores keep source order and only `xorps xmm0` is hoisted less than the game's; best score 6)
void CPlayerCar::FUN_10F7E0()
{
    m_1160 = 0;
    m_198 = 0;
    m_212 = 0;
    m_211 = 0;
    for (int i = 0; i < m_numWheels; i++) {
        m_wheels[i].m_63 = 0;
        m_wheels[i].m_60 = 0;
        m_wheels[i].m_28 = 0;
    }
    ResetMotionF(this);
    ZeroForcesV();
    Slot7();
}

// FUNCTION: 0x0010f8a0
void CPlayerCar::FUN_10F8A0()
{
    ZeroForcesV();
    Slot7();
}
