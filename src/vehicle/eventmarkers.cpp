// Draws the markers over the road: start, checkpoints, finish, and a crash event's pickups and ramps (0x18BF70).
// See world/eventmarkers.h.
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
#include "game/b3game.h"
#include "game/racers.h"
#include "score/combo.h"

// The file's own constants, in the original's order.
const float krModelFxTime  = 20.0f;
const float krModelFxScale = 2.1f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants485(float r) { return r * krModelFxTime + r * krModelFxScale; }

// Which markers the mode wants (CB3StageLogic::GetCheckpointMarkerFlags).
enum
{
    kMarkerStart         = 0x01,        // the start markers, until the racer has crossed the line
    kMarkerFinishLastLap = 0x02,        // the finish markers, in the last lap
    kMarkerSplit         = 0x04,        // the checkpoints; no mode found asks for them, so they are never drawn
    kMarkerLapLine       = 0x18         // either bit: the finish markers in every lap, before the last one as checkpoints
};

// DrawMarkers must call CPickupMarker::Update through this wrapper, or both change.
static __forceinline void UpdatePickupMarker(CPickupMarker *fx, int player)
{
    fx->Update(player);
}

// FUNCTION: 0x0018bf70
// Draws the markers that the game mode asks for and the racer's lap calls for, as `player` sees them; then, in any game mode,
// the pickups and the ramps' boxes.
void CEventMarkers::DrawMarkers(int player)
{
    bool crashMode = g_game.IsCrashMode();
    CRacer *racer = &g_raceState.racerPool[player];
    unsigned int flags;
    if (g_game.current->mode) {
        CB3StageLogic *mode = g_game.current->mode;     // must be a local
        flags = mode->GetCheckpointMarkerFlags();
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
    if (kMarkerStart & flags) {
        if (p.lap < 0 || (g_game.IsCrashMode() && !RacerNoAwards(racer))) {
            for (int i = 0; i < NumChecks(); i++) {
                CVec4 colour;
                colour.x = 0.5f;
                colour.y = 0.5f;
                colour.z = 0.5f;
                colour.w = 1.0f;
                if (m_lineMarkers[i].m_isFinish)        // never set for these two: a start marker is not drawn
                    m_lineMarkers[i].Draw((int)m_lineMarkers[i].m_texture, &colour);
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
            int material = (int)m_lineMarkers[2 + i].m_texture;
            if (m_lineMarkers[2 + i].m_isFinish) {
                if (flags & kMarkerLapLine)
                    material = (int)m_lineMarkers[2 + i].m_checkTexture;
                m_lineMarkers[2 + i].Draw(material, &colour);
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
            m_splitMarkers[i].Draw((int)m_splitMarkers[i].m_texture, &colour);
        }
    }
    if (g_game.current->mode) {
        for (int i = 0; i < m_places->m_numPickups; i++)
            UpdatePickupMarker((CPickupMarker *)&m_pickups[i], player);
        for (int i = 0; i < m_places->m_numRamps; i++)
            ((CRampMarker *)&m_ramps[i])->Update((int)m_rampTexture);
    }
}
