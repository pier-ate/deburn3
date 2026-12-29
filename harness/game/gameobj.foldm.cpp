// esc333: member-function callees of 0x15F10 / 0x165F0 that were undefined under /FORCE:UNRESOLVED and so shared
// one address (tools/foldaudit.py FOLD/CALL/unres). Opaque bodies (the game's call out).
#include "frontend/toursetup.h"
#include "game/b3game.h"
#include "game/gameobj.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "cg1/statemachine.h"
#include "gamemodes/onlinemodeglobals.h"
#include "input/options.h"
#include "net/netsession.h"
#include "app/appstate.h"
#include "audio/musicstream.h"
#include "audio/vehicleaudiomgr.h"
#include "core/loadqueue.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/memorymanager.h"
#include "gamemodes/memorymanagerxbox.h"
#include "game/savegame.h"
#include "core/valuedb.h"
#include "frontend/raceresults.h"
#include "frontend/screenmgr.h"
#include "game/memoryblock.h"
#include "frontend/screenload.h"
#include "app/feloadtask.h"
#include "assets/progressiondata.h"
#include "ai/aituning.h"
#include "cg1/savedevice.h"
#include "cg1/spriteview.h"
#include "frontend/feheap.h"

static void (*volatile g_gmOp)();
static volatile int g_gmSink[32];
#define GM_BODY(k, v) { g_gmSink[k] = (int)(v); g_gmOp(); }

#include "frontend/widgets/profilemessagebox.texdict.cpp" // 0x1C6850 CFeSpritePool::Alloc: the real leaf body
void CB3MemoryManagerXBox::Update() GM_BODY(9, this)
// esc482: 0x110E0 takes this in EDI (a local with more uses takes ESI).
void CLoadQueue::Update() { int v = g_gmSink[22]; g_gmOp(); g_gmSink[14] = v * 3 + (int)this; g_gmOp(); g_gmSink[14] += v * 5; g_gmSink[14] ^= v + (int)this; }
#ifdef GM_ALL
bool CCarSlots::LoadDirectory() { g_gmSink[0] = (int)this; g_gmOp(); return g_gmSink[31] != 0; }
bool CFrontEndShared::Restart() { g_gmSink[1] = (int)this; g_gmOp(); return g_gmSink[30] != 0; }
bool CNetSession::Prepare(int a) { g_gmSink[2] = (int)this + a; g_gmOp(); return g_gmSink[29] != 0; }
bool CSoundMgr::Start() { g_gmSink[3] = (int)this; g_gmOp(); return g_gmSink[28] != 0; }
bool CValueDB::Load(CFileDevice *dev, const char *name) { g_gmSink[4] = (int)this + (int)dev + (int)name; g_gmOp(); return g_gmSink[27] != 0; }
int CLoadQueue::Load(const char *name, bool *done, void *dst, int size) { g_gmSink[5] = (int)this + (int)name + (int)done + (int)dst + size; g_gmOp(); return g_gmSink[26]; }
int CMemoryBlock::TryAcquire(int a) { g_gmSink[6] = (int)this + a; g_gmOp(); return g_gmSink[25]; }
int CSaveDevice::Reset() { g_gmSink[7] = (int)this; g_gmOp(); return g_gmSink[24]; }
void CAITuning::Init() GM_BODY(10, this)
void CAudioStreamPool::StopAll() GM_BODY(11, this)
void CGameOptions::Apply() GM_BODY(12, this)
void CInput::OutputRumble() GM_BODY(13, this)
void CMusicPlayer::Stop() GM_BODY(15, this)
void CB3ProgressionDataStruct::Relocate(char *base) GM_BODY(16, (int)this + (int)base)
void CSoundMgr::ApplyOptions(const CGameOptions *o) GM_BODY(17, (int)this + (int)o)
void CSoundMgr::Init() GM_BODY(18, this)
void CSoundPlayer::StopAll() GM_BODY(19, this)
void CSpriteView::Reset() GM_BODY(20, this)
void CVoicePool::StopAll() GM_BODY(21, this)
#endif
