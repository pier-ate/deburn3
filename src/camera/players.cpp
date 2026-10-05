// The per-player camera object (config/tu_split.csv tu 444, 0x15BD10-0x15CDF0, vtable 0x3A9514).
// Not decompiled: 0x15BD10 (Setup), 0x15C130 and the rest. Placeholder names.
#include <string.h>
#include "camera/players.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/conv.h"
#include "core/maths.h"
#include "camera/C_vt_003A93BC.h"
#include "render/water.h"

// The game calls the matrix product and GetQuat out of line, and copies matrices row by row.
#pragma inline_depth(0)
#define CopyMatrix(d, s) do { const CMatrix &s_ = (s); (d).row[0].v = s_.row[0].v; (d).row[1].v = s_.row[1].v;     (d).row[2].v = s_.row[2].v; (d).row[3].v = s_.row[3].v; } while (0)

// FUNCTION: 0x0015bd10 ?Setup@C_vt_003A9514@@ (NONMATCHING the game takes this in EDI (out on the stack, ret 4); here LTCG leaves both this and out on the stack (ret 8), and the body then differs in the CopyMatrix-style copies (rep movsd for `basis = *car`, hidden-slot copies) and the x87 tail; tried: inline_depth(255) region (inlines TransformPoint), forceinline Sqrt/ATan2 wrappers (still out of line), hand-spelled sqrtss/fpatan, CONV_STACK(out), a second visible caller V04 (plain and with an aligned CVec4 local), Begin without CONV_ALIGN_NEED)
// The look-at pose from the followed car's matrix: distance, yaw and pitch (degrees) of the car's
// position in the camera basis.
void C_vt_003A9514::Setup(CCamOut *out)
{
    CONV_STACK(out);
    const CMatrix *car = *(const CMatrix **)((char *)g_slotCars[m_68].car + 0x204);
    CMatrix look = ((CQuatPos *)&out->quat)->ToMatrix();
    look = CamLookAt(&look, (const CVec4 *)&car->row[3], &g_camUp);
    CMatrix basis = *car;
    NormaliseLook(&basis);
    CVec4 d = TransformPoint(basis, look.row[3]);
    float len = d.Length();
    m_50 = len;
    float s = d.y / len;
    float rt = 1.0f - s * s;
    float rsq, pitch, nx = 0.0f - d.x, nz = 0.0f - d.z, yaw;
#if defined(_M_IX86)
    // HAND-ASM: core/maths.h Sqrt and ATan2 expanded (0x15BE6F: sqrtss [esp+14]; fld; fld; fpatan);
    // the helpers would be called out of line under inline_depth(0).
    __asm sqrtss xmm0, rt
    __asm movss rsq, xmm0
    __asm fld s
    __asm fld rsq
    __asm fpatan
    __asm fstp pitch
#else
    rsq = Sqrt(rt);
    pitch = ATan2(s, rsq);
#endif
    m_5c = pitch * 57.29578f;
#if defined(_M_IX86)
    __asm fld nx
    __asm fld nz
    __asm fpatan
    __asm fstp yaw
#else
    yaw = ATan2(nx, nz);
#endif
    m_54 = yaw * 57.29578f;
}

// FUNCTION: 0x0015bef0 (NONMATCHING the game's this arrives directly in ESI with slot=EAX, out=ECX (no ret N) because its GetQuat copy takes matrix=EAX, quat=ECX; the harness's out-of-line GetQuat takes this in ESI, which pushes ours to a stack slot param and copies; tried: member vs static, parameter orders, CopyMatrix helper vs macro, extra driver callers of operator*/GetQuat)
void C_vt_003A9514::Retarget(int slot, CCamOut *out, C_vt_003A9514 *cam)
{
    cam->m_68 = slot;
    CQuatPos *qp = (CQuatPos *)&out->quat;
    CMatrix m;
    CopyMatrix(m, qp->ToMatrix());
    CSlotCar *to = g_slotCars[cam->m_68].car;
    CopyMatrix(m, m * *(const CMatrix *)((char *)g_slotCars[cam->m_6c].car + 0x70));
    CopyMatrix(m, m * **(const CMatrix **)((char *)to + 0x204));
    cam->m_6c = cam->m_68;
    qp->FromMatrix(m);
}

// FUNCTION: 0x0015bff0
void C_vt_003A9514::Init(int player, int arg)
{
    m_player = player;
    m_04 = false;
    m_68 = g_raceState.racerPool[player].progress.slot;
    m_70 = arg;
    if (player == 0)
        strcpy(m_name, "Player 1");
    else
        strcpy(m_name, "Player 2");
    m_60 = 0;
    m_88 = false;
    m_89 = false;
}

// FUNCTION: 0x0015c070 (NONMATCHING the game's frame is 16-aligned (and esp,-16; sub esp,8) and keeps the who-flag in DL; ours is unaligned and uses EBX; tried: CONV_ALIGN_NEED, ALIGN_NEED in the Setup stand-in, aligned direct and virtual driver callers, Setup this=EDI)
bool C_vt_003A9514::Begin(CCamOut *out)
{
    CONV_ALIGN_NEED();      // the game's frame is 16-aligned (and esp,-16; sub esp,8) with no aligned local of ours
    signed char who;
    if (g_race.input.m_b3b[m_player])
        who = (&g_onlineActivePlayer)[m_player];
    else
        who = -1;
    CopyMatrix(*(CMatrix *)m_10, **(const CMatrix **)((char *)g_slotCars[m_68].car + 0x204));
    m_6c = m_68;
    m_89 = false;
    m_60 = who != 1;
    if (m_70 == 0) {
        m_74 = 3;
        Setup(out);
        out->m_10 = 90.0f;
    } else {
        m_74 = 0;
    }
    return true;
}
