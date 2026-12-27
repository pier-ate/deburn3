/*
 * RenderWare Audio, Xbox: the class of the waves in the device's sound memory (xbox/rwaxboxwave.c).
 *
 * Written from the game's code; no source of this file is known. Every name in it is a guess after what the code does.
 */
#ifndef RENDERWARE_AUDIO_RWAXBOXWAVE_H
#define RENDERWARE_AUDIO_RWAXBOXWAVE_H

#include "renderware/audio/rwawave.h"

/* the class a wave gets if none is named */
// GLOBAL: 0x0036EC04
extern const RwUUID rwaUUIDXboxWaveClass;

// EXTERN: 0x0020DFB0
RwBool        _rwaXboxWaveClassClose(void);
/* the address of a wave's data (RwaWave.data) in the device's memory */
// EXTERN: 0x0020DFD0
void         *_rwaXboxWaveGetAddress(void *data);
// EXTERN: 0x0020E370
RwaWaveClass *_rwaXboxWaveClassOpen(void);
/* takes the memory from every wave of the class: the device goes */
// EXTERN: 0x0020E430
void          _rwaXboxWaveClassRelease(void);

#endif /* RENDERWARE_AUDIO_RWAXBOXWAVE_H */
