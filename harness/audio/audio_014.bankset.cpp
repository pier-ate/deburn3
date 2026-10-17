// p278: stand-ins for CVehicleSoundBank::Set (0x149730): the front-end car pointer, the emitter and
// DSP updates its curve groups drive.
#include "common/conv.h"
#include "audio/engineaudio.h"
#include "camera/enginedsp.h"
#include "camera/emitterspec.h"

static void (*volatile g_bsFp)();
volatile int g_bsSink;
struct CCarEntity;
CCarEntity *g_playerCar;
void *volatile harness_escape_bs[] = {&g_playerCar};

// 0x159240: player=EAX, settings=ECX.
void UpdateEngineDsp(int player, const SDspSettings *settings)
{
    // esc211: settings as a shift count pins it to ECX (as a plain first use it went to the stack, R2,
    // or took EAX).
    g_bsSink = player << (int)settings;
    g_bsSink = (int)settings->m_mix;
    g_bsFp();
}
// 0x159060: this=EDI, balance=ESI (both kept across calls), voice and two floats on the stack (ret 0xC).
void CEngineEmitterPlayer::PlaceEmitter(SVoice *voice, float scaleL, float scaleR, const SBalance *bal)
{
    CONV_STACK(voice);
    CONV_STACK(scaleL);
    CONV_STACK(scaleR);
    g_bsSink = (int)voice + (int)scaleL;
    g_bsFp();
    g_bsSink = ((int *)this)[0] + (int)scaleR + (int)bal->scaleL;
    g_bsFp();
    g_bsSink = ((int *)this)[1] + (int)bal->scaleR;
}
