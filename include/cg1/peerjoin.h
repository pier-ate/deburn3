// Who may talk over the headsets in an online game (push to talk): a small state machine driven by the talk control
// messages (type 3) that the players send each other, with a queue of five statuses to send. One object lies at the start
// of the session's voice part (session +0xFAC, CNetComms in net/netvoice.h). In the PS2 version: CGtNetworkHeadset.
//
// The session and player views below are minimal: the full classes are CNetSession/CNetPlayer
// (include/net/netsession_min.h); these only name what this code touches, at the offsets it
// uses (the message slot's type sits 8 bytes before its message pointer).
#ifndef CG1_PEERJOIN_H
#define CG1_PEERJOIN_H

enum { HEADSET_MAX_PLAYERS = 8, HEADSET_MAX_STATUSES = 5 };

// A message slot of a player.
struct SHeadsetMsgSlot
{
    int            m_type;             // +0x00 the message type (2: voice)
    int            size;
    unsigned char *m_msg;               // +0x08 bit 0 of the first byte: send pending
    int            m_pad[3];
};

struct SHeadsetPlayerView
{
    char         m_pad00[8];
    int          m_id;                  // +0x08
    char         m_pad0c[0x2c - 0x0c];
    SHeadsetMsgSlot m_inSlots[24];         // +0x02C
    SHeadsetMsgSlot m_outSlots[23];        // +0x26C
    char         m_pad494[0x4ac - 0x494];
    int          m_numMsgSlots;         // +0x4AC
};

struct SHeadsetSessionView
{
    char             m_pad00[8];
    SHeadsetPlayerView *m_players[HEADSET_MAX_PLAYERS];  // +0x08
    int              m_numPlayers;      // +0x28
    char             m_pad2c[0x78 - 0x2c];
    int              m_localPlayerId;   // +0x78
};

// The talk control message as it comes (CNetMsgHeader, then the status and its value).
struct SHeadsetControlMessage
{
    unsigned char  m_flags;             // +0x00 bit 0: unhandled
    char           m_pad01[3];
    int            m_from;              // +0x04
    char           m_pad08[4];
    unsigned short m_stamp;             // +0x0C the network clock when it was sent
    char           m_pad0e[2];
    int            m_status;              // +0x10 EHeadsetTalkControlStatus
    unsigned short m_statusValue;              // +0x14 HEADSETSTATUS_TALKING: the time the player may talk
};

enum EHeadsetTalkControlStatus
{
    HEADSETSTATUS_REQUEST_TALK = 1,                // may I talk?
    HEADSETSTATUS_REFUSE_TALK  = 2,                // no
    HEADSETSTATUS_ACCEPT_TALK     = 3,                // yes
    HEADSETSTATUS_FINISHED_TALKING  = 4,                // the player stopped talking
    HEADSETSTATUS_CANCEL_REQUEST   = 5,                // the player gave the request up
    HEADSETSTATUS_TALKING = 6,                // the player talks
};

enum EHeadsetState
{
    HEADSETSTATE_IDLE,                     // nobody talks
    HEADSETSTATE_REQUESTING_TALK,                  // we asked and wait for the answers
    HEADSETSTATE_TALKING,                 // we talk
    HEADSETSTATE_OTHER_REQUESTING_TALK,                  // another player asked and we accepted
    HEADSETSTATE_OTHER_TALKING,               // another player talks
};

// The state machine.
class CNetworkHeadset
{
public:
    void ReceiveStatusMessage(int from, unsigned short value, unsigned short stamp, int status);  // 0x1BED00
    void ReceiveStatusMessageIdle(int status, int from, unsigned short value);                       // 0x1BEA90
    void ReceiveStatusMessageRequestingTalk(int status, int from, unsigned short value);                    // 0x1BEAE0
    void ReceiveStatusMessageOtherPlayerRequestingTalk(int status, int from, unsigned short value);                    // 0x1BEC20
    void ReceiveStatusMessageOtherPlayerTalking(int from, int status, unsigned short value);                 // 0x1BEC90
    void ChangeControlStateToOtherPlayerTalking(int playerId, unsigned short talkTime);                           // 0x1BED80 (this=ESI)
    void SetStatusToSend(int eventType, int eventArg);                                  // 0x1BEDF0 (this=EBX)

    char              m_pad0000[8];
    int               m_state;          // +0x0008 EHeadsetState
    char              m_pad000c[0x81c - 0xc];
    int               m_81c;            // +0x081C
    int               m_820;            // +0x0820
    int               m_finishedTalkValue;           // +0x0824 the value that came when the talker stopped, 0xFFFF: none
    bool              m_started;        // +0x0828
    bool              m_829;            // +0x0829
    char              m_pad082a[0x811c - 0x82a];
    int               m_811c;           // +0x811C
    int               m_8120;           // +0x8120
    char              m_pad8124[4];
    int               m_8128[15];       // +0x8128
    int               m_8164;           // +0x8164
    char              m_pad8168[2];
    bool              m_816a;           // +0x816A
    char              m_pad816b[0x8178 - 0x816b];
    float             m_talkTimeLeft;   // +0x8178 of the player who talks
    float             m_maxTalkTime;           // +0x817C what we get when we begin to talk
    char              m_pad8180[4];
    float             m_stateTime;      // +0x8184
    int               m_requestingPlayerId;           // +0x8188 the other player who asked to talk, -1: none
    int               m_acceptedIds[HEADSET_MAX_PLAYERS];  // +0x818C the players that accepted our request
    int               m_numAccepted;       // +0x81AC
    char              m_pad81b0[0x81d4 - 0x81b0];
    int               m_talkingPlayerId;         // +0x81D4 the player who talks
    SHeadsetSessionView *m_session;        // +0x81D8
    int               m_statusesToSend[HEADSET_MAX_STATUSES];     // +0x81DC EHeadsetTalkControlStatus, 0: empty
    int               m_statusPlayerIds[HEADSET_MAX_STATUSES];  // +0x81F0 who gets them
    bool              m_clearPending;   // +0x8204
};

// The handler of message type 3 (0x1BEA60), registered by CNetPlayer::RegisterMessages.
void HeadsetControlMessageArrivedCallback(SHeadsetControlMessage *packet, int unused, CNetworkHeadset *join);
// Clears the send-pending flag of every player's voice message, out and in (0x1BE9B0).
void __stdcall ClearPendingVoiceMessages(CNetworkHeadset *join);

// The buddy client at 0x57C1CC, seen from this file (cg1/buddyclient.h has the full class), over EA's BuddyApi.
struct BuddyApiRefT;
struct BuddyT;
extern "C" {
BuddyT     *BuddyApiFind(BuddyApiRefT *ref, const char *name);   // 0x211580
const char *BuddyGetPresence(BuddyT *buddy);                     // 0x211380
int         BuddyRosterIsJoinable(BuddyT *buddy);                      // 0x2113D0
}

enum { BUDDY_ERR_NOT_FOUND = 5 };

class CBuddyList
{
public:
    int GetPresence(const char *name, const char **presence);   // 0x1BE940 (this=ECX, name=EAX)
    int IsJoinable(const char *name, bool *joinable);           // 0x1BE970

    char          m_pad000[0x118];
    BuddyApiRefT *m_buddyApi;           // +0x118
};

#endif
