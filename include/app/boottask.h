// The boot stage (vtable 0x3A9154, g_game+0x2D0F0; src/app/boottask.cpp): what the game runs from power-on until the front end
// is loaded. Also the reads of the active online player's pad in the lobby (0x12200-0x12580; g_onlinePlayers is the array
// of CPad, stride 0x188).
#ifndef APP_BOOTTASK_H
#define APP_BOOTTASK_H

#include "app/racetask.h"

struct SCarDefinition;                  // physics/cardamage.h
struct SCarDamage;

#include "cg1/childgroup.h"

// The boot stage, vtable 0x3A9154.
class CCarViewer : public CStageBase
{
public:
    virtual void Reset();               // 0x00012760
    virtual bool Start();
    virtual void Update();
    virtual void Render();
    virtual void Stop();                // 0x00013AD0

    void UpdateMovingParts(SCarDefinition *car, SCarDamage *damage);    // 0x00012930 (this=ESI, car=EAX, damage on the stack, ret 4)

    char     pad1c4[0x1D0 - 0x1C4];
    CChildGroup m_sub;                  // +0x1D0 (g_game+0x2D2C0); m_40 = the view camera
    char     pad_sub[0x74 - sizeof(CChildGroup)];
    int      m_step;                    // +0x244 start-up step (1 after Reset, 0x18 after Stop)
};

extern int g_bootKeepView;              // 0x004A1C70 (non-zero keeps the camera preset)

// Online-lobby pad reads (the active online player's pad; each notes activity like CPad::Value).
float OnlinePadValue26();               // 0x00012580 (the caller ignores the value)
bool  OnlinePadAxis0Active();           // 0x00012200 (|value| >= 0.3)
bool  OnlinePadAxis21Active();          // 0x00012280
bool  OnlinePadAxis20Active();          // 0x00012300
bool  OnlinePadAxis19Active();
bool  OnlinePadAxis16Active();          // 0x00012400
bool  OnlinePadAxis18Active();          // 0x00012480
bool  OnlinePadAxis17Active();          // 0x00012500
bool  OnlinePadAxis14Latch(char *obj);  // 0x00011FB0 (edge latch at obj+0x24C)          // 0x00012380

// Edge latches on the caller's bytes (this = the caller's object; ECX).
bool OnlinePadAxis1Latch(char *obj);    // 0x00012040 (Value(1), latch obj+0x230)
bool OnlinePadAxis15Latch(char *obj);   // 0x000120D0 (Value(15), latch obj+0x231)
bool OnlinePadAxis12Latch(char *obj);   // 0x00012170 (Value(12), latch obj+0x232)
// Value(24)/Value(25) with a 0.3 dead zone, clamped to [-1, 1].
float OnlinePadClamped24();             // 0x000125E0
float OnlinePadClamped25();             // 0x000126A0

#endif
