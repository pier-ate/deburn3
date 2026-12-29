// Stand-ins for the callees of DealWithShuntsAndSlams (0x102810, p269_net) and globals it reads.
#define OWN_g_firstPlayerCar            // (b6x) config/inobject_keep.txt
#include "common/pin.h"
#include "core/conv.h"
#include "net/netsession.h"
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/offlinemodes.h"
#include "score/scoreprogress.h"
#include "world/entitymgr.h"

static void (*volatile g_fpS)();
static volatile int g_sS, g_sS2;
const void *volatile g_escS;

CPlayerCarView g_firstPlayerCar;
void *volatile harness_escape_shunt[] = { &g_firstPlayerCar, &g_sfx, &g_numPlayers };

// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *pair, const CRaceResult *info)
{
    int contactPair = (int)pair, crashInfo = (int)info;
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fpS();
    g_sS = crashInfo;
    g_sS2 = contactPair;
    g_fpS();
    g_sS2 += crashInfo;
    g_sS += contactPair;
}
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_escS = bank;
    g_fpS();
    g_escS = (void *)((int)id + (int)volume + (int)pitch + loop + *(int *)&fade);
}
// 0x197720: this=ECX, other=EAX, caller-pops.
void CRaceProgress::LinkRacer(struct CRacer *other)
{
    g_sS = (int)other;
    g_sS <<= (int)this;
    g_fpS();
}
// 0x197680 / 0x1976D0: flag=AL, racer=EDX, two stack arguments, ret 8.
// esc207: racer pinned to EDX as the 2nd arg of an address-taken __fastcall sink (standinaudit: the plain
// `g_escS = racer` form built racer=ECX).
static void __fastcall FSinkS(int a, const void *b) { g_sS2 = a; g_escS = b; }
static void (__fastcall *volatile g_fsinkS)(int, const void *) = FSinkS;
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, CRaceProgress *other, float value)
{
    CONV_STACK(other); CONV_STACK(value);
    g_sS = flag;
    g_fsinkS(0, racer);
    g_fpS();
    g_sS2 = value + (int)other;
}
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, float arg)
{
    CONV_STACK(other); CONV_STACK(arg);
    g_sS = flag;
    g_fsinkS(1, racer);
    g_fpS();
    g_sS2 = arg + (int)other;
}
// 0x198E60: victim=EDI, p=ESI.
bool ScoreTakedown(CRacer *victim, CRaceProgress *p)
{
    g_fpS();
    g_sS = (int)victim;
    g_fpS();
    g_sS2 = (int)p;
    g_sS += (int)victim;
    g_sS2 += (int)p;
    return g_sS != 0;
}
