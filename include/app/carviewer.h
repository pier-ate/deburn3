// The developers' car viewer (CCarViewer, vtable 0x3A9154, g_game+0x2D0F0; src/app/carviewer.cpp): one car on an empty stage, with a camera
// that the pad turns round it (what each button does: CCarViewer::Update). The menus of the retail game never start
// it; SetupCarViewer (game/eventrequest.h) would.
// Also the viewer's reads of the pad (0x11FB0-0x126A0). "OnlinePad" is a misnomer: they read the active player's pad, an
// entry of g_onlinePlayers, which is the array of all CPads (0x188 bytes each).
#ifndef APP_CARVIEWER_H
#define APP_CARVIEWER_H

#include "app/racetask.h"

struct SCarDefinition;                  // physics/cardamage.h
struct SCarDamage;

#include "cg1/childgroup.h"
#include "core/loadsteps.h"

enum { VIEWERSTEP_STAGE = 2 };          // CCarViewer::m_step after LOADSTEP_BEGIN: the memory is free, prepare the stage
enum { VIEWERMODE_BODY = 2 };           // the only mode Prepare sets: the overlay is the debug drawing of the car's body

// The doors, bonnet and boot (UpdateMovingParts).
enum EMovingParts
{
    PARTS_SHUT     = 0,
    PARTS_OPENING  = 1,
    PARTS_OPEN     = 2,
    PARTS_SHUTTING = 3
};

class CCarViewer : public CStageBase
{
public:
    virtual void Construct();               // 0x00012760
    virtual bool Prepare();
    virtual void Update();
    virtual void Render();
    virtual void Release();                // 0x00013AD0

    void UpdateMovingParts(SCarDefinition *car, SCarDamage *damage);    // 0x00012930 (this=ESI, car=EAX, damage on the stack, ret 4)

    char     pad1c4[0x1D0 - 0x1C4];
    CGtCamera m_camera;                  // +0x1D0 (g_game+0x2D2C0); m_40 = the view camera
    char     pad_sub[0x74 - sizeof(CGtCamera)];
    int      m_step;                    // +0x244 start-up step (1 after Construct, 0x18 after Release)
};

extern int g_bootKeepView;              // 0x004A1C70 (non-zero keeps the camera preset)

// The viewer's pad reads. Each notes that the pad was used, as CPad::Value does.
float OnlinePadRightStickX();               // 0x00012580 (the caller ignores the value)
bool  OnlinePadUpHeld();           // 0x00012200 (|value| >= 0.3)
bool  OnlinePadWhiteHeld();          // 0x00012280
bool  OnlinePadBlackHeld();          // 0x00012300
bool  OnlinePadYHeld();          // 0x00012380
bool  OnlinePadAHeld();          // 0x00012400
bool  OnlinePadXHeld();          // 0x00012480
bool  OnlinePadBHeld();          // 0x00012500
bool  OnlinePadLeftThumbPressed(char *obj);  // 0x00011FB0 (edge latch at obj+0x24C)

// Edge latches on the caller's bytes (this = the caller's object; ECX).
bool OnlinePadDownPressed(char *obj);    // 0x00012040 (Value(1), latch obj+0x230)
bool OnlinePadRightThumbPressed(char *obj);   // 0x000120D0 (Value(15), latch obj+0x231)
bool OnlinePadStartPressed(char *obj);   // 0x00012170 (Value(12), latch obj+0x232)
// Value(24)/Value(25) with a 0.3 dead zone, clamped to [-1, 1].
float OnlinePadLeftStickX();             // 0x000125E0
float OnlinePadLeftStickY();             // 0x000126A0

#endif
