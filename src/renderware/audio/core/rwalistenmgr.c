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
/* rwaLISTENERSELECT*; 1 is none of them: no listener is chosen */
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

/* a listener that is not in the list is ignored, and the one set before stays */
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

/* turns the sound's position, velocity and at vector into the listener's axes; position and velocity as seen from the listener */
// FUNCTION: 0x001F7840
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
    place->position.x = RwV3dDotProductMacro(&right, &in);
    place->position.y = RwV3dDotProductMacro(&up, &in);
    place->position.z = RwV3dDotProductMacro(&at, &in);

    RwV3dSubMacro(&in, &place->velocity, &listener->velocity);
    place->velocity.x = RwV3dDotProductMacro(&right, &in);
    place->velocity.y = RwV3dDotProductMacro(&up, &in);
    place->velocity.z = RwV3dDotProductMacro(&at, &in);

    in = place->at;
    place->at.x = RwV3dDotProductMacro(&right, &in);
    place->at.y = RwV3dDotProductMacro(&up, &in);
    place->at.z = RwV3dDotProductMacro(&at, &in);
}

/* Which listener hears the sound, and what. The place that the caller gave is overwritten with the one in that listener's axes; the sound
   hardware's listener then hears it from there. With no listener in the list, or none set, ListenerTransform gets the NULL all the same. */
// FUNCTION: 0x001F79B0
void _rwaListenerFindNearest(RwaPhysListener *physListener, void *data, RwaSoundPlace *place, RwaSoundHeard *heard,
                             RwUInt32 speakers, RwUInt32 what)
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
            distance = RwV3dDotProductMacro(&diff, &diff);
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
    _rwaPhysListenerHear(physListener, place, heard, speakers, what);
}
