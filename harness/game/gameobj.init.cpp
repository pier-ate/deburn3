// p245: stand-ins for the callees of CB3Game::Init (0x15A60) and the globals it touches.
#include "game/b3game.h"
#include "game/memorymanager.h"
#include "gamemodes/memorymanagerxbox.h"
#include "game/savegame.h"
#include "core/valuedb.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "cg1/statemachine.h"
#include "input/options.h"
#include "race/playerflow.h"
#include "render/graphicsmgr.h"
#include "app/appstate.h"
#include "app/racetask.h"
#include "net/netsession.h"
#include "frontend/screenmgr.h"
#include "frontend/raceresults.h"
#include "game/eventrequest.h"
#include "core/loadqueue.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"

static void (*volatile g_fp)();
static volatile int g_sinkI;
static void *volatile g_escI;

#include "core/threadhandle.h"
SThreadHandle g_threads[4];     // pb2: core/pool.cpp
int g_cpuMonitors[31];          // pb2: app/cpumonitors.cpp
int g_499E48;                   // pb2: cg1/valuedb/valuedb.cpp
__declspec(align(16)) char g_statusTableStorage[0x9F8];
#pragma comment(linker, "/ALTERNATENAME:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
extern int g_cpuMonitors[];
extern int g_frameCountNext;
bool g_is60Hz = true;       // q31x: cg1/string/utf8tounicode.cpp
extern int g_frameInterval;
extern int g_499E48;
extern int g_profileResets;
extern char g_profileStorage[];
extern char g_eaTraxMem[];
extern float g_frameStep;
extern CCarSlots g_carSlots;
extern CB3EATraxDisplay g_eaTraxDisplay;
extern SProfileRecord *g_profile;
extern CValueDB *g_valueDB;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_is60Hz, g_frameStep, g_frameCountNext
// esc312: re-escaped g_profile (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_initEscape[] = { g_threads, g_cpuMonitors, &g_frameInterval, &g_499E48, &g_profileResets, g_profileStorage, g_eaTraxMem, &g_carSlots, &g_eaTraxDisplay, &g_frontEndShared, &g_saveJob, &g_valueDB, &g_profile };

// 0x13B20: block=EAX (real body).
void ResetCpuMonitors(int *p)
{
    p[0] = -1;
    p[1] = -1;
    p[3] = -1;
    p[4] = -1;
    p[5] = -1;
    p[6] = -1;
    p[7] = -1;
    p[8] = -1;
    p[9] = -1;
    p[10] = -1;
    p[11] = -1;
    p[12] = -1;
    p[13] = -1;
    p[14] = -1;
    p[15] = -1;
    p[16] = -1;
    p[17] = -1;
    p[18] = -1;
    p[19] = -1;
    p[20] = -1;
    p[21] = -1;
    p[22] = -1;
    p[23] = -1;
    p[24] = -1;
    p[25] = -1;
    p[26] = -1;
    p[27] = -1;
    p[28] = -1;
    p[29] = -1;
    p[30] = -1;
}

// 0x62B40: req=EAX.
#include "common/leafclob.h"
void ResetCarSlots(CCarSlots *slots) { g_escI = slots; LEAF_CLOBBER(); }   // esc186: a leaf in the game (was g_fp())

// 0x22F60 (slot 0 of the status table): this=ECX.
void CB3MemoryManagerXBox::Construct() { g_fp(); g_sinkI = *(int *)this; }

// 0x20760: this=ESI.
void CGameOptions::Reset() { g_fp(); g_sinkI = *(int *)this; ((int *)this)[1] = 3; }

// 0x11030: this=EDX (see report: the stand-in cannot pin EDX).
// esc91: the real body (src/core/loadqueue.cpp) instead of a sink, to let LTCG pick its registers.
// esc222: a pinned __fastcall sink taking `this` as its 2nd argument (first statement) still leaves
// `this` arriving in EAX (`mov edx,eax` before the call); suspect the ctor's implicit `return this`.
// esc285: confirmed, 0x11030 is a void Init().
void CLoadQueue::Init()
{
    m_stream = 0;
    m_head = 0;
    m_tail = 0;
    m_nextId = 1;
    for (int i = 0; i < NUM_REQUESTS; i++) {
        m_req[i].name[0] = '\0';
        m_req[i].done = 0;
        m_req[i].buffer = 0;
        m_req[i].size = 0;
        m_req[i].id = 0;
    }
    m_finished = false;
    m_startRead = false;
}

// 0x3C8A0: this=EAX, clobbers everything.
// esc287: the three this=EAX stand-ins (0x3C8A0, 0xFC420, 0x21C20) get distinct tails; identical bodies were
// folded into one function by the linker and the harness reported "addresses map inconsistently".
void CGraphicsManager::Construct() { g_sinkI = *(int *)this; g_fp(); g_sinkI = 1; }

// 0x13EB0: this=ESI.
void CAppState::Init() { g_fp(); g_sinkI = *(int *)this; ((int *)this)[1] = 5; }

// 0xFC420: this=EAX.
void CNetSession::Construct() { g_sinkI = *(int *)this; g_fp(); g_sinkI = 2; }

// 0x1A9C50: this on the stack, ret 4.
void CB3World::Construct() { CONV_STACK_THIS(); g_fp(); g_sinkI = 6; }

// 0x63050: this=ESI.
void CFrontEndShared::Init() { g_fp(); g_sinkI = *(int *)this; ((int *)this)[1] = 7; }

// 0x1C6660: totalSize=ECX, nodeCount=EDX, four on the stack, ret 0x10. Unpinned LTCG-custom (esc293): the
// pinned __fastcall sink homes totalSize=ECX, nodeCount=EDX on entry.
static void __fastcall ISVRegs(int totalSize, int nodeCount) { g_sinkI = totalSize * nodeCount; }
PIN_FUNC(ISVRegs);
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int layers, void *mem)
{
    CONV_STACK(view); CONV_STACK(numPools); CONV_STACK(layers); CONV_STACK(mem);
    ISVRegs(totalSize, nodeCount);
    g_fp();
    g_escI = view;
    g_escI = mem;
    g_sinkI = numPools + layers;
}

// 0x21C20: this=EAX.
void CSaveJob::Setup() { g_sinkI = *(int *)this; g_fp(); g_sinkI = 3; }

// 0x1673E0: index=EAX, this=ECX.
void CB3PlayerCameraManager::Setup(int index) { g_sinkI = index; g_escI = this; g_fp(); }
