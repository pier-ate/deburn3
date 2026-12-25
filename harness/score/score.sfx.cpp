// w49aj: the REAL audio/C_vt_003AD188.cpp bodies (CSfxPlayer::Func_140480 / Func_140610 match there), so SlamImpl
// sees their real convention (pos=EAX car=EDX, this and other on the stack) and register clobbers.
// The audio core stand-ins (FindBankSound id=EAX, Play this=ESI params=EDI) come from soundcore.standins.h as in
// the audio harness: with opaque cdecl callees the cue bodies took pos in ESI.
// Func_141700 keeps its stand-in in score.p131.cpp (the real one is renamed out of the way here).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "audio/ambientaudio.h"
#include "../audio/soundcore.standins.h"
#include "audio/sfxplayer.h"
#include "core/rdataconst.h"
extern const float g_k387C04;
extern const float g_k3A69BC = 0.05f;
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C
void *volatile harness_escape_sfx[] = {&g_engineDuckTime};
extern const CgsID kCarPosCueB;
extern const CgsID kCarPosCue;
#include "../../src/audio/C_vt_003AD188.cpp"
