// audio_r408. Part of audio_019.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/oldnames.h"
#include "core/defs.h"
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/vec4.h"
#include "core/random.h"
#include "cg1/audioengine.h"

// The file's own constants, in the game's order (row 408 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krDspGain  = 1.0f;                                          // no reader found
const float krDspLevel = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants408(float r) { return r * krDspGain + r * krDspLevel + r * krTwoPi; }

// FUNCTION: 0x001526a0
void CEngineDsp::Init(void *effects)
{
    *(void **)((char *)this + 0x1A0) = effects;
    g_soundEngineTable2[0] = 0xE;
    g_soundEngineTable2[1] = m_filters[0].Create(1, effects, 0x11, 0x11);
    g_soundEngineTable2[2] = 0xF;
    g_soundEngineTable2[3] = m_filters[1].Create(2, effects, 0x12, 0x12);
    *(int *)&m_filters[0] = 0;
    *(int *)&m_filters[1] = 0;
    *(char *)this = 0;
}

// FUNCTION: 0x00152720
// Moves the position of both filter handles of this player to the slot car's position.
void CEngineDsp::Func_152720()
{
    char *self = (char *)this;
    struct SCarMatrix { char pad[0x30]; CVec4 trans; };
    struct SCar { char pad[0x204]; SCarMatrix *matrix; };
    SCar *car = (SCar *)g_slotCars[*(int *)(self + 0x1A4)].car;
    CVec4 pos = car->matrix->trans;
    // g17: each 3-float copy lives in its own block. RwDspSetPosition is RenderWare code, so the copies escape,
    // and the game still gives both one slot (frame 0x20): only a scope end allows that. At function scope the
    // whole-program link kept two slots (frame 0x30, 21); the harness stand-in keeps no pointer and hid it.
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(*(int *)(self + 0x11C), &p);
    }
    RwDspSetValue(*(int *)(self + 0x11C), *(int *)(self + 0xF0));
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(*(int *)(self + 0x190), &p);
    }
    RwDspSetValue(*(int *)(self + 0x190), *(int *)(self + 0x164));
}
int g_soundEngineTable2[5];                              // 0x0047A064
