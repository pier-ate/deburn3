// CCarViewer (vtable 0x3A9154). Despite its name this is the developers' car viewer: a camera that the pad turns round one car,
// whose wheels it spins and whose parts it swings and damages. include/app/boottask.h describes the class.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/defs.h"
#include "core/maths.h"
#include "game/input.h"
#include "core/rdataconst.h"
#include "app/boottask.h"
#include "frontend/online/lobbypage.h"
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "physics/physicsdebug.h"
#include "cg1/viewcamera.h"
#include "rw/rwcore.h"
#include "physics/partfx.h"
#include "traffic/carview.h"
#include "gamemodes/memorytable.h"

// The file's own constants, in the game's order.
const float krBootStartHeight = 5.0f;
const float krBootStartSpin   = 40.0f;
const float krBootStartTurn   = 0.0f;
const float krBootTurnRate    = 2.5f;
const float krBootZoomRate    = 0.05f;
const float krBootMinHeight   = 0.5f;
const float krBootMaxHeight   = 200.0f;
const float krBootDeadZone    = 0.3f;
const float krBootSpinRate    = 10.0f;
const float krBootWheelRate   = 6.0f;
const float krBootAxisLimit   = 0.5f;
const float krBootValue30     = 0.3f;
const float krBootLengthScale = 1.6f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants2(float r) { return r * krBootValue30; }

// The active online player's pad.
static __forceinline CPad *ActiveOnlinePad()
{
    return (CPad *)&g_onlinePlayers[g_onlineActivePlayer];
}

// The viewer's questions to the pad. The number in a name is the pad's input (CPad::Value). "Latch" ones are true only in
// the frame in which the input is pressed; `obj` is the task, which keeps the "is held" flags.

// FUNCTION: 0x00011FB0
bool OnlinePadAxis14Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x24C;
    float v = pad->Value(14);
    if (Abs(v) < krBootDeadZone) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x00012040
bool OnlinePadAxis1Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x230;
    float v = pad->Value(1);
    if (Abs(v) < krBootDeadZone) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x000120D0
bool OnlinePadAxis15Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x231;
    float v = pad->Value(15);
    if (Abs(v) < krBootDeadZone) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x00012170
bool OnlinePadAxis12Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x232;
    float v = pad->Value(12);
    if (Abs(v) < krBootDeadZone) {
        if (latch)
            *latch = 0;
        return false;
    }
    if (latch) {
        if (*latch)
            return false;
        *latch = 1;
    }
    return true;
}

// FUNCTION: 0x00012200
bool OnlinePadAxis0Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(0);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012280
bool OnlinePadAxis21Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(21);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012300
bool OnlinePadAxis20Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(20);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012380
bool OnlinePadAxis19Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(19);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012400
bool OnlinePadAxis16Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(16);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012480
bool OnlinePadAxis18Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(18);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012500
bool OnlinePadAxis17Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(17);
    if (Abs(v) < krBootDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012580
float OnlinePadValue26()
{
    CPad *pad = ActiveOnlinePad();
    return pad->Value(26);
}

// FUNCTION: 0x000125E0
float OnlinePadClamped24()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(24);
    if (Abs(v) < krBootDeadZone)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x000126A0
float OnlinePadClamped25()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(25);
    if (Abs(v) < krBootDeadZone)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x00012760
void CCarViewer::Reset()
{
    mode = 0;
    owner = 0;
    reset = true;
    m_sub.Init();
    m_step = 1;
}

// The task's own fields. m_cameraPitch / m_cameraYaw are the camera's angles, m_cameraDistance its distance, m_wheelSpin the turning of the wheels.
struct SBootState
{
    char  m_pad000[0x220];
    float m_cameraPitch, m_cameraYaw, m_wheelSpin, m_cameraDistance;
    bool  m_debrisAButton, m_debrisBButton, m_232, m_paintButton, m_234;
    char  m_pad235[3];
    int   m_paint, m_needsSetup;
    float m_debrisStrength;
    int   m_step;                       // +0x244
    int   m_248;
    bool  m_24c, m_24d;
    char  m_pad24e[2];
    float m_partsOpen;                       // +0x250 fade level 0..1
    int   m_partsState;                  // +0x254 0 off, 1 fading in, 2 on, 3 fading out
    char  m_pad258[8];
    float m_260, m_264, m_268;
    char  m_pad26c[4];
    float m_270, m_274, m_278;
    char  m_pad27c[4];
    float m_280, m_284, m_288;
    char  m_pad28c[4];
    float m_290;
    int   m_294;
    char  m_pad298[0x320 - 0x298];
    float m_partAngle[6];
};

// FUNCTION: 0x00012790
// Starts the viewer once the mode has settled. The `return false` must stay the else arm.
bool CCarViewer::Start()
{
    SBootState *d = (SBootState *)this;
    switch (d->m_step) {
    case 1:
    case 0x18:
        if (g_memoryManager.m_modeHold <= 0) {
        if (g_memoryManager.mode != 1)
            g_memoryManager.mode = 1;
        d->m_step = 2;
        g_raceViewReset = false;
        g_raceViewFlag = false;
        if (g_bootKeepView == 0) {
            d->m_cameraPitch = g_k3A7950;
            d->m_cameraYaw = -135.0f;
        }
        d->m_wheelSpin = krBootStartTurn;
        d->m_cameraDistance = krBootStartHeight;
        d->m_paint = 0;
        d->m_needsSetup = 1;
        d->m_debrisStrength = 1.0f;
        d->m_248 = 2;
        d->m_260 = 1.0f;
        d->m_264 = 0.0f;
        d->m_268 = 0.0f;
        d->m_270 = 0.0f;
        d->m_274 = 1.0f;
        d->m_278 = 0.0f;
        d->m_280 = 0.0f;
        d->m_284 = 0.0f;
        d->m_288 = 1.0f;
        d->m_partsState = 0;
        d->m_partsOpen = 0.0f;
        d->m_294 = 0;
        d->m_290 = 0.0f;
        d->m_24d = false;
        d->m_24c = false;
        d->m_234 = false;
        } else return false;
    case 2:
        ((CTaskLink *)this)->CTaskLink::Start();
        d->m_debrisAButton = false;
        d->m_debrisBButton = false;
        d->m_232 = false;
        d->m_paintButton = false;
        d->m_234 = false;
        for (int i = 0; i < 6; i++)
            d->m_partAngle[i] = 0.0f;
        return true;
    default:
        return true;
    }
    return false;
}

// The parts of the racer that UpdateMovingParts uses: the car's model with an angle per moving part, and the angles in use.
struct SBootFadeSrc
{
    char        m_pad000[0xC];
    signed char m_count;                // +0x0C
    char        m_pad00d[0xAFC - 0xD];
    float       m_levels[1];            // +0xAFC
};
struct SBootFadeA
{
    char          m_pad000[0x40];
    SBootFadeSrc *m_src;                // +0x40
};
struct SBootFadeB
{
    char  m_pad000[0xF60];
    float m_out[1];                     // +0xF60
};

// FUNCTION: 0x00012930
// The pad's input 0 swings all moving parts of the car (probably doors, bonnet and boot) out within half a
// second, or back in. Not a fade of the screen: Update turns the parts by these angles.
void CCarViewer::UpdateMovingParts(SBootFadeA *a, SBootFadeB *b)
{
    SBootState *d = (SBootState *)this;
    SBootFadeSrc *src = a->m_src;
    if (OnlinePadAxis0Active()) {
        switch (d->m_partsState) {
        case 0:
            d->m_partsState = 1;
            break;
        case 2:
            d->m_partsState = 3;
            break;
        }
    }
    switch (d->m_partsState) {
    case 1:
        if (1.0f > d->m_partsOpen) {
            d->m_partsOpen += g_frameTime * 2.0f;
            d->m_partsOpen = ClampF(d->m_partsOpen, 0.0f, 1.0f);
        } else {
            d->m_partsState = 2;
        }
        break;
    case 3:
        if (d->m_partsOpen > 0.0f) {
            d->m_partsOpen -= g_frameTime * 2.0f;
            d->m_partsOpen = ClampF(d->m_partsOpen, 0.0f, 1.0f);
        } else {
            d->m_partsState = 0;
        }
        break;
    }
    for (int i = 0; i < src->m_count; i++)
        b->m_out[i] = src->m_levels[i] * d->m_partsOpen;
}

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

static inline CVec4 &BtVecAt(void *base, int off) { return *(CVec4 *)((char *)base + off); }
static inline float &BtFloatAt(void *base, int off) { return *(float *)((char *)base + off); }
static inline CMatrix &BtMatAt(void *base, int off) { return *(CMatrix *)((char *)base + off); }
static inline CVec4 BtSplat(float f)
{
    float t = f;
    CVec4 r;
    r.v = _mm_load1_ps(&t);
    return r;
}

#include "core/vec4init.h"
extern SVec4Init g_bootAxisYData;  // 0x003F7F80
#define g_bootAxisY ((CVec4 &)g_bootAxisYData)
extern SVec4Init g_bootAxisXData;  // 0x003F7F70
#define g_bootAxisX ((CVec4 &)g_bootAxisXData)

// 0x12FA40 (partdamage.cpp): starts one debris piece at `pos` in the direction `dir`.
void __stdcall ImpactVehicleDeform(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2);

// What Update reaches through the task's two link objects (+0x1B8 / +0x1BC): slot 2 / slot 4 of their vtables.
struct SBootModeView
{
    virtual void V0() = 0; virtual void V1() = 0;
    virtual void Update() = 0;
};
struct SBootOwnerView
{
    virtual void V0() = 0; virtual void V1() = 0; virtual void V2() = 0; virtual void V3() = 0;
    virtual void Stop() = 0;
};

// The input bits Update copies into the first racer (racer+0x68).
struct SBootPadBits
{
    char          pad00[0x68];
    unsigned char m_0 : 1, m_1 : 1, m_axis19 : 1, m_axis16 : 1, m_axis18 : 1, m_axis21 : 1, m_axis20 : 1, m_axis17 : 1;
};

// FUNCTION: 0x00012ac0 ?Update@CCarViewer@@UAEXXZ
// One frame of the car viewer. The pad turns the camera round the first racer's car (24, 25), zooms (27) and spins its
// wheels (23); 14 shows the drawing of the car's body, 1 and 15 send a debris piece at the car from the camera's side and from
// above (probably to see it take damage), 26 and 12 choose other parts and probably another paint, six more switch bits of the racer. 13 goes to the
// front end. `matrix` is racer + 0x10, `body` racer + 0x90.
// Must stay: one `pos` for both pieces, `matrix` set before `body`, `orient` as a copy, the loop that clears the six flags.
#define BtFloatAt(base, off) (*(float *)((char *)(base) + (off)))
#define BtVecAt(base, off) (*(CVec4 *)((char *)(base) + (off)))
#define BtMatAt(base, off) (*(CMatrix *)((char *)(base) + (off)))
void CCarViewer::Update()
{
    CVec4 pos;                          // the spawn point of both blocks (one variable, `dir` is one per block)
    SBootState *d = (SBootState *)this;
    if (mode)
        ((SBootModeView *)mode)->Update();
    if (owner)
        ((SBootOwnerView *)owner)->Stop();
    char *matrix = (char *)g_raceState.racers[0] + 0x10;
    char *list = *(char **)(*(char **)(matrix + 0x40) + 0x16c0);
    char *body = (char *)g_raceState.racers[0] + 0x90;
    if (list)
        *(char **)(body + 0x1024) = list + d->m_paint * 12;
    char *model = *(char **)(matrix + 0x40);
    if (d->m_needsSetup) {
        d->m_cameraDistance = (BtFloatAt(model, 0xe88) - BtFloatAt(model, 0xe98)) * krBootLengthScale;
        CChildGroup *sub = &m_sub;
        if (m_sub.Activate()) {
            BtFloatAt(this, 0x1e0) = krBootStartSpin;
            BtFloatAt(this, 0x1e4) = 0.0f;
            g_viewCamera.m_target = (CViewTarget *)sub;
            sub->m_40 = (int)&g_viewCamera;
        }
        d->m_needsSetup = 0;
    }
    ((CPartDyn *)(body + 0x300))->Update();
    d->m_cameraYaw += OnlinePadClamped24() * krBootTurnRate;
    d->m_cameraPitch += OnlinePadClamped25() * krBootTurnRate;
    float v = ActiveOnlinePad()->Value(27);
    d->m_cameraDistance -= v * krBootZoomRate;
    d->m_cameraDistance = ClampF(d->m_cameraDistance, krBootMinHeight, krBootMaxHeight);
    d->m_wheelSpin = ActiveOnlinePad()->Value(23) * krBootSpinRate;
    if (OnlinePadAxis14Latch((char *)this))
        d->m_24d = !d->m_24d;
    if (OnlinePadAxis1Latch((char *)this)) {
        CVec4 right;
        right.v = QuatRight(BtVecAt(this, 0x1f0)).v;
        CVec4 dir;
        pos = right * 3.0f;
        dir = right * -1.5f;
        dir.y = -0.5f;
        dir.Normalise();
        ImpactVehicleDeform((CCarDamageView *)body, 12, body + 0x300, *(CCarView **)((char *)&g_raceState.racerPool[0] + 0x2440),
                         (CCarDef *)matrix, *(CgsID *)&g_raceState.racerPool[0].progress.snapA, 2, 3, &pos, &dir,
                         d->m_debrisStrength * 30000.0f, 0);
        d->m_debrisAButton = true;
        if (d->m_debrisStrength == 1.0f)
            d->m_debrisStrength = 0.333f;
    }
    if (OnlinePadAxis15Latch((char *)this)) {
        CVec4 up;
        up.v = QuatUp(BtVecAt(this, 0x1f0)).v;
        CVec4 dir;
        pos = up * 2.0f;
        dir = up * -1.0f;
        ImpactVehicleDeform((CCarDamageView *)body, 12, body + 0x300, *(CCarView **)((char *)&g_raceState.racerPool[0] + 0x2440),
                         (CCarDef *)matrix, *(CgsID *)&g_raceState.racerPool[0].progress.snapA, 2, 3, &pos, &dir,
                         d->m_debrisStrength * 10000.0f, 0);
        d->m_debrisBButton = true;
        if (d->m_debrisStrength == 1.0f)
            d->m_debrisStrength = 0.333f;
    }
    if (*(char **)(*(char **)(matrix + 0x40) + 0x16c0)) {
        float sel = ActiveOnlinePad()->Value(26);
        if (sel > krBootAxisLimit) {
            if (!d->m_paintButton) {
                d->m_paint = Min(d->m_paint + 1, *(signed char *)(*(char **)(matrix + 0x40) + 0x16c8) - 1);
                d->m_paintButton = true;
            }
        } else if (-0.5f > OnlinePadValue26()) {
            if (!d->m_paintButton) {
                d->m_paint = Max(d->m_paint - 1, 0);
                d->m_paintButton = true;
            }
        } else {
            d->m_paintButton = false;
        }
    }
    UpdateMovingParts((SBootFadeA *)matrix, (SBootFadeB *)body);
    if (OnlinePadAxis19Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis19 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis19 = 0;
    if (OnlinePadAxis16Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis16 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis16 = 0;
    if (OnlinePadAxis18Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis18 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis18 = 0;
    if (OnlinePadAxis21Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis21 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis21 = 0;
    if (OnlinePadAxis20Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis20 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis20 = 0;
    if (OnlinePadAxis17Active())
        ((SBootPadBits *)g_raceState.racers[0])->m_axis17 = 1;
    else
        ((SBootPadBits *)g_raceState.racers[0])->m_axis17 = 0;
    {
        CMatrix *wheel = (CMatrix *)body;
        for (int i = 0; i < *(signed char *)(*(char **)(matrix + 0x40) + 0xd); i++) {
            float ang = (i & 1) ? d->m_wheelSpin : -d->m_wheelSpin;
            CMatrix rot;
            rot = CMatrix::Rotation(wheel[i].row[0], ang);
            CVec4 keep;
            keep.v = wheel[i].row[3].v;
            CMatrix turned = wheel[i] * rot;
            wheel[i] = turned;
            wheel[i].row[3] = keep;
            *(float *)(body + 0x4e8 + i * 4) = d->m_wheelSpin * krBootWheelRate;
        }
    }
    {
        CMatrix rot;
        rot = CMatrix::Rotation(g_bootAxisX, d->m_cameraPitch);
        CMatrix rotY;
        rotY = CMatrix::Rotation(g_bootAxisY, d->m_cameraYaw);
        CMatrix both = rot * rotY;
        CMatrix orient;
        orient = both;
        orient.GetQuat(BtVecAt(this, 0x1f0));
        BtVecAt(this, 0x200) = both.row[2] * -d->m_cameraDistance;
    }
    m_sub.Notify(g_frameTime);
    {
        CMatrix *part = (CMatrix *)(body + 0x180);
        for (int j = 0; j < *(signed char *)(*(char **)(matrix + 0x40) + 0xc); j++) {
            int idx = *(unsigned char *)(model + 0xadc + j);
            CVec4 axis;
            axis.v = BtVecAt(this, (idx + 0x26) * 16).v;
            CVec4 keep;
            keep.v = part[j].row[3].v;
            CMatrix rot;
            rot = CMatrix::Rotation(axis, d->m_partAngle[j] - ((float *)(body + 0xf60))[j]);
            part[j] *= rot;
            part[j].row[3] = keep;
            d->m_partAngle[j] = ((float *)(body + 0xf60))[j];
        }
    }
    if (OnlinePadAxis12Latch((char *)this)) {
        char *mdl = *(char **)(matrix + 0x40);
        if (*(char **)(mdl + 0x60)) {
            matrix[0x59]++;
            matrix[0x59] = (signed char)matrix[0x59] % *(unsigned char *)(*(char **)(mdl + 0x60) + 0x69);
        }
    }
    float stick = ActiveOnlinePad()->Value(13);
    if (!(Abs(stick) < 0.3f)) {
        if (d->m_248 != 2) {
            char *r = (char *)g_raceState.racers[0] + 0x90;
            r[0x101b] = 0;
            for (int k = 0; k < 6; k++)     // the part flags (SCarDamage::partFlags)
                r[0x101c + k] = 0;
        }
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
    }
}
#undef BtFloatAt
#undef BtVecAt
#undef BtMatAt

// A corner of a debug line. The empty constructor must stay: the game calls it for each of Render's 120 vertices.
struct SBtVertex
{
    float x, y, z;                      // +0x00
    float nx, ny, nz;                   // +0x0C
    CRGBA colour;                       // +0x18
    float pad1C;                        // +0x1C
    SBtVertex() {}
};

// ONLY-MATCHING: this call must stand in a function of its own; CLightVolume::Setup 0x3A740, which it reaches, depends on it.
static __forceinline void BtBeginFrame()
{
    g_world.BeginFrame();
}

// FUNCTION: 0x000134d0 ?Render@CCarViewer@@UAEXXZ
// Clears the screen, starts the first racer's camera and, when the task's draw flag (+0x24D) is set, draws the
// racer's debug overlay: through CPhysicsBody::DrawOverlay in mode 2, else 20 arrows (8 suspension axes + 12
// wheel axes) drawn as one line list. Both loops must count the arrows with the one `n`.
void CCarViewer::Render()
{
    D3DDevice_Clear(0, NULL, 0xF3, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    BtBeginFrame();
    char *racer = (char *)g_raceState.racers[0];
    CMatrix *matrix = (CMatrix *)(racer + 0x10);
    void *owner = racer + 0x90;
    void *model = *(void **)((char *)matrix + 0x40);
    if (*((char *)this + 0x24d)) {
        g_graphicsManager.m_currentView = &g_viewCamera;
        g_graphicsManager.m_currentView2 = &g_boostEffectView;
        RwCameraBeginUpdate(g_graphicsManager.m_currentView->m_camera);
        char *gm = (char *)&g_graphicsManager;
        *(float *)(gm + 0x9a0) = *(float *)((char *)g_graphicsManager.m_currentView->m_camera + 0x68);
        *(float *)(gm + 0x9a4) = *(float *)((char *)g_graphicsManager.m_currentView->m_camera + 0x6c);
        *(int *)(gm + 0x990) = 0;
        *(int *)(gm + 0x994) = 0;
        *(int *)(gm + 0x998) = *(int *)((char *)g_graphicsManager.m_currentView + 0x78);
        *(int *)(gm + 0x99c) = *(int *)((char *)g_graphicsManager.m_currentView + 0x7c);
        UpdateViewBlock(&g_graphicsManager, gm + 0x500);
        if (*(int *)((char *)this + 0x248) == 2) {
            ((CPhysicsBody *)owner)->DrawOverlay((CPhysicsDebug *)((char *)owner + 0x300), matrix);
        } else {
            SBtVertex verts[120];
            CDebugArrow *arrows = (CDebugArrow *)verts;
            CVec4 yellow, red;
            red.x = 255.0f;    red.y = 0.0f;      red.z = 0.0f; red.w = 255.0f;
            yellow.x = 255.0f; yellow.y = 255.0f; yellow.z = 0.0f; yellow.w = 255.0f;
            CVec4 head, barb1, barb2, tail;
            int n = 0;                              // counts through both loops
            {
                for (int i = 0; i < 8; i++) {
                    tail.v = BtVecAt(owner, 0x730 + i * 0x40).v;
                    float length = BtFloatAt(model, 0xa70 + i * 4);
                    // side row (+0x700) and axis row (+0x720) are read in place at each use
                    head.v = _mm_add_ps(tail.v, _mm_mul_ps(BtVecAt(owner, 0x720 + i * 0x40).v, _mm_load1_ps(&length)));
                    barb1 = Vec4Add(head, Vec4Sub(BtVecAt(owner, 0x700 + i * 0x40), BtVecAt(owner, 0x720 + i * 0x40)) * 0.2f * 0.3f);
                    barb2 = Vec4Add(head, Vec4Sub(-BtVecAt(owner, 0x700 + i * 0x40), BtVecAt(owner, 0x720 + i * 0x40)) * 0.2f * 0.3f);
                    arrows[n].Set(red, tail, head, barb1, barb2);
                    n++;
                }
            }
            {
                for (int i = 0; i < 6; i++) {
                    for (int k = 0; k < 2; k++) {
                        int j = i * 2 + k;
                        CMatrix product = BtMatAt(owner, 0xc00 + j * 0x40) * BtMatAt(owner, 0x180 + i * 0x40);
                        CMatrix wheel;
                        wheel = product;
                        tail = wheel.row[3];
                        float length = BtFloatAt(model, 0xa90 + j * 4);
                        const CVec4 &axis = wheel.row[2];
                        CVec4 reach;
                        reach.v = _mm_mul_ps(axis.v, BtSplat(length).v);
                        head.v = _mm_add_ps(tail.v, reach.v);
                        barb1 = Vec4Add(head, Vec4Sub(wheel.row[0], axis) * 0.2f * 0.3f);
                        const CVec4 &side = wheel.row[0];       // must stand after the first barb
                        barb2 = Vec4Add(head, Vec4Sub(-side, axis) * 0.2f * 0.3f);
                        arrows[n].Set(yellow, tail, head, barb1, barb2);
                        n++;
                    }
                }
            }
            BeginDebugDraw();
            SetDebugUntextured();
            D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
            RwXbDrawWithState(2, 0x78, (int)arrows, 0x20);
            ResetAlphaBlend();
        }
        RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
        g_graphicsManager.m_currentView = 0;
        g_graphicsManager.m_currentView2 = 0;
    }
}

// FUNCTION: 0x00013ad0
void CCarViewer::Stop()
{
    reset = true;
    if (owner)
        owner->Release();
    if (mode)
        mode->Stop();
    m_sub.Stop();
    int *delay = &g_memoryManager.m_modeHold;
    *delay = 2;
    m_step = 0x18;
}

// ==== data this file owns (values and order from the XBE) ====
#include "core/vec4init.h"
SVec4Init g_bootAxisXData(1.0f, 0.0f, 0.0f, 0.0f);       // 0x003F7F70
SVec4Init g_bootAxisYData(0.0f, 1.0f, 0.0f, 0.0f);       // 0x003F7F80
int g_bootKeepView = 0;                                  // 0x004A1C70 (`= 0` must stay: it decides where this lies in memory)
// ==== end of data ====

// The 1.0 of CVec4::Normalise must be written first in this file, the first one that uses it. Only for the linker, which drops the pointer.
#include "core/normaliseone.h"
__declspec(selectany) __m128 (*g_firstUserNormaliseOne)() = NormaliseOne;
