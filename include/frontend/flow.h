// Shared declarations for the front-end menu-flow states (src/frontend/flow/).
#ifndef FRONTEND_FLOW_H
#define FRONTEND_FLOW_H

#include "core/inobject.h"
#include "game/b3game.h"              // feLocalPlayer, resumeRequest
#include "core/textids.h"             // TEXT_, for the headings and messages that a state gives to its screen

#include "frontend/menuflow.h"        // with the ids of the states, kMenuState.. (frontend/menustates.h)
#include "frontend/screenmgr.h"

// The messages of a state machine (EStateMsg in cg1/statemachine.h), under the flow states' names. The parameters are those of
// the states' OnMessage(msg, a, b, c); see the top of frontend/menuflow.h.
enum
{
    FLOW_MSG_INIT   = STATEMSG_INIT,    // sent to every state by CStateMachine::Init
    FLOW_MSG_LEAVE      = STATEMSG_LEAVE,   // b = the state that follows (CState *)
    FLOW_MSG_ENTER  = STATEMSG_ENTER,   // b = the state being left (CState *)
    FLOW_MSG_RESULT = STATEMSG_NOTIFY   // b = the screen's result code
};

// 0x463C48: the training film to play (CB3PlayVideoPage::Show), filled in by the flow states.
struct CFlowFilm
{
    int   film;                        // +0x0 EFeMovie: each training film exists in eight languages; any other language gets the English one
    int   heading;                       // +0x4 its title, a text number
    float length;                        // +0x8 the film's length in seconds
};
#define g_flowFilm IN_OBJECT(g_eventRequest, 0x158, CFlowFilm *)  // 0x00463C48

extern int g_language;                  // 0x0045B9BC

// Its values, in the order of g_onlineLocales (cg1/timer/timer.cpp).
enum ELanguage
{
    LANGUAGE_ENGLISH_UK = 0,            // English outside North America, and any language that has no number here
    LANGUAGE_ENGLISH    = 1,            // American English
    LANGUAGE_JAPANESE   = 2,
    LANGUAGE_GERMAN     = 3,
    LANGUAGE_FRENCH     = 4,
    LANGUAGE_SPANISH    = 5,
    LANGUAGE_ITALIAN    = 6,
    LANGUAGE_KOREAN     = 7,            // 8 is Chinese (XC_LANGUAGE_TCHINESE), with the English texts
    LANGUAGE_PORTUGUESE = 9,
    LANGUAGE_DUTCH      = 10,
    LANGUAGE_SWEDISH    = 11
};
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_eventState IN_OBJECT(g_eventRequest, 0, int *)  // 0x00463AF0 EVENTSTATE_ (game/gamemodes.h), the same as g_eventRequest.m_state

// CStateMachine::Update (0x15570) once more, for the five flow states that keep the save system (g_memCardMaster) going: there the
// game has it inlined.
inline void UpdateStateMachine(CStateMachine *sm)
{
    if (sm->m_current)
        sm->m_current->OnMessage(STATEMSG_UPDATE, sm->m_context, 0, 0);
}

#endif
