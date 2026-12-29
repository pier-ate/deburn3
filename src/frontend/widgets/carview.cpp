// The 3D view of a car on SELECT CAR, YOUR GARAGE and the unlock screens. Two show cars take turns: one is seen while the
// next one loads, and a picture of noise ("Camchange") covers the change. The camera circles the car; on the
// unlock screens it first makes four short shots with a flash between them.
// All code reads this file's copy of 180/pi (0x00395D78): its name for the other files.
#define krRadToDeg g_k395D78
extern const float g_k395D78;
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/defs.h"
#include "core/anglesdeg.h"             // AtanDeg
#include "core/maths.h"
#include "core/vec4.h"
#include "core/assign.h"
#include "core/matrix.h"
#include "camera/pathcamera.h"         // CamLookAt
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "core/valuedb.h"
#include "audio/sfxplayer.h"
#include "cg1/cgsid.h"
#include "cg1/viewcamera.h"
#include "audio/soundmgr.h"       // g_timeStep
#include "app/feloader.h"
#include "camera/cartables.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include "physics/cardamage.h"          // SCarPartModel
#include "vehicle/vehiclemodel.h"       // CB3PlayerCar::SetCar (the show cars)
#include "audio/carscrape.h"
#include "frontend/carpictures.h"       // g_carousel
#include <stdio.h>

// The file's own constants, in the game's order.
#include "core/vec4init.h"
const float krFirstDistance          = 9.0f;
const float krFullScale              = 1.0f;
const float krViewFov                = 45.0f;
const float krSpinSpeed              = 20.0f;
const float krStartAngle             = 180.0f;
const float krHeightShare            = 0.9f;
const float krTargetShare            = 0.2f;
const float krDistancePerRadius      = 2.8f;
const float krNoiseFadeRate              = 5.0f;
const float krNoiseStepTime             = 0.05f;
const float krBackwards              = -1.0f;
const float krFlashLength             = 0.5f;
const float krFrontTilt              = -5.0f;
const float krRearTurn               = 15.0f;
const float krRearTilt               = 10.0f;
const float krSideTurn               = 270.0f;
const float krFrontHeightShare       = 0.3f;
const float krRearHeightShare        = 0.9f;
const float krSideHeightShare        = 0.6f;
const float krFrontDistancePerHeight = 1.5f;
const float krRearDistancePerHeight  = 1.5f;
const float krFarthestDistance       = 2.5f;
const float krShotRate              = 0.5f;
const float krShotLength3            = 3.0f;
const float krFrontShotLength        = 2.0f;
const float krRearShotLength         = 2.0f;
const float krSideShotLength         = 2.0f;
const float krFlashPeak              = 0.1333f;
const float krFlashAlpha             = 0.8f;

const CVec2 kPicturePosition(0.0f, 64.0f);                              // 0x00406B50
const CVec2 kPictureSize(640.0f, 352.0f);                               // 0x00406B58
const CVec2 kPicturePivot(0.0f, 0.0f);                                  // 0x004A3250
const CVec4F kTiltAxis(1.0f, 0.0f, 0.0f, 0.0f);                         // 0x00406B60 no reader known
const CVec4F kTurnAxis(0.0f, 1.0f, 0.0f, 0.0f);                         // 0x00406B70
const CVec2 kPictureUV0(0.0f, 0.0f);                                    // 0x004A3258
const CVec2 kPictureUVRight(1.0f, 0.0f);                                // 0x00406B80 no reader known, as the next
const CVec2 kPictureUVBottom(0.0f, 1.0f);                               // 0x00406B88
const CVec2 kPictureUV1(1.0f, 1.0f);                                    // 0x00406B90
const CVec4F kSwingStart(12.0f, 1.0f, 6.0f, 0.0f);                      // 0x00406BA0
const CVec4F kSwingEnd(8.0f, 1.0f, 6.0f, 0.0f);                         // 0x00406BB0

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants289(float r) { return r * krBackwards + r * krFrontTilt + r * krShotLength3 + r * krPopupWidth; }

// FUNCTION: 0x000bfae0 ?AtanDeg@@YAMM@Z
HEADER_INLINE(float AtanDeg(float t))

// FUNCTION: 0x000bfb10 ??ZCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-=(const CVec4 &o))

// inline_depth(0) must stay: the game calls Normalise (0x11640) here. It keeps the header's vector functions out as well,
// so the cross products are written out.
#pragma inline_depth(0)
// FUNCTION: 0x000bfb50 ?LookBasis@@YA?AUCMatrix@@ABUCVec4@@0@Z
// The three axes of something that looks along `dir`: row 2 = dir, row 0 = normalise(up x dir), row 1 = dir x row 0.
// Row 3 is left unset; the caller fills it. Must be called through LookBasisCall (core/basis.h): a direct call changes
// its registers.
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix basis;
    basis.row[2].v = dir.v;
    basis.row[1].v = up.v;
    __m128 firstYzx = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 secondZxy = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 firstZxy = _mm_shuffle_ps(firstYzx, firstYzx, 0xC9);
    __m128 secondYzx = _mm_shuffle_ps(secondZxy, secondZxy, 0xD2);
    basis.row[0].v = _mm_sub_ps(_mm_mul_ps(firstYzx, secondZxy), _mm_mul_ps(firstZxy, secondYzx));
    basis.row[0].Normalise();
    firstYzx = _mm_shuffle_ps(basis.row[2].v, basis.row[2].v, 0xC9);
    secondZxy = _mm_shuffle_ps(basis.row[0].v, basis.row[0].v, 0xD2);
    firstZxy = _mm_shuffle_ps(firstYzx, firstYzx, 0xC9);
    secondYzx = _mm_shuffle_ps(secondZxy, secondZxy, 0xD2);
    basis.row[1].v = _mm_sub_ps(_mm_mul_ps(firstYzx, secondZxy), _mm_mul_ps(firstZxy, secondYzx));
    return basis;
}
#pragma inline_depth()

// FUNCTION: 0x000bfbe0 ?CamLookAt@@YA?AUCMatrix@@PBU1@PBUCVec4@@1@Z
// The matrix of a camera at the position of `from` that looks at *to.
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CVec4 pos;
    pos.v = from->row[3].v;
    CVec4 dir;
    dir.v = _mm_sub_ps(to->v, pos.v);
    dir.Normalise();
    CMatrix m = LookBasisCall(dir, *up);
    m.row[3].v = pos.v;
    return m;
}

// FUNCTION: 0x000bfc40
void CB3CarViewComponent::Init()
{
    Register(1);
    CGtCamera *comp = &m_component;
    comp->Construct();
    m_noiseSprite = 0;
    m_flash = 0;
    m_vehicle = 0;
    m_shownSlot = 0;
    m_colour = 0;
    m_introDone = 0;
    m_loadingSlot = -1;
    m_visibleSlot = -1;
}

#include "core/vec2init.h"
extern const int g_vehicleCategory[];
class CGraphicsManager;
extern CGraphicsManager g_graphicsManager;      // 0x004D6170
#define g_viewCamera IN_OBJECT(g_graphicsManager, 0x90, CViewCamera *)  // 0x004D6200
#define g_invViewWidth IN_OBJECT(g_graphicsManager, 0x120, float *)     // 0x004D6290

// Sets up the covering picture.
static __forceinline void SetFadeImage(CFeSprite *spr, CTexture *texture, float alpha)
{
    CVec4 colour;
    colour = g_frontEndShared.m_white;
    colour.w = alpha;
    spr->SetImage(&kPicturePosition, &kPicturePivot, &kPictureSize, &colour, texture, &kPictureUV0,
                  &kPictureUV1, 0);
}

// FUNCTION: 0x000bfcb0
// Opens the view with no car in it. `flash` chooses the camera of the unlock screens (four shots, a white flash) instead
// of the turning car with the covering picture; `aside` moves the car to one side of the picture. m_random gets a random
// number generator's usual start value; no reader of it is known.
bool CB3CarViewComponent::Prepare(bool flash, char aside)
{
    m_time = 0.0f;
    m_random[1] = 0x02B9D6F8;
    AssignRef(m_random[0], (int)0xFD462907);   // ONLY-MATCHING: a plain store changes the order of the instructions
    m_active = true;
    m_0B = false;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_carAside = aside;
    m_unlockCamera = flash;
    m_noiseSprite = 0;
    m_flash = 0;
    if (!flash) {
        g_frontEndShared.m_spritePool.m_layers[m_layer].mode = 8;
        m_noiseSprite = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    } else {
        g_frontEndShared.m_spritePool.m_layers[m_layer].mode = 2;
        m_flash = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    }
    m_noiseAlpha = krFullScale;
    m_c4 = 0.0f;
    m_nextNoiseTime = 0.0f;
    m_noiseTextures[0] = (int)g_feTextures->Find("Camchange");
    m_noiseTextures[1] = (int)g_feTextures->Find("Camchange2");
    m_noiseTextures[2] = (int)g_feTextures->Find("Camchange3");
    m_noiseTextures[3] = (int)g_feTextures->Find("Camchange4");
    m_noiseTextures[4] = (int)g_feTextures->Find("Camchange5");
    CVec4 colour;
    if (m_noiseSprite) {
        colour = g_frontEndShared.m_white;
        colour.w = m_noiseAlpha;
        m_noiseSprite->SetImage(&kPicturePosition, &kPicturePivot, &kPictureSize, &colour, (CTexture *)m_noiseTextures[0],
                         &kPictureUV0, &kPictureUV1, 0);
    }
    if (m_flash) {
        // must be the same variable as above
        colour = g_frontEndShared.m_white;
        colour.w = 0.0f;
        m_flash->Place(kPicturePosition, kPicturePivot, kPictureSize, colour, Draw2DSprite);
    }
    CGtCamera *comp = &m_component;
    comp->Prepare();
    g_viewCamera.m_target = (CViewTarget *)comp;
    ((CViewTarget *)comp)->m_camera = &g_viewCamera;
    float turn = krStartAngle;
    if (m_unlockCamera)
        turn = 0.0f;
    // the camera's distance, angle, zoom and height; the order must stay
    m_cameraDistance = krFirstDistance;
    m_cameraAngle = turn;
    m_zoom = krFullScale;
    m_cameraHeight = krFullScale;
    m_shownSlot = 0;
    m_loadingSlot = -1;
    m_visibleSlot = -1;
    m_lookAt.v = _mm_setzero_ps();
    g_feShowCars[0].m_carId[0] = -1;
    g_feShowCars[0].m_carId[1] = -1;
    int idx = FindCarIndex(-1);
    g_feShowCars[0].m_category = idx == -1 ? 0 : g_vehicleCategory[idx];
    g_feShowCars[1].m_carId[0] = -1;
    g_feShowCars[1].m_carId[1] = -1;
    idx = FindCarIndex(-1);
    g_feShowCars[1].m_category = idx == -1 ? 0 : g_vehicleCategory[idx];
    m_vehicle = 0;
    m_loadStep = LOAD_IDLE;
    m_noiseState = NOISE_FULL;
    m_flashing = false;
    g_frontEnd.CloseMovie();
    g_frontEnd.StopMovieSound();
    g_viewCamera.m_target = (CViewTarget *)comp;
    ((CViewTarget *)comp)->m_camera = &g_viewCamera;
    m_introDone = 0;
    return true;
}

// FUNCTION: 0x000c0020
// Asks for car `id` in `colour`; UpdateLoadState loads and shows it.
void CB3CarViewComponent::SetSelection(CgsID id, int colour)
{
    m_vehicle = id;
    m_colour = colour;
    m_shotTime = 0.0f;
    m_shot = SHOT_WAIT;
}

// FUNCTION: 0x000c0060
// Gives the shown car another colour.
void CB3CarViewComponent::SetCarColour(int colour)
{
    if (m_visibleSlot > -1)
        g_feShowCars[m_visibleSlot].colour = colour;
}

// CValueRegistry::RegisterFloat (0x1AEE20), inline.
static __forceinline void RegisterPhysFloat(CValueRegistry *r, const char *name, const char *group,
                                            float *var, const char *cfg, float min, float max,
                                            unsigned char count, int flags)
{
    CValueEntry *e = r->Register(name, group, cfg, flags);
    e->type  = VALUE_FLOAT;
    e->var   = var;
    e->count = count;
    e->min   = min;
    e->max   = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x000c0080
// Fetches the weight and the top speed in boost of show car `slot` from the car's tuning file, for the bars under the car.
void __stdcall RegisterVehicleValues(CB3CarViewComponent *MATCH_VOLATILE widget, int slot)   // ONLY-MATCHING: volatile
{
    char name[16];
    char cfg[0x100];
    CgsIDToString(*(CgsID *)g_feShowCars[slot].m_carId, name);
    char *p = name + 11;
    while (*p == ' ' && p >= name)
        *p-- = 0;
    sprintf(cfg, "../Export/ValueDB/VehiclePhysics/%s.cfg", name);
    RegisterPhysFloat(&g_valueDB->m_registry, "Mass (Kg)", "Physics/Vehicle", &widget->m_phys[slot][0], cfg, 0.0f, 0.0f, 0, 0);
    RegisterPhysFloat(&g_valueDB->m_registry, "Max Speed In Boost", "Physics/Race Car/Misc", &widget->m_phys[slot][1], cfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x000c01e0
void CB3CarViewComponent::UnregisterValues(int slot)
{
    CONV_STACK_THIS();
    UnregisterValue(&m_phys[slot][0]);
    UnregisterValue(&m_phys[slot][1]);
}

static __forceinline char *ShowCar(int slot) { return (char *)&g_feShowCars[slot]; }
static __forceinline CgsID ShowCarId(int slot) { return *(CgsID *)g_feShowCars[slot].m_carId; }
static __forceinline void ShowCarReset(int slot)
{
    ((CB3PlayerCar *)ShowCar(slot))->SetCar(~(CgsID)0);
}

// FUNCTION: 0x000c0230 ?UpdateLoadState@CB3CarViewComponent@@QAEXXZ
// Changes the car, called every frame. LOAD_IDLE: when another car than the shown one is wanted (m_vehicle), loads it
// into the free show car (m_loadingSlot) and lets the picture of noise appear. LOAD_CHANGE: once the car is loaded and covered,
// drops the old one, places the new one (m_visibleSlot) and sets the camera for its size.
void CB3CarViewComponent::UpdateLoadState()
{
    switch (m_loadStep) {
    case LOAD_IDLE:
        if (ShowCarId(m_shownSlot) != m_vehicle) {
            m_loadingSlot = (m_shownSlot + 1) % 2;
            ((CB3PlayerCar *)ShowCar(m_loadingSlot))->SetCar(m_vehicle);
            g_feShowCars[m_loadingSlot].colour = m_colour;
            m_loadStep = LOAD_CHANGE;
            m_noiseState = NOISE_FADE_IN;
            g_sfx.PlayStaticNoise();
        }
        break;
    case LOAD_CHANGE: {
        // the player has moved on meanwhile: read the newest choice, or stop when it is the car still shown
        if (ShowCarId(m_loadingSlot) != m_vehicle) {
            if (ShowCarId(m_loadingSlot) != 0) {
                UnregisterValues(m_loadingSlot);
                ((CFeShowCarIface *)ShowCar(m_loadingSlot))->Release();
                ShowCarReset(m_loadingSlot);
            }
            if (ShowCarId(m_shownSlot) == m_vehicle) {
                m_loadStep = LOAD_IDLE;
                m_noiseState = NOISE_FADE_OUT;
                m_loadingSlot = -1;
                return;
            }
            ((CB3PlayerCar *)ShowCar(m_loadingSlot))->SetCar(m_vehicle);
        }
        // no car is wanted: show the empty stage
        if (ShowCarId(m_loadingSlot) == 0) {
            if (!m_unlockCamera) {
                if (m_noiseState != NOISE_FULL)
                    return;
                m_noiseState = NOISE_FADE_OUT;
            }
            if (m_visibleSlot != -1) {
                UnregisterValues(m_visibleSlot);
                ((CFeShowCarIface *)ShowCar(m_visibleSlot))->Release();
                ShowCarReset(m_visibleSlot);
                m_visibleSlot = -1;
            }
            m_shownSlot = m_loadingSlot;
            m_visibleSlot = -1;
            m_loadingSlot = -1;
            m_loadStep = LOAD_IDLE;
            return;
        }
        // read, and hidden by the noise: change the cars
        if (!((CB3PlayerCar *)ShowCar(m_loadingSlot))->Prepare())
            return;
        CFeShowCar *car = &g_feShowCars[m_loadingSlot];
        if (!m_unlockCamera) {
            if (m_noiseState != NOISE_FULL)
                return;
            m_noiseState = NOISE_FADE_OUT;
        }
        if (m_visibleSlot != -1) {
            UnregisterValues(m_visibleSlot);
            ((CFeShowCarIface *)ShowCar(m_visibleSlot))->Release();
            m_visibleSlot = -1;
        }
        RegisterVehicleValues(this, m_loadingSlot);
        SCarPartModel *mi = car->m_model;
        car->m_matrix[3].v = _mm_setzero_ps();
        // the light of the stage, and the height at which the wheels stand on the ground
        float *light = car->m_lights;
        light[0] = 0.3125f;
        light[1] = 0.247825757f;
        light[2] = -0.0931382477f;
        light[3] = 0.15f;
        light[4] = 0.146874994f;
        light[5] = -0.0851906464f;
        light[6] = -0.0785328001f;
        light[7] = -0.118749999f;
        light[8] = 0.065624997f;
        float y = mi->wheelScale;
        if (mi->numWheels > 2 && car->m_rearAxleHeight > car->m_frontAxleHeight) {
            // Tilts the car about its x axis so that it stands on both axles: the angle of the line from the
            // rear point to the front one (x = along the car, y = height). The steps must stay as they are.
            CVec2 front;
            front.x = mi->wheelRest[0].row[3].z;
            CVec2 rear;
            rear.x = mi->wheelRest[2].row[3].z;
            front.y = car->m_frontAxleHeight;
            rear.y = car->m_rearAxleHeight;
            CVec2 v;
            v = front - rear;
            float k = 1.0f / v.x;
            float ang = AtanDeg(v.y / v.x);
            CMatrix *m = (CMatrix *)car->m_matrix;
            CMatrix rot;
            rot = CMatrix::Rotation(m->row[0], -ang);
            car->m_matrix[3].z = -rear.x;
            *m = *m * rot;
            car->m_matrix[3].z = 0.0f;
            float ka = k * front.x;
            y = ka * v.y + y;
        }
        car->m_matrix[3].y = y;
        m_shownSlot = m_loadingSlot;
        m_visibleSlot = m_loadingSlot;
        m_loadingSlot = -1;
        // the camera's angle, target and distance for this size of car
        if (!m_unlockCamera)
            m_cameraAngle = krStartAngle;
        else
            m_cameraAngle = 0.0f;
        mi = car->m_model;
        CVec4 ext = Vec4Sub(mi->boxMax, mi->boxMin);
        m_cameraHeight = ext.y * krHeightShare;
        m_lookAt = ext * krTargetShare;
        m_lookAt.x = 0.0f;
        m_lookAt.z = 0.0f;
        m_cameraDistance = car->m_model->boundRadius * krDistancePerRadius;
        if (m_cameraDistance > 8.0f && 12.0f > m_cameraDistance)
            m_cameraDistance = 8.0f;
        if (!m_unlockCamera)
            SetCarColour(g_carousel.SlotColour(g_carousel.m_pos));
        m_loadStep = LOAD_IDLE;
    }
    }
}

#include "core/vec4init.h"

// FUNCTION: 0x000c07e0
// Moves the camera around the car at 20 degrees per second, aimed at the car, so that the car seems to turn.
// `dt` holds a float.
void CB3CarViewComponent::UpdateTurntable(int dt)
{
    float frameTime = *(float *)&dt;
    ((CViewTarget *)&m_component)->m_fov = krViewFov / m_zoom;
    m_cameraAngle = frameTime * krSpinSpeed + m_cameraAngle;
    if (m_cameraAngle > 360.0f)
        m_cameraAngle = m_cameraAngle - 360.0f;
    CMatrix m;
    m = CMatrix::Rotation(kTurnAxis, m_cameraAngle);
    m.row[3] = m.row[2] * -m_cameraDistance;
    m.row[3].y = m_cameraHeight;
    m = CamLookAt(&m, &m_lookAt, &kTurnAxis);
    if (m_carAside) {
        // m.row[3] -= m.row[0] * k: one unit to the side. ONLY-MATCHING: equal arms
        float k = -1.0f;
        __m128 kk = _mm_load_ps1(&k);
        CVec4 d;
        if ((int)this > 0)
            d.v = _mm_mul_ps(m.row[0].v, kk);
        else
            d.v = _mm_mul_ps(m.row[0].v, kk);
        m.row[3] -= d;
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(m);
    CGtCamera *comp = &m_component;
    g_viewCamera.m_target = (CViewTarget *)comp;
    CViewCamera *cam = &g_viewCamera;
    g_viewCamera.m_target->m_camera = cam;
    float step = g_timeStep;
    comp->Update(step);
    cam->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
}

extern float g_unlockCameraAngles[3];            // 0x003EB140: 145, 185, 145 (camera swing angles)

// FUNCTION: 0x000c0960
// The camera of the unlock screens. m_shot is the shot, m_shotTime its clock; every shot but the last ends in a flash,
// started 0.06665 s before the cut: that is when a flash of 0.5 s is at its brightest (krFlashPeak).
// Distances and heights follow the size of the car (`box`: its bounding box, largest corner first). `dt` holds a float.
// The locals of each case must stay in their own block, and the products and sums in their steps.
void CB3CarViewComponent::UpdateUnlockCamera(int dt)
{
    float frameTime = *(float *)&dt;
    CMatrix cam;
    cam.row[0].v = g_vecX.v;
    cam.row[1].v = g_vecY.v;
    cam.row[2].v = g_vecZ.v;
    cam.row[3].v = g_vecOrigin.v;
    switch (m_shot) {
    // swings in over the stage until the car is there
    case SHOT_WAIT: {
        float t = m_shotTime * 0.33333334f;
        cam = CMatrix::Rotation(kTurnAxis, g_unlockCameraAngles[0]);
        cam.row[3] = LerpCall(kSwingStart, kSwingEnd, t);
        if (!m_flashing) {
            if (t > 1.0f && m_visibleSlot != -1) {
                StartFlash(krFlashLength);
                m_introDone = 1;
            }
        }
        if (m_flashing) {
            if (m_flashTime >= 0.06665f) {
                m_shotTime = 0.0f;
                m_shot = SHOT_FRONT;
            }
        }
        break;
    }
    // moves across the front of the car
    case SHOT_FRONT: {
        CVec4 to, from;
        float done = m_shotTime * krShotRate;
        float *box = &g_feShowCars[m_visibleSlot].m_model->boxMax.x;   // and boxMin in box[4]..
        float height = box[1] - box[5];
        float front = box[2];
        float farthest = krFarthestDistance;
        float distance = MinF(height * krFrontDistancePerHeight, farthest);
        float z = distance + front;
        float y = height * krFrontHeightShare;
        cam = CMatrix::Rotation(cam.row[1], (g_unlockCameraAngles[2] - g_unlockCameraAngles[1]) * done + g_unlockCameraAngles[1]);
        CMatrix tilt;
        tilt = CMatrix::Rotation(cam.row[0], -5.0f);
        CMatrix turned = cam * tilt;
        cam = turned;
        from.x = box[0]; from.y = y; from.z = z;
        to.x = box[0] * -2.0f; to.y = y; to.z = z - 0.5f;
        cam.row[3] = LerpCall(from, to, done);
        if (!m_flashing) {
            if (m_shotTime + 0.06665f >= krFrontShotLength)
                StartFlash(krFlashLength);
        }
        if (done >= 1.0f) {
            m_shot = SHOT_REAR;
            m_shotTime = 0.0f;
        }
        break;
    }
    // across its rear
    case SHOT_REAR: {
        CVec4 from, to;
        float done = m_shotTime * krShotRate;
        float *box = &g_feShowCars[m_visibleSlot].m_model->boxMax.x;   // and boxMin in box[4]..
        float height = box[1] - box[5];
        float rear = box[6];
        float farthest = krFarthestDistance;
        float distance = MinF(height * krRearDistancePerHeight, farthest);
        float z = rear - distance;
        float y = height * krRearHeightShare;
        cam = CMatrix::Rotation(cam.row[1], krRearTurn);
        CMatrix tilt;
        tilt = CMatrix::Rotation(cam.row[0], krRearTilt);
        CMatrix turned = cam * tilt;
        cam = turned;
        from.x = box[4] * -2.0f; from.y = y; from.z = z;
        to.x = box[4]; to.y = y; to.z = z;
        cam.row[3] = LerpCall(from, to, done);
        if (!m_flashing) {
            if (m_shotTime + 0.06665f >= krRearShotLength)
                StartFlash(0.5f);
        }
        if (done >= 1.0f) {
            m_shot = SHOT_SIDE;
            m_shotTime = 0.0f;
        }
        break;
    }
    // along its side
    case SHOT_SIDE: {
        CVec4 from, to;
        float done = m_shotTime * 0.5f;
        float *box = &g_feShowCars[m_visibleSlot].m_model->boxMax.x;   // and boxMin in box[4]..
        float height = box[1] - box[5];
        float side = box[0];
        float farthest = 6.5f;
        float distance = MinF(height * 2.5f, farthest);
        float x = distance + side;
        float y = height * krSideHeightShare;
        cam = CMatrix::Rotation(kTurnAxis, krSideTurn);
        from.x = x; from.y = y; from.z = box[2] + box[0];
        to.x = x; to.y = y; to.z = 0.0f;
        cam.row[3] = LerpCall(from, to, done);
        if (!m_flashing) {
            if (m_shotTime + 0.06665f >= krSideShotLength)
                StartFlash(0.5f);
        }
        if (done >= 1.0f) {
            m_shot = SHOT_CIRCLE;
            m_shotTime = 0.0f;
        }
        break;
    }
    // and circles it, going up and down, until the screen closes
    case SHOT_CIRCLE: {
        float *box = &g_feShowCars[m_visibleSlot].m_model->boxMax.x;   // and boxMin in box[4]..
        m_cameraAngle = m_cameraAngle - frameTime * krSpinSpeed;
        if (m_cameraAngle > 360.0f)
            m_cameraAngle = m_cameraAngle - 360.0f;
        float wave = Sin((m_cameraAngle + 225.0f) * DEG_TO_RAD);
        float top = box[1];
        float bottom = box[5];
        cam = CMatrix::Rotation(kTurnAxis, m_cameraAngle);
        cam.row[3] = cam.row[2] * -m_cameraDistance;
        cam.row[3].y = wave * 0.4f + 0.75f;
        cam.row[3].y *= top - bottom;
        cam = CamLookAt(&cam, &m_lookAt, &kTurnAxis);
        break;
    }
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(cam);
    CGtCamera *comp = &m_component;
    float step = g_timeStep;
    comp->Update(step);
    ((CViewTarget *)&m_component)->m_fov = krViewFov;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    m_shotTime = frameTime + m_shotTime;
}

// FUNCTION: 0x000c1270
// Starts a white flash of `length` seconds, unless one is running.
void CB3CarViewComponent::StartFlash(float length)
{
    if (!m_flashing) {
        m_flashTime = 0.0f;
        m_flashing = true;
        m_flashLength = length;
    }
}

// FUNCTION: 0x000c12a0
// The flash over the picture: rises quickly to its brightest and fades out again.
void CB3CarViewComponent::UpdateFlash(float dt)
{
    CONV_STACK(dt);
    if (m_flashing) {
        CVec4 colour;
        colour.v = g_frontEndShared.m_white.v;
        float &time = m_flashTime;      // must be a reference
        float now = time + dt;
        float light = now / m_flashLength;      // how much of it is over, then how bright it is
        time = now;
        if (light < krFlashPeak)
            light = light * 7.501875f;
        else
            light = 1.0f - (light - krFlashPeak) * 1.1538018f;
        if (now >= m_flashLength) {
            light = 0.0f;
            m_flashing = false;
        }
        colour.w = light * krFlashAlpha;
        m_flash->colour = colour;
    }
}

// FUNCTION: 0x000c1350
// The picture of noise that covers the change of car (m_noiseState); its sound stops when it is gone. Every 0.05 s it takes
// the next of the five textures. `dt` holds a float.
void CB3CarViewComponent::UpdateCameraNoise(int dt)
{
    float frameTime = *(float *)&dt;
    switch (m_noiseState) {
    case NOISE_FULL:
        m_noiseAlpha = 1.0f;
        break;
    case NOISE_FADE_OUT:
        m_noiseAlpha = m_noiseAlpha - frameTime * krNoiseFadeRate;
        if (m_noiseAlpha <= 0.0f) {
            m_noiseState = NOISE_GONE;
            m_noiseAlpha = 0.0f;
        }
        break;
    case NOISE_GONE:
        m_noiseAlpha = 0.0f;
        g_sfx.StopStaticNoise();
        break;
    case NOISE_FADE_IN:
        m_noiseAlpha = frameTime * krNoiseFadeRate + m_noiseAlpha;
        if (m_noiseAlpha >= 1.0f) {
            m_noiseState = NOISE_FULL;
            m_noiseAlpha = 1.0f;
        }
        break;
    }
    if (m_time > m_nextNoiseTime) {
        int tex = m_noiseTextures[m_noiseIndex];
        if (tex != 0) {
            int *image = (int *)m_noiseSprite->context;
            image[4] = tex;
            image[5] = 0;
            int next = (m_noiseIndex + 1) % 5;
            m_nextNoiseTime = m_time + krNoiseStepTime;
            m_noiseIndex = next;
        }
    }
    CVec4 colour = g_frontEndShared.m_white;
    colour.w = m_noiseAlpha;
    m_noiseSprite->colour = colour;
}

// FUNCTION: 0x000c14d0
// Slot 0: per-frame update; `arg` carries the frame time (float bits).
void CB3CarViewComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    m_time += dt;
    UpdateLoadState();
    if (m_unlockCamera) {
        UpdateUnlockCamera(arg);
        UpdateFlash(dt);
    } else {
        UpdateTurntable(arg);
    }
    if (!m_unlockCamera)
        UpdateCameraNoise(arg);
}

// FUNCTION: 0x000c1530
void CB3CarViewComponent::Release()
{
    if (m_loadingSlot != -1) {
        UnregisterValues(m_loadingSlot);
        ((CFeShowCarIface *)& g_feShowCars[m_loadingSlot])->Release();
        m_loadingSlot = -1;
    }
    if (m_visibleSlot != -1) {
        UnregisterValues(m_visibleSlot);
        ((CFeShowCarIface *)& g_feShowCars[m_visibleSlot])->Release();
        m_visibleSlot = -1;
    }
    m_loadStep = LOAD_IDLE;
    m_active = false;
    (&m_component)->Release();
    if (m_noiseSprite) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_noiseSprite);
        m_noiseSprite = 0;
    }
    if (m_flash) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_flash);
        m_flash = 0;
    }
    ReleaseVoice(g_sfx.m_noiseVoice);
}

#include "core/vec2init.h"
#include "core/vec4init.h"
float g_unlockCameraAngles[3] = { 145.0f, 185.0f, 145.0f };       // 0x003EB140
