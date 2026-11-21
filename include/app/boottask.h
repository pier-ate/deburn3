// The boot / front-end loader task (vtable 0x3A9154, g_game+0x2D0F0; src/app/boottask.cpp,
// config/tu_split.csv tu 4, 0x114E0-0x13B20). A CTaskLink (include/app/racetask.h) with a nested
// member object at +0x1D0 (its own vtable) and a start-up step at +0x244.
// Also holds the controller helpers that head the TU (0x12200-0x12580): the online-lobby pad
// reads, which are CPad::Value calls on the active online player's pad (g_onlinePlayers is the
// array of CPad, stride 0x188).
#ifndef APP_BOOTTASK_H
#define APP_BOOTTASK_H

#include "app/racetask.h"

struct SBootFadeA;
struct SBootFadeB;

// The nested member at +0x1D0: five virtual slots (placeholder names); size 0x74.
class CBootSub
{
public:
    virtual void Slot0();               // slot 0: called by Reset
    virtual void Slot1();
    virtual bool Slot2();               // slot 2: called by Update (0x12AC0), true = take over the view camera
    virtual void Slot3();               // slot 3: called by Stop
    virtual void Slot4(float dt);       // slot 4: per-frame step, called by Update with g_frameTime
    char m_pad04[0x40 - 4];
    class CViewCamera *m_camera;        // +0x40 set by Update (0x12AC0) when Slot2 takes over the view camera
    char m_pad44[0x74 - 0x44];
};

// 0x3A9154
class CBootTask : public CTaskLink
{
public:
    virtual void Reset();               // 0x00012760
    virtual bool Start();
    virtual void Update();
    virtual void Render();
    virtual void Stop();                // 0x00013AD0
    virtual void Slot7();

    void UpdateFade(SBootFadeA *a, SBootFadeB *b);   // 0x00012930 (this=ESI, a=EAX, b on the stack, ret 4)

    char     pad1c4[0x1D0 - 0x1C4];
    CBootSub m_sub;                     // +0x1D0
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
