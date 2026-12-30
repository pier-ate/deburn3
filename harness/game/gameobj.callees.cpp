// esc482: stand-ins with the game's conventions for the callees of CB3Game::LoadStep (0x15F10) and
// CB3Game::Update (0x165F0) that were unresolved (tools/unresaudit.py --live: under /FORCE:UNRESOLVED each was an
// opaque cdecl call). Register homes per tools/convprobe.py and RULES "Stand-in recipes": a scratch register (EAX)
// = the param used first, before any call; ESI = used twice after a call; EDI = a local takes ESI; EBX = recipe 5
// (used after a call and twice after a loop, never inside it); stack = CONV_STACK. Leaves = the real bodies.
#include "game/b3game.h"
#include "game/gameobj.h"
#include "core/conv.h"
#include "common/pin.h"
#include "audio/soundmgr.h"
#include "input/options.h"
#include "net/netsession.h"
#include "app/appstate.h"
#include "core/loadqueue.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "core/valuedb.h"
#include "frontend/raceresults.h"
#include "game/memoryblock.h"
#include "assets/progressiondata.h"
#include "ai/aituning.h"
#include "cg1/savedevice.h"
#include "cg1/spriteview.h"
#include "cg1/frametimer.h"
#include "game/input.h"
#include "render/eatrax.h"
#include "gamemodes/onlinemodeglobals.h"
#include "world/entitymgr.h"
#include <math.h>
#include "cg1/raceclock.h"
#include "core/textbank.h"

static void (*volatile g_cOp)();
static volatile int g_cS[48];

// EDI shape: a local with more uses takes ESI, the param EDI (esc356 InitEATraxSprite).
#define BODY_EDI(k, p) { int v_ = g_cS[k + 1]; g_cOp(); g_cS[k] = v_ * 3 + (int)(p); g_cOp(); \
                         g_cS[k] += v_ * 5; g_cS[k] ^= v_ + (int)(p); }
// ESI shape: used after an opaque call, twice.
#define BODY_ESI(k, p) { g_cOp(); g_cS[k] = (int)(p); g_cOp(); g_cS[k] += (int)(p); }
// EAX shape: used first, before any call.
#define BODY_EAX(k, p) { g_cS[k] = (int)(p); g_cOp(); }

// ---- LoadStep (0x15F10) ----
// 0x20800 (this=EAX)
void CGameOptions::Apply() BODY_EAX(0, this)
// 0x135350 (this=EAX, options=EBX)
void CSoundMgr::ApplyOptions(const CGameOptions *o)
{
    g_cS[1] = (int)this;
    g_cOp();
    g_cS[2] = (int)o;
    volatile int *q = g_cS + 3;
    for (int n = g_cS[47]; n; n--, q++) { g_cOp(); *q = n; }
    g_cS[2] += (int)o;
}
// 0x62BD0 (this=EDI)
bool CCarSlots::LoadDirectory() { BODY_EDI(4, this) return g_cS[46] != 0; }
// 0x63590 (this=ESI)
// h7d: the real body holds a CVec2 (its panel scale), so it needs an aligned stack and LoadStep 0x15F10 pads its frame.
bool CFrontEndShared::Restart() { double need = 0.0; (void)need; BODY_ESI(6, this) return g_cS[45] != 0; }
// 0xFC5D0 (this=EAX, a on the stack, ret 4)
bool CNetSession::Prepare(int a)
{
    CONV_STACK(a);
    g_cS[7] = (int)this;
    g_cOp();
    g_cS[8] = a;
    return g_cS[44] != 0;
}
// 0x16AFD0 (this=EAX)
void CAITuning::Init() BODY_EAX(9, this)
// 0x135040 (this=EDI)
void CSoundMgr::Init() BODY_EDI(10, this)
// 0x135240 (this=EAX)
bool CSoundMgr::Start() { BODY_EAX(12, this) return g_cS[43] != 0; }
// 0x11240 (everything on the stack, ret 0x14)
int CLoadQueue::Load(const char *name, bool *done, void *dst, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(done);
    CONV_STACK(dst);
    CONV_STACK(size);
    g_cS[13] = (int)this + (int)name;
    g_cS[14] = (int)done + (int)dst + size;
    g_cOp();
    return g_cS[42];
}
// 0x1AF200 (this=EBX, device=ECX, path=EAX)
bool CValueDB::Load(CFileDevice *dev, const char *path)
{
    g_cS[15] = (int)path;
    g_cS[16] = g_cS[41] << (int)dev;
    g_cOp();
    g_cS[17] = (int)this;
    volatile int *q = g_cS + 18;
    for (int n = g_cS[40]; n; n--, q++) { g_cOp(); *q = n; }
    g_cS[17] += (int)this;
    return true;
}
// 0x21B40 (this=EDI)
void CInput::OutputRumble() BODY_EDI(20, this)
// 0x159710 (this=ESI, base=EAX)
void CB3ProgressionDataStruct::Relocate(char *base)
{
    g_cS[22] = (int)base;
    g_cOp();
    g_cS[23] = (int)this;
    g_cOp();
    g_cS[23] += (int)this;
}
// 0x1B4310 (this=ESI): the real leaf body (src/cg1/fs/savedevice.cpp).
BOOL CSaveDevice::Reset()
{
    int i;
    for (i = 0; i < NUM_MU_SLOTS; i++) {
        m_units[i].m_file  = 0;
        m_units[i].m_drive = 0;
        m_units[i].m_port  = (char)((unsigned)i >> 1);
        m_units[i].m_slot  = (char)(i & 1);
        m_units[i].m_state = SAVESTATE_ERROR;
        m_units[i].m_error = SAVEERR_NO_DEVICE;
        m_units[i].m_12C   = 0;
    }
    m_units[HARD_DISK].m_file  = 0;
    m_units[HARD_DISK].m_state = SAVESTATE_IDLE;
    m_units[HARD_DISK].m_error = SAVEERR_NONE;
    m_units[HARD_DISK].m_drive = 'u';
    m_units[HARD_DISK].m_port  = -1;
    m_units[HARD_DISK].m_slot  = -1;
    m_units[i].m_12C = 0;
    m_current = &m_units[HARD_DISK];
    m_freeBytes.HighPart = 0;
    m_freeBytes.LowPart  = 0;
    m_state = 0;
    m_find  = INVALID_HANDLE_VALUE;
    return TRUE;
}
// 0x1C66F0 (this=EAX)
void CSpriteView::Reset() BODY_EAX(24, this)
// 0x18BB0 (this=ECX, id=EDX): the real leaf body (src/game/memorymanager.cpp).
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

// ---- Update (0x165F0) ----
// 0x20CE0 (this=EAX): the real leaf body (src/app/paddriving.cpp).
bool CPad::AnyButton()
{
    if (device->connected) {
        for (int i = 0; i < kPadNumButtons; i++)
            if (fabsf((float)Down(i)) != 0.0f)
                return true;
    }
    return false;
}
// 0x13F10 (app=EAX): the real leaf body (src/app/appstate.cpp).
void ApplyPauseRequests(CAppState *app)
{
    if (g_reqPauseOn) {
        app->pauseLatched = true;
        app->showLatched = true;
        app->running = false;
        app->camerasRun = false;
    }
    if (g_reqPause) {
        app->pauseLatched = true;
        app->running = false;
    }
    if (g_reqPauseOff) {
        app->pauseLatched = false;
        app->showLatched = false;
        app->running = true;
        app->camerasRun = true;
    }
    if (g_reqShow) {
        app->showLatched = false;
        app->camerasRun = true;
    }
    if (app->pauseLatched) {
        if (g_reqStepFrame) {
            app->running = true;
            g_heldFrameRuns = true;
        } else {
            app->running = false;
            g_heldFrameRuns = false;
        }
    }
    if (app->showLatched)
        app->camerasRun = g_heldFrameRuns != false;
    g_reqPauseOn = false;
    g_reqPause = false;
    g_reqStepFrame = false;
    g_heldFrameRuns = false;
    g_reqPauseOff = false;
    g_reqShow = false;
}
// 0x64490 (this=ESI)
void CB3MenuFlowFSM::EnterFromGame() BODY_ESI(25, this)
// 0x1AA990 (mgr=EAX)
void ReleaseWorld(CB3World *mgr) BODY_EAX(26, mgr)
// 0x1AA100 (mgr on the stack, ret 4)
bool __stdcall PrepareWorld(CB3World *mgr) { CONV_STACK(mgr); g_cS[27] = (int)mgr; g_cOp(); return g_cS[39] != 0; }
// 0x21A50 (this=EDI)
void CInput::Poll() BODY_EDI(28, this)
// 0x2EB50 (this=ESI)
void CB3EATraxDisplay::Render() BODY_ESI(30, this)
// 0x1C67D0 (this=ECX, first=EAX, count on the stack, ret 4)
void CSpriteView::Render(int first, int count)
{
    CONV_STACK(count);
    g_cS[31] = first;
    g_cS[32] = g_cS[38] << (int)this;
    g_cOp();
    g_cS[33] = count;
}
// 0x3D9E0 (this=ESI, pass=EDI)
void CGraphicsManager::StartView(int pass)
{
    g_cOp();
    g_cS[34] = (int)this + pass;
    g_cOp();
    g_cS[34] += (int)this;
    g_cS[35] += (int)this;
    g_cS[37] += pass;
}
// 0x18250 (this=EAX): the real body (src/game/game_006.cpp); the game inlines it in 0x15F10 (0x164BC) and calls
// it from 0x165F0.
void CInput::StopRumble()
{
    if (rumbleOff) {
        SetRumblePaused(false);
        rumbleOff = false;
    }
    for (char p = 0; p < kNumPlayers; p++)
        stop[p] = true;
    OutputRumble();
}
// 0x1B5A80 (this=ECX): the real body (src/cg1/timer/raceclock.cpp); the game inlines it in 0x15F10 (0x163D5).
bool CRaceClock::Init()
{
    m_startFrame = g_frameCount;
    m_tickTime = g_frameStep;
    m_lastFrame = 0;
    m_lastElapsed = 0;
    m_stoppedFrames = 0;
    m_ticks = 0;
    m_subTicks = 0;
    m_rate = 1;
    m_newRate = 1;
    m_running = false;
    m_time = 0.0f;
    return true;
}
// 0x1B58E0 (this=ESI, two stack args, ret 8)
int CFrameTimer::Update(int minFrames, int maxFrames)
{
    CONV_STACK(minFrames);
    CONV_STACK(maxFrames);
    g_cOp();
    g_cS[19] = (int)this + minFrames;
    g_cOp();
    g_cS[19] += (int)this + maxFrames;
    return g_cS[21];
}
// RenderWare (outside LTCG, cdecl): distinct opaque stubs.
extern "C" RwCamera *RwCameraEndUpdate(RwCamera *obj) { CONV_STACK(obj); g_cS[29] = (int)obj; g_cOp(); return (RwCamera *)g_cS[29]; }
extern "C" RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags) { CONV_STACK(camera); CONV_STACK(dev); CONV_STACK(flags); g_cS[11] = (int)camera + (int)dev * 2 + flags * 4; g_cOp(); g_cOp(); return camera; }
