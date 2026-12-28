// Draws the markers of the event for one player's view (0x18BF70): the check, finish and split lines, the pickups and the ramps.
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
#include "world/eventmarkers.h"
#include "core/vec4.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "score/combo.h"

// The file's own constants, in the original's order.
const float krModelFxTime  = 20.0f;
const float krModelFxScale = 2.1f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants485(float r) { return r * krModelFxTime + r * krModelFxScale; }

// The game-mode rules object's slot 15 (+0x3C): which markers to show. gamemode.h declares
// the slot as `void V15()`.
class CMarkerRules
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual unsigned int MarkerFlags();  // slot 15
};

enum
{
    kMarkerCheck         = 0x01,        // the check lines before the first lap
    kMarkerFinishLastLap = 0x02,        // the finish line in the last lap
    kMarkerSplit         = 0x04,        // the split lines
    kMarkerLapLine       = 0x18         // the finish line in the other laps, with its second texture
};

// DrawMarkers must call CPickupMarker::Update through this wrapper, or both change.
static __forceinline void UpdatePickupMarker(CPickupMarker *fx, int player)
{
    fx->Update(player);
}

// FUNCTION: 0x0018bf70
// Draws the boards over the lines that the game mode wants to show the given player, then the pickups and the ramps.
void CEventMarkers::DrawMarkers(int player)
{
    bool crashMode = g_game.IsCrashMode();
    CRacer *racer = &g_raceState.racerPool[player];
    unsigned int flags;
    if (g_game.current->mode) {
        CB3StageLogic *mode = g_game.current->mode;     // must be a local
        flags = ((CMarkerRules *)mode)->MarkerFlags();
    } else
        flags = 0;
    bool lastLap = false;
    int numFinishes = NumFinishes();
    if (crashMode) {
        lastLap = false;        // already false, but must be set again here
        numFinishes = 0;
    }
    CRaceProgress &p = racer->progress;
    if ((flags & kMarkerFinishLastLap) && p.numGatesPassed > 0 && p.numLaps > 0 && p.lap >= p.numLaps - 1)
        lastLap = true;
    if (kMarkerCheck & flags) {
        if (p.lap < 0 || (g_game.IsCrashMode() && !RacerNoAwards(racer))) {
            for (int i = 0; i < NumChecks(); i++) {
                CVec4 colour;
                colour.x = 0.5f;
                colour.y = 0.5f;
                colour.z = 0.5f;
                colour.w = 1.0f;
                if (m_checkMarkers[i].on)
                    m_checkMarkers[i].board.Draw(m_checkMarkers[i].material, &colour);
            }
        }
    }
    if ((flags & kMarkerLapLine) && p.numGatesPassed > 0 && p.lap >= 0) {
        if (p.numLaps > 0 && p.lap >= p.numLaps - 1)
            flags = (flags & ~kMarkerLapLine) | kMarkerFinishLastLap;
    } else if (!lastLap) {
        goto indicators;
    }
    if (numFinishes > 0) {
        CVec4 colour;
        colour.x = 0.5f;
        colour.y = 0.5f;
        colour.z = 0.5f;
        colour.w = 1.0f;
        for (int i = 0; numFinishes; i++, numFinishes--) {
            int material = m_finishMarkers[i].material;
            if (m_finishMarkers[i].on) {
                if (flags & kMarkerLapLine)
                    material = m_finishMarkers[i].altMaterial;
                m_finishMarkers[i].board.Draw(material, &colour);
            }
        }
    }
indicators:
    if (flags & kMarkerSplit) {
        for (int i = 0; i < NumSplitMarkers(); i++) {
            CVec4 colour;
            colour.x = 0.375f;
            colour.y = 0.125f;
            colour.z = 0.125f;
            colour.w = 1.0f;
            m_splitMarkers[i].board.Draw(m_splitMarkers[i].material, &colour);
        }
    }
    if (g_game.current->mode) {
        for (int i = 0; i < m_places->m_numPickups; i++)
            UpdatePickupMarker(&m_pickupMarkers[i], player);
        for (int i = 0; i < m_places->m_numRamps; i++)
            m_rampMarkers[i].Update(m_boxTexture);
    }
}
