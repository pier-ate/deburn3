// esc531: the real CEngineEmitterPlayer::PlaceEmitter (0x159060, MATCH in src/camera/camera_007.cpp) for
// CVehicleSoundBank::Set (0x149730), replacing the bankset stand-in (esc510), with camera_007's own stand-ins.
#include "camera/emitterspec.h"
#include "vehicle/carentity.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_peFp)();
static volatile int g_peSink;
CPlayerSlot g_playerSlots[4];
// RenderWare (not LTCG, cdecl).
extern "C" int RwSoundHandleBusy(void *h) { g_peFp(); return (int)h; }
PIN_FUNC(RwSoundHandleBusy);
// The real 0x1CA9A0 reads the block and keeps its address (esc21, esc362).
static const void *volatile g_peEscPlace;
void __stdcall PlaceVoice(SVoice *voice, const SEmitterPlace *place) { CONV_STACK(voice); CONV_STACK(place); g_peEscPlace = place; g_peFp(); g_peFp = (void (*)())voice; g_peSink = place->handle + place->zero18 + (int)place->pos[0]; }

#include "../../src/camera/camera_007.cpp"
