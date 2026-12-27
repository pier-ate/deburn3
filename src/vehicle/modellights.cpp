// The lights and effects of a vehicle's model, each frame (0x18BF70).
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
#include "vehicle/vehiclemodelset.h"
#include "core/vec4.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "score/combo.h"

// The file's own constants, in the original's order.
const float krModelFxTime  = 20.0f;
const float krModelFxScale = 2.1f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants485(float r) { return r * krModelFxTime + r * krModelFxScale; }

// The game-mode rules object's slot 15 (+0x3C): which model lights to show. gamemode.h declares
// the slot as `void V15()`.
class CLightRules
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual unsigned int LightFlags();  // slot 15
};

// CRaceProgress+0x2DC (racer+0x13AC), for which game/racers.h has no field.
static inline int RacerLapsToGo(const CRaceProgress &p) { return *(const int *)((const char *)&p + 0x2DC); }

enum
{
    kLightBrake     = 0x01,
    kLightLastLap   = 0x02,
    kLightIndicator = 0x04,
    kLightAlt       = 0x18
};

// UpdateLights must call CModelFx1::Update through this wrapper, or both change.
static __forceinline void UpdateFx1(CModelFx1 *fx, int player)
{
    fx->Update(player);
}

// FUNCTION: 0x0018bf70
// Sets the colours of the brake, rear and indicator lights for the given player's car and
// updates the model's effects.
void CVehicleModelSet::UpdateLights(int player)
{
    bool replay = g_game.IsCrashMode();
    CRacer *racer = &g_raceState.racerPool[player];
    unsigned int flags;
    if (g_game.current->mode) {
        CB3StageLogic *mode = g_game.current->mode;     // must be a local
        flags = ((CLightRules *)mode)->LightFlags();
    } else
        flags = 0;
    bool lastLap = false;
    int numRear = NumRearLights();
    if (replay) {
        lastLap = false;        // already false, but must be set again here
        numRear = 0;
    }
    CRaceProgress &p = racer->progress;
    if ((flags & kLightLastLap) && RacerLapsToGo(p) > 0 && p.numLaps > 0 && p.lap >= p.numLaps - 1)
        lastLap = true;
    if (kLightBrake & flags) {
        if (p.lap < 0 || (g_game.IsCrashMode() && !RacerNoAwards(racer))) {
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
