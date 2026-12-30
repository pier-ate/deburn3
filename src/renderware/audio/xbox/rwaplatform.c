/*
 * RenderWare Audio on the Xbox: opens all interfaces and classes of the stream half and of the Xbox.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwawavesource.h"
#include "renderware/audio/rwaxboxwave.h"

/* like classOpenTable below, but the first three classes get no attributes and no interface; nothing uses it */
// GLOBAL: 0x003C3800
RwaOpenFn _rwaXboxClassRegisterTable[] = {
    (RwaOpenFn)_rwaDeviceClassRegister,
    (RwaOpenFn)_rwaVoiceClassRegister,
    (RwaOpenFn)_rwaStreamClassRegister,
    (RwaOpenFn)_rwaWaveSourceClassOpen,
    (RwaOpenFn)_rwaStreamSourceClassOpen,
    (RwaOpenFn)_rwaStreamFanOutClassOpen,
    (RwaOpenFn)_rwaWmaSourceClassOpen,
};
// GLOBAL: 0x003C381C
static RwaOpenFn classOpenTable[] = {
    (RwaOpenFn)_rwaDeviceClassOpen,
    (RwaOpenFn)_rwaVoiceClassOpen,
    (RwaOpenFn)_rwaStreamClassOpen,
    (RwaOpenFn)_rwaWaveSourceClassOpen,
    (RwaOpenFn)_rwaStreamSourceClassOpen,
    (RwaOpenFn)_rwaStreamFanOutClassOpen,
    (RwaOpenFn)_rwaWmaSourceClassOpen,
};
// GLOBAL: 0x003C3838
static RwaOpenFn classCloseTable[] = {
    _rwaStreamFanOutClassClose,
    _rwaStreamSourceClassClose,
    _rwaWaveSourceClassClose,
    _rwaStreamClassClose,
    _rwaVoiceClassClose,
    _rwaDeviceClassClose,
    _rwaWmaSourceClassClose,
};
// GLOBAL: 0x003C3854
static RwaOpenFn waveClassOpenTable[] = {(RwaOpenFn)_rwaXboxWaveClassOpen};
// GLOBAL: 0x003C3858
static RwaOpenFn waveClassCloseTable[] = {_rwaXboxWaveClassClose};
// GLOBAL: 0x003C385C
static RwaOpenFn interfaceOpenTable[] = {
    (RwaOpenFn)_rwaStreamInterfaceOpen,
    (RwaOpenFn)_rwaNodeInterfaceOpen,
    (RwaOpenFn)_rwaWaveSourceInterfaceOpen,
};
// GLOBAL: 0x003C3868
static RwaOpenFn interfaceCloseTable[] = {_rwaWaveSourceInterfaceClose, _rwaNodeInterfaceClose, _rwaStreamInterfaceClose};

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
