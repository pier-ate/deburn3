// The two sound filters of the player's engine sounds (CEngineDsp): creation, and their position in the world.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/defs.h"
#include "audio/dspfilter.h"
#include "camera/enginedsp.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/vec4.h"
#include "core/random.h"
#include "cg1/audioengine.h"

// The file's own constants, in the game's order.
const float krDspGain  = 1.0f;                                          // no reader found
const float krDspLevel = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants408(float r) { return r * krDspGain + r * krDspLevel + r * krTwoPi; }

// Makes the two filters. g_soundFilterOutputs gets two pairs: the output of RenderWare Audio that leads into a filter (0xE, 0xF),
// and the filter's voice. 0x11 and 0x12 are the mix bins that a filter reads and writes. Nothing here writes the fifth entry.
// FUNCTION: 0x001526a0
void CEngineDsp::Init(void *effects)
{
    m_effects = effects;
    g_soundFilterOutputs[0] = 0xE;
    g_soundFilterOutputs[1] = m_filters[0].Create(1, effects, 0x11, 0x11);
    g_soundFilterOutputs[2] = 0xF;
    g_soundFilterOutputs[3] = m_filters[1].Create(2, effects, 0x12, 0x12);
    m_filters[0].m_filter.m_mode = 0;
    m_filters[1].m_filter.m_mode = 0;
    m_active = false;
}

// FUNCTION: 0x00152720
// Moves the voices of both filters to the slot car's position and sets how much of the filter is heard.
void CEngineDsp::Update()
{
    struct SCarMatrix { char pad[0x30]; CVec4 trans; };
    struct SCar { char pad[0x204]; SCarMatrix *matrix; };
    SCar *car = (SCar *)g_slotCars[m_carSlot].car;
    CVec4 pos = car->matrix->trans;
    // Each copy of the position must live in a block of its own, so that both share one place on the stack.
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(m_filters[0].m_voice, &p);
    }
    // The value is a float, although RwDspSetValue is declared with an int.
    RwDspSetValue(m_filters[0].m_voice, *(int *)&m_filters[0].m_filter.m_mix);
    {
        CVec3f p;
        p.x = pos.x;
        p.y = pos.y;
        p.z = pos.z;
        RwDspSetPosition(m_filters[1].m_voice, &p);
    }
    RwDspSetValue(m_filters[1].m_voice, *(int *)&m_filters[1].m_filter.m_mix);
}
int g_soundFilterOutputs[5];                              // 0x0047A064
