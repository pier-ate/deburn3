// The boot / front-end loader task (vtable 0x3A9154; config/tu_split.csv tu 4, 0x114E0-0x13B20).
// Out-of-line header inlines head the TU (0x114E0-0x11FB0, tracked in src/core/vec4.cpp); own code
// starts at 0x11FB0. include/app/boottask.h describes the class.
#include "core/defs.h"
#include "core/maths.h"
#include "game/input.h"
#include "app/boottask.h"
#include "frontend/online/screens_C_vt_003ABF34.h"

// The active online player's pad.
static __forceinline CPad *ActiveOnlinePad()
{
    return (CPad *)&g_onlinePlayers[g_onlineActivePlayer];
}

// FUNCTION: 0x00011FB0
bool OnlinePadAxis14Latch(char *obj)
{
    CPad *pad = ActiveOnlinePad();
    char *latch = obj + 0x24C;
    float v = pad->Value(14);
    if (Abs(v) < 0.3f) {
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
    if (Abs(v) < 0.3f) {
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
    if (Abs(v) < 0.3f) {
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
    if (Abs(v) < 0.3f) {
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
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012280
bool OnlinePadAxis21Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(21);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012300
bool OnlinePadAxis20Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(20);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012380
bool OnlinePadAxis19Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(19);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012400
bool OnlinePadAxis16Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(16);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012480
bool OnlinePadAxis18Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(18);
    if (Abs(v) < 0.3f)
        return false;
    return true;
}

// FUNCTION: 0x00012500
bool OnlinePadAxis17Active()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(17);
    if (Abs(v) < 0.3f)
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
    if (Abs(v) < 0.3f)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x000126A0
float OnlinePadClamped25()
{
    CPad *pad = ActiveOnlinePad();
    float v = pad->Value(25);
    if (Abs(v) < 0.3f)
        return 0.0f;
    return ClampF(v, -1.0f, 1.0f);
}

// FUNCTION: 0x00012760
void CBootTask::Reset()
{
    mode = 0;
    owner = 0;
    reset = true;
    m_sub.Slot0();
    m_step = 1;
}

// FUNCTION: 0x00013ad0
void CBootTask::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    m_sub.Slot3();
    int *delay = &g_raceStartDelay;
    *delay = 2;
    m_step = 0x18;
}
