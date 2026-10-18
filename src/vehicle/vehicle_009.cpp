// Vehicle model lights and effects per frame (provisional; config/tu_split.csv tu 488,
// 0x18BF70-0x18C260).
#include "vehicle/vehiclemodelset.h"
#include "core/vec4.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "score/combo.h"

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

// FUNCTION: 0x0018bf70  (NONMATCHING: this lands in EBX instead of ESI and the replay flag is spilled. esc15: the Fx stand-ins were being inlined (now noinline); CModelFx1 (0x17CBB0, this=EBX direct) still gets this re-homed on the stack, because this function holds CVec4 locals: a 16-class caller re-homes its callees' EBX parameters (research/phase4/conventions/e43_ebxaligned.cpp), and the game's exception here is unexplained)
// Sets the colours of the brake, rear and indicator lights for the given player's car and
// updates the model's effects.
void CVehicleModelSet::UpdateLights(int player)
{
    bool replay = g_game.IsShowingReplay();
    CRacer *racer = &g_raceState.racerPool[player];
    unsigned int flags;
    if (g_game.current->mode)
        flags = ((CLightRules *)g_game.current->mode)->LightFlags();
    else
        flags = 0;
    bool lastLap = false;
    int numRear = NumRearLights();
    if (replay) {
        lastLap = false;
        numRear = 0;
    }
    CRaceProgress &p = racer->progress;
    if ((flags & kLightLastLap) && RacerLapsToGo(p) > 0 && p.numLaps > 0 && p.lap >= p.numLaps - 1)
        lastLap = true;
    if (flags & kLightBrake) {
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
        for (CLightSlot *l = m_rearLights; numRear; l++, numRear--) {
            if (l->on) {
                int material = l->material;
                if (flags & kLightAlt)
                    material = l->altMaterial;
                l->light.SetColour(material, &colour);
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
            m_fx1[i].Update(player);
        for (int i = 0; i < m_altData->m_numFx2; i++)
            m_fx2[i].Update(m_454);
    }
}
