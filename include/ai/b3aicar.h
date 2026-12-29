// A car driven by the AI (vtable 0x3B1204): the racer with its planner. The same object as game/racers.h's CRacer (RacerOf).
#ifndef AI_B3AICAR_H
#define AI_B3AICAR_H

#include "ai/aiplanner.h"
#include "vehicle/modelbase.h"

class CB3AICar : public CPlannedCar             // slots 3, 5, 6, 8 and 9: vehicle/modelbase.h
{
public:
    virtual bool Prepare();                       // 0x1706A0 (result in AL: true when the model is loaded and the driver ready)
    virtual void Update();                       // 0x170820
    virtual void Release();                       // 0x170990 (stops the engine sound, frees the model: ReleaseBase)
    virtual void StopCrashing();                       // 0x1709B0 (the crash is over: back on the road)
    virtual bool PrepareSound();                       // 0x171100

    // 0x18DD20 is the family base's own slot 2 (vehicle/modelbase.h); this must call it qualified.
    void ReleaseBase() { ((CB3RaceCar *)this)->CB3RaceCar::Release(); }
    static void __stdcall PutBackOnRoad(CB3AICar *d, bool fromRight);   // 0x1709F0 (ret 8, both on the stack)
    void UpdateDead();                        // 0x1714C0 (this=ECX)
    void CheckSunkBelowRoad();                         // 0x1712E0 (this=EAX; called from Update 0x170820)
    void UpdateAICheckpoint();                         // 0x1711B0 (this=ECX; called from Update 0x170820 and CB3PlayerCar::Update 0x18C510)

    char    m_pad04[0x10 - 4];
    float   m_matrix[4][4];                         // +0x10 where the car is drawn (a CMatrix)
    char    m_pad50[0x18FA - 0x50];
    bool    m_crashing;                             // +0x18FA
    bool    m_stoppedCrashing;                             // +0x18FB
    char    m_pad18FC[0x1920 - 0x18FC];
    int     m_kind;                             // +0x1920
    char    m_pad1924[0x19A8 - 0x1924];
    bool    m_active;                             // +0x19A8
    char    m_pad19A9[0x19C0 - 0x19A9];
    CVec4   m_driveDir;                             // +0x19C0
    CVec4   m_lastDriveDir;                             // +0x19D0
    char    m_pad19E0[0x1A00 - 0x19E0];
    CAIPlanner m_planner;                       // +0x1A00
    char    m_pad21A0[0x2410 - 0x21A0];
    unsigned char m_checkpoint;                       // +0x2410
    char    m_pad2411[0x2440 - 0x2411];
    struct CCarEntity *m_car;                       // +0x2440
    char    m_pad2444[0x245E - 0x2444];
    bool    m_skipNextUpdate;                       // +0x245E
    char    m_pad245F[0x2464 - 0x245F];
    int     m_loadState;                             // +0x2464
};
typedef char CheckSize_CB3AICar[sizeof(CB3AICar) == 0x2470 ? 1 : -1];

#endif
