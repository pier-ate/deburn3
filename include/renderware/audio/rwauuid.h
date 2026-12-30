/*
 * RenderWare Audio: the UUIDs of types, interfaces, attributes and classes.
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does. Each file that
 * defines an interface also defines the UUIDs of its attributes (.rdata order); a class's UUID stands in the class's file. The UUIDs of the
 * other interfaces and classes are declared with their part: rwavoiceid.h, rwavoice.h, rwasound.h, rwanode.h, rwastream.h, rwawave.h,
 * rwaxboxwave.h.
 */
#ifndef RENDERWARE_AUDIO_RWAUUID_H
#define RENDERWARE_AUDIO_RWAUUID_H

#include "renderware/audio/rwabase.h"

/* ---- types of values (core/rwatype.c) --------------------------------------------------------------------------------------------- */

/* the integers are told apart by the smallest and greatest value that rwatype.c registers with them */
// GLOBAL: 0x0036DFA0
extern const RwUUID rwaUUIDTypeUInt8;
// GLOBAL: 0x0036DFB0
extern const RwUUID rwaUUIDTypeInt8;
// GLOBAL: 0x0036DFC0
extern const RwUUID rwaUUIDTypeUInt16;
// GLOBAL: 0x0036DFD0
extern const RwUUID rwaUUIDTypeInt16;
// GLOBAL: 0x0036DFE0
extern const RwUUID rwaUUIDTypeUInt32;
// GLOBAL: 0x0036DFF0
extern const RwUUID rwaUUIDTypeInt32;
// GLOBAL: 0x0036E000
extern const RwUUID rwaUUIDTypeUInt64;
// GLOBAL: 0x0036E010
extern const RwUUID rwaUUIDTypeInt64;
// GLOBAL: 0x0036E020
extern const RwUUID rwaUUIDTypeReal;
// GLOBAL: 0x0036E030
extern const RwUUID rwaUUIDTypeV2d;
// GLOBAL: 0x0036E040
extern const RwUUID rwaUUIDTypeV3d;
// GLOBAL: 0x0036E050
extern const RwUUID rwaUUIDTypeBool;
// GLOBAL: 0x0036E060
extern const RwUUID rwaUUIDTypePointer; /* a structure of the attribute's own */
// GLOBAL: 0x0036E070
extern const RwUUID rwaUUIDTypeMatrix;
// GLOBAL: 0x0036E080
extern const RwUUID rwaUUIDTypeWave;

/* ---- classes ---------------------------------------------------------------------------------------------------------------------- */

// GLOBAL: 0x0036DB9C
extern const RwUUID rwaUUIDListenerClass;
// GLOBAL: 0x0036DBAC
extern const RwUUID rwaUUIDPhysListenerClass;

/* ---- the listener interface (core/rwaiflistener.c) --------------------------------------------------------------------------------- */

// GLOBAL: 0x0036E0B0
extern const RwUUID rwaUUIDListenerInterface;
// GLOBAL: 0x0036E0C0
extern const RwUUID rwaUUIDListenerSetPosition;
// GLOBAL: 0x0036E0D0
extern const RwUUID rwaUUIDListenerGetPosition;
// GLOBAL: 0x0036E0E0
extern const RwUUID rwaUUIDListenerSetVelocity;
// GLOBAL: 0x0036E0F0
extern const RwUUID rwaUUIDListenerGetVelocity;
// GLOBAL: 0x0036E100
extern const RwUUID rwaUUIDListenerSetMatrix;
// GLOBAL: 0x0036E110
extern const RwUUID rwaUUIDListenerGetMatrix;
// GLOBAL: 0x0036E120
extern const RwUUID rwaUUIDListenerSetUp;
// GLOBAL: 0x0036E130
extern const RwUUID rwaUUIDListenerGetUp;
// GLOBAL: 0x0036E140
extern const RwUUID rwaUUIDListenerSetAt;
// GLOBAL: 0x0036E150
extern const RwUUID rwaUUIDListenerGetAt;
// GLOBAL: 0x0036E160
extern const RwUUID rwaUUIDListenerGetRight;

/* ---- the physical listener interface (core/rwaifphyslistener.c) --------------------------------------------------------------------- */

// GLOBAL: 0x0036E170
extern const RwUUID rwaUUIDPhysListenerInterface;
// GLOBAL: 0x0036E180
extern const RwUUID rwaUUIDPhysListenerSetPosition;
// GLOBAL: 0x0036E190
extern const RwUUID rwaUUIDPhysListenerGetPosition;
// GLOBAL: 0x0036E1A0
extern const RwUUID rwaUUIDPhysListenerSetVelocity;
// GLOBAL: 0x0036E1B0
extern const RwUUID rwaUUIDPhysListenerGetVelocity;
// GLOBAL: 0x0036E1C0
extern const RwUUID rwaUUIDPhysListenerSetMatrix;
// GLOBAL: 0x0036E1D0
extern const RwUUID rwaUUIDPhysListenerGetMatrix;
// GLOBAL: 0x0036E1E0
extern const RwUUID rwaUUIDPhysListenerSetUp;
// GLOBAL: 0x0036E1F0
extern const RwUUID rwaUUIDPhysListenerGetUp;
// GLOBAL: 0x0036E200
extern const RwUUID rwaUUIDPhysListenerSetAt;
// GLOBAL: 0x0036E210
extern const RwUUID rwaUUIDPhysListenerGetAt;
// GLOBAL: 0x0036E220
extern const RwUUID rwaUUIDPhysListenerGetRight;
// GLOBAL: 0x0036E230
extern const RwUUID rwaUUIDPhysListenerSetDopplerFactor;
// GLOBAL: 0x0036E240
extern const RwUUID rwaUUIDPhysListenerGetDopplerFactor;
// GLOBAL: 0x0036E250
extern const RwUUID rwaUUIDPhysListenerSetDistanceFactor;
// GLOBAL: 0x0036E260
extern const RwUUID rwaUUIDPhysListenerGetDistanceFactor;
// GLOBAL: 0x0036E270
extern const RwUUID rwaUUIDPhysListenerSetRolloffFactor;
// GLOBAL: 0x0036E280
extern const RwUUID rwaUUIDPhysListenerGetRolloffFactor;

/* ---- the node interface (stream/rwaifnode.c): what wave source, fan-out and stream sources have in common ---------------------------- */

// GLOBAL: 0x0036E9C8
extern const RwUUID rwaUUIDNodeInterface;
// GLOBAL: 0x0036E9D8
extern const RwUUID rwaUUIDNodeSetState;
// GLOBAL: 0x0036E9E8
extern const RwUUID rwaUUIDNodeSetOutput;
// GLOBAL: 0x0036E9F8
extern const RwUUID rwaUUIDNodeGetState;
// GLOBAL: 0x0036EA08
extern const RwUUID rwaUUIDNodeGetOutput;
// GLOBAL: 0x0036EA18
extern const RwUUID rwaUUIDNodeReset;

#endif /* RENDERWARE_AUDIO_RWAUUID_H */
