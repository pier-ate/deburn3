// The pickups on the road in crash mode (boost, cash bonuses, heartbreaker, score multipliers, crashbreaker, steal): the
// test whether a car drives through one, with its award (CEnvSlot), and the drawing of a flat image that faces the camera
// (CModelFx1).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "fx/fxtypes.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/intersection.h"
#include "core/maths.h"
#include "render/water.h"
#include "debug/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/netsnapshot.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "gamemodes/offlinemodes.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krEnvSlotRange     = 15.0f;
const float krEnvSlotSeconds   = 30.0f;
const float krEnvRadiusB       = 2.5f;
const float krEnvRadiusC       = 2.7f;
const float krEnvRadiusA       = 1.3f;
const float krModelFxHalfWidth = 1.4f;
const float krModelFxAlpha     = 0.078125f;                             // 10 / 128
const float krModelFxHeight    = 1.2f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants477(float r) { return r * krModelFxHeight + r * krHalfFrame; }

// FUNCTION: 0x0017c0f0
void NetSendCrashBreakerPickup(CNetSession *s)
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
void NetSendScoreStealer(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9b) = true;
        }
    }
}

// What CEnvSlot::Update reads.
struct SEnvPoint                        // the slot's target: a position and a kind byte
{
    CVec4         pos;                  // +0x00
    unsigned char kind;                 // +0x10
};
struct SEnvMode                         // g_session+0x1B8: the game-mode rules, slots 16 / 39 / 40
{
    virtual void Construct() = 0; virtual void Prepare() = 0; virtual void Update() = 0; virtual void UpdateCameras() = 0;
    virtual void Release() = 0; virtual void Destruct() = 0; virtual void StartLoadingTrack() = 0; virtual void V07() = 0;
    virtual void HasStageFinished() = 0; virtual void StartReplay() = 0; virtual void GetHUDType() = 0; virtual void GetRacePositionType() = 0;
    virtual void GetResultsPageType() = 0; virtual void GetTitleType() = 0; virtual void GetAIMode() = 0; virtual void GetCheckpointMarkerFlags() = 0;
    virtual int  GetScoreModeFlags() = 0;             // +0x40 scoring flags
    virtual void GetResultsPageString() = 0; virtual void OnCrashStart() = 0; virtual void OnPreCrashReset() = 0; virtual void OnPostCrashReset() = 0;
    virtual void OnNonFatalCollision() = 0; virtual void OnPropHit() = 0; virtual void OnTakedown() = 0; virtual void OnBoostStart() = 0;
    virtual void OnRaceCarCollision() = 0; virtual void OnRaceCarStartNewLap() = 0; virtual void OnWorldPrepared() = 0; virtual void UpdateLoading() = 0;
    virtual void OnPlayerCarDeath() = 0; virtual void OnNetworkCarDeath() = 0; virtual void OnRaceCarFinished() = 0; virtual void OnGameOwnerChanged() = 0;
    virtual void ClearUpCrash() = 0; virtual void PlayerCarShouldResetAtFrontOfPack() = 0; virtual void CarsBecomeFragileAfterBeingSlammed() = 0; virtual void GetOfflineGameModeType() = 0;
    virtual void GetOnlineGameModeType() = 0; virtual void IsTurnBased() = 0;
    virtual bool IsCooperative() = 0;             // +0x9C
    virtual bool IsCrashBattle() = 0;             // +0xA0
};
struct SEnvCar                          // the slot car's vtable (slots 2 and 8)
{
    virtual void V00() = 0; virtual void V01() = 0;
    virtual void V02(int a, int b) = 0; // +0x08 (ret 8)
    virtual void V03() = 0; virtual void V04() = 0; virtual void V05() = 0; virtual void V06() = 0;
    virtual void V07() = 0;
    virtual void V08(int a) = 0;        // +0x20 (ret 4)
};

// The award of a pickup: a score event (`level`) in the racer's combo (racer+0x11F4), unless one with a higher number is there
// (0x17C3C8 / 0x17C409, repeated in every case of CEnvSlot::Update).
#define ENV_AWARD(racerExpr, level)                                                                 \
    {                                                                                               \
        char *r2 = (racerExpr) + 0x11f4;                                                            \
        if (!g_game.IsCrashMode() && *(int *)(r2 + 0x130) > (level)) {                          \
            SEnvMode *mode = *(SEnvMode **)((char *)g_session + 0x1b8);                             \
            if (mode->GetScoreModeFlags())                                                                        \
                *(int *)(r2 + 0x134) = Max(0, *(int *)(r2 + 0x134));                                \
        } else {                                                                                    \
            *(bool *)(r2 + 0x11) = true;                                                            \
            SEnvMode *mode = *(SEnvMode **)((char *)g_session + 0x1b8);                             \
            mode->GetScoreModeFlags();                                                                            \
            *(int *)(r2 + 0x130) = (level);                                                         \
            *(int *)(r2 + 0x134) = Max(0, *(int *)(r2 + 0x134));                                    \
            *(int *)(r2 + 0x138) = *(int *)(*(char **)(r2 + 0x148) + 0x10dc);                       \
            *(bool *)(r2 + 0x10) = true;                                                            \
        }                                                                                           \
    }

// FUNCTION: 0x0017c170 ?Update@CEnvSlot@@QAEXM@Z
// Per racer: while the slot is idle and the racer's car is within 15 units of the slot's point, tests the
// car's box against a sphere around the point (transformed into the car's frame); on a touch it arms the
// slot (m_taken/m_09, racer index in m_takenBy, a 0x1D record in the racer's effects) and awards by the point's
// kind (0 boost, 1..3 cash bonus, 4 HBreak, 5/6 multi, 7 CBreak, 8 steal). While armed it only keeps
// the racer's flag 0x4AC4 set for 30 units of time.
void CEnvSlot::Update(float time)
{
    // ONLY-MATCHING: i and cur always hold the same racer index, i in memory and cur in a register; the memset is `i = 0`.
    int i;
    memset(&i, 0, sizeof(i));
    int cur = i;
    if (g_raceState.numRacers > 0) do {
        char *car = (char *)g_slotCars[cur].car;
        if (!m_taken) {
            CVec4 sphere;
            CVec4 carPos = (*(CMatrix **)(car + 0x204))->row[3];
            CVec4 delta;
            delta.v = _mm_sub_ps(carPos.v, ((SEnvPoint *)m_rec)->pos.v);   // m_rec must be read again at every use
            // CVec4::Length written out
            __m128 sq = _mm_mul_ps(delta.v, delta.v);
            __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
            __m128 len = _mm_add_ss(sq, yzwx);
            __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
            CVec4 lenV;
            lenV.v = _mm_add_ss(len, zwxy);
            lenV.v = _mm_sqrt_ss(lenV.v);
            float dist;
            _mm_store_ss(&dist, lenV.v);
            if (krEnvSlotRange > dist) {
                CMatrix *cm = *(CMatrix **)(car + 0x204);
                CAabb box;
                box.a.v = ((CVec4 *)(car + 0x1d0))->v;
                box.b.v = ((CVec4 *)(car + 0x1e0))->v;
                CMatrix mat;
                const CVec4 *src = cm->row;
                mat.row[0].v = src[0].v;
                mat.row[1].v = src[1].v;
                mat.row[2].v = src[2].v;
                mat.row[3].v = src[3].v;
                NormaliseLook(&mat);
                // depth 0 must stay for this call alone: the game calls TransformPoint, but expands the copy of its result
#pragma inline_depth(0)
                // One full expression: the returned temporary must outlive the three copies.
                const CVec4 *centre;
                centre = &TransformPoint(mat, ((SEnvPoint *)m_rec)->pos),
                    sphere.x = centre->x, sphere.y = centre->y, sphere.z = centre->z;
#pragma inline_depth()
                if ((int)((SEnvPoint *)m_rec)->kind == 4)
                    sphere.w = krEnvRadiusA;
                else if (!(g_session && (void *)g_session == (void *)&g_game.crashSetup2P) && !g_onlineStage)
                    sphere.w = krEnvRadiusB;
                else
                    sphere.w = krEnvRadiusC;
                if (SphereBoxClass(&sphere, &box)) {
                    SEnvMode *mode = *(SEnvMode **)((char *)g_session + 0x1b8);
                    bool flagA = mode->IsCrashBattle();
                    bool flagB = mode->IsCooperative();
                    m_taken = 1;
                    m_09 = 1;
                    m_takenBy = (char)i;
                    char *thing = *(char **)(*(char **)(car + 0x13f4) + 0x1348);
                    if (thing) {
                        CFxRecord *rec = ((CFxSlot *)thing)->NewRecord();
                        rec->a = 0;
                        rec->b = 0x1d;
                        rec->c = 0;
                        rec->d = 0.0f;
                    }
                    *(float *)&m_takenTime = time;
                    switch (((SEnvPoint *)m_rec)->kind) {
                    case 0: {
                        char *racer = *(char **)(car + 0x13f4);
                        CBoostBar *bar = (CBoostBar *)(racer + 0x119c);
                        *(bool *)((char *)bar + 0x50) = true;
                        bar->Add(*(float *)((char *)bar + 0x34));
                        ENV_AWARD(*(char **)(car + 0x13f4), 200);
                        break;
                    }
                    case 7:
                        if (g_raceState.racers[i]->progress.kind == 0) {
                            int other;
                            if (flagA) {
                                other = (i == 0);
                                NetSendCrashBreakerPickup(&g_netSession);
                            } else {
                                other = i;
                            }
                            if (g_raceState.racers[other]->progress.kind == 0) {
                                SEnvCar *oc = (SEnvCar *)g_slotCars[other].car;
                                CrashStartCall(g_crashActionDirector, g_slotCars[other].car, other, 0, 0);
                                oc->V02(other, 0);
                                oc->V08(1);
                                *(float *)((char *)oc + 0x3a74) = g_worldTime;
                            }
                        }
                        g_sfx.PlayCBreak();
                        break;
                    case 1:
                        g_breakerState.AddAward(i, 1);
                        ENV_AWARD(*(char **)(car + 0x13f4), 201);
                        g_sfx.PlayCashBonus();
                        break;
                    case 2:
                        g_breakerState.AddAward(i, 2);
                        ENV_AWARD(*(char **)(car + 0x13f4), 202);
                        g_sfx.PlayCashBonus();
                        break;
                    case 3:
                        g_breakerState.AddAward(i, 3);
                        ENV_AWARD(*(char **)(car + 0x13f4), 203);
                        g_sfx.PlayCashBonus();
                        break;
                    case 4:
                        *((char *)&g_breakerState + 0x4a9 + i * 3) = 1;
                        ENV_AWARD(*(char **)(car + 0x13f4), 204);
                        if (flagB) {
                            int other = (i == 0);
                            // ONLY-MATCHING: the test has no effect, the value is the car
                            char *oc = ((char *)g_slotCars[other].car) ? ((char *)g_slotCars[other].car) : 0;
                            *((char *)&g_breakerState + 0x4a9 + other * 3) = 1;
                            ENV_AWARD(*(char **)(oc + 0x13f4), 204);
                        }
                        g_sfx.PlayHBreak();
                        break;
                    case 5:
                        *((char *)&g_breakerState + 0x4aa + i * 3) = 1;
                        ENV_AWARD(*(char **)(car + 0x13f4), 205);
                        g_sfx.PlayMulti();
                        break;
                    case 6:
                        *((char *)&g_breakerState + 0x4ab + i * 3) = 1;
                        ENV_AWARD(*(char **)(car + 0x13f4), 206);
                        g_sfx.PlayMulti();
                        break;
                    case 8:
                        if (*(unsigned char *)(car + 0x215) == 3)
                            return;
                        *((char *)&g_breakerState + 0x4fb) = 1;
                        if (g_onlineStage) {
                            ENV_AWARD(*(char **)(car + 0x13f4), 208);
                            g_sfx.PlaySteal();
                            NetSendScoreStealer(&g_netSession);
                        }
                        break;
                    }
                }
            }
        } else {
            SEnvPoint *pt = (SEnvPoint *)m_rec;
            if (g_raceState.racers[cur]->progress.kind == 0 && cur == m_takenBy && pt->kind == 0) {
                if (krEnvSlotSeconds > time - *(float *)&m_takenTime)
                    *(bool *)(car + 0x4ac4) = true;
                else
                    *(bool *)(car + 0x4ac4) = false;
            }
        }
        cur = i + 1;
        *(MATCH_VOLATILE int *)&i = cur;    // ONLY-MATCHING: volatile, keeps i in memory
    } while (cur < g_raceState.numRacers);
}
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodelset.h"
#include <xtl.h>

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
extern float g_debugQuadAlpha;          // 0x004A1D34
#include "core/vec4init.h"
extern SVec4Init g_fxModelExtentData;  // 0x00415EC0 (half extents of the box)
#define g_fxModelExtent ((CVec4 &)g_fxModelExtentData)
extern SVec4Init g_fxModelColourData;  // 0x00415EF0 (vertex colour, set through CRGBA::Set)
#define g_fxModelColour ((CVec4 &)g_fxModelColourData)
// A texture coordinate pair; the game copies whole pairs (two integer moves), not the floats.
struct SModelFxUV { float u, v; };
struct SModelFxUVInit : SModelFxUV { SModelFxUVInit(float au, float av) { u = au; v = av; } };     // must stay: it decides where the objects lie in memory
extern SModelFxUVInit g_fxModelUV[3];   // 0x00415ED0 (u, v of the lo and left/right corners)
extern SModelFxUVInit g_fxModelUV2;     // 0x004A3ED0

struct SModelFxVert                     // 0x20 bytes
{
    float x, y, z, pad0;
    SModelFxUV uv;                      // +0x10
    CRGBA colour;                       // +0x18
    int   pad1;
};

// The effect object: +0x00 position, +0x08 disabled flag, +0x0C texture.
struct SModelFxData { const CVec4 *m_pos; int m_04; bool m_disabled; char m_09[3]; void *m_texture; };

// FUNCTION: 0x0017cbb0 ?Update@CModelFx1@@QAEXH@Z
// Draws the image as two triangles: 1.4 up and down from the object's position, and 1.4 to each side along the right vector
// of the player's camera. The matrix must be assigned, not initialised, and its row taken by reference.
void CModelFx1::Update(int player)
{
    SModelFxData *fx = (SModelFxData *)this;
    if (fx->m_disabled || !fx->m_pos)
        return;
    CVec4 centre;
    centre.v = fx->m_pos->v;
    CQuatPos *qp = (CQuatPos *)((char *)&g_playerFlows[player] + 0x270);
    CMatrix m;
    m = qp->ToMatrix();
    const CVec4 &right = m.row[0];
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModelColour);
    CVec4 hi, lo, left, rgt;
    hi.v = _mm_add_ps(centre.v, g_fxModelExtent.v);
    lo.v = _mm_sub_ps(centre.v, g_fxModelExtent.v);
    CVec4 off;                          // must stay one vector, worked out twice
    off = right * krModelFxHalfWidth;
    left = Vec4Sub(centre, off);
    off = right * krModelFxHalfWidth;
    rgt = Vec4Add(centre, off);
    v[0].x = hi.x; v[0].y = hi.y; v[0].z = hi.z; v[0].uv = g_fxModelUV2;
    v[1].x = left.x; v[1].y = left.y; v[1].z = left.z; v[1].uv = g_fxModelUV[2];
    v[2].x = lo.x; v[2].y = lo.y; v[2].z = lo.z; v[2].uv = g_fxModelUV[0];
    v[3].x = hi.x; v[3].y = hi.y; v[3].z = hi.z; v[3].uv = g_fxModelUV2;
    v[4].x = lo.x; v[4].y = lo.y; v[4].z = lo.z; v[4].uv = g_fxModelUV[0];
    v[5].x = rgt.x; v[5].y = rgt.y; v[5].z = rgt.z; v[5].uv = g_fxModelUV[1];
    BeginDebugDraw();
    g_debugQuadAlpha = krModelFxAlpha;
    RwXbSetRenderState(0x3D, 0x13);
    BindDrawTexture(fx->m_texture);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}
SVec4Init g_fxModelExtentData(0.0f, 1.4f, 0.0f, 0.0f);   // 0x00415EC0
SModelFxUVInit g_fxModelUV[3] = {                        // 0x00415ED0
    SModelFxUVInit(1.0f, 1.0f), SModelFxUVInit(0.0f, 1.0f), SModelFxUVInit(1.0f, 0.0f),
};
SVec4Init g_fxModelColourData(0.6f, 0.6f, 0.6f, 1.0f);   // 0x00415EF0
SModelFxUVInit g_fxModelUV2(0.0f, 0.0f);                 // 0x004A3ED0
