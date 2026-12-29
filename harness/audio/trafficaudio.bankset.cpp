// p278: stand-ins for CVehicleSoundBank::Update (0x149730): the front-end car pointer, the emitter and
// DSP updates its curve groups drive.
#include "core/inobject.h"
#include "common/conv.h"
#include "audio/engineaudio.h"
#include "camera/enginedsp.h"
#include "audio/engineemitter.h"

static void (*volatile g_bsFp)();
volatile int g_bsSink;
struct CCarEntity;
#define g_playerCar IN_OBJECT(g_world, 0x12dc10, CCarEntity **)  // 0x0073C610
void *volatile harness_escape_bs[] = {&g_playerCar};

// 0x159240: player=EAX, settings=ECX.
void UpdateEngineDsp(const SDspSettings *settings, int player)
{
    // esc211: settings as a shift count pins it to ECX (as a plain first use it went to the stack, R2,
    // or took EAX).
    g_bsSink = player << (int)settings;
    g_bsSink = (int)settings->m_mix;
    g_bsFp();
}
// 0x159060 PlaceEmitter: the real body, harness/audio/trafficaudio.placeemitter.cpp (esc531).
