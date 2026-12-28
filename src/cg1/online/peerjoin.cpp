// Who may talk over the headsets: one player at a time, after the others agreed (push to talk). A console asks with a request;
// when all others accept, it sends "talking" and the time it has.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/peerjoin.h"
#include "net/netsession_min.h"
#include "core/conv.h"
void __stdcall ClearPendingVoiceMessages(CNetworkHeadset *join);

// FUNCTION: 0x001bea60
// A talk control message (type 3) has come.
// ONLY-MATCHING: status, stamp (as an int) and value must be read volatile, in this order, before the flag is stored.
void __cdecl HeadsetControlMessageArrivedCallback(SHeadsetControlMessage *packet, int unused, CNetworkHeadset *join)
{
    if (!(packet->m_flags & 1))
        return;
    // matching: the three fields are loaded before the flag byte is stored; plain reads move past the store
    int status = *(MATCH_VOLATILE int *)&packet->m_status;
    int stamp = *(MATCH_VOLATILE unsigned short *)&packet->m_stamp;
    unsigned short value = *(MATCH_VOLATILE unsigned short *)&packet->m_statusValue;
    packet->m_flags &= ~1;
    join->ReceiveStatusMessage(packet->m_from, value, stamp, status);
}

// FUNCTION: 0x001bea90
// Nobody talks.
void CNetworkHeadset::ReceiveStatusMessageIdle(int status, int from, unsigned short value)
{
    switch (status) {
    case HEADSETSTATUS_TALKING:
        ChangeControlStateToOtherPlayerTalking(from, value);
        break;
    case HEADSETSTATUS_REQUEST_TALK:
        m_requestingPlayerId = from;
        SetStatusToSend(HEADSETSTATUS_ACCEPT_TALK, from);
        m_state = HEADSETSTATE_OTHER_REQUESTING_TALK;
        m_stateTime = 0.0f;
        break;
    }
}

// FUNCTION: 0x001beae0
// We asked to talk: others that ask are refused, one refusal ends our request, and when every player of the session has
// accepted we talk.
void CNetworkHeadset::ReceiveStatusMessageRequestingTalk(int status, int from, unsigned short value)
{
    int ackIdx;
    switch (status) {
    case HEADSETSTATUS_REQUEST_TALK :
        SetStatusToSend(HEADSETSTATUS_REFUSE_TALK, from);
        return;
    case HEADSETSTATUS_REFUSE_TALK :
        SetStatusToSend(HEADSETSTATUS_CANCEL_REQUEST, -1);
        m_state = HEADSETSTATE_IDLE;
        m_stateTime = 0.0f;
        return;
    case HEADSETSTATUS_ACCEPT_TALK :
        {
            int i = 0;
            for (; i < m_numAccepted; i++) {
                if (m_acceptedIds[i] == from)
                    break;
            }
            if (i == m_numAccepted && m_numAccepted < HEADSET_MAX_PLAYERS) {
                if (m_numAccepted < HEADSET_MAX_PLAYERS) {
                    m_acceptedIds[m_numAccepted] = from;
                    m_numAccepted++;
                }
            }
            CNetPlayer *player;
            int playerIdx = 0;
            while (playerIdx < m_session->m_numPlayers) {
                player = m_session->m_players[playerIdx];
                if (player) {
                    for (ackIdx = 0; ackIdx < HEADSET_MAX_PLAYERS; ackIdx++)
                        if (m_acceptedIds[ackIdx] == player->id)
                            break;
                    if (ackIdx == HEADSET_MAX_PLAYERS)
                        return;
                }
                playerIdx++;
            }
            unsigned long localId = m_session->m_localPlayerId;
            m_started = true;
            m_820 = m_81c = 0;
            m_talkingPlayerId = localId;
            m_talkTimeLeft = m_maxTalkTime;
            m_816a = true;
            SetStatusToSend(HEADSETSTATUS_TALKING, -1);
            m_state = HEADSETSTATE_TALKING;
            m_stateTime = 0.0f;
            return;
        }
    case HEADSETSTATUS_TALKING :
        ChangeControlStateToOtherPlayerTalking(from, value);
        return;
    }
}

// FUNCTION: 0x001bec20
// Another player asked to talk and we accepted.
void CNetworkHeadset::ReceiveStatusMessageOtherPlayerRequestingTalk(int status, int from, unsigned short value)
{
    switch (status) {
    case HEADSETSTATUS_REQUEST_TALK:
        SetStatusToSend(HEADSETSTATUS_REFUSE_TALK, from);
        break;
    case HEADSETSTATUS_FINISHED_TALKING:
    case HEADSETSTATUS_CANCEL_REQUEST:
        if (m_requestingPlayerId == from) {
            m_requestingPlayerId = -1;
            m_state = HEADSETSTATE_IDLE;
            m_stateTime = 0.0f;
        }
        break;
    case HEADSETSTATUS_TALKING:
        ChangeControlStateToOtherPlayerTalking(from, value);
        break;
    }
}

// FUNCTION: 0x001bec90
// Another player talks.
void CNetworkHeadset::ReceiveStatusMessageOtherPlayerTalking(int from, int status, unsigned short value)
{
    switch (status) {
    case HEADSETSTATUS_FINISHED_TALKING:
        if (m_talkingPlayerId == from) {
            if (m_8164 != -1 && m_8120 != 0) {
                m_finishedTalkValue = value;
                return;
            }
            m_talkingPlayerId = -1;
            m_requestingPlayerId = -1;
            m_8120 = 0;
            m_8164 = -1;
            m_state = HEADSETSTATE_IDLE;
            m_stateTime = 0.0f;
        }
        break;
    case HEADSETSTATUS_REQUEST_TALK:
        SetStatusToSend(HEADSETSTATUS_REFUSE_TALK, from);
        break;
    }
}

// FUNCTION: 0x001bed00
// The order of the parameters must stay (caller: 0x1BEA60); stamp is not used.
void CNetworkHeadset::ReceiveStatusMessage(int from, unsigned short value, unsigned short stamp, int status)
{
    {
        const void *stampAddr = &stamp;
        (void) stampAddr;
    }
    if (0 > m_session->m_localPlayerId) {
        return;
    }
    switch (m_state) {
    case HEADSETSTATE_IDLE :
        ReceiveStatusMessageIdle(status, from, value);
        return;
    case HEADSETSTATE_REQUESTING_TALK :
        ReceiveStatusMessageRequestingTalk(status, from, value);
        return;
    case HEADSETSTATE_TALKING :
        switch (status) {
        case HEADSETSTATUS_REQUEST_TALK :
            SetStatusToSend(HEADSETSTATUS_REFUSE_TALK, from);
            break;
        }
        return;
    case HEADSETSTATE_OTHER_REQUESTING_TALK :
        ReceiveStatusMessageOtherPlayerRequestingTalk(status, from, value);
        return;
    case HEADSETSTATE_OTHER_TALKING :
        ReceiveStatusMessageOtherPlayerTalking(from, status, value);
        return;
    }
}

// FUNCTION: 0x001bed80
// Another player begins to talk, for `talkTime`. The 60 bytes must be cleared by a loop over bytes.
void CNetworkHeadset::ChangeControlStateToOtherPlayerTalking(int playerId, unsigned short talkTime)
{
    m_talkingPlayerId = playerId;
    m_requestingPlayerId = -1;
    for (int i = 0; i < (int)sizeof(m_8128); i++)
        ((char *)m_8128)[i] = 0;
    m_8164 = -1;
    m_811c = 0;
    m_8120 = 0;
    m_finishedTalkValue = 0xffff;
    m_829 = false;
    m_talkTimeLeft = talkTime;
    ClearPendingVoiceMessages(this);
    m_state = HEADSETSTATE_OTHER_TALKING;
    m_stateTime = 0.0f;
}

// FUNCTION: 0x001bedf0
// Queues a status for player `eventArg` (-1: probably for all). If the queue has leading empty slots it is first shifted
// down so the oldest entry is at the front.
void CNetworkHeadset::SetStatusToSend(int eventType, int eventArg)
{
    bool foundEvent = false;
    int firstUsed;
    for (firstUsed = 0; firstUsed < HEADSET_MAX_STATUSES; firstUsed++) {
        if (foundEvent)
            break;
        if (m_statusesToSend[firstUsed] != 0)
            foundEvent = true;
    }
    if (!foundEvent) {
        m_statusesToSend[0] = eventType;
        m_statusPlayerIds[0] = eventArg;
        return;
    }
    firstUsed--;
    if (firstUsed != 0) {
        int count = 0;
        for (int i = 0; i < HEADSET_MAX_STATUSES - firstUsed; i++) {
            m_statusesToSend[i] = m_statusesToSend[i + firstUsed];
            m_statusPlayerIds[i] = m_statusPlayerIds[i + firstUsed];
            if (m_statusesToSend[i] != 0)
                count = i + 1;
        }
        m_statusesToSend[count] = eventType;
        m_statusPlayerIds[count] = eventArg;
        for (int i = count + 1; i < HEADSET_MAX_STATUSES; i++) {
            m_statusesToSend[i] = 0;
            m_statusPlayerIds[i] = -1;
        }
    } else {
        for (int i = 0; i < HEADSET_MAX_STATUSES; i++) {
            if (m_statusesToSend[i] == 0) {
                m_statusesToSend[i] = eventType;
                m_statusPlayerIds[i] = eventArg;
                return;
            }
        }
    }
}
