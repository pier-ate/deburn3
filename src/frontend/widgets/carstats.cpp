// The 3D view of a car on SELECT CAR, YOUR GARAGE and the unlock screens. Two show cars take turns: one is seen while the
// next one loads, and a picture of noise ("Camchange") covers the change. The car turns on the spot; for an unlocked car
// the camera first makes four short shots with a flash between them.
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
#include "vehicle/vehiclemodel.h"       // C_vt_003B11A0::SetCar (the show cars)
#include "audio/ambientaudio.h"         // CSfxVoiceOwner::PlayStart
#include "frontend/felobby.h"           // g_carousel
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
const float krDistancePerLength      = 2.8f;
const float krTiltAngle              = 5.0f;
const float krFadeMargin             = 0.05f;
const float krBackwards              = -1.0f;
const float krFlashDelay             = 0.5f;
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
const float krSwingRate              = 0.5f;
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
    CMatrix m;
    m.row[2].v = dir.v;
    m.row[1].v = up.v;
    __m128 a1 = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[0].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[0].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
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
    C_vt_003A9AEC *comp = &m_component;
    comp->Init();
    m_fade = 0;
    m_flash = 0;
    m_vehicle = 0;
    m_shownSlot = 0;
    m_colour = 0;
    m_0c = 0;
    m_slotA = -1;
    m_slotB = -1;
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
    colour = g_feFade.m_white;
    colour.w = alpha;
    spr->SetImage(&kPicturePosition, &kPicturePivot, &kPictureSize, &colour, texture, &kPictureUV0,
                  &kPictureUV1, 0);
}

// FUNCTION: 0x000bfcb0
// Opens the view with no car in it. `flash` chooses the camera of the unlock screens (four shots, a white flash) instead
// of the turning car with the covering picture; `m90` moves the car to one side of the picture. +0xB4 is the clock, +0xB8
// a random number generator's usual start value.
bool CB3CarViewComponent::Prepare(bool flash, char m90)
{
    m_time = 0.0f;
    *(int *)(m_b8 + 4) = 0x02B9D6F8;
    AssignRef(*(int *)m_b8, (int)0xFD462907);   // ONLY-MATCHING: a plain store changes the order of the instructions
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    m_carAside = m90;
    m_unlockCamera = flash;
    m_fade = 0;
    m_flash = 0;
    if (!flash) {
        g_feFade.m_texDict.m_layers[m_layer].mode = 8;
        m_fade = (CFeSprite *)g_feFade.m_texDict.Alloc(tex, m_layer);
    } else {
        g_feFade.m_texDict.m_layers[m_layer].mode = 2;
        m_flash = (CFeSprite *)g_feFade.m_texDict.Alloc(tex, m_layer);
    }
    m_noiseAlpha = krFullScale;
    *(float *)m_c4 = 0.0f;
    m_nextNoiseTime = 0.0f;
    m_noiseTextures[0] = (int)g_feTextures->Find("Camchange");
    m_noiseTextures[1] = (int)g_feTextures->Find("Camchange2");
    m_noiseTextures[2] = (int)g_feTextures->Find("Camchange3");
    m_noiseTextures[3] = (int)g_feTextures->Find("Camchange4");
    m_noiseTextures[4] = (int)g_feTextures->Find("Camchange5");
    CVec4 colour;
    if (m_fade) {
        colour = g_feFade.m_white;
        colour.w = m_noiseAlpha;
        m_fade->SetImage(&kPicturePosition, &kPicturePivot, &kPictureSize, &colour, (CTexture *)m_noiseTextures[0],
                         &kPictureUV0, &kPictureUV1, 0);
    }
    if (m_flash) {
        // must be the same variable as above
        colour = g_feFade.m_white;
        colour.w = 0.0f;
        m_flash->Place(kPicturePosition, kPicturePivot, kPictureSize, colour, Draw2DSprite);
    }
    C_vt_003A9AEC *comp = &m_component;
    comp->Activate();
    g_viewCamera.m_target = (CViewTarget *)comp;
    *(CViewCamera **)((char *)comp + 0x40) = &g_viewCamera;
    float turn = krStartAngle;
    if (m_unlockCamera)
        turn = 0.0f;
    // the camera's distance, angle, zoom and height; the order must stay
    m_cameraDistance = krFirstDistance;
    m_cameraAngle = turn;
    m_zoom = krFullScale;
    m_cameraHeight = krFullScale;
    m_shownSlot = 0;
    m_slotA = -1;
    m_slotB = -1;
    (*(CVec4 *)m_70).v = _mm_setzero_ps();
    *(int *)((char *)&g_feShowCars[0] + 0x1970) = -1;
    *(int *)((char *)&g_feShowCars[0] + 0x1974) = -1;
    int idx = FindCarIndex(-1);
    *(int *)((char *)&g_feShowCars[0] + 0x1980) = idx == -1 ? 0 : g_vehicleCategory[idx];
    *(int *)((char *)&g_feShowCars[1] + 0x1970) = -1;
    *(int *)((char *)&g_feShowCars[1] + 0x1974) = -1;
    idx = FindCarIndex(-1);
    *(int *)((char *)&g_feShowCars[1] + 0x1980) = idx == -1 ? 0 : g_vehicleCategory[idx];
    m_vehicle = 0;
    m_loadStep = 0;
    m_noiseState = 0;
    m_flashing = false;
    g_frontEnd.CloseMovie();
    g_frontEnd.StopMovie();
    g_viewCamera.m_target = (CViewTarget *)comp;
    *(CViewCamera **)((char *)comp + 0x40) = &g_viewCamera;
    m_0c = 0;
    return true;
}

// FUNCTION: 0x000c0020
// Asks for car `id` in colour `c`; UpdateLoadState loads and shows it.
void CB3CarViewComponent::SetSelection(CgsID id, int c)
{
    m_vehicle = id;
    m_colour = c;
    m_shotTime = 0.0f;
    m_shot = 0;
}

// FUNCTION: 0x000c0060
// Gives the shown car colour `v`.
void CB3CarViewComponent::SetSlotFlag(int v)
{
    if (m_slotB > -1)
        g_feShowCars[m_slotB].flag = v;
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
// Fetches the weight and the top speed of show car `slot` from the car's tuning file, for the bars under the car.
void __stdcall RegisterVehicleValues(CB3CarViewComponent *MATCH_VOLATILE widget, int slot)   // ONLY-MATCHING: volatile
{
    char name[16];
    char cfg[0x100];
    CgsIDToString(*(CgsID *)((char *)&g_feShowCars[slot] + 0x1970), name);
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

// A show car (0x2470 bytes, from 0x73F190 on; a vehicle model): matrix at +0x10 with the position at +0x40, model data at
// +0x50, lights at +0x6C, height of the front and rear axle at +0x560 / +0x568, car id at +0x1970. CFeShowCar names only
// the vtable and the flag.
static __forceinline char *ShowCar(int slot) { return (char *)&g_feShowCars[slot]; }
static __forceinline CgsID ShowCarId(int slot) { return *(CgsID *)(ShowCar(slot) + 0x1970); }
static __forceinline void ShowCarReset(int slot)
{
    ((CB3PlayerCar *)ShowCar(slot))->SetCar(~(CgsID)0);
}

// FUNCTION: 0x000c0230 ?UpdateLoadState@CB3CarViewComponent@@QAEXXZ
// Changes the car, called every frame. Step m_loadStep = 0: when another car than the shown one is wanted (m_vehicle), loads it
// into the free show car (m_slotA) and lets the picture of noise appear. Step 1: once the car is loaded and covered, drops
// the old one, places the new one (m_slotB) and sets the camera for its size.
void CB3CarViewComponent::UpdateLoadState()
{
    switch (m_loadStep) {
    case 0:
        if (ShowCarId(m_shownSlot) != m_vehicle) {
            m_slotA = (m_shownSlot + 1) % 2;
            ((CB3PlayerCar *)ShowCar(m_slotA))->SetCar(m_vehicle);
            g_feShowCars[m_slotA].flag = m_colour;
            m_loadStep = 1;
            m_noiseState = 3;
            ((CSfxVoiceOwner *)&g_sfx)->PlayStart();
        }
        break;
    case 1: {
        if (ShowCarId(m_slotA) != m_vehicle) {
            if (ShowCarId(m_slotA) != 0) {
                UnregisterValues(m_slotA);
                ((CFeShowCarIface *)ShowCar(m_slotA))->Release();
                ShowCarReset(m_slotA);
            }
            if (ShowCarId(m_shownSlot) == m_vehicle) {
                m_loadStep = 0;
                m_noiseState = 1;
                m_slotA = -1;
                return;
            }
            ((CB3PlayerCar *)ShowCar(m_slotA))->SetCar(m_vehicle);
        }
        if (ShowCarId(m_slotA) == 0) {
            if (!m_unlockCamera) {
                if (m_noiseState != 0)
                    return;
                m_noiseState = 1;
            }
            if (m_slotB != -1) {
                UnregisterValues(m_slotB);
                ((CFeShowCarIface *)ShowCar(m_slotB))->Release();
                ShowCarReset(m_slotB);
                m_slotB = -1;
            }
            m_shownSlot = m_slotA;
            m_slotB = -1;
            m_slotA = -1;
            m_loadStep = 0;
            return;
        }
        if (!((CB3PlayerCar *)ShowCar(m_slotA))->Prepare())
            return;
        char *car = ShowCar(m_slotA);
        if (!m_unlockCamera) {
            if (m_noiseState != 0)
                return;
            m_noiseState = 1;
        }
        if (m_slotB != -1) {
            UnregisterValues(m_slotB);
            ((CFeShowCarIface *)ShowCar(m_slotB))->Release();
            m_slotB = -1;
        }
        RegisterVehicleValues(this, m_slotA);
        char *mi = *(char **)(car + 0x50);
        ((CVec4 *)(car + 0x40))->v = _mm_setzero_ps();
        float *light = (float *)(car + 0x6C);
        light[0] = 0.3125f;
        light[1] = 0.247825757f;
        light[2] = -0.0931382477f;
        light[3] = 0.15f;
        light[4] = 0.146874994f;
        light[5] = -0.0851906464f;
        light[6] = -0.0785328001f;
        light[7] = -0.118749999f;
        light[8] = 0.065624997f;
        float y = *(float *)(mi + 0x18);
        if (*(signed char *)(mi + 0xD) > 2 && *(float *)(car + 0x568) > *(float *)(car + 0x560)) {
            // Tilts the car about its x axis so that it stands on both axles: the angle of the line from the
            // rear point to the front one (x = along the car, y = height). The steps must stay as they are.
            CVec2 front;
            front.x = *(float *)(mi + 0xBB8);
            CVec2 rear;
            rear.x = *(float *)(mi + 0xC38);
            front.y = *(float *)(car + 0x560);
            rear.y = *(float *)(car + 0x568);
            CVec2 v;
            v = front - rear;
            float k = 1.0f / v.x;
            float ang = AtanDeg(v.y / v.x);
            CMatrix *m = (CMatrix *)(car + 0x10);
            CMatrix rot;
            rot = CMatrix::Rotation(m->row[0], -ang);
            *(float *)(car + 0x48) = -rear.x;
            *m = *m * rot;
            *(float *)(car + 0x48) = 0.0f;
            float ka = k * front.x;
            y = ka * v.y + y;
        }
        *(float *)(car + 0x44) = y;
        m_shownSlot = m_slotA;
        m_slotB = m_slotA;
        m_slotA = -1;
        if (!m_unlockCamera)
            m_cameraAngle = krStartAngle;
        else
            m_cameraAngle = 0.0f;
        mi = *(char **)(car + 0x50);
        CVec4 ext = Vec4Sub(*(CVec4 *)(mi + 0xE80), *(CVec4 *)(mi + 0xE90));
        m_cameraHeight = ext.y * krHeightShare;
        *(CVec4 *)m_70 = ext * krTargetShare;
        ((float *)m_70)[0] = 0.0f;
        ((float *)m_70)[2] = 0.0f;
        m_cameraDistance = *(float *)(*(char **)(car + 0x50) + 0x14) * krDistancePerLength;
        if (m_cameraDistance > 8.0f && 12.0f > m_cameraDistance)
            m_cameraDistance = 8.0f;
        if (!m_unlockCamera)
            SetSlotFlag(g_carousel.SlotIndex(g_carousel.m_selected));
        m_loadStep = 0;
    }
    }
}

#include "core/vec4init.h"

// FUNCTION: 0x000c07e0
// The turning car: moves the camera around it at 20 degrees per second, aimed at the car, and updates the view.
// `dt` holds a float.
void CB3CarViewComponent::UpdateTurntable(int dt)
{
    float ft = *(float *)&dt;
    ((CViewTarget *)&m_component)->m_fov = krViewFov / m_zoom;
    m_cameraAngle = ft * krSpinSpeed + m_cameraAngle;
    if (m_cameraAngle > 360.0f)
        m_cameraAngle = m_cameraAngle - 360.0f;
    CMatrix m;
    m = CMatrix::Rotation(kTurnAxis, m_cameraAngle);
    m.row[3] = m.row[2] * -m_cameraDistance;
    m.row[3].y = m_cameraHeight;
    m = CamLookAt(&m, (const CVec4 *)m_70, &kTurnAxis);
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
    C_vt_003A9AEC *comp = &m_component;
    g_viewCamera.m_target = (CViewTarget *)comp;
    CViewCamera *cam = &g_viewCamera;
    *(CViewCamera **)((char *)g_viewCamera.m_target + 0x40) = cam;
    float step = g_timeStep;
    comp->Notify(step);
    cam->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
}

extern float g_unlockCameraAngles[3];            // 0x003EB140: 145, 185, 145 (camera swing angles)

// FUNCTION: 0x000c0960
// The camera of the unlock screens. m_shot is the shot, m_shotTime its clock: 0 waits for the car, 1 moves across its front, 2
// across its rear, 3 along its side, each ending in a flash; 4 circles it. Distances and heights follow the size of the
// car (`b`: its bounding box, largest corner first). `dt` holds a float.
// The locals of each case must stay in their own block, and the products and sums in their steps.
void CB3CarViewComponent::UpdateUnlockCamera(int dt)
{
    float ft = *(float *)&dt;
    CMatrix cam;
    cam.row[0].v = g_vecX.v;
    cam.row[1].v = g_vecY.v;
    cam.row[2].v = g_vecZ.v;
    cam.row[3].v = g_vecOrigin.v;
    switch (m_shot) {
    case 0: {
        float t = m_shotTime * 0.33333334f;
        cam = CMatrix::Rotation(kTurnAxis, g_unlockCameraAngles[0]);
        cam.row[3] = LerpCall(kSwingStart, kSwingEnd, t);
        if (!m_flashing) {
            if (t > 1.0f && m_slotB != -1) {
                StartFlash(krFlashDelay);
                m_0c = 1;
            }
        }
        if (m_flashing) {
            if (m_flashTime >= 0.06665f) {
                m_shotTime = 0.0f;
                m_shot = 1;
            }
        }
        break;
    }
    case 1: {
        CVec4 a, c;
        float u = m_shotTime * krSwingRate;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bz = b[2];
        float lim = krFarthestDistance;
        float m = MinF(h * krFrontDistancePerHeight, lim);
        float y = m + bz;
        float k = h * krFrontHeightShare;
        cam = CMatrix::Rotation(cam.row[1], (g_unlockCameraAngles[2] - g_unlockCameraAngles[1]) * u + g_unlockCameraAngles[1]);
        CMatrix r2;
        r2 = CMatrix::Rotation(cam.row[0], -5.0f);
        CMatrix r = cam * r2;
        cam = r;
        c.x = b[0]; c.y = k; c.z = y;
        a.x = b[0] * -2.0f; a.y = k; a.z = y - 0.5f;
        cam.row[3] = LerpCall(c, a, u);
        if (!m_flashing) {
            if (m_shotTime + 0.06665f >= krFrontShotLength)
                StartFlash(krFlashDelay);
        }
        if (u >= 1.0f) {
            m_shot = 2;
            m_shotTime = 0.0f;
        }
        break;
    }
    case 2: {
        CVec4 a, c;
        float u = m_shotTime * krSwingRate;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bz = b[6];
        float lim = krFarthestDistance;
        float m = MinF(h * krRearDistancePerHeight, lim);
        float z = bz - m;
        float hh = h * krRearHeightShare;
        cam = CMatrix::Rotation(cam.row[1], krRearTurn);
        CMatrix r2;
        r2 = CMatrix::Rotation(cam.row[0], krRearTilt);
        CMatrix r = cam * r2;
        cam = r;
        a.x = b[4] * -2.0f; a.y = hh; a.z = z;
        c.x = b[4]; c.y = hh; c.z = z;
        cam.row[3] = LerpCall(a, c, u);
        if (!m_flashing) {
            if (m_shotTime + 0.06665f >= krRearShotLength)
                StartFlash(0.5f);
        }
        if (u >= 1.0f) {
            m_shot = 3;
            m_shotTime = 0.0f;
        }
        break;
    }
    case 3: {
        CVec4 a, c;
        float u = m_shotTime * 0.5f;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bx = b[0];
        float lim = 6.5f;
        float m = MinF(h * 2.5f, lim);
        float p = m + bx;
        float k = h * krSideHeightShare;
        cam = CMatrix::Rotation(kTurnAxis, krSideTurn);
        a.x = p; a.y = k; a.z = b[2] + b[0];
        c.x = p; c.y = k; c.z = 0.0f;
        cam.row[3] = LerpCall(a, c, u);
        if (!m_flashing) {
            if (m_shotTime + 0.06665f >= krSideShotLength)
                StartFlash(0.5f);
        }
        if (u >= 1.0f) {
            m_shot = 4;
            m_shotTime = 0.0f;
        }
        break;
    }
    case 4: {
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        m_cameraAngle = m_cameraAngle - ft * krSpinSpeed;
        if (m_cameraAngle > 360.0f)
            m_cameraAngle = m_cameraAngle - 360.0f;
        float s = Sin((m_cameraAngle + 225.0f) * DEG_TO_RAD);
        float lo = b[1];
        float hi = b[5];
        cam = CMatrix::Rotation(kTurnAxis, m_cameraAngle);
        cam.row[3] = cam.row[2] * -m_cameraDistance;
        cam.row[3].y = s * 0.4f + 0.75f;
        cam.row[3].y *= lo - hi;
        cam = CamLookAt(&cam, (const CVec4 *)m_70, &kTurnAxis);
        break;
    }
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(cam);
    C_vt_003A9AEC *comp = &m_component;
    float step = g_timeStep;
    comp->Notify(step);
    ((CViewTarget *)&m_component)->m_fov = krViewFov;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    m_shotTime = ft + m_shotTime;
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
        colour.v = g_feFade.m_white.v;
        float &time = m_flashTime;      // must be a reference
        float t = time + dt;
        float f = t / m_flashLength;
        time = t;
        if (f < krFlashPeak)
            f = f * 7.501875f;
        else
            f = 1.0f - (f - krFlashPeak) * 1.1538018f;
        if (t >= m_flashLength) {
            f = 0.0f;
            m_flashing = false;
        }
        colour.w = f * krFlashAlpha;
        m_flash->colour = colour;
    }
}

// FUNCTION: 0x000c1350
// The picture of noise that covers the change of car: m_noiseState = 0 fully there, 1 fading out, 2 gone (its sound stops),
// 3 fading in. Every 0.05 s it takes the next of the five textures. `dt` holds a float.
void CB3CarViewComponent::UpdateCameraNoise(int dt)
{
    float ft = *(float *)&dt;
    switch (m_noiseState) {
    case 0:
        m_noiseAlpha = 1.0f;
        break;
    case 1:
        m_noiseAlpha = m_noiseAlpha - ft * krTiltAngle;
        if (m_noiseAlpha <= 0.0f) {
            m_noiseState = 2;
            m_noiseAlpha = 0.0f;
        }
        break;
    case 2:
        m_noiseAlpha = 0.0f;
        g_sfx.StopVoice();
        break;
    case 3:
        m_noiseAlpha = ft * krTiltAngle + m_noiseAlpha;
        if (m_noiseAlpha >= 1.0f) {
            m_noiseState = 0;
            m_noiseAlpha = 1.0f;
        }
        break;
    }
    if (m_time > m_nextNoiseTime) {
        int tex = m_noiseTextures[m_noiseIndex];
        if (tex != 0) {
            int *s = (int *)((char *)m_fade + 0x20);
            s[4] = tex;
            s[5] = 0;
            int next = (m_noiseIndex + 1) % 5;
            m_nextNoiseTime = m_time + krFadeMargin;
            m_noiseIndex = next;
        }
    }
    CVec4 colour = g_feFade.m_white;
    colour.w = m_noiseAlpha;
    m_fade->colour = colour;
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
    if (m_slotA != -1) {
        UnregisterValues(m_slotA);
        ((CFeShowCarIface *)& g_feShowCars[m_slotA])->Release();
        m_slotA = -1;
    }
    if (m_slotB != -1) {
        UnregisterValues(m_slotB);
        ((CFeShowCarIface *)& g_feShowCars[m_slotB])->Release();
        m_slotB = -1;
    }
    m_loadStep = 0;
    m_active = false;
    (&m_component)->Stop();
    if (m_fade) {
        g_feFade.m_texDict.Free(m_layer, m_fade);
        m_fade = 0;
    }
    if (m_flash) {
        g_feFade.m_texDict.Free(m_layer, m_flash);
        m_flash = 0;
    }
    ReleaseVoice(g_sfx.m_voice);
}

#include "core/vec2init.h"
#include "core/vec4init.h"
float g_unlockCameraAngles[3] = { 145.0f, 185.0f, 145.0f };       // 0x003EB140
