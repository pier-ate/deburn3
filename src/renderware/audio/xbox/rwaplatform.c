/*
 * RenderWare Audio on the Xbox: opens all interfaces and classes of the stream half and of the Xbox.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwavoice.h"

typedef RwBool (*OpenCloseFn)(void);

/* calls the functions of a list until one returns FALSE */
// EXTERN: 0x001FD300
RwBool _rwaInterfaceOpenAll(OpenCloseFn *functions, RwInt32 numFunctions);

// EXTERN: 0x001F9C00
RwBool _rwaStreamClassRegister(void);
// EXTERN: 0x001F9C40
RwBool _rwaStreamClassOpen(void);
// EXTERN: 0x001F9080
RwBool _rwaStreamClassClose(void);
// EXTERN: 0x00200170
RwBool _rwaStreamInterfaceOpen(void);
// EXTERN: 0x002001C0
RwBool _rwaStreamInterfaceClose(void);
// EXTERN: 0x00207E50
RwBool _rwaWaveSourceClassClose(void);
// EXTERN: 0x00208660
RwBool _rwaWaveSourceClassOpen(void);
// EXTERN: 0x002086D0
RwBool _rwaMixerClassClose(void);
// EXTERN: 0x00208E40
RwBool _rwaMixerClassOpen(void);
// EXTERN: 0x00208F00
RwBool _rwaStreamSourceClassClose(void);
// EXTERN: 0x00209910
RwBool _rwaStreamSourceClassOpen(void);
// EXTERN: 0x00209980
RwBool _rwaWaveSourceInterfaceOpen(void);
// EXTERN: 0x002099D0
RwBool _rwaWaveSourceInterfaceClose(void);
// EXTERN: 0x002099E0
RwBool _rwaNodeInterfaceOpen(void);
// EXTERN: 0x00209A30
RwBool _rwaNodeInterfaceClose(void);
// EXTERN: 0x0020DFB0
RwBool _rwaXboxWaveClassClose(void);
// EXTERN: 0x0020E370
RwBool _rwaXboxWaveClassOpen(void);
// EXTERN: 0x0020E4B0
RwBool _rwaWmaSourceClassClose(void);
// EXTERN: 0x0020F8D0
RwBool _rwaWmaSourceClassOpen(void);

/* what follows is the same without attributes and interfaces for the first three; nothing uses it */
// GLOBAL: 0x003C3800
OpenCloseFn _rwaXboxClassRegisterTable[] = {
    (OpenCloseFn)_rwaDeviceClassRegister,
    (OpenCloseFn)_rwaVoiceClassRegister,
    _rwaStreamClassRegister,
    _rwaWaveSourceClassOpen,
    _rwaStreamSourceClassOpen,
    _rwaMixerClassOpen,
    _rwaWmaSourceClassOpen,
};
// GLOBAL: 0x003C381C
static OpenCloseFn classOpenTable[] = {
    (OpenCloseFn)_rwaDeviceClassOpen,
    (OpenCloseFn)_rwaVoiceClassOpen,
    _rwaStreamClassOpen,
    _rwaWaveSourceClassOpen,
    _rwaStreamSourceClassOpen,
    _rwaMixerClassOpen,
    _rwaWmaSourceClassOpen,
};
// GLOBAL: 0x003C3838
static OpenCloseFn classCloseTable[] = {
    _rwaMixerClassClose,
    _rwaStreamSourceClassClose,
    _rwaWaveSourceClassClose,
    _rwaStreamClassClose,
    _rwaVoiceClassClose,
    _rwaDeviceClassClose,
    _rwaWmaSourceClassClose,
};
// GLOBAL: 0x003C3854
static OpenCloseFn waveClassOpenTable[] = {_rwaXboxWaveClassOpen};
// GLOBAL: 0x003C3858
static OpenCloseFn waveClassCloseTable[] = {_rwaXboxWaveClassClose};
// GLOBAL: 0x003C385C
static OpenCloseFn interfaceOpenTable[] = {_rwaStreamInterfaceOpen, _rwaNodeInterfaceOpen, _rwaWaveSourceInterfaceOpen};
// GLOBAL: 0x003C3868
static OpenCloseFn interfaceCloseTable[] = {_rwaWaveSourceInterfaceClose, _rwaNodeInterfaceClose, _rwaStreamInterfaceClose};

// FUNCTION: 0x0020B3D0
RwBool RwaXboxRegisterClasses(void)
{
    if (_rwaInterfaceOpenAll(interfaceOpenTable, 3) && _rwaInterfaceOpenAll(classOpenTable, 7) &&
        _rwaInterfaceOpenAll(waveClassOpenTable, 1)) {
        return TRUE;
    }
    if (_rwaInterfaceOpenAll(interfaceCloseTable, 3) == TRUE && _rwaInterfaceOpenAll(classCloseTable, 7) == TRUE) {
        _rwaInterfaceOpenAll(waveClassCloseTable, 1);
    }
    return FALSE;
}
