// The camera states of a player's flow (race/playerflow.h) that keep little or nothing of their own. They are constructed in
// game/gameobj.cpp (0x15900), which therefore holds their tables 0x3A9044 .. 0x3AA0DC.
// The file that handles a state's messages stands above its class.
#ifndef RACE_FLOWSTATES_H
#define RACE_FLOWSTATES_H

#include "cg1/statemachine.h"

struct CB3PlayerCameraManager;

// Plays the camera request it is entered with (src/race/requestcamerastate.cpp).
class CB3PlayerCameraStatePlayer : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168CF0
};

// Steps the player's track of camera keys (CB3PlayerCameraManager::m_camera) while g_cameraEditorMode is 2 or 3. Left over from the
// developers' camera editor: nothing found enters it (src/race/editorcamerastate.cpp).
class CB3PlayerCameraStateEditor : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168260

    CgsID m_prevId;                     // +0x18
};

// Runs the crash camera (CB3CrashCameraDirector) until a notification leads to another state (src/race/crashmodecamerastate.cpp).
class CB3PlayerCameraStateCrashMode : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x167F50
};

// The replay: watches the player's car from the side of the road, from a new place every few seconds (src/race/replaycamerastate.cpp).
class CB3PlayerCameraStateReplay : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168E50

    void SetNextCut(CB3PlayerCameraManager *flow);   // 0x168D60 (this=ECX, flow=EAX)

    float m_time;                       // +0x18 time since the shot began
    float m_wait;                       // +0x1C how long it lasts
};

// Before the start of an event: in a crash event (but not the online Crash Party) a camera move over the junction, else the view
// behind the car (src/race/introcamerastate.cpp).
class CB3PlayerCameraStateIntro : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168A40

    static void Begin(CB3PlayerCameraManager *flow);   // 0x168B80 (flow=EAX)
};

// Remembers which state comes next and goes there when the world is loaded (src/race/waitcamerastate.cpp).
class CB3PlayerCameraStateInactive : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x1682A0

    CgsID m_next;                       // +0x18
};

// The developers' free camera; remembers the state to return to. Nothing found enters it (src/race/debugcamerastate.cpp).
class CB3PlayerCameraStateDebug : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168170

    CgsID m_prevId;                     // +0x18
};

// Watches the player's own racer from a place ahead on the road (src/race/outrocamerastate.cpp).
class CB3PlayerCameraStateOutro : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168BF0
};

#endif
