// In-game effects, second half (config/tu_split.csv tu 480, 0x17C0F0-0x17E100): the Crash Breaker
// state object at 0x739C60 and a few helpers over the net session. Placeholder names.
#include "fx/fxtypes.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include <string.h>
#include "vehicle/netsnapshot.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "gamemodes/modes007.h"

// FUNCTION: 0x0017c0f0
void NetPlayersFlag4D9A(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9a) = true;
        }
    }
}

// FUNCTION: 0x0017c130
void NetPlayersFlag4D9B(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9b) = true;
        }
    }
}

// The listener an environment channel follows (its position and a mode at +0x40).
struct CEnvTarget
{
    CVec4 row0;                         // +0x00
    CVec4 row1;                         // +0x10
    CVec4 row2;                         // +0x20
    CVec4 pos;                          // +0x30
    int   m_40;                         // +0x40 (2: ...)
};

// ---- CModelFx1::Update (0x17CBB0): the shadow-quad overlay of a model effect ----------------------------------
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodelset.h"
#include <xtl.h>

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
extern float g_shadowConst[4];          // 0x004D6730 (vertex shader constant 0x70)
extern float g_debugQuadAlpha;          // 0x004A1D34
extern CVec4 g_fxModelExtent;           // 0x00415EC0 (half extents of the box)
extern CVec4 g_fxModelColour;           // 0x00415EF0 (vertex colour, set through CRGBA::Set)
extern float g_fxModelUV[6];            // 0x00415ED0 (u, v of the lo and left/right corners)
extern float g_fxModelUV2[2];           // 0x004A3ED0

struct SModelFxVert                     // 0x20 bytes
{
    float x, y, z, pad0;
    float u, v;                         // +0x10
    CRGBA colour;                       // +0x18
    int   pad1;
};

// The effect object: +0x00 position, +0x08 disabled flag, +0x0C texture.
struct SModelFxData { const CVec4 *m_pos; int m_04; bool m_disabled; char m_09[3]; void *m_texture; };

// FUNCTION: 0x0017cbb0 ?Update@CModelFx1@@QAEXH@Z (NONMATCHING)
// Draws two triangles (box corners hi/lo and the player's right vector +-1.4) with the debug-draw states.
// Written from the disassembly; one compare done: structure and all callees agree, but (1) the game copies *m_pos and
// the ToMatrix row 0 with movaps (ours uses integer moves), (2) it takes this=EBX and player on the stack with ret 4,
// (3) it reads the g_fxModel* tables at their .data addresses and orders the vertex stores differently (the game
// interleaves them with the xmm reloads). Not tried: CONV_STACK, .v copies, store orders (budget).
void CModelFx1::Update(int player)
{
    CONV_STACK(player);
    SModelFxData *fx = (SModelFxData *)this;
    if (fx->m_disabled || !fx->m_pos)
        return;
    CVec4 centre = *fx->m_pos;
    CQuatPos *qp = (CQuatPos *)((char *)&g_playerFlows[player] + 0x270);
    CVec4 right = qp->ToMatrix().row[0];
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModelColour);
    CVec4 hi, lo, left, rgt;
    hi.v = _mm_add_ps(centre.v, g_fxModelExtent.v);
    lo.v = _mm_sub_ps(centre.v, g_fxModelExtent.v);
    left.v = _mm_sub_ps(centre.v, _mm_mul_ps(right.v, _mm_set1_ps(1.4f)));
    rgt.v = _mm_add_ps(centre.v, _mm_mul_ps(right.v, _mm_set1_ps(1.4f)));
    v[0].x = hi.x; v[0].y = hi.y; v[0].z = hi.z; v[0].u = g_fxModelUV2[0]; v[0].v = g_fxModelUV2[1];
    v[3].x = hi.x; v[3].y = hi.y; v[3].z = hi.z; v[3].u = g_fxModelUV2[0]; v[3].v = g_fxModelUV2[1];
    v[1].x = left.x; v[1].y = left.y; v[1].z = left.z; v[1].u = g_fxModelUV[4]; v[1].v = g_fxModelUV[5];
    v[2].x = lo.x; v[2].y = lo.y; v[2].z = lo.z; v[2].u = g_fxModelUV[0]; v[2].v = g_fxModelUV[1];
    v[4].x = lo.x; v[4].y = lo.y; v[4].z = lo.z; v[4].u = g_fxModelUV[0]; v[4].v = g_fxModelUV[1];
    v[5].x = rgt.x; v[5].y = rgt.y; v[5].z = rgt.z; v[5].u = g_fxModelUV[2]; v[5].v = g_fxModelUV[3];
    BeginDebugDraw();
    g_debugQuadAlpha = 0.078125f;
    RwXbSetRenderState(0x3D, 0x13);
    BindShadowTexture(fx->m_texture);
    D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}

// FUNCTION: 0x0017ce70
// Lays out the channel's 6 corner points (this+0x00..+0x50) around the target's frame: the front/back
// pair at +-h along row 2 and +-w along row 0, then two raised points; the extents depend on the
// target's mode (+0x40). Modes outside 0..3 leave them unset (the game reads uninitialised floats).
// this=EAX, rec=ECX; always returns true.
bool CEnvChannel::Setup(const char *rec)
{
    float h, up5, up4, w;
    const CEnvTarget *t = (const CEnvTarget *)rec;
    m_60 = (int)rec;
    int mode = t->m_40;
    if (mode == 0) {
        h = 4.0f; up5 = 1.2f; up4 = 1.2f; w = 3.0f;
    } else if (mode == 1) {
        h = 6.0f; up5 = 3.0f; up4 = 3.0f; w = 4.0f;
    } else if (mode == 2) {
        h = 7.0f; up5 = 1.0f; up4 = 3.2f; w = 2.55f;
    } else if (mode == 3) {
        h = 7.0f; up5 = 3.2f; up4 = 1.0f; w = 2.55f;
    }
    CVec4 *c = (CVec4 *)this;
    c[0] = Vec4Sub(Vec4Add(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[1] = Vec4Add(Vec4Add(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[2] = Vec4Sub(Vec4Sub(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[3] = Vec4Add(Vec4Sub(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[4] = Vec4Add(Vec4Sub(Vec4Add(t->pos, t->row2 * h), t->row0 * w), t->row1 * up4);
    t = (const CEnvTarget *)m_60;
    c[5] = Vec4Add(Vec4Add(Vec4Add(t->pos, t->row2 * h), t->row0 * w), t->row1 * up5);
    return true;
}

// FUNCTION: 0x0017d0f0 ?Update@CEnvChannel@@QAEXPAM0H@Z
void CEnvChannel::Update(float *a, float *b, int numRacers)
{
    for (int i = 0; i < numRacers; i++) {
        float *dst = (i == 0) ? a : b;
        CSlotCar *car = g_slotCars[i].car;
        CVec4 carPos = ((SFxCar *)car)->m_vecs->v30;
        CEnvTarget *t = (CEnvTarget *)m_60;
        CVec4 d;
        d.v = _mm_sub_ps(carPos.v, t->pos.v);
        float dist = d.Length();
        if (*dst > dist) {
            if (t->m_40 == 2)
                EnvChannelApply(true, this, car, t);
            else
                EnvChannelApply(false, this, car, t);
            g_envSlotValue[i] = ((CEnvTarget *)m_60)->m_40;
            *dst = dist;
        }
    }
}

// Raw byte/field access to the parts of CBreakerState fxtypes.h leaves as padding.
static inline char *BreakerFlags(CBreakerState *s) { return (char *)s + 0x4f4; }   // per-slot flag bytes
static inline bool &BreakerFlag4F8(CBreakerState *s) { return *(bool *)((char *)s + 0x4f8); }

static __forceinline int BreakerFindCar(const CBreakerState *state, int car)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// The session's host object (g_session+0x1b8): only vtable slots 39, 40 and 42 are used here.
class CSessionHost
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38();
    virtual bool V39(); virtual bool V40(); virtual void V41(); virtual bool V42();
};
// The game re-reads g_session and the host pointer for each call.
#define SESSION_HOST() (*(CSessionHost **)((char *)g_session + 0x1b8))

extern CVec4 g_fxModel2Colour;          // 0x00416010 (vertex colour of the second debug box)

// The second debug-draw effect object (0x70 bytes): six corner points (CVec4 each, +0x00..+0x50) and a
// pointer at +0x60 to a record whose +0x40 selects the shape of the last quad.
struct SModelFx2Target { char pad[0x40]; int m_mode; };
struct SModelFx2Data { CVec4 m_p[6]; SModelFx2Target *m_target; };

static __forceinline void Fx2Vert(SModelFxVert &d, const CVec4 &p, float u, float v)
{
    d.x = p.x; d.y = p.y; d.z = p.z;
    d.u = u; d.v = v;
}

// FUNCTION: 0x0017d1f0 ?Update@CModelFx2@@QAEXH@Z (NONMATCHING 15 diff lines in the 4th draw's set-up only: the game keeps xmm3 as the temp (ours xmm2) and interleaves the mode load, v2/v0 stores differently; header, first three draws, callees, aligned frame match; tried: CONV_ALIGN16_OBJ (needed for and esp,-16), v[3].u hoisted out of the branches (78 lines), mode local before the stores (15, kept), per-branch Fx2Vert)
// Debug draw of the six corner points as three groups of triangles with the shadow texture (the pushed
// argument is the texture; this=EDI). The game interleaves the vertex stores with the xmm reloads.
void CModelFx2::Update(int texture)
{
    CONV_STACK(texture);
    CONV_ALIGN16_OBJ();
    if (g_752D81)
        return;
    SModelFx2Data *fx = (SModelFx2Data *)this;
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModel2Colour);
    BeginDebugDraw();
    g_debugQuadAlpha = 0.5f;
    RwXbSetRenderState(0x3D, 0x7F);
    BindShadowTexture((void *)texture);
    Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[3], 0.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[1], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], fx->m_p[4], 0.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[0], 0.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[2], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], fx->m_p[5], 0.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[0], 1.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[1], 0.0f, 1.0f);
    Fx2Vert(v[3], fx->m_p[0], 1.0f, 1.0f);
    Fx2Vert(v[4], fx->m_p[4], 1.0f, 0.5f);
    Fx2Vert(v[5], fx->m_p[5], 0.0f, 0.5f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    int mode = fx->m_target->m_mode;
    Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.0f);
    Fx2Vert(v[2], fx->m_p[3], 0.0f, 0.0f);
    if (mode == 2) {
        Fx2Vert(v[1], fx->m_p[2], 0.0f, 0.5f);
        Fx2Vert(v[3], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[4], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[5], fx->m_p[2], 0.0f, 0.5f);
    } else {
        Fx2Vert(v[1], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[3], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[4], fx->m_p[2], 0.0f, 0.5f);
        Fx2Vert(v[5], fx->m_p[3], 0.0f, 0.0f);
    }
    D3DDevice_SetVertexShaderConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}

static __forceinline void ClearFlags3(bool *p)
{
    *(short *)p = 0;
    p[2] = false;
}

// FUNCTION: 0x0017d790 ?Init@C_vt_003B122C@@UAE_NXZ (NONMATCHING structure, loops, vcalls and field stores agree; the game keeps zero as immediates / EDX / AX and uses EBX as the 0x438 pointer walker, ours hoists the zero into EBX (esc50 zero-store count) and walks other pointers in EBP/EDX; tried: flags3 as 3 bool stores vs short+byte, one vs two ClearFlags3 calls)
bool C_vt_003B122C::Init()
{
    m_14 = 0x2b9d6f8;
    m_10 = (int)0xfd462907;
    for (int i = 0; i < 0x42; i++) {
        m_cars[i] = 0;
        m_ids[i] = 0;
        m_hit[i] = false;
    }
    for (int k = 0; k < 2; k++) {
        memset(m_times[k], 0, sizeof(m_times[k]));
        for (int j = 0; j < 5; j++)
            m_awards[k][j] = 9;
        ClearFlags3(m_flags3[k]);
        ClearFlags3(m_flags3[k]);
        m_460[k] = 0;
        m_4f2[k] = 0;
        m_4f4[k] = 0;
        m_4f6[k] = 0;
    }
    m_08 = 0;
    m_numCars = 0;
    m_4fb = false;
    if (SESSION_HOST()) {
        m_4f8 = SESSION_HOST()->V42();
        m_4f9 = SESSION_HOST()->V40();
        m_4fa = SESSION_HOST()->V39();
    } else {
        m_4f8 = false;
        m_4f9 = false;
        m_4fa = false;
    }
    for (int i = 0; i < 8; i++)
        m_recentCars[i] = 0;
    for (int i = 0; i < 8; i++)
        m_recentTimes[i] = -1.0f;
    m_recentHead = 0;
    m_override = -1;
    return true;
}

// FUNCTION: 0x0017d980
void BreakerAddCar(CBreakerState *state, char *car)
{
    if (BreakerFindCar(state, (int)car) != -1)
        return;
    int n = state->m_numCars;
    char *prog = *(char **)(car + 0x13f4);
    int side = *(char *)(prog + 0x19bc);
    int lo = *(int *)(prog + 0x1970);
    int hi = *(int *)(prog + 0x1974);
    for (int i = 0; i < 128; i++) {
        if (lo == g_laneKeys[i].lo && hi == g_laneKeys[i].hi) {
            state->m_hit[n] = true;
            state->m_ids[state->m_numCars] = g_laneValues[i];
            state->m_times[0][side * 0x42 + state->m_numCars] = 100.0f;
            break;
        }
    }
    state->m_cars[state->m_numCars] = (int)car;
    state->m_numCars++;
}

// FUNCTION: 0x0017da40
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit)
{
    if (BreakerFindCar(state, (int)car) != -1)
        return;
    state->m_hit[state->m_numCars] = hit;
    state->m_cars[state->m_numCars] = (int)car;
    state->m_ids[state->m_numCars] = g_breakerIdBase[*(unsigned char *)(obj + 0x176)];
    state->m_numCars++;
}

// FUNCTION: 0x0017dab0
void BreakerHit(char *player, char *car, CBreakerState *state)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == (int)car) {
            if (i == -1)
                return;
            int side;
            if (player)
                side = *(char *)(*(char **)(player + 0x13f4) + 0x19bc);
            else
                side = *(char *)(car + 0x218);
            state->m_hit[i] = true;
            float *t = &state->m_times[0][side * 0x42 + i];
            if (*t < 0.1f)
                *t = 0.1f;
            return;
        }
    }
}

// FUNCTION: 0x0017db20 ?BreakerSlotShare@@YGHPAUCBreakerState@@H@Z (NONMATCHING structure/stack slot and loop match; differs in total/pointer register roles (ebx/ebp swapped), (slot==0) lowered via neg/sbb vs xor/cmp-mem/sete, 0.1 constant load order; tried: 2D vs flat index, pointer vs index walk, local for slot==0, volatile slot, decl order)
int __stdcall BreakerSlotShare(CBreakerState *state, volatile int slot)
{
    const int *p = state->m_cars;
    int total = 0;
    int i = 0;
    if (state->m_numCars != 0) {
        do {
            int id = BreakerId(state, *p);
            if (id > 0) {
                bool add = true;
                if (BreakerFlag4F8(state)) {
                    float frac = 0.0f;
                    const float *t = &((float *)state->m_times)[slot * 0x42 + i];
                    if (!(*t > 0.0f)) {
                        add = false;
                    } else {
                        int sw = slot == 0;
                        if (*t >= 0.1f)
                            frac = *t / (((float *)state->m_times)[sw * 0x42 + i] + *t);
                        id = (int)((float)id * frac);
                    }
                }
                if (add)
                    total += id;
            }
            i++;
            p++;
        } while (i < state->m_numCars);
    }
    return total;
}

// FUNCTION: 0x0017dbe0 ?AwardTotal@CBreakerState@@QAEHH@Z (NONMATCHING only the order of the three addss blocks (original lays out case 3, 2, 1; compiler gives 1, 2, 3); tried: switch with case orders 1-2-3/3-2-1/2-3-1/3-1-2/2-1-3, default label, if-chain, for loop, unsigned/int count)
int CBreakerState::AwardTotal(int slot)
{
    float total = 0.0f;
    int n = m_numAwards[slot];
    if (n > 0) {
        const int *p = m_awards[slot];
        do {
            switch (*p) {
            case 1: total += 5000.0f; break;
            case 2: total += 10000.0f; break;
            case 3: total += 20000.0f; break;
            }
            p++;
            n--;
        } while (n != 0);
    }
    return (int)total;
}

// FUNCTION: 0x0017dc40
int BreakerKind(unsigned char a, unsigned char b, const CBreakerState *state)
{
    if (a & 1)
        return 4;
    if (state->m_4fa) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}

// FUNCTION: 0x0017dca0
int BreakerScale(int a, int mode, int b)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// FUNCTION: 0x0017dcf0
void CBreakerState::AddAward(int slot, int kind)
{
    if (m_numAwards[slot] < 5) {
        m_awards[slot][m_numAwards[slot]] = kind;
        m_numAwards[slot]++;
    }
}

// FUNCTION: 0x0017dd20 ?Func_17DD20@CBreakerState@@QAEXPADMM0@Z (NONMATCHING convention/ret 0xC and structure agree; float register allocation differs: game keeps 1.0f in XMM5 and loads T1[ib],T0[ib] first, ours puts 1.0f in XMM1 and reassociates the first mul chain; tried: local load order x3/x4 swap, CONV_STACK(other))
void CBreakerState::Func_17DD20(char *car, float a, float b, char *other)
{
    CONV_STACK(other);
    int ia = BreakerFindCar(this, (int)car);
    int ib = BreakerFindCar(this, (int)other);
    float x3 = m_times[0][ib];
    float x4 = m_times[1][ib];
    float x1 = m_times[0][ia];
    float x2 = m_times[1][ia];
    float rb = 1.0f / (x4 + x3);
    m_times[1][ia] = rb * x4 * a + x2;
    float ra = 1.0f / (x2 + x1);
    m_times[0][ia] = rb * x3 * a + x1;
    m_times[1][ib] = ra * x2 * b + x4;
    m_times[0][ib] = ra * x1 * b + x3;
    if (m_times[0][ia] > 0.0f && 0.1f > m_times[0][ia])
        m_times[0][ia] = 0.1f;
    if (m_times[1][ia] > 0.0f && 0.1f > m_times[1][ia])
        m_times[1][ia] = 0.1f;
    if (m_times[0][ib] > 0.0f && 0.1f > m_times[0][ib])
        m_times[0][ib] = 0.1f;
    if (m_times[1][ib] > 0.0f && 0.1f > m_times[1][ib])
        m_times[1][ib] = 0.1f;
}

// FUNCTION: 0x0017deb0
unsigned char BreakerPlayedCount(CBreakerState *state, int slot)
{
    unsigned char n = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_times[slot][i] > 0.0f)
            n++;
    }
    if (n > 0)
        n--;
    return n;
}


static __forceinline int BreakerFindCarN(const CBreakerState *state, int car)
{
    int n = state->m_numCars;
    const int *p = state->m_cars;
    for (int i = 0; i < n; i++, p++) {
        if (*p == car)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0017df50 ?BreakerIdBody@@YAHPAUCBreakerState@@H@Z (NONMATCHING body and loop shape match; only the entry registers differ: ours state=ECX car=EAX, original state=EAX car=ECX. Named BreakerIdBody so that BreakerRefresh/BreakerSlotShare keep calling the harness stand-in BreakerId with the original convention; tried: for/while/pointer loops, hoisted n, swapped param order, inline find helper)
int BreakerIdBody(CBreakerState *state, int car)
{
    int i = BreakerFindCarN(state, car);
    if (i == -1)
        return 0;
    float f = *(float *)(*(char **)(car + 0xcc4) + 0x370);
    if (f < 0.1f)
        f = 0.1f;
    f = f * 1.69f;
    if (f > 1.0f)
        f = 1.0f;
    int v = (int)((float)state->m_ids[i] * f);
    if (v > 100000)
        v = 100000;
    int a = state->m_10;
    int b = state->m_14;
    a = (a << 16) + (a >> 16);
    a += b;
    state->m_10 = a;
    state->m_14 = a + b;
    float r = (float)(unsigned)state->m_10 * g_breakerRandScale;
    r = r * -1.0f;
    r = r * -25.0f;
    return v - (int)(unsigned)r;
}

// FUNCTION: 0x0017e030 ?CrashBreakersLeft@@
// match_m25: the game's [esi+ebx+0x4f4] (slot as the SIB base) needs slot declared before state: in
// [a + b + K] VC makes the earlier-declared variable the base. The parameter order is otherwise invisible
// (slot=ESI, state is the only stack argument).
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    if (g_race.IsShowingReplay() && !BreakerFlags(state)[slot]) {
        int left;
        if (state->m_4fa) {
            left = *(int *)((char *)g_735524 + 0x3ac) - state->m_numCars;
            if (*((char *)g_raceState.racers[0] + 0x18fa))
                left++;
            if (*((char *)g_raceState.racers[1] + 0x18fa))
                left++;
        } else {
            left = *(int *)((char *)g_735524 + 0x3ac) - BreakerPlayedCount(state, slot);
        }
        if (left >= 0)
            return left;
    }
    return 0;
}

// FUNCTION: 0x0017e0c0
void BreakerRefresh(CBreakerState *state)
{
    for (int i = 0; i < 0x42; i++) {
        if (state->m_cars[i])
            state->m_ids[i] = BreakerId(state, state->m_cars[i]);
    }
    state->m_4a8 = false;
}
