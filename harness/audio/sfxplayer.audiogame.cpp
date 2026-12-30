// Stand-ins for CAudioGame::Init's callees (0x13E980): each sub-object's Init with the game's
// `this` register.
#include "common/conv.h"
#include "audio/audiogame.h"
#include "audio/vehicleaudiomgr.h"

static void (*volatile g_agFp)();
volatile int g_agSink;
volatile int g_agLoop;
extern int g_musicMonitorId;  extern int g_audioGameMonitorId;

// 0x137F50: this=EDI, preserved (a loop counter takes ESI).
void CVehicleAudioSet::Init()
{
    g_agFp();
    for (int i = g_agLoop; i != 0; i = g_agLoop + i) {
        g_agSink = ((char *)this)[0] + i;
        g_agFp();
    }
    g_agSink = ((char *)this)[1];
}

// 0x14A490: this=EAX.
void CVehicleSoundBanks::Init()
{
    g_agSink = m_pad[0];
    g_agFp();
}

// 0x14B3D0: this=ESI, preserved.
void CTrackAudioPlace::Init()
{
    g_agFp();
    g_agSink = m_pad[1];
    g_agFp();
    g_agSink = m_pad[2];
}

// 0x1434E0: this=EAX.
void CAmbientSlotsPlace::Init()
{
    g_agSink = m_pad[3];
    g_agFp();
}

// 0x153B00: this=ESI.
void CMusicPlayer::Init()
{
    g_agFp();
    g_agSink = m_state;
    g_agFp();
    g_agSink = m_mode;
}

// ---- CSfxPlayer::LoadBanks (0x140110) callees.
#include "audio/soundmgr.h"
volatile int g_bkA, g_bkB;
// 0x1C9DE0: this=EBX, bank=EAX.
void CSoundBankList::Unload(void *bank)
{
    g_agSink = (int)bank;
    int a = g_bkA, b = g_bkB;
    g_agFp();
    g_agSink = m_pad[0] + a + b;
    g_agFp();
    g_agSink = m_pad[1] + a + b;
    g_agFp();
    g_agSink = m_pad[2] + a + b;
}
// 0x1C9C80: this and arguments on the stack, ret 0x10.
const char *volatile g_bkName;
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    g_bkName = name;
    g_agFp();
    return (void *)(m_pad[0] + flags + size);
}

// 0x1CB1C0: this=ESI (CSoundHandle::Stop).
#include "audio/musicplayerdata.h"
void CSoundHandle::Stop() { g_agSink = ((int *)this)[5]; g_agFp(); g_agSink = ((int *)this)[8]; }

// 0x1CB210: this=ECX, returns AL.
#include "common/pin.h"
bool CSoundHandle::IsActive() { bool r = ((char *)this)[0x2e] != 0; g_agFp(); return r; }
typedef bool (CSoundHandle::*PFN_IsActive)();
PIN_METHOD(CSoundHandle, IsActive, PFN_IsActive);

// 0x1CA9A0 (voice, place on the stack, ret 8): the place block escapes (esc21) and is read.
#include "audio/engineemitter.h"
static const void *volatile g_escPlaceAg;
void __stdcall PlaceVoice(CPlayerChannel *voice, const CSoundParams *place)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    CONV_STACK(voice);
    CONV_STACK(place);
    g_escPlaceAg = place;
    g_agFp();
    g_agSink = (int)voice + place->m_startSample + (int)place->m_volume;
}
