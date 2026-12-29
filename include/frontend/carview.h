// Widget CB3CarViewComponent (g_widgetMgr+0x60C0, size 0x100): the car on its stage (src/frontend/widgets/carstats.cpp). A
// camera (+0x20), the picture of noise that covers a change of car (+0xB0), a flash (+0xF0), and two show cars that take
// turns. It also fetches the weight and top speed of the cars, which the widget CB3CarStatsComponent shows.
#ifndef FRONTEND_CARVIEW_H
#define FRONTEND_CARVIEW_H

#include "core/inobject.h"
#include "frontend/feheap.h"
#include "frontend/component.h"
#include "frontend/scrollbar.h"         // CFeSprite
#include "core/vec4.h"
#include "core/defs.h"             // CgsID

// One showroom car (5 x 0x2470 bytes at 0x73F190; a vehicle model: matrix at +0x10 with the position at +0x40, lights at
// +0x6C, height of the front and rear axle at +0x560 / +0x568).
struct CFeShowCar
{
    void **vtbl;                        // +0x00 (slot 2, +8: release; called as thiscall)
    char   m_pad04[0x10 - 0x4];
    CVec4  m_matrix[4];                 // +0x10 a CMatrix, row 3 = the position (core/matrix.h must not be included here)
    struct SCarPartModel *m_model;      // +0x50 (physics/cardamage.h)
    char   m_pad54[0x69 - 0x54];
    unsigned char colour;                 // +0x69 the colour
    char   m_pad6A[0x6c - 0x6a];
    float  m_lights[9];                 // +0x6C
    char   m_pad90[0x560 - 0x90];
    float  m_frontAxleHeight;           // +0x560
    float  m_pad564;
    float  m_rearAxleHeight;            // +0x568
    char   m_pad56C[0x1970 - 0x56c];
    int    m_carId[2];                  // +0x1970 a CgsID in two halves (-1: none)
    char   m_pad1978[0x1980 - 0x1978];
    int    m_category;                  // +0x1980 g_vehicleCategory of the car
    char   m_pad1984[0x2470 - 0x1984];
};
#define g_feShowCars IN_OBJECT(g_world, 0x130790, CFeShowCar (*)[])  // 0x0073F190
// The show cars are the AI drivers of a race: game/racers.h g_raceState.aiDrivers[5], table 0x3B1204.
// The showroom car seen through its vtable (the objects are raw storage here).
struct CFeShowCarIface
{
    virtual void Prepare() = 0;
    virtual void Update() = 0;
    virtual void Release() = 0;         // +8
};

class CB3CarViewComponent : public CFeWidget
{
public:
    enum                                // m_loadStep
    {
        LOAD_IDLE   = 0,                // the wanted car is shown
        LOAD_CHANGE = 1                 // another one is being read
    };
    enum                                // m_noiseState: the picture of noise that covers the change
    {
        NOISE_FULL     = 0,
        NOISE_FADE_OUT = 1,
        NOISE_GONE     = 2,
        NOISE_FADE_IN  = 3
    };
    enum                                // m_shot, of the camera of the unlock screens
    {
        SHOT_WAIT   = 0,                // until the car is there
        SHOT_FRONT  = 1,
        SHOT_REAR   = 2,
        SHOT_SIDE   = 3,
        SHOT_CIRCLE = 4
    };

    void UpdateFrame(int arg);
    void Release();                     // 0xC1530 (this=ECX)

    void Init();                        // 0xBFC40 (this=ESI)
    bool Prepare(bool flash, char aside);   // 0xBFCB0 (this=EBX, flash=AL, aside=CL): Open, returns true
    void SetSelection(CgsID id, int colour);    // 0xC0020 (this=EAX, id and colour on the stack, ret 0xC)
    void SetCarColour(int colour);      // 0xC0060 (this=EAX, colour on the stack, ret 4)
    void StartFlash(float length);      // 0xC1270 (this=EAX, length on the stack, ret 4)
    void UpdateFlash(float dt);         // 0xC12A0 (this=EAX, dt on the stack, ret 4)
    void UnregisterValues(int slot);    // 0xC01E0 (this on the stack, slot=ESI, ret 4)
    void UpdateLoadState();                  // 0xC0230 (this=EDI)
    void UpdateUnlockCamera(int dt);            // 0xC0960 (this=ESI, dt bits on the stack, ret 4)
    void UpdateTurntable(int dt);            // 0xC07E0 (this=ESI, dt bits on the stack, ret 4)
    void UpdateCameraNoise(int dt);            // 0xC1350 (this=ESI, dt bits on the stack, ret 4)

    char           m_introDone;                // +0x0C
    char           m_pad0D[3];
    float          m_phys[2][2];        // +0x10 per show car: [0] the mass in kg, [1] the top speed in boost
    CGtCamera    m_component;        // +0x20 (0x50 bytes)
    CVec4          m_lookAt;            // +0x70 the point the camera looks at
    float          m_cameraHeight;                // +0x80
    float          m_cameraDistance;                // +0x84
    float          m_cameraAngle;                // +0x88
    float          m_zoom;                // +0x8C
    char           m_carAside;                // +0x90
    char           m_pad91[0x98 - 0x91];
    CgsID          m_vehicle;           // +0x98 the car that is wanted (0 = none)
    char           m_colour;                // +0xA0 and its colour
    char           m_padA1[3];
    int            m_loadStep;                // +0xA4
    int            m_noiseState;                // +0xA8
    char           m_shownSlot;                // +0xAC the show car used last (index into g_feShowCars); the next one goes into the other
    signed char    m_loadingSlot;             // +0xAD the show car that loads, -1 = none
    signed char    m_visibleSlot;             // +0xAE the show car that is seen, -1 = none
    char           m_padAF;
    CFeSprite     *m_noiseSprite;              // +0xB0 the picture of noise
    float          m_time;                // +0xB4
    int            m_random[2];         // +0xB8 state of a random number generator
    float          m_noiseAlpha;                // +0xC0 opacity of the noise (0..1)
    float          m_c4;                // +0xC4 only cleared
    float          m_nextNoiseTime;                // +0xC8 time of the next texture step
    int            m_noiseIndex;                // +0xCC index into m_noiseTextures
    int            m_noiseTextures[5];             // +0xD0 texture ids to step through (0 = none)
    char           m_unlockCamera;                // +0xE4
    char           m_padE5[3];
    int            m_shot;                // +0xE8
    float          m_shotTime;                // +0xEC
    CFeSprite     *m_flash;             // +0xF0
    float          m_flashTime;         // +0xF4
    float          m_flashLength;       // +0xF8
    bool           m_flashing;          // +0xFC
    char           m_padFD[3];
};

typedef char CheckSize_CB3CarViewComponent[sizeof(CB3CarViewComponent) == 0x100 ? 1 : -1];

// 0xC0080 (this and slot on the stack, ret 8): binds the slot's mass and boost speed to the value
// registry under the car's VehiclePhysics settings.
void __stdcall RegisterVehicleValues(CB3CarViewComponent *widget, int slot);

#endif
