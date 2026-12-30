// CCarViewer (vtable 0x3A9154), the developers' car viewer: a camera that the pad
// turns round one car, whose wheels it spins and whose parts it swings and damages. include/app/carviewer.h describes the class.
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
#include "app/carviewer.h"
#include "frontend/online/lobbypage.h"
#include "world/entitymgr.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "render/viewrender.h"
#include "physics/physicsdebug.h"
#include "cg1/viewcamera.h"
#include "rw/rwcore.h"
#include "physics/partfx.h"
#include "physics/cardamage.h"
#include "cg1/packedtexture.h"
#include "traffic/carview.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order.
const float krViewerStartDistance = 5.0f;
const float krViewerStartFov   = 40.0f;
const float krViewerStartWheelSpin   = 0.0f;
const float krViewerTurnRate    = 2.5f;
const float krViewerZoomRate    = 0.05f;
const float krViewerMinDistance   = 0.5f;
const float krViewerMaxDistance   = 200.0f;
const float krViewerDeadZone    = 0.3f;
const float krViewerSpinRate    = 10.0f;
const float krViewerWheelRate   = 6.0f;
const float krViewerAxisLimit   = 0.5f;
const float krViewerValue30     = 0.3f;
const float krViewerLengthScale = 1.6f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants2(float r) { return r * krViewerValue30; }

// The pad of player 1.
static __forceinline CPad *Player1Pad()
{
    return &g_pads[g_padOfPlayer1];
}

// The viewer's questions to the pad. The "...Pressed" ones are true only in the frame in which the input goes down; `obj` is the
// viewer, which keeps the "is held" flags.

// FUNCTION: 0x00011FB0
bool ViewerPadLeftThumbPressed(char *obj)
{
    CPad *pad = Player1Pad();
    char *latch = obj + 0x24C;
    float v = pad->Value(kPadLeftThumb);
    if (Abs(v) < krViewerDeadZone) {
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
bool ViewerPadDownPressed(char *obj)
{
    CPad *pad = Player1Pad();
    char *latch = obj + 0x230;
    float v = pad->Value(kPadDown);
    if (Abs(v) < krViewerDeadZone) {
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
bool ViewerPadRightThumbPressed(char *obj)
{
    CPad *pad = Player1Pad();
    char *latch = obj + 0x231;
    float v = pad->Value(kPadRightThumb);
    if (Abs(v) < krViewerDeadZone) {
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
bool ViewerPadStartPressed(char *obj)
{
    CPad *pad = Player1Pad();
    char *latch = obj + 0x232;
    float v = pad->Value(kPadStart);
    if (Abs(v) < krViewerDeadZone) {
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
bool ViewerPadUpHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadUp);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012280
bool ViewerPadWhiteHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadWhite);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012300
bool ViewerPadBlackHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadBlack);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012380
bool ViewerPadYHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadY);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012400
bool ViewerPadAHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadA);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012480
bool ViewerPadXHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadX);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012500
bool ViewerPadBHeld()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadB);
    if (Abs(v) < krViewerDeadZone)
        return false;
    return true;
}

// FUNCTION: 0x00012580
float ViewerPadRightStickX()
{
    CPad *pad = Player1Pad();
    return pad->Value(kPadRightStickX);
}

// FUNCTION: 0x000125E0
float ViewerPadLeftStickX()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadLeftStickX);
    if (Abs(v) < krViewerDeadZone)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x000126A0
float ViewerPadLeftStickY()
{
    CPad *pad = Player1Pad();
    float v = pad->Value(kPadLeftStickY);
    if (Abs(v) < krViewerDeadZone)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x00012760
void CCarViewer::Construct()
{
    mode = 0;
    owner = 0;
    reset = true;
    m_camera.Construct();
    m_step = LOADSTEP_BEGIN;
}

// The viewer's own fields. m_cameraPitch / m_cameraYaw are the camera's angles, m_cameraDistance its distance, m_wheelSpin the turning of the wheels.
struct SViewerState
{
    char  m_pad000[0x1E0];
    float m_viewFov, m_view14;          // +0x1E0 m_camera as the view camera's CViewTarget
    char  m_pad1e8[8];
    CQuat m_viewRotation;               // +0x1F0
    CVec4 m_viewPosition;               // +0x200
    char  m_pad210[0x10];
    float m_cameraPitch, m_cameraYaw, m_wheelSpin, m_cameraDistance;
    bool  m_sideHitButton, m_topHitButton, m_colourButton, m_payloadButton, m_234;     // the button is held; m_234 is written, never read
    char  m_pad235[3];
    int   m_payload, m_needsSetup;      // +0x238 which load the lorry carries
    float m_hitStrength;             // +0x240 share of a hit's strength: 1 for the first one, then 0.333
    int   m_step;                       // +0x244
    int   m_viewerMode;
    bool  m_overlayButton, m_showOverlay;   // +0x24C the button is held, the debug drawing is on
    char  m_pad24e[2];
    float m_partsOpen;                       // +0x250 how far the moving parts are swung out, 0..1
    int   m_partsState;                  // +0x254 PARTS_
    char  m_pad258[8];
    float m_hingeAxes[3][4];            // +0x260 x, y and z axis, by SCarPartModel::partKind
    float m_290;                        // written, never read
    int   m_294;                        // written, never read
    char  m_pad298[0x320 - 0x298];
    float m_partAngle[6];
};

// FUNCTION: 0x00012790
// Starts the viewer once the memory manager lets go of what ran before. The `return false` must stay the else arm.
bool CCarViewer::Prepare()
{
    SViewerState *d = (SViewerState *)this;
    switch (d->m_step) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        if (g_memoryManager.m_modeHold <= 0) {
        if (g_memoryManager.mode != MEMMODE_RACE)
            g_memoryManager.mode = MEMMODE_RACE;
        d->m_step = VIEWERSTEP_STAGE;
        g_player1Active = false;
        g_player2Active = false;
        if (g_viewerKeepView == 0) {
            d->m_cameraPitch = kTwenty;
            d->m_cameraYaw = -135.0f;
        }
        d->m_wheelSpin = krViewerStartWheelSpin;
        d->m_cameraDistance = krViewerStartDistance;
        d->m_payload = 0;
        d->m_needsSetup = 1;
        d->m_hitStrength = 1.0f;
        d->m_viewerMode = VIEWERMODE_BODY;
        d->m_hingeAxes[0][0] = 1.0f;
        d->m_hingeAxes[0][1] = 0.0f;
        d->m_hingeAxes[0][2] = 0.0f;
        d->m_hingeAxes[1][0] = 0.0f;
        d->m_hingeAxes[1][1] = 1.0f;
        d->m_hingeAxes[1][2] = 0.0f;
        d->m_hingeAxes[2][0] = 0.0f;
        d->m_hingeAxes[2][1] = 0.0f;
        d->m_hingeAxes[2][2] = 1.0f;
        d->m_partsState = PARTS_SHUT;
        d->m_partsOpen = 0.0f;
        d->m_294 = 0;
        d->m_290 = 0.0f;
        d->m_showOverlay = false;
        d->m_overlayButton = false;
        d->m_234 = false;
        } else return false;
    case VIEWERSTEP_STAGE:
        CStageBase::Prepare();
        d->m_sideHitButton = false;
        d->m_topHitButton = false;
        d->m_colourButton = false;
        d->m_payloadButton = false;
        d->m_234 = false;
        for (int i = 0; i < 6; i++)
            d->m_partAngle[i] = 0.0f;
        return true;
    default:
        return true;
    }
    return false;
}

// FUNCTION: 0x00012930
// Up on the cross swings all moving parts of the car (probably doors, bonnet and boot) out within half a second, or back in.
// Update turns the parts by these angles.
void CCarViewer::UpdateMovingParts(SCarDefinition *car, SCarDamage *damage)
{
    SViewerState *d = (SViewerState *)this;
    SCarPartModel *model = car->model;
    if (ViewerPadUpHeld()) {
        switch (d->m_partsState) {
        case PARTS_SHUT:
            d->m_partsState = PARTS_OPENING;
            break;
        case PARTS_OPEN:
            d->m_partsState = PARTS_SHUTTING;
            break;
        }
    }
    switch (d->m_partsState) {
    case PARTS_OPENING:
        if (1.0f > d->m_partsOpen) {
            d->m_partsOpen += g_frameTime * 2.0f;
            d->m_partsOpen = ClampF(d->m_partsOpen, 0.0f, 1.0f);
        } else {
            d->m_partsState = PARTS_OPEN;
        }
        break;
    case PARTS_SHUTTING:
        if (d->m_partsOpen > 0.0f) {
            d->m_partsOpen -= g_frameTime * 2.0f;
            d->m_partsOpen = ClampF(d->m_partsOpen, 0.0f, 1.0f);
        } else {
            d->m_partsState = PARTS_SHUT;
        }
        break;
    }
    for (int i = 0; i < model->numParts; i++)
        damage->hingeAngle[i] = model->hingeLimit[i] * d->m_partsOpen;
}

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

static inline CVec4 BtSplat(float f)
{
    float t = f;
    CVec4 r;
    r.v = _mm_load1_ps(&t);
    return r;
}

#include "core/vec4init.h"
extern SVec4Init g_bootAxisYData;  // 0x003F7F80
#define g_viewerAxisY ((CVec4 &)g_bootAxisYData)
extern SVec4Init g_bootAxisXData;  // 0x003F7F70
#define g_viewerAxisX ((CVec4 &)g_bootAxisXData)

// 0x12FA40 (physics/partdamage.cpp): dents the car's body with one hit at `pos` in the direction `dir`; `dist` is the strength of
// the hit, damageCause an EDamageCause (physics/cardamage.h).
void __stdcall ImpactVehicleDeform(SCarDamage *damage, int trafficType, SCarPartFx *block, CCarView *car, SCarDefinition *def,
                                CgsID owner, int slotType, int damageCause, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool atOnce);

// The lights of the first racer's car (SCarDefinition::lights at racer+0x68), which Update switches by the pad.
struct SViewerPadBits
{
    char          pad00[0x68];
    // CARLIGHT_ON, FLASH, FRONT (Y), REAR (A), BRAKE (X), LEFT (White), RIGHT (Black), REVERSE (B)
    unsigned char m_0 : 1, m_1 : 1, m_front : 1, m_rear : 1, m_brake : 1, m_left : 1, m_right : 1, m_reverse : 1;
};

// FUNCTION: 0x00012ac0 ?Update@CCarViewer@@UAEXXZ
// One frame of the car viewer. The left stick turns the camera round the first racer's car, the right one zooms (up and down) and
// chooses the load of a lorry (left and right); the right trigger spins the wheels. Pressing the left stick shows the drawing of
// the car's body or hides it. Down on the cross dents the car with a hit from the camera's left, pressing the right stick with one
// from above it; the first hit has its full strength, all later ones a third. Up on the cross opens and shuts the moving parts.
// Start gives the next colour. While they are held, Y lights the front lamps, A the rear, X the brake lamps, B the reversing lamps,
// White and Black the left and the right indicators. Back goes to the front end.
// Must stay: one `pos` for both hits, `car` set before `damage`, `orient` as a copy, the loop that clears the six flags.
void CCarViewer::Update()
{
    CVec4 pos;                          // where either hit comes from (one variable, `dir` is one per block)
    SViewerState *d = (SViewerState *)this;
    if (mode)
        mode->Update();
    if (owner)
        owner->Update();
    SCarDefinition *car = (SCarDefinition *)g_raceState.racers[0]->matrix;
    SCarPayload *payloads = car->model->payloads;
    SCarDamage *damage = &g_raceState.racers[0]->Damage();
    if (payloads)
        damage->payload = &payloads[d->m_payload];
    SCarPartModel *model = car->model;
    if (d->m_needsSetup) {
        d->m_cameraDistance = (model->boxMax.z - model->boxMin.z) * krViewerLengthScale;
        CGtCamera *camera = &m_camera;
        if (m_camera.Prepare()) {
            d->m_viewFov = krViewerStartFov;
            d->m_view14 = 0.0f;
            g_viewCamera.m_target = (CViewTarget *)camera;
            camera->m_viewCamera = (int)&g_viewCamera;
        }
        d->m_needsSetup = 0;
    }
    damage->fx.Update();
    d->m_cameraYaw += ViewerPadLeftStickX() * krViewerTurnRate;
    d->m_cameraPitch += ViewerPadLeftStickY() * krViewerTurnRate;
    float zoom = Player1Pad()->Value(kPadRightStickY);
    d->m_cameraDistance -= zoom * krViewerZoomRate;
    d->m_cameraDistance = ClampF(d->m_cameraDistance, krViewerMinDistance, krViewerMaxDistance);
    d->m_wheelSpin = Player1Pad()->Value(kPadRightTrigger) * krViewerSpinRate;
    if (ViewerPadLeftThumbPressed((char *)this))
        d->m_showOverlay = !d->m_showOverlay;
    if (ViewerPadDownPressed((char *)this)) {
        CVec4 left;
        left.v = QuatLeft(d->m_viewRotation).v;
        CVec4 dir;
        pos = left * 3.0f;
        dir = left * -1.5f;
        dir.y = -0.5f;
        dir.Normalise();
        ImpactVehicleDeform(damage, 12, &damage->fx, (CCarView *)g_raceState.racerPool[0].progress.car,
                         car, g_raceState.racerPool[0].progress.CarId(), 2, DAMAGECAUSE_VIEWER, &pos, &dir,
                         d->m_hitStrength * 30000.0f, 0);
        d->m_sideHitButton = true;
        if (d->m_hitStrength == 1.0f)
            d->m_hitStrength = 0.333f;
    }
    if (ViewerPadRightThumbPressed((char *)this)) {
        CVec4 up;
        up.v = QuatUp(d->m_viewRotation).v;
        CVec4 dir;
        pos = up * 2.0f;
        dir = up * -1.0f;
        ImpactVehicleDeform(damage, 12, &damage->fx, (CCarView *)g_raceState.racerPool[0].progress.car,
                         car, g_raceState.racerPool[0].progress.CarId(), 2, DAMAGECAUSE_VIEWER, &pos, &dir,
                         d->m_hitStrength * 10000.0f, 0);
        d->m_topHitButton = true;
        if (d->m_hitStrength == 1.0f)
            d->m_hitStrength = 0.333f;
    }
    if (car->model->payloads) {
        float stickX = Player1Pad()->Value(kPadRightStickX);
        if (stickX > krViewerAxisLimit) {
            if (!d->m_payloadButton) {
                d->m_payload = Min(d->m_payload + 1, car->model->numPayloads - 1);
                d->m_payloadButton = true;
            }
        } else if (-0.5f > ViewerPadRightStickX()) {
            if (!d->m_payloadButton) {
                d->m_payload = Max(d->m_payload - 1, 0);
                d->m_payloadButton = true;
            }
        } else {
            d->m_payloadButton = false;
        }
    }
    UpdateMovingParts(car, damage);
    if (ViewerPadYHeld())
        ((SViewerPadBits *)g_raceState.racers[0])->m_front = 1;
    else
        ((SViewerPadBits *)g_raceState.racers[0])->m_front = 0;
    if (ViewerPadAHeld())
        ((SViewerPadBits *)g_raceState.racers[0])->m_rear = 1;
    else
        ((SViewerPadBits *)g_raceState.racers[0])->m_rear = 0;
    if (ViewerPadXHeld())
        ((SViewerPadBits *)g_raceState.racers[0])->m_brake = 1;
    else
        ((SViewerPadBits *)g_raceState.racers[0])->m_brake = 0;
    if (ViewerPadWhiteHeld())
        ((SViewerPadBits *)g_raceState.racers[0])->m_left = 1;
    else
        ((SViewerPadBits *)g_raceState.racers[0])->m_left = 0;
    if (ViewerPadBlackHeld())
        ((SViewerPadBits *)g_raceState.racers[0])->m_right = 1;
    else
        ((SViewerPadBits *)g_raceState.racers[0])->m_right = 0;
    if (ViewerPadBHeld())
        ((SViewerPadBits *)g_raceState.racers[0])->m_reverse = 1;
    else
        ((SViewerPadBits *)g_raceState.racers[0])->m_reverse = 0;
    {
        CMatrix *wheel = damage->wheelMatrix;
        for (int i = 0; i < car->model->numWheels; i++) {
            float angle = (i & 1) ? d->m_wheelSpin : -d->m_wheelSpin;
            CMatrix rot;
            rot = CMatrix::Rotation(wheel[i].row[0], angle);
            CVec4 keep;
            keep.v = wheel[i].row[3].v;
            CMatrix turned = wheel[i] * rot;
            wheel[i] = turned;
            wheel[i].row[3] = keep;
            damage->wheelSpinRate[i] = d->m_wheelSpin * krViewerWheelRate;
        }
    }
    {
        CMatrix rot;
        rot = CMatrix::Rotation(g_viewerAxisX, d->m_cameraPitch);
        CMatrix rotY;
        rotY = CMatrix::Rotation(g_viewerAxisY, d->m_cameraYaw);
        CMatrix both = rot * rotY;
        CMatrix orient;
        orient = both;
        orient.GetQuat(d->m_viewRotation);
        d->m_viewPosition = both.row[2] * -d->m_cameraDistance;
    }
    m_camera.Update(g_frameTime);
    {
        CMatrix *part = damage->partBase;
        for (int j = 0; j < car->model->numParts; j++) {
            int kind = model->partKind[j];
            CVec4 axis;
            axis.v = ((CVec4 *)d->m_hingeAxes[kind])->v;
            CVec4 keep;
            keep.v = part[j].row[3].v;
            CMatrix rot;
            rot = CMatrix::Rotation(axis, d->m_partAngle[j] - damage->hingeAngle[j]);
            part[j] *= rot;
            part[j].row[3] = keep;
            d->m_partAngle[j] = damage->hingeAngle[j];
        }
    }
    if (ViewerPadStartPressed((char *)this)) {
        SCarPartModel *mdl = car->model;
        if (mdl->colourTexture) {
            car->colour++;
            car->colour = car->colour % mdl->colourTexture->m_numSurfaces;
        }
    }
    float back = Player1Pad()->Value(kPadBack);
    if (!(Abs(back) < 0.3f)) {
        if (d->m_viewerMode != VIEWERMODE_BODY) {
            SCarDamage *dented = &g_raceState.racers[0]->Damage();
            dented->deformed = 0;
            for (int k = 0; k < 6; k++)
                dented->partFlags[k] = 0;
        }
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
    }
}

// A corner of a debug line. The empty constructor must stay: the game calls it for each of Render's 120 vertices.
struct SAxisVertex
{
    float x, y, z;                      // +0x00
    float nx, ny, nz;                   // +0x0C
    CRGBA colour;                       // +0x18
    float pad1C;                        // +0x1C
    SAxisVertex() {}
};

// ONLY-MATCHING: this call must stand in a function of its own; CInstancedMesh::Setup 0x3A740, which it reaches, depends on it.
static __forceinline void BtBeginFrame()
{
    g_world.RenderOneView();
}

// FUNCTION: 0x000134d0 ?Render@CCarViewer@@UAEXXZ
// Draws the car and, when m_showOverlay is set, the debug drawing of its body: SCarDamage::DrawOverlay in VIEWERMODE_BODY, the
// only mode Prepare sets. The other modes would draw 20 arrows as one list of lines: a red one for each of the body's eight
// bones, two yellow ones for each of six moving parts. Both loops must count the arrows with the one `n`.
void CCarViewer::Render()
{
    D3DDevice_Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);
    g_graphicsManager.m_feClearedFlag = true;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    BtBeginFrame();
    CRacer *racer = g_raceState.racers[0];
    SCarDefinition *car = (SCarDefinition *)racer->matrix;
    SCarDamage *damage = &racer->Damage();
    SCarPartModel *model = car->model;
    if (((SViewerState *)this)->m_showOverlay) {
        g_graphicsManager.m_currentView = &g_viewCamera;
        g_graphicsManager.m_currentBlurView = &g_boostEffectView;
        RwCameraBeginUpdate(g_graphicsManager.m_currentView->m_camera);
        g_graphicsManager.m_viewWindowX = g_graphicsManager.m_currentView->m_camera->viewWindowX;
        g_graphicsManager.m_viewWindowY = g_graphicsManager.m_currentView->m_camera->viewWindowY;
        g_graphicsManager.m_viewX = 0;
        g_graphicsManager.m_viewY = 0;
        g_graphicsManager.m_viewWidth = g_graphicsManager.m_currentView->m_width;
        g_graphicsManager.m_viewHeight = g_graphicsManager.m_currentView->m_height;
        UpdateViewBlock(&g_graphicsManager, g_graphicsManager.m_viewMatrix);
        if (((SViewerState *)this)->m_viewerMode == VIEWERMODE_BODY) {
            damage->DrawOverlay(&damage->fx, car);
        } else {
            SAxisVertex verts[120];
            CDebugArrow *arrows = (CDebugArrow *)verts;
            CVec4 yellow, red;
            red.x = 255.0f;    red.y = 0.0f;      red.z = 0.0f; red.w = 255.0f;
            yellow.x = 255.0f; yellow.y = 255.0f; yellow.z = 0.0f; yellow.w = 255.0f;
            CVec4 head, barb1, barb2, tail;
            int n = 0;                              // counts through both loops
            {
                for (int i = 0; i < 8; i++) {
                    tail.v = damage->partInput[i].row[3].v;
                    float length = model->partScale[i];
                    // side row (0) and axis row (2) are read in place at each use
                    head.v = _mm_add_ps(tail.v, _mm_mul_ps(damage->partInput[i].row[2].v, _mm_load1_ps(&length)));
                    barb1 = Vec4Add(head, Vec4Sub(damage->partInput[i].row[0], damage->partInput[i].row[2]) * 0.2f * 0.3f);
                    barb2 = Vec4Add(head, Vec4Sub(-damage->partInput[i].row[0], damage->partInput[i].row[2]) * 0.2f * 0.3f);
                    arrows[n].Set(red, tail, head, barb1, barb2);
                    n++;
                }
            }
            {
                for (int i = 0; i < 6; i++) {
                    for (int k = 0; k < 2; k++) {
                        int j = i * 2 + k;
                        CMatrix product = damage->partPairB[j] * damage->partBase[i];
                        CMatrix piece;          // one of the part's two pieces, in the car's space
                        piece = product;
                        tail = piece.row[3];
                        float length = model->pairLength[j];
                        const CVec4 &axis = piece.row[2];
                        CVec4 reach;
                        reach.v = _mm_mul_ps(axis.v, BtSplat(length).v);
                        head.v = _mm_add_ps(tail.v, reach.v);
                        barb1 = Vec4Add(head, Vec4Sub(piece.row[0], axis) * 0.2f * 0.3f);
                        const CVec4 &side = piece.row[0];      // must stand after the first barb
                        barb2 = Vec4Add(head, Vec4Sub(-side, axis) * 0.2f * 0.3f);
                        arrows[n].Set(yellow, tail, head, barb1, barb2);
                        n++;
                    }
                }
            }
            BeginSimpleDraw();
            SetDebugUntextured();
            D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
            RwXbDrawWithState(2, 0x78, (int)arrows, 0x20);
            ResetAlphaBlend();
        }
        RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
        g_graphicsManager.m_currentView = 0;
        g_graphicsManager.m_currentBlurView = 0;
    }
}

// FUNCTION: 0x00013ad0
void CCarViewer::Release()
{
    reset = true;
    if (owner)
        owner->Release();
    if (mode)
        mode->Release();
    m_camera.Release();
    int *delay = &g_memoryManager.m_modeHold;
    *delay = 2;
    m_step = LOADSTEP_RELEASED;
}

// ==== data this file owns (values and order from the XBE) ====
#include "core/vec4init.h"
SVec4Init g_bootAxisXData(1.0f, 0.0f, 0.0f, 0.0f);       // 0x003F7F70
SVec4Init g_bootAxisYData(0.0f, 1.0f, 0.0f, 0.0f);       // 0x003F7F80
int g_viewerKeepView = 0;                                  // 0x004A1C70 (`= 0` must stay: it decides where this lies in memory)
// ==== end of data ====

// The 1.0 of CVec4::Normalise must be written first in this file, the first one that uses it. Only for the linker, which drops the pointer.
#include "core/normaliseone.h"
__declspec(selectany) __m128 (*g_firstUserNormaliseOne)() = NormaliseOne;
