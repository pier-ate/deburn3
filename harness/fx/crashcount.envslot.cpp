// Stand-ins for CB3CrashPickup::Update (0x17C170, src/fx/crashcount.cpp): the out-of-line header-inline copies
// (Max, TransformPoint), the sound/boost/record callees and the globals it reads.
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#pragma inline_depth()
#include "fx/fxtypes.h"
#include "net/netsession.h"
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/intersection.h"
#include "render/viewrender.h"
#include "world/entitymgr.h"
#include "game/eventrequest.h"
#include "gamemodes/offlinemodes.h"
#include "audio/sound3d.h"
#include "world/eventdata.h"

#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=?g_netStorage@@3PADA")

CB3CrashPickup g_envSlot;
void *volatile harness_escape_envslot[] = { &g_sfx, &g_crashActionDirector, &g_onlineStage, &g_worldTime, &g_game.splitScreenStage, &g_envSlot };

static void (*volatile g_esOp)();
static volatile int g_esSink;
static CFxRecord g_esRec;

// 0x17A530 CBoostBar::Add: this=ESI, amount on the stack, ret 4.
void CBoostBar::Add(float amount)
{
    // esc355: the game body's shape (IsCrashMode with EAX busy at entry, then the fields through ESI)
    // without its optional virtual scale; the opaque form came out this=EAX (standinaudit DIFF:regs).
    if (g_game.IsCrashMode())
        return;
    float a = (m_bonus + m_multiplier) * amount;
    m_earned += a;
    float f = m_fill + a;
    m_fill = f;
    if (f > m_size)
        m_fill = m_size;
}
// 0x17ADD0 SFxObj::NewRecord: this=ECX, returns the record in EAX.
CFxRecord *SFxObj::NewRecord()
{
    g_esSink <<= (int)this;
    g_esOp();
    return &g_esRec;
}
// 0x141750 / 0x1417B0 / 0x141840: this=EAX. 0x1417E0 / 0x141810: this=ESI.
void CSfxPlayer::PlayMulti() { g_esSink = (int)this; g_esOp(); }
void CSfxPlayer::PlaySteal() { g_esSink = (int)this + 1; g_esOp(); }
void CSfxPlayer::PlayCBreak() { g_esSink = (int)this + 2; g_esOp(); }
// esc355: the real bodies (sfxplayer.cpp; crashtallysprites.tally.cpp's form) over a Play stand-in: the opaque
// forms came out this=EAX (standinaudit DIFF:regs).
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_esSink = (int)bank;
    g_esOp();
    g_esSink = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
void CSfxPlayer::PlayCashBonus()
{
    if (!m_busy) {
        Play(m_gameBank, 0x59515DBEAC000000ui64, 1.0f, 1.0f, false, 0.0f);   // CASH
        m_busy = 1;
    }
}
void CSfxPlayer::PlayHBreak()
{
    if (!m_busy) {
        Play(m_gameBank, 0x769034D7F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // HBREAK
        m_busy = 1;
    }
}
// 0x10DCA0: crashInfo=ESI, contactPair=EDI, three stack arguments, ret 0xC.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *pair, const CRaceResult *info)
{
    int contactPair = (int)pair, crashInfo = (int)info;
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_esOp();
    g_esSink = crashInfo + 1;
    g_esSink = contactPair + 2;
    g_esSink = crashInfo + (int)table;
    g_esSink = contactPair + (int)car + slot;
}
// i5b: the real leaves InvertRigid 0x40AE0 and SphereBoxClass 0x1B1F90 (crashcount.math001.cpp). The old stand-ins
// kept the pointers, so CB3CrashPickup::Update's sphere / box / matrix escaped (92 -> 84).
#include "../render/normaliselook_real.h"
