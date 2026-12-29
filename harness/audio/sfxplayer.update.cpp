// p247: stand-ins for the callees of CVehicleAudioMgr::UpdateGameAudio (0x13EF40).
#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audiogame.h"
#include "audio/soundmgr.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/trackaudio.h"
#include "audio/proximityaudio.h"
#include "camera/enginedsp.h"

static void (*volatile g_ufFp)();
volatile int g_ufSink, g_ufA, g_ufB;
float g_sfxVolumeScale, g_engineVolumeScale, g_sfxGainCScale;
#define g_worldReady IN_OBJECT(g_game, 0x2e1ec, bool *)  // 0x004D538C
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_engineVolumeScale
// esc329: re-escaped g_worldReady (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc567 (tools/escprune.py): g_engineVolumeScale un-escaped again: 0x13EF40 189 -> 181, no MATCH lost (dropping
// &g_sfxVolumeScale instead gives the same 181; dropping both gives back 189).
void *volatile harness_escape_uf[] = {&g_sfxVolumeScale, &g_worldReady };   // esc336: g_engineVolumeScale escaped again (undone by esc567)

// 0x153E50: this=EAX.
void CMusicPlayer::Update() { g_ufSink = ((int *)this)[0]; g_ufFp(); }
// 0x145F60: this on the stack, ret 4.
void CAmbientSlotsPlace::Update() { CONV_STACK_THIS(); g_ufSink = m_pad[0]; g_ufFp(); }
// 0x13B270: set on the stack, ret 4.
// esc357: CONV_STACK(set) (ASM_OPAQUE alone left set in EAX).
void __stdcall UpdateRacerSounds(CVehicleAudioSet *set) { CONV_STACK(set); ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_ufSink = (int)set; g_ufFp(); }
// 0x14C880: this=EBX (used twice after a call).
void CTrackAudio::Update()
{
    int a = g_ufA, b = g_ufB;
    g_ufFp();
    g_ufSink = ((int *)this)[0] + a + b;
    g_ufFp();
    g_ufSink = ((int *)this)[1] + a + b;
}
// 0x155FD0: this on the stack, ret 4.
void CProximityAudio::Update() { CONV_STACK_THIS(); g_ufSink = (int)m_lastTime; g_ufFp(); }
// 0x152720: this=ESI (used twice after a call).
void CEngineDsp::Update() { g_ufFp(); g_ufSink = ((int *)this)[0]; g_ufFp(); g_ufSink = ((int *)this)[1]; }
// 0x20A200 (XDK, cdecl, outside LTCG).
struct SI3DL2Listener;
extern "C" void AudioSetI3DL2Listener(void *effects, const SI3DL2Listener *params)
{
    g_ufSink = (int)effects;
    g_ufSink = *(const int *)params;
    g_ufFp();
}
PIN_FUNC(AudioSetI3DL2Listener);
