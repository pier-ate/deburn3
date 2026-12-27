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
#include "core/rdataconst.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "score/combo.h"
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
        CNetPlayer *p = s->m_players[i];
        if (p) {
            p->m_eventSendsLeft = 5;
            p->m_eventCrashBreaker = true;
        }
    }
}

// FUNCTION: 0x0017c130
void NetSendScoreStealer(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        CNetPlayer *p = s->m_players[i];
        if (p) {
            p->m_eventSendsLeft = 5;
            p->m_eventScoreStealer = true;
        }
    }
}

// What CEnvSlot::Update reads.
struct SEnvMode                         // the session's mode: the game-mode rules, slots 16 / 39 / 40
{
    virtual void Construct() = 0; virtual void Prepare() = 0; virtual void Update() = 0; virtual void UpdateCameras() = 0;
    virtual void Release() = 0; virtual void Destruct() = 0; virtual void StartLoadingTrack() = 0; virtual void OnQuit() = 0;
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
struct SEnvCar                          // the slot car's vtable (slots 2 and 8; names as in vehicle/playercar.h)
{
    virtual void Update() = 0; virtual void Release() = 0;
    virtual void StartCrashing(int a, int b) = 0;   // +0x08 (ret 8)
    virtual void StopCrashing() = 0; virtual void PreStep() = 0; virtual void V05() = 0; virtual void SetInput() = 0;
    virtual void SetUpCollisionBools() = 0;
    virtual void DoCrashBreaker(int a) = 0;         // +0x20 (ret 4)
};

// The award of a pickup: a score event (`level`) in the racer's combo (racer+0x11F4), unless one with a higher number is there
// (0x17C3C8 / 0x17C409, repeated in every case of CEnvSlot::Update). It is CScoreCombo::Post without a value.
#define SESSION_MODE() ((SEnvMode *)((CStageBase *)g_session)->mode)
#define ENV_AWARD(racer, level)                                                                     \
    {                                                                                               \
        CScoreCombo *combo = (CScoreCombo *)((char *)(racer) + 0x11f4);                             \
        if (!g_game.IsCrashMode() && combo->m_award > (level)) {                                    \
            SEnvMode *mode = SESSION_MODE();                                                        \
            if (mode->GetScoreModeFlags())                                                          \
                combo->m_awardValue = Max(0, combo->m_awardValue);                                  \
        } else {                                                                                    \
            (&combo->m_showAward)[1] = true;    /* +0x11: posted by force */                        \
            SEnvMode *mode = SESSION_MODE();                                                        \
            mode->GetScoreModeFlags();                                                              \
            combo->m_award = (level);                                                               \
            combo->m_awardValue = Max(0, combo->m_awardValue);                                      \
            *(int *)&combo->m_awardTime = *(int *)&combo->m_racer->progress.time;                   \
            combo->m_showAward = true;                                                              \
        }                                                                                           \
    }

// FUNCTION: 0x0017c170 ?Update@CEnvSlot@@QAEXM@Z
// Per racer: while the slot is idle and the racer's car is within 15 units of the slot's point, tests the
// car's box against a sphere around the point (transformed into the car's frame); on a touch it arms the
// slot (m_taken/m_09, racer index in m_takenBy, a 0x1D record in the racer's effects) and awards by the point's
// kind. While armed it only keeps the car's m_autoBoost set for 30 units of time.
void CEnvSlot::Update(float time)
{
    // ONLY-MATCHING: i and cur always hold the same racer index, i in memory and cur in a register; the memset is `i = 0`.
    int i;
    memset(&i, 0, sizeof(i));
    int cur = i;
    if (g_raceState.numRacers > 0) do {
        SFxCar *car = (SFxCar *)g_slotCars[cur].car;
        if (!m_taken) {
            CVec4 sphere;
            CVec4 carPos = car->m_matrix->row[3];
            CVec4 delta;
            delta.v = _mm_sub_ps(carPos.v, m_rec->pos.v);  // m_rec must be read again at every use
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
                CMatrix *cm = car->m_matrix;
                CAabb box;
                box.a.v = car->m_boxMax.v;
                box.b.v = car->m_boxMin.v;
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
                centre = &TransformPoint(mat, m_rec->pos),
                    sphere.x = centre->x, sphere.y = centre->y, sphere.z = centre->z;
#pragma inline_depth()
                if ((int)m_rec->kind == PICKUP_HEARTBREAKER)
                    sphere.w = krEnvRadiusA;
                else if (!(g_session && (void *)g_session == (void *)&g_game.crashSetup2P) && !g_onlineStage)
                    sphere.w = krEnvRadiusB;
                else
                    sphere.w = krEnvRadiusC;
                if (SphereBoxClass(&sphere, &box)) {
                    SEnvMode *mode = SESSION_MODE();
                    bool battle = mode->IsCrashBattle();
                    bool cooperative = mode->IsCooperative();
                    m_taken = 1;
                    m_09 = 1;
                    m_takenBy = (char)i;
                    CFxSlot *recorder = *(CFxSlot **)((char *)car->m_racer + 0x1348);     // the racer's crash recorder
                    if (recorder) {
                        CFxRecord *rec = recorder->NewRecord();
                        rec->a = 0;
                        rec->b = 0x1d;
                        rec->c = 0;
                        rec->d = 0.0f;
                    }
                    m_takenTime = time;
                    switch (m_rec->kind) {
                    case PICKUP_BOOST: {
                        CRacer *racer = car->m_racer;
                        CBoostBar *bar = &racer->progress.boostBar;
                        bar->m_full = true;
                        bar->Add(bar->m_size);
                        ENV_AWARD(car->m_racer, 200);
                        break;
                    }
                    case PICKUP_CRASHBREAKER:
                        if (g_raceState.racers[i]->progress.kind == 0) {
                            int other;
                            if (battle) {
                                other = (i == 0);
                                NetSendCrashBreakerPickup(&g_netSession);
                            } else {
                                other = i;
                            }
                            if (g_raceState.racers[other]->progress.kind == 0) {
                                SEnvCar *oc = (SEnvCar *)g_slotCars[other].car;
                                CrashStartCall(g_crashActionDirector, g_slotCars[other].car, other, 0, 0);
                                oc->StartCrashing(other, 0);
                                oc->DoCrashBreaker(1);
                                ((SFxCar *)oc)->m_lastBoost = g_worldTime;
                            }
                        }
                        g_sfx.PlayCBreak();
                        break;
                    case PICKUP_CASH_1:
                        g_breakerState.AddAward(i, 1);
                        ENV_AWARD(car->m_racer, 201);
                        g_sfx.PlayCashBonus();
                        break;
                    case PICKUP_CASH_2:
                        g_breakerState.AddAward(i, 2);
                        ENV_AWARD(car->m_racer, 202);
                        g_sfx.PlayCashBonus();
                        break;
                    case PICKUP_CASH_3:
                        g_breakerState.AddAward(i, 3);
                        ENV_AWARD(car->m_racer, 203);
                        g_sfx.PlayCashBonus();
                        break;
                    case PICKUP_HEARTBREAKER:
                        g_breakerState.m_multiplierPickups[i][MULTIPLIER_HEARTBREAKER] = 1;
                        ENV_AWARD(car->m_racer, 204);
                        if (cooperative) {
                            int other = (i == 0);
                            // ONLY-MATCHING: the test has no effect, the value is the car
                            SFxCar *oc = ((SFxCar *)g_slotCars[other].car) ? ((SFxCar *)g_slotCars[other].car) : 0;
                            g_breakerState.m_multiplierPickups[other][MULTIPLIER_HEARTBREAKER] = 1;
                            ENV_AWARD(oc->m_racer, 204);
                        }
                        g_sfx.PlayHBreak();
                        break;
                    case PICKUP_MULTIPLIER_1:
                        g_breakerState.m_multiplierPickups[i][MULTIPLIER_1] = 1;
                        ENV_AWARD(car->m_racer, 205);
                        g_sfx.PlayMulti();
                        break;
                    case PICKUP_MULTIPLIER_2:
                        g_breakerState.m_multiplierPickups[i][MULTIPLIER_2] = 1;
                        ENV_AWARD(car->m_racer, 206);
                        g_sfx.PlayMulti();
                        break;
                    case PICKUP_STEAL:
                        if ((unsigned char)car->m_driverKind == 3)
                            return;
                        g_breakerState.m_scoreStealer = 1;
                        if (g_onlineStage) {
                            ENV_AWARD(car->m_racer, 208);
                            g_sfx.PlaySteal();
                            NetSendScoreStealer(&g_netSession);
                        }
                        break;
                    }
                }
            }
        } else {
            SEnvPoint *pt = m_rec;
            if (g_raceState.racers[cur]->progress.kind == 0 && cur == m_takenBy && pt->kind == PICKUP_BOOST) {
                if (krEnvSlotSeconds > time - m_takenTime)
                    car->m_autoBoost = true;
                else
                    car->m_autoBoost = false;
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
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}
SVec4Init g_fxModelExtentData(0.0f, 1.4f, 0.0f, 0.0f);   // 0x00415EC0
SModelFxUVInit g_fxModelUV[3] = {                        // 0x00415ED0
    SModelFxUVInit(1.0f, 1.0f), SModelFxUVInit(0.0f, 1.0f), SModelFxUVInit(1.0f, 0.0f),
};
SVec4Init g_fxModelColourData(0.6f, 0.6f, 0.6f, 1.0f);   // 0x00415EF0
SModelFxUVInit g_fxModelUV2(0.0f, 0.0f);                 // 0x004A3ED0
