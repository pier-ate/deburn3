// Car debris/effects helpers (config/tu_split.csv tu 383, 0x127080-0x127340). Placeholder names.
// CarOwnerId, 0x1270D0 (spawns one debris piece, this=ESI, a=EAX, two stack arguments) and 0x127180
// (five pieces).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/randomfloat.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "game/racers.h"
#include "traffic/carview.h"
#include "core/matrix.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order (row 379 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krDebrisValueA = 0.1f;                                      // no reader found, the meaning is not known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants379(float r) { return r * krDebrisValueA; }

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A). TODO(merge): CCarEntity field.
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70

// FUNCTION: 0x00127080
// The id of the car's owner: the racer's for player/AI cars (control 1-3), the traffic slot's for
// traffic (4, 5), 0 otherwise.
CgsID CarOwnerId(const CCarEntity *car)
{
    char control = car->m_control;
    if (control == 4 || control == 5)
        return g_trafficCarIds[*((const unsigned char *)car + 0x242A)];
    if (control == 1 || control == 2 || control == 3)
        return *(const CgsID *)&car->m_racer->progress.snapA;
    return 0;
}

// 0x12FA40 (physics_002.cpp; damage=EAX, c=ECX, the rest on the stack, ret 0x2C): spawns one piece.
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);

// Aligned 3-vector local: the original frame is realigned (and esp,-16).
struct __declspec(align(16)) CVec3A : CVec3 { CVec3A(float a, float b, float c) : CVec3(a, b, c) {} };

// FUNCTION: 0x001270d0
// esc559 MATCH (1 -> 0): no source change; the SpawnDebrisPiece stand-in now lets `pos` escape (stores the
// pointer, as the game's 0x12FA40 hands it to TransformPoint's asm) and only reads `dir`, so the first return
// temp can no longer share pos's slot and takes d's, as in the game. History: (esc250: ddc's body (lerp written inline, d declared first, m_matrix read into a local for the first transform) 21 -> 1: left only the TransformPoint return slot, the game uses a shared temp at esp+0x20 for both transforms and copies to pos, ours writes pos directly; pos/d declaration swap no change. sv62_05: SpawnDebrisPiece stand-in now takes damage in EAX (used before the ECX shift), 36 -> 21; operand-order variants of the lerp, decl orders, block scope: no change; suspect: the out-of-line TransformPoint/TransformDirection COMDAT copies or the CallPiece driver shape decide the frac-first load order and EAX for m_matrix. esc52: frame now 0x3c as the game (the SpawnDebrisPiece stand-in no longer pins pos/dir with CONV_STACK, which escaped them and stopped the return-slot sharing). Left: the TransformPoint return slot is shared with pos here but with d in the game; the game loads *a first and m_matrix before the first push; damage is pushed here but passed in EAX (via EDI) in the game; tried: copy-construct vs assign, direct init (drops the copies), __m128 frac, d/pos declaration orders, d reused as the point temp, block-scoped local, const& binding, inlT65; esc316, all 1: pos declared first, d as the point temp then pos = d, store through a CVec4 *pp)
// Spawns one debris piece at a point of the car given as fractions (a) between its two corner
// points (+0x1D0 / +0x1E0), moving along dir, both taken to world space by the car's matrix.
void CCarView::Func_1270D0(const CVec3 &a, const CVec3 *dir, float dist)
{
    CVec4 *lo = (CVec4 *)((char *)this + 0x1E0);    // TODO(merge): CCarView fields
    CVec4 *hi = (CVec4 *)((char *)this + 0x1D0);
    CVec4 d;
    CVec4 local;
    local.v = _mm_add_ps(lo->v, _mm_mul_ps(((const CVec4 *)&a)->v, _mm_sub_ps(hi->v, lo->v)));
    CVec4 pos;
    CMatrix *mat = m_matrix;
    pos = TransformPoint(*mat, local);
    d = TransformDirection(*m_matrix, *(const CVec4 *)dir);
    CgsID owner = CarOwnerId((const CCarEntity *)this);
    if (owner != 0)
        SpawnDebrisPiece(m_damage, 0xC, (char *)m_damage + 0x300, this, m_def, owner, 2, 1, &pos, &d, dist, 1);
}

// FUNCTION: 0x00127180
// Spawns five debris pieces from points on the car's faces, each travelling along a face normal.
void CCarView::Func_127180()
{
    float d = 1000000.0f;
    {
        CVec3A dir(0.0f, -1.0f, 0.0f); CVec3A a(0.5f, 1.0f, 0.5f);
        Func_1270D0(a, &dir, d);
    }
    {
        CVec3A dir(0.0f, 0.0f, -1.0f); CVec3A a(g_k3A5600, g_k3A5600, 1.0f);
        Func_1270D0(a, &dir, d);
    }
    {
        CVec3A dir(0.0f, 0.0f, 1.0f); CVec3A a(g_k3A69B4, g_k3A69B4, -1.0f);
        Func_1270D0(a, &dir, d);
    }
    {
        CVec3A dir(-1.0f, 0.0f, 0.0f); CVec3A a(1.0f, g_k3A69B4, g_k3A69C0);
        Func_1270D0(a, &dir, d);
    }
    {
        CVec3A dir(1.0f, 0.0f, 0.0f); CVec3A a(-1.0f, g_k3A69B4, g_k3A69C4);
        Func_1270D0(a, &dir, d);
    }
}
