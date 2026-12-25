// Traffic reactions to racers (config/tu_split.csv tu 516, 0x1A9170-0x1A98C0). Placeholder names.
// Every so often a traffic vehicle looks at the racers near it: one coming up from behind makes it
// move over (ApplyNiceSameWayBehaviour), one ahead of it makes it swerve (ApplyNiceOncomingBehaviour); either may honk.
#include "traffic/trafficcar.h"
#include "debug/entitymgr.h"
#include "core/conv.h"

// Starts honking at racer i (one horn pattern of five, handed out in turn). esc343: the game expands it
// in both callers (0x1A9360 idiv by 5 inline, 0x1A9600 too); plain `inline` left it out of line under
// the driver's -inlT56 thresholds, which cost both callers and DoTraffic's convention (147 -> 70, 213 -> 152).
__forceinline void CB3TrafficVehicle::StartHorn(int i)
{
    if (m_hornState == 0) {
        m_hornCycle = g_trafficHornCycle;
        m_hornState = 2;
        m_hornTime = 0.0f;
        m_hornStep = 0;
        g_trafficHornCycle = (g_trafficHornCycle + 1) % 5;
    }
    m_hornRacer = (signed char)i;
}

// FUNCTION: 0x001a9170
// f9a: MATCH (38 -> 0) with the first loop's difference as a declared-then-assigned CVec4 (`CVec4 rel; rel =
// Vec4Sub(..);`, the esc369 form of 0x1A9360): the game loads row3 before pos and copies the difference for the
// multiply; the loop-head padding went with it. `m_matrix.row[2].Dot(rel)` stays at 38, a `float *` walk 14.
// (history, when NONMATCHING: game this=EAX copied to ESI, now kept in XMM5 and the 0.4 store not tail-merged; ours this direct in ESI, now in XMM2; tried: named CVec4 d in loop 1, dropping the driver inliner-threshold line - both score-neutral; suspect: R3f - our ApplyNiceOncomingBehaviour 0x1A9600 takes this on the stack - push esi - where the game passes ESI; game ApplyNiceOncomingBehaviour re-reads m_route with no route local and keeps dodged in a stack byte, so drop its route local first; esc228: done (ApplyNiceOncomingBehaviour re-reads m_route, neutral for both); DoTrafficBehaviour' only register param is this, so no declaration order applies: the cause is ApplyNiceOncomingBehaviour's this-on-stack entry (R3f); best score 63; hk3_27 tried: `now` read after the vector loop (85), `reacted` inside the speed block (74), else-nested oncoming call (63, same): all no better; esc343: StartHorn __forceinline (the game expands it in both callees) 63 -> 60 and DoTraffic now takes this in EAX (convprobe SAME); left: Oncoming takes this in EDI (game ESI) so ours copies this to EBX/EDI, now XMM2 vs XMM5; an esc44 wrapper on the oncoming call is not needed (same 152 for the callee, 66 for this); best score 60; esc405: with 0x1A9600 matched (GetFrame stand-in this=ECX) 60 -> 38: left the first loop (ours jumps over loop-head padding, `jmp; lea esp,[esp]; nop`, the game has none) and its XMM numbering (game: row3 into XMM0 first, pos-row3 in XMM2 then copied to XMM0 for the multiply))
// Caller 0x1A6E20 (0x1A6B40).
void CB3TrafficVehicle::DoTrafficBehaviour(CTrafficRacer *racers, int count)
{
    // m47x: no CONV_STACK pins here or in the two callees: the conventions come out right without them, and the pins let
    // 0x1A20F0's `view` escape in the whole-program link (17 -> 3 rows there).
    float now = g_worldTime;
    bool reacted = false;

    for (int i = 0; i < count; i++) {
        CVec4 rel;
        rel = Vec4Sub(racers[i].pos, m_matrix.row[3]);
        m_racerAhead[i] = rel.Dot(m_matrix.row[2]);
    }

    if (now > m_nextScan) {
        m_route->m_lateral = 0.0f;
        m_dodgeTime = 1.0f;
        m_nextScan = now;
        if (m_speed > 2.0f) {
            for (int i = 0; i < count; i++) {
                float dist = g_trafficRacerDist[i][m_index];
                if (dist >= 0.0f && dist < 60.0f) {
                    float dot = m_matrix.row[2].Dot(racers[i].dir);
                    if (dot > 0.0f) {
                        if (ApplyNiceSameWayBehaviour(racers, i, dist)) {
                            m_nextScan = now + 0.4f;
                            reacted = true;
                        }
                    } else if (ApplyNiceOncomingBehaviour(racers, i, dist)) {
                        m_nextScan = now + 0.8f;
                        reacted = true;
                    }
                }
            }
            if (reacted)
                return;
        }
        if (m_hornState == 1) {
            m_hornState = 0;
            m_hornRacer = -1;
        }
    }
}

// FUNCTION: 0x001a9360
// esc343: StartHorn expanded inline 147 -> 70. esc369: MATCH from three source changes: racers[i] read at
// each use with no racer pointer local (racer ESI / frame EAX as the game, 70 -> 28), the side vector as a
// declared-then-assigned CVec4 (`CVec4 rel; rel = Vec4Sub(..);`: the game loads row3/row0 before pos, 28 -> 6),
// and the 10 m check nested inside the `dist < 25 && ahead < 0` test (constant hoist order, 6 -> 0).
// A racer coming up behind: move over, away from its side.
bool CB3TrafficVehicle::ApplyNiceSameWayBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_49];

    if (racers[i].m_69) {
        if (dist < 40.0f && !(m_racerAhead[i] > 0.0f && dist >= 25.0f)) {
            CVec4 rel;
            rel = Vec4Sub(racers[i].pos, frame->m.row[3]);
            float side = rel.Dot(frame->m.row[0]);
            if (side > -10.0f && side < 10.0f) {
                m_dodgeTime = MaxF(3.0f, m_dodgeTime);
                if (side > 0.0f)
                    m_route->m_lateral += 1.5f;
                else
                    m_route->m_lateral -= 1.5f;
                return true;
            }
        }
        return false;
    }

    if (dist < 25.0f && m_racerAhead[i] < 0.0f) {
        if (dist >= 10.0f)
            return false;
    }
    CVec4 rel;
    rel = Vec4Sub(racers[i].pos, frame->m.row[3]);
    float side = rel.Dot(frame->m.row[0]);
    if ((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)) {
        m_dodgeTime = MaxF(2.0f, m_dodgeTime);
        if (side > 0.0f)
            m_route->m_lateral += 1.0f;
        else
            m_route->m_lateral -= 1.0f;
        if (m_racerAhead[i] > 10.0f)
            StartHorn(i);
        return true;
    }
    return false;
}

// FUNCTION: 0x001a9600
// (esc405 match: the GetFrame stand-in takes this in ECX like 0x19FFA0, 152 -> 96; ONE `return dodged` at the end
// that the failed tests jump to (the game spills dodged=0 across the GetFrame call: `mov cl,[esp+0x13]`), 96 -> 50;
// the +-20 test as `!(side > -20 && side < 20)`, 50 -> 38; a `&racers[i].pos` pointer (`lea edi,[..+0x30]`), 38 -> 1;
// the GetFrame output local is a CMatrix (0x40 bytes: frame 0x68), 1 -> MATCH.)
// A racer ahead: swerve if it is beside the lane.
bool CB3TrafficVehicle::ApplyNiceOncomingBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_49];
    bool dodged = false;
    bool behind = true;

    if (m_racerAhead[i] < 0.0f) {
        if (dist >= 20.0f)
            return false;
        behind = false;
    }

    const CVec4 *racerPos = &racers[i].pos;
    if (behind) {
        float side = Vec4Sub(*racerPos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!(side > -20.0f && side < 20.0f))
            goto done;
        CMatrix ahead;   // GetFrame writes only the matrix part of a frame (the game's local is 0x40 bytes)
        m_route->GetFrame(m_route->m_30 + m_racerAhead[i] * 0.16666667f, (CTrafficFrame *)&ahead);
        CVec4 d = Vec4Sub(*racerPos, ahead.row[3]);
        float side2 = d.Dot(ahead.row[0]);
        if (!((side2 > -6.0f && side2 < -1.0f) || (side2 > 1.0f && side2 < 6.0f)))
            goto done;
        if (side2 > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    } else {
        float side = Vec4Sub(*racerPos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)))
            goto done;
        if (side > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    }

    dodged = true;
    if (m_racerAhead[i] > 0.0f)
        StartHorn(i);
done:
    return dodged;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_trafficDodgeTime[14] = {            // 0x003A5EA4
    1.0f, 4.0f, 3.0f, 1.5f, 1.5f, 1.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.5f, 3.0f, 0.5f,
};
unsigned char g_trafficHornCycle;                        // 0x00499D20
// ==== end of data ====
