// EA online SDK: the values that the game's own files hand to the library too. The game sees the library's functions through
// cg1/lobbyclient.h and cg1/buddyclient.h, which declare them with types of their own, so it can't include the library's headers;
// those and these all include this file.
#ifndef EAONLINE_SHAREDVALUES_H
#define EAONLINE_SHAREDVALUES_H

// what a request wants (ProtoHttpRequest, ProtoHttpT::iMode)
enum
{
    HTTPMODE_HEADER = 1,            // only the header
    HTTPMODE_HEADER_AND_BODY = 2,
    HTTPMODE_BODY = 3,              // any other value does the same
    HTTPMODE_BODY_CUT = 4           // the body; what the buffer has no room for is thrown away
};

// The answers to a friend request (BuddyClientRespondBuddy) and to a game invite (BuddyClientRespondGame): indices of s_apAnswer
// and s_aReplyModes in buddyclient.cpp
enum
{
    BUDDYANSWER_ACCEPT = 0,
    BUDDYANSWER_REJECT = 1,
    BUDDYANSWER_TAKE_BACK = 2,              // not an answer: withdraws our own request or invite
    BUDDYANSWER_BLOCK = 3,                  // friend requests only
    BUDDYANSWER_REMOVE = 4                  // game invites only (for a friend BuddyClientDropRec uses its letter)
};

// What the buddy API hands back when all is well: its functions, its callbacks and BuddyMsgT::iCode. The errors are negative.
enum { BUDDYMSG_NO_ERROR = 0 };

// the states of a session with the lobby server (LobbySessionTransition, LobbySessionT::aState)
enum
{
    LOBBYSESSION_NONE = 0,          // the bottom of the stack
    LOBBYSESSION_CONNECT = 1,       // to be connected
    LOBBYSESSION_SIGN_IN = 2,       // to be signed in
    LOBBYSESSION_TERMS = 3,         // the terms of service have to be accepted: the server refused with 'tosa'
    LOBBYSESSION_SHARE = 4,         // the questions about mail and sharing have to be answered: refused with 'shar'
    LOBBYSESSION_DUPLICATE = 5,     // the sign-in was refused with 'dupl' (elsewhere the server says so of a name that is taken)
    LOBBYSESSION_SIGNED_IN = 6,
    LOBBYSESSION_STATES = 7,
    LOBBYSESSION_BACK = 0x1000      // no state: goes back to the one below (LobbySessionSetState, LobbySessionTransition)
};

#endif
