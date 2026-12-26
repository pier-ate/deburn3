// Vehicle model lights and effects per frame (provisional; config/tu_split.csv tu 488,
// 0x18BF70-0x18C260).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "vehicle/vehiclemodelset.h"
#include "core/vec4.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "score/combo.h"

// The file's own constants, in the game's order (row 485 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krModelFxTime  = 20.0f;
const float krModelFxScale = 2.1f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants485(float r) { return r * krModelFxTime + r * krModelFxScale; }

// The game-mode rules object's slot 15 (+0x3C): which model lights to show. gamemode.h declares
// the slot as `void V15()`: MERGE ITEM (should be `int LightFlags()`).
class CLightRules
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14();
    virtual unsigned int LightFlags();  // slot 15
};

// CRaceProgress+0x2DC (racer+0x13AC): game/racers.h has no field for it yet (MERGE ITEM).
static inline int RacerLapsToGo(const CRaceProgress &p) { return *(const int *)((const char *)&p + 0x2DC); }

enum
{
    kLightBrake     = 0x01,
    kLightLastLap   = 0x02,
    kLightIndicator = 0x04,
    kLightAlt       = 0x18
};

// esc426 (esc44 wrapper): CModelFx1::Update takes this in EBX; called straight from UpdateLights' aligned
// body it lost the register convention (16-class caller re-homes an EBX param), which also moved our this to EBX.
static __forceinline void UpdateFx1(CModelFx1 *fx, int player)
{
    fx->Update(player);
}

// FUNCTION: 0x0018bf70
// Sets the colours of the brake, rear and indicator lights for the given player's car and
// updates the model's effects.
void CVehicleModelSet::UpdateLights(int player)
{
    bool replay = g_game.IsShowingReplay();
    CRacer *racer = &g_raceState.racerPool[player];
    unsigned int flags;
    if (g_game.current->mode) {
        CB3GameMode *mode = g_game.current->mode;     // esc524: this local is load-bearing (without it: 10 regalloc)
        flags = ((CLightRules *)mode)->LightFlags();
    } else
        flags = 0;
    bool lastLap = false;
    int numRear = NumRearLights();
    if (replay) {
        lastLap = false;        // redundant, but the game stores it (removing it costs the MATCH: 60)
        numRear = 0;
    }
    CRaceProgress &p = racer->progress;
    if ((flags & kLightLastLap) && RacerLapsToGo(p) > 0 && p.numLaps > 0 && p.lap >= p.numLaps - 1)
        lastLap = true;
    if (kLightBrake & flags) {
        if (p.lap < 0 || (g_game.IsShowingReplay() && !RacerNoAwards(racer))) {
            for (int i = 0; i < NumBrakeLights(); i++) {
                CVec4 colour;
                colour.x = 0.5f;
                colour.y = 0.5f;
                colour.z = 0.5f;
                colour.w = 1.0f;
                if (m_brakeLights[i].on)
                    m_brakeLights[i].light.SetColour(m_brakeLights[i].material, &colour);
            }
        }
    }
    if ((flags & kLightAlt) && RacerLapsToGo(p) > 0 && p.lap >= 0) {
        if (p.numLaps > 0 && p.lap >= p.numLaps - 1)
            flags = (flags & ~kLightAlt) | kLightLastLap;
    } else if (!lastLap) {
        goto indicators;
    }
    if (numRear > 0) {
        CVec4 colour;
        colour.x = 0.5f;
        colour.y = 0.5f;
        colour.z = 0.5f;
        colour.w = 1.0f;
        for (int i = 0; numRear; i++, numRear--) {
            int material = m_rearLights[i].material;
            if (m_rearLights[i].on) {
                if (flags & kLightAlt)
                    material = m_rearLights[i].altMaterial;
                m_rearLights[i].light.SetColour(material, &colour);
            }
        }
    }
indicators:
    if (flags & kLightIndicator) {
        for (int i = 0; i < GetAltValue(); i++) {
            CVec4 colour;
            colour.x = 0.375f;
            colour.y = 0.125f;
            colour.z = 0.125f;
            colour.w = 1.0f;
            m_indicators[i].light.SetColour(m_indicators[i].material, &colour);
        }
    }
    if (g_game.current->mode) {
        for (int i = 0; i < m_altData->m_numFx1; i++)
            UpdateFx1(&m_fx1[i], player);
        for (int i = 0; i < m_altData->m_numFx2; i++)
            m_fx2[i].Update(m_454);
    }
}
