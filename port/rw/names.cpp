// PC port: RenderWare's functions under the other names that the game's code calls them by. The functions themselves are
// src/renderware/, compiled as it is (tools/portbuild.py; docs/research/pc-port.md "RenderWare").
#include <port/interp.h>

typedef struct RwCamera RwCamera;
extern "C" RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, unsigned flags);   // 0x001D9420

// The engine's block (rwcore.h: rwEngineInstance), for tools/portdata.py: at its Xbox address, where the game reads its
// current camera and its memory functions under names of its own (g_rwCurrentCamera, g_onlineAlloc, g_onlineFree).
extern "C" unsigned char rwEngineInstance[];   // 0x007592A0

#pragma comment(linker, "/alternatename:?RwObjectRelease@@YAXH@Z=_RwCameraEndUpdate")          // 0x001D9280
#pragma comment(linker, "/alternatename:_LightDraw=_RwXbDrawIndexedPrimitive")                 // 0x001D7D10
#pragma comment(linker, "/alternatename:_RwXbDrawPrim=_RwXbDrawPrimitive")                     // 0x001D7D30
#pragma comment(linker, "/alternatename:_RwXbDrawWithState=_RwXbDrawPrimitiveUP")              // 0x001D7D50
#pragma comment(linker, "/alternatename:_RwEngineFunc_1DADC0=_RwEngineClose")                  // 0x001DADC0
#pragma comment(linker, "/alternatename:_RwEngineFunc_1DAE20=_RwEngineTerm")                   // 0x001DAE20
#pragma comment(linker, "/alternatename:_RwEngineFunc_1DD310=_RwFrameSetStaticPluginsSize")    // 0x001DD310
#pragma comment(linker, "/alternatename:_RwEngineFunc_1ED200=_RpWorldPluginAttach")            // 0x001ED200

#pragma comment(linker, "/alternatename:_GetOnlineMemHooks=_RwOsGetMemoryInterface")           // 0x001E0E00

// ---- RenderWare Audio: the game's name = the source's
#pragma comment(linker, "/alternatename:_RwFileFunc_1F56A0=_RwaSetFileIsReadyCallBack")        // 0x001F56A0
#pragma comment(linker, "/alternatename:_RwFileFunc_1F56B0=_RwaSetFileCancelCallBack")         // 0x001F56B0
#pragma comment(linker, "/alternatename:_AudioBeginFrame=_RwaBeginFrame")                      // 0x001F5810
#pragma comment(linker, "/alternatename:_AudioEndFrame=_RwaEndFrame")                          // 0x001F5840
#pragma comment(linker, "/alternatename:_AudioDeviceReset=_RwaRegisterClasses")                // 0x001F5880
#pragma comment(linker, "/alternatename:_AudioOpenDevice=_RwaOpen")                            // 0x001F5990
#pragma comment(linker, "/alternatename:_RwMixLevelsSet=_RwaMixLevelsSet")                     // 0x001F5A10
#pragma comment(linker, "/alternatename:_RwMixLevelsDestroy=_RwaMixLevelsDestroy")             // 0x001F5A30
#pragma comment(linker, "/alternatename:_RwAudioFree=_RwaObjectDestroy")                       // 0x001F5F30
#pragma comment(linker, "/alternatename:_RwaInterfaceSetID=_RwaWaveDictSetID")                 // 0x001F64C0
#pragma comment(linker, "/alternatename:_RwListGet=_RwaWaveDictGetWave")                       // 0x001F6590
#pragma comment(linker, "/alternatename:_RwListCount=_RwaWaveDictGetNumWaves")                 // 0x001F65A0
#pragma comment(linker, "/alternatename:_RwListFree=_RwaWaveDictDestroy")                      // 0x001F6720
#pragma comment(linker, "/alternatename:_RwBankFinish=_RwaWaveDictReadInitialize")             // 0x001F6890
#pragma comment(linker, "/alternatename:_RwListDestroy=_RwaWaveDictReadDestroy")               // 0x001F68D0
#pragma comment(linker, "/alternatename:_RwBankOpen=_RwaWaveDictReadBegin")                    // 0x001F6D40
#pragma comment(linker, "/alternatename:_RwBankPoll=_RwaWaveDictReadPoll")                     // 0x001F70C0
#pragma comment(linker, "/alternatename:_AudioCreateListener=_RwaListenerCreate")              // 0x001F7150
#pragma comment(linker, "/alternatename:_AudioListenerPrepareA=_RwaListenerAdd")               // 0x001F77C0
#pragma comment(linker, "/alternatename:_AudioSetListenerMode=_RwaListenerSetSelection")       // 0x001F7800
#pragma comment(linker, "/alternatename:_AudioListenerPrepareB=_RwaListenerSetCurrent")        // 0x001F7810
#pragma comment(linker, "/alternatename:_AudioCreateListenerObj=_RwaPhysListenerCreate")       // 0x001F7A90
#pragma comment(linker, "/alternatename:_RwStreamSetPosition=_RwaStreamSetPosition")           // 0x001F9170
#pragma comment(linker, "/alternatename:_RwStreamGetInfo=_RwaStreamGetPosition")               // 0x001F9220
#pragma comment(linker, "/alternatename:_RwStreamSetState=_RwaStreamSetPlayState")             // 0x001F93C0
#pragma comment(linker, "/alternatename:_RwStreamGetState=_RwaStreamGetState")                 // 0x001F9400
#pragma comment(linker, "/alternatename:_RwStreamSetVoiceLevel=_RwaStreamSetSubstreamVolume")  // 0x001F9410
#pragma comment(linker, "/alternatename:_RwStreamSetPitch=_RwaStreamSetPitch")                 // 0x001F9460
#pragma comment(linker, "/alternatename:_RwStreamQuery=_RwaStreamGetSegmentInfo")              // 0x001F94A0
#pragma comment(linker, "/alternatename:_RwStreamGetVoice=_RwaStreamGetVoice")                 // 0x001F9670
#pragma comment(linker, "/alternatename:_RwVoiceSetMixFlag=_RwaWaveSetFlag80")                 // 0x001FACB0
#pragma comment(linker, "/alternatename:_RwSoundPlay=_RwaSoundPlay")                           // 0x001FB100
#pragma comment(linker, "/alternatename:_RwSoundSetWave=_RwaSoundSetWave")                     // 0x001FB140
#pragma comment(linker, "/alternatename:_RwSoundSetVec=_RwaObjectRefSet")                      // 0x001FBAE0
#pragma comment(linker, "/alternatename:_RwSoundSetParam=_RwaObjectRefSetReal")                // 0x001FBB40
#pragma comment(linker, "/alternatename:_RwSoundGetParam=_RwaObjectRefGetUInt32")              // 0x001FBBB0
#pragma comment(linker, "/alternatename:_AudioLoadDspImage=_RwaDeviceCreate")                  // 0x00209FF0
#pragma comment(linker, "/alternatename:?RwDspPushParam@@YAXHPAUSDspParam@@@Z=_RwaDeviceSetEffectData")   // 0x0020A1B0
#pragma comment(linker, "/alternatename:_AudioAttachEffects=_RwaDeviceSetListener")            // 0x0020A1F0
#pragma comment(linker, "/alternatename:_AudioSetI3DL2Listener=_RwaDeviceSetI3DL2Listener")    // 0x0020A200
#pragma comment(linker, "/alternatename:_AudioMixerReset=_RwaXboxRegisterClasses")             // 0x0020B3D0
#pragma comment(linker, "/alternatename:_RwDspSetPosition=_RwaVoiceSetPosition")               // 0x0020BC00
#pragma comment(linker, "/alternatename:_RwSoundSetVelocity=_RwaVoiceSetVelocity")             // 0x0020BC20
#pragma comment(linker, "/alternatename:_RwSoundSetFrequency=_RwaVoiceSetFrequency")           // 0x0020BC80
#pragma comment(linker, "/alternatename:_RwDspSetValue=_RwaVoiceSetVolume")                    // 0x0020BCB0
#pragma comment(linker, "/alternatename:_RwDspSetValueF=_RwaVoiceSetVolume")                   // 0x0020BCB0
#pragma comment(linker, "/alternatename:_RwSoundGetGain=_RwaVoiceGetVolume")                   // 0x0020BCD0
#pragma comment(linker, "/alternatename:_RwVoicePlay=_RwaVoicePlay")                           // 0x0020BCE0
#pragma comment(linker, "/alternatename:_RwVoiceIsPlaying=_RwaVoiceIsPlaying")                 // 0x0020BD20
#pragma comment(linker, "/alternatename:_RwSoundSetPosition=_RwaVoiceSetPlayPosition")         // 0x0020BD30
#pragma comment(linker, "/alternatename:_RwSoundGetPosition=_RwaVoiceGetPlayPosition")         // 0x0020BDB0
#pragma comment(linker, "/alternatename:_RwSoundSetLooped=_RwaVoiceSetLooped")                 // 0x0020BDC0
#pragma comment(linker, "/alternatename:_RwVoiceSetWave=_RwaVoiceSetWave")                     // 0x0020BEB0
#pragma comment(linker, "/alternatename:_RwSoundSetPan=_RwaVoiceSetPan")                       // 0x0020C290

// data that no source file defines, for tools/portdata.py
extern "C" signed char _rwaBitCount[];   // 0x003C0848
extern "C" int _rwaThreadPriority;   // 0x0041B740
extern "C" const unsigned char rwaUUIDConverterInterface[];   // 0x0036E928

// Functions that src/renderware/ only declares (`// EXTERN: 0x..`): the console's linker kept one function for all that have the
// same code. The same code here.
extern "C" {
// 0x001F09B0 and 0x001ED3B0: the bodies of the worlds' and the atomics' function
#pragma comment(linker, "/alternatename:__rpWriteAtomicRights=__rpWriteWorldRights")
#pragma comment(linker, "/alternatename:__rpSizeWorldRights=__rpSizeAtomicRights")
// 0x002087B0: returns the first argument
int _rwerror(int code, ...) { return code; }
void *ClumpDeInitObjectExt(void *object, int, int) { return object; }
void *WorldCopyAtomicExt(void *dst, const void *, int, int) { return dst; }
void *WorldDeInitClumpExt(void *object, int, int) { return object; }
// 0x001E8760: returns 1
int _rwPipeAttach() { return 1; }
int _rpCreatePlatformMaterialPipelines() { return 1; }
// 0x00020CD0: does nothing
void _rwPipeInitForCamera(const RwCamera *) {}
void _rwStringClose() {}
void _rwFileSystemClose() {}
void _rpDestroyPlatformMaterialPipelines() {}
void _rwaMemoryClose() {}
void _rwaWaveQueueNothing(void *) {}
// 0x00024B90: returns 0
void *_rwaNodeOutputNone(void *, void *) { return 0; }
}

// 0x001D9420 too: CB3Game::Update ends its frame here. A PC feature follows the Swap: an interpolated race frame draws its
// extra frames (port/render/interp.cpp; they come back here with PortInterpExtraFrame set).
void RwCameraSetup(int camera, int dev, int flags)
{
    RwCameraShowRaster((RwCamera *)camera, (void *)dev, (unsigned)flags);
    if (!PortInterpExtraFrame())
        PortInterpAfterShow(camera, dev, flags);
}
