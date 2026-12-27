/*
 * RenderWare Audio, core: the application's listeners, and which of them hears a sound.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
// RWMATCH-FLAGS: /O2 /Ob1 /G6
#include "renderware/audio/rwalistener.h"

#include <float.h>

// GLOBAL: 0x0041B550
static RwLinkList listeners = {0};
// GLOBAL: 0x0041B558
static RwBool listenersOpen = 0;
// GLOBAL: 0x0041B55C
static RwaListener *currentListener = 0;
// GLOBAL: 0x0041B560
static RwaListenerDistanceCallBack distanceCallBack = 0;       /* nobody in the game sets it */
// GLOBAL: 0x003C1260
static RwUInt32 selection = 1;

// FUNCTION: 0x001F7780
RwBool _rwaListenerManagerOpen(void)
{
    listenersOpen = TRUE;
    rwLinkListInitialize(&listeners);
    _rwaListenerClassOpen();
    return TRUE;
}

// FUNCTION: 0x001F77B0
void _rwaListenerManagerClose(void)
{
    _rwaListenerClassClose();
    listenersOpen = FALSE;
}

// FUNCTION: 0x001F77C0
void RwaListenerAdd(RwaListener *listener)
{
    RwLLLink *link = &listener->link;

    rwLLLinkInitialize(link);
    rwLinkListAddLLLink(&listeners, link);
}

// FUNCTION: 0x001F7800
void RwaListenerSetSelection(RwUInt32 newSelection)
{
    selection = newSelection;
}

// FUNCTION: 0x001F7810
void RwaListenerSetCurrent(RwaListener *listener)
{
    RwLLLink *cur = rwLinkListGetFirstLLLink(&listeners);

    while (cur != rwLinkListGetTerminator(&listeners)) {
        if (cur == &listener->link) {
            currentListener = listener;
            return;
        }
        cur = rwLLLinkGetNext(cur);
    }
}

// FUNCTION: 0x001F7840
// NONMATCHING: the size is right, 16 rows, scheduling only: the copy of place->at begins a few instructions earlier in the game, before the
// last products of the velocity. Tried: the order of the factors and of the variables, copies by members and through a pointer (rwaA).
static void ListenerTransform(RwaListener *listener, RwaSoundPlace *place)
{
    RwV3d right;
    RwV3d up;
    RwV3d at;
    RwV3d in;

    RwV3dNormalize(&right, &listener->right);
    RwV3dNormalize(&up, &listener->up);
    RwV3dNormalize(&at, &listener->at);

    RwV3dSubMacro(&in, &place->position, &listener->position);
    place->position.x = RwaV3dDotProduct(&right, &in);
    place->position.y = RwaV3dDotProduct(&up, &in);
    place->position.z = RwaV3dDotProduct(&at, &in);

    RwV3dSubMacro(&in, &place->velocity, &listener->velocity);
    place->velocity.x = RwaV3dDotProduct(&right, &in);
    place->velocity.y = RwaV3dDotProduct(&up, &in);
    place->velocity.z = RwaV3dDotProduct(&at, &in);

    in = place->at;
    place->at.x = RwaV3dDotProduct(&right, &in);
    place->at.y = RwaV3dDotProduct(&up, &in);
    place->at.z = RwaV3dDotProduct(&at, &in);
}

/* Without a listener in the list the NULL is used all the same. */
// FUNCTION: 0x001F79B0
void _rwaListenerFindNearest(RwaPhysListener *physListener, void *data, RwaSoundPlace *place, RwaSoundHeard *heard,
                             RwUInt32 numSpeakers, RwUInt32 what)
{
    switch (selection) {
    case rwaLISTENERSELECTSET:
        ListenerTransform(currentListener, place);
        break;

    case rwaLISTENERSELECTNEAREST: {
        RwLLLink    *cur = rwLinkListGetFirstLLLink(&listeners);
        RwaListener *nearest = NULL;
        RwReal       nearestDistance = FLT_MAX;

        while (cur != rwLinkListGetTerminator(&listeners)) {
            RwaListener *listener = rwLLLinkGetData(cur, RwaListener, link);
            RwV3d        diff;
            RwReal       distance;

            RwV3dSubMacro(&diff, &listener->position, &place->position);
            distance = RwaV3dDotProduct(&diff, &diff);
            if (distanceCallBack) {
                distance += distanceCallBack(data, listener);
            }
            if (distance < nearestDistance) {
                nearestDistance = distance;
                nearest = listener;
            }
            cur = rwLLLinkGetNext(cur);
        }
        ListenerTransform(nearest, place);
        break;
    }
    }
    _rwaPhysListenerHear(physListener, place, heard, numSpeakers, what);
}
