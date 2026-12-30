// Stand-ins for the callees and data of CB3FrontEnd::Prepare (0x14860), shaped like the game's
// (registers from the call sites in the original). From the decompdecomp project's harness (esc245).
#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "game/memorymanager.h"
#include "game/memoryblock.h"
#include "core/loadqueue.h"
#include "world/environment.h"
#include "audio/sfxplayer.h"
#include "audio/musicplayer.h"
#include "render/graphicsmgr.h"
#include "net/netsession.h"
#include "frontend/raceresults.h"
#include "game/eventrequest.h"
#include "gamemodes/memorymanagerxbox.h"
#include "frontend/fefade.h"

static void (*volatile g_stFp)();
static volatile int g_stSink[8];

#define g_player1Active IN_OBJECT(g_game, 0x28950, bool *)  // 0x004CFAF0
#define g_player2Active IN_OBJECT(g_game, 0x28974, bool *)  // 0x004CFB14
#define g_rumbleStop IN_OBJECT(g_game, 0x7be9, unsigned short *)  // 0x004AED89
#define g_musicUsesStreamObj IN_OBJECT(g_soundMgr, 0x6810, bool *)  // 0x00411B20
int g_language;                         // 0x0045B9BC
#define g_frameTimerMode IN_OBJECT(g_game, 0x2e1f0, int *)  // 0x004D5390
#define g_halfRateRequest IN_OBJECT(g_game, 0x2e1ed, bool *)  // 0x004D538D
CGraphicsManager g_graphicsManager;     // 0x004D6170
extern "C" char g_statusTableStorage[0x9F8];
char g_statusTableStorage[0x9F8];
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=_g_statusTableStorage")
extern "C" char g_loadQueueStorage[0x800];
char g_loadQueueStorage[0x800];
#pragma comment(linker, "/alternatename:?g_loadQueue@@3VCLoadQueue@@A=_g_loadQueueStorage")
extern "C" char g_carSlotsStorage[0x700];
char g_carSlotsStorage[0x700];
#pragma comment(linker, "/alternatename:?g_carSlots@@3VCCarSlots@@A=_g_carSlotsStorage")
void *volatile harness_escape_start[] = { &g_memoryManager.mode, &g_frontEndShared.m_loadPictureWait, &g_player1Active, &g_player2Active,
                                          &g_rumbleStop, /* esc284: g_musicUsesStreamObj unescaped (game W0 A0) */ &g_language, &g_frameTimerMode, &g_halfRateRequest,
                                          &g_sfx, &g_graphicsManager, g_statusTableStorage, g_loadQueueStorage,
                                          g_carSlotsStorage };

// 0x190F0 CB3MemoryManager::SetMode (the real body): this=EAX, mode=ECX.
bool CB3MemoryManager::SetMode(int newMode)
{
    if (m_modeHold > 0)
        return false;
    if (mode != newMode)
        mode = newMode;
    return true;
}

// 0x18BB0 CMemoryBlock::TryAcquire (the real body): this=ECX, id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

// 0x11240 CLoadQueue::Load: everything on the stack, ret 0x14.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(done);
    CONV_STACK(buffer);
    CONV_STACK(size);
    g_stSink[0] = (int)name;
    g_stSink[1] = (int)done;
    g_stFp();
    return (int)buffer + size + (int)this;
}

// 0x62D60 LoadFeSlotTextures: slots=EAX.
void LoadFeSlotTextures(SCarSlotTextures *slots)
{
    g_stSink[2] = (int)slots;
    g_stFp();
}

// 0x1888F0 CEnvironment::LoadStep: this=EBX.
static int g_stArr[8];
bool CEnvironment::LoadStep()
{
    g_stFp();
    g_stSink[3] = (int)this;
    int *p = g_stArr;
    for (int n = g_stSink[4]; n; n--, p++) { g_stFp(); *p = n; }
    g_stSink[3] += (int)this;
    g_stSink[4] = (int)this;
    return g_stSink[3] != 0;
}

// 0x153BE0 CMusicPlayer::PrepareStep: this=EAX, a on the stack, ret 4.
bool CMusicPlayer::PrepareStep(int a)
{
    CONV_STACK(a);
    g_stSink[5] = (int)this + a;
    g_stFp();
    return g_stSink[5] != 0;
}

// 0x140110 CSfxPlayer::LoadBanks: this=ESI, inGame=AL.
bool CSfxPlayer::LoadBanks(bool inGame)
{
    m_inGame = inGame;
    m_busy = 0;
    if (inGame) {
        if (m_frontEndBank) {
            g_stFp();
            m_frontEndBank = 0;
            return false;
        }
    } else {
        if (m_gameBank) {
            g_stFp();
            m_gameBank = 0;
            return false;
        }
    }
    g_stFp();
    return true;
}

// 0x1B9480 CLobbyClient::Prepare: this=ECX, six stack arguments, ret 0x18; calls out.
bool CLobbyClient::Prepare(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *),
                               void *userB, int language)
{
    CONV_STACK(port); CONV_STACK(cbA); CONV_STACK(userA); CONV_STACK(cbB); CONV_STACK(userB);
    CONV_STACK(language);
    g_stSink[7] = port + language + (int)cbA + (int)userA + (int)cbB + (int)userB;
    g_stFp();
    g_stSink[6] = *(int *)this;
    return g_stSink[7] != 0;
}
typedef bool (CLobbyClient::*PFN_Lobby1B9480)(int, void (*)(void *), void *, void (*)(void *), void *, int);
PIN_METHOD(CLobbyClient, Prepare, PFN_Lobby1B9480);

// 0x1B7CC0 CNetSession::ClearAllPlayers: this=ESI (kept), calls out.
void CNetSession::ClearAllPlayers()
{
    g_stFp();
    g_stSink[0] = m_numPlayers;
    g_stSink[1] = m_localPlayerId;
}

// 0x2F380 CGraphicsManager::SetView: this=EDI (kept), view on the stack, ret 4.
void CGraphicsManager::SetView(int view)
{
    CONV_STACK(view);
    g_stFp();
    g_stSink[2] = ((char *)this)[0] + view;
    g_stFp();
    g_stSink[3] = ((char *)this)[1] + view;
}
