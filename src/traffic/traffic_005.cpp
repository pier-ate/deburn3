// Traffic reactions to racers (config/tu_split.csv tu 516, 0x1A9170-0x1A98C0). Placeholder names.
// Every so often a traffic vehicle looks at the racers near it: one coming up from behind makes it
// move over (ApplyNiceSameWayBehaviour), one ahead of it makes it swerve (ApplyNiceOncomingBehaviour); either may honk.
#include "traffic/trafficcar.h"
#include "debug/entitymgr.h"
#include "core/conv.h"

// Starts honking at racer i (one horn pattern of five, handed out in turn).
inline void CB3TrafficVehicle::StartHorn(int i)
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

// FUNCTION: 0x001a9170  (NONMATCHING: game this=EAX copied to ESI, now kept in XMM5 and the 0.4 store not tail-merged; ours this direct in ESI, now in XMM2; tried: named CVec4 d in loop 1, dropping the driver inliner-threshold line - both score-neutral; suspect: R3f - our ApplyNiceOncomingBehaviour 0x1A9600 takes this on the stack - push esi - where the game passes ESI; game ApplyNiceOncomingBehaviour re-reads m_route with no route local and keeps dodged in a stack byte, so drop its route local first; esc228: done (ApplyNiceOncomingBehaviour re-reads m_route, neutral for both); DoTrafficBehaviour' only register param is this, so no declaration order applies: the cause is ApplyNiceOncomingBehaviour's this-on-stack entry (R3f); best score 63; hk3_27 tried: `now` read after the vector loop (85), `reacted` inside the speed block (74), else-nested oncoming call (63, same): all no better)
// Caller 0x1A6E20 (0x1A6B40).
void CB3TrafficVehicle::DoTrafficBehaviour(CTrafficRacer *racers, int count)
{
    CONV_STACK(racers);
    float now = g_worldTime;
    bool reacted = false;

    for (int i = 0; i < count; i++)
        m_racerAhead[i] = Vec4Sub(racers[i].pos, m_matrix.row[3]).Dot(m_matrix.row[2]);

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

// FUNCTION: 0x001a9360  (NONMATCHING: register allocation of i/racer (game EBX/ESI, here ESI/EDI+EAX); the branches and constants match)
// A racer coming up behind: move over, away from its side.
bool CB3TrafficVehicle::ApplyNiceSameWayBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CONV_STACK(racers); CONV_STACK(i); CONV_STACK(dist);
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_49];
    CTrafficRacer *racer = &racers[i];

    if (racer->m_69) {
        if (dist < 40.0f && !(m_racerAhead[i] > 0.0f && dist >= 25.0f)) {
            float side = Vec4Sub(racer->pos, frame->m.row[3]).Dot(frame->m.row[0]);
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

    if (dist < 25.0f && m_racerAhead[i] < 0.0f && dist >= 10.0f)
        return false;
    float side = Vec4Sub(racer->pos, frame->m.row[3]).Dot(frame->m.row[0]);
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

// FUNCTION: 0x001a9600  (NONMATCHING: the game calls CVec4::Dot out of line (0x13C60) only for side2 and keeps this in ESI; with the game's inliner thresholds (esc27, driver /d2:"-inlT56 -inlfcsw20") the diff score drops 251 -> 213, but this build then also out-lines a second Dot (3 calls vs 2) as the whole-program ltcgfull link does too, and puts this on the stack; esc228: no route local (m_route re-read, as the game) is score-neutral (213): this stays on the stack, ours keeps m_route in ESI; the game also returns early (`xor al,al; pop; ret 8`) for dist >= 20 and keeps dodged in a stack byte; not a declaration order case (racers/i are stack params, dist XMM0); best score 213)
// A racer ahead: swerve if it is beside the lane.
bool CB3TrafficVehicle::ApplyNiceOncomingBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CONV_STACK(racers); CONV_STACK(i);
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_49];
    bool dodged = false;
    bool behind = true;

    if (m_racerAhead[i] < 0.0f) {
        if (dist >= 20.0f)
            return false;
        behind = false;
    }

    CTrafficRacer *racer = &racers[i];
    if (behind) {
        float side = Vec4Sub(racer->pos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (side <= -20.0f || side >= 20.0f)
            return dodged;
        CTrafficFrame ahead;
        m_route->GetFrame(m_route->m_30 + m_racerAhead[i] * 0.16666667f, &ahead);
        CVec4 d = Vec4Sub(racer->pos, ahead.m.row[3]);
        float side2 = d.Dot(ahead.m.row[0]);
        if (!((side2 > -6.0f && side2 < -1.0f) || (side2 > 1.0f && side2 < 6.0f)))
            return dodged;
        if (side2 > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    } else {
        float side = Vec4Sub(racer->pos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)))
            return dodged;
        if (side > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    }

    dodged = true;
    if (m_racerAhead[i] > 0.0f)
        StartHorn(i);
    return dodged;
}
