// esc531: the real CEngineEmitterPlayer::PlaceEmitter (0x159060, MATCH in src/audio/engineemitter.cpp) for
// CVehicleSoundBank::Update (0x149730), replacing the bankset stand-in (esc510), with audio/engineemitter's own stand-ins.
#include "audio/engineemitter.h"
#include "vehicle/carentity.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_peFp)();
static volatile int g_peSink;
// RenderWare (not LTCG, cdecl).
extern "C" int RwVoiceIsPlaying(void *h) { g_peFp(); return (int)h; }
PIN_FUNC(RwVoiceIsPlaying);
// The real 0x1CA9A0 reads the block and keeps its address (esc21, esc362).
static const void *volatile g_peEscPlace;
void __stdcall PlaceVoice(CPlayerChannel *voice, const CSoundParams *place) { CONV_STACK(voice); CONV_STACK(place); g_peEscPlace = place; g_peFp(); g_peFp = (void (*)())voice; g_peSink = place->m_startSample + (int)place->m_sound + (int)place->m_x; }

#include "../../src/audio/engineemitter.cpp"
