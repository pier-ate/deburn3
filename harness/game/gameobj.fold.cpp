// esc333: free-function callees of 0x15F10 / 0x165F0 that were undefined under /FORCE:UNRESOLVED and so shared
// one address (tools/foldaudit.py FOLD/CALL/unres). Opaque bodies (the game's call out); the declared
// convention (cdecl/stdcall) is the src declaration's, LTCG picks the registers.
#include "core/conv.h"
struct CTextBank; struct SProfileRecord; struct SRecords; struct CB3Game; struct CTexture; struct CPackedTable;
struct CEATraxSprite; class CGraphicsManager;

static void (*volatile g_goOp)();
static volatile int g_goSink[16];

bool LoadTextBank(CTextBank *bank, CTextBank **out) { g_goSink[0] = (int)bank + (int)out; g_goOp(); return g_goSink[15] != 0; }
// esc356: register homes per the game (standinaudit --conv): EBX = esc77 recipe-5 loop between two uses after a
// call; ESI = used after the call; EDI = a later local across the calls takes ESI; stack = CONV_STACK.
bool ResetProfile(SProfileRecord *record)          // 0x1B5C0: record=EBX
{
    g_goOp();
    g_goSink[1] = (int)record;
    volatile int *p = g_goSink;
    for (int n = g_goSink[15]; n; n--, p++) { g_goOp(); *p = n; }
    g_goSink[1] += (int)record;
    return true;
}
bool ResetRecords(SRecords *records) { g_goOp(); g_goSink[2] = (int)records; g_goOp(); g_goSink[2] += (int)records; return true; }   // 0x1EE50: ESI
bool WaitDiscReady(CB3Game *game)                  // 0x21790: game=EBX
{
    g_goOp();
    g_goSink[3] = (int)game;
    volatile int *p = g_goSink + 4;
    for (int n = g_goSink[14]; n; n--, p++) { g_goOp(); *p = n; }
    g_goSink[3] += (int)game;
    return g_goSink[14] != 0;
}
bool __stdcall InitGlassOverlay(CGraphicsManager *gm) { CONV_STACK(gm); g_goSink[4] = (int)gm; g_goOp(); return g_goSink[13] != 0; }
bool __stdcall LoadWaterTextures(CTexture **tex) { CONV_STACK(tex); g_goSink[5] = (int)tex; g_goOp(); return g_goSink[12] != 0; }
void CheckVehicleDb() { g_goSink[6] = 0; g_goOp(); }
void CountCourseEvents() { g_goSink[7] = 0; g_goOp(); }
void FixupTextureTable(CPackedTable *table) { g_goOp(); g_goSink[8] = (int)table; g_goOp(); g_goSink[8] += (int)table; }   // 0x14730: ESI
void InitEATraxSprite(CEATraxSprite *spr)          // 0x2DE40: spr=EDI
{
    int v = g_goSink[9];
    g_goOp();
    g_goSink[9] = v * 3 + (int)spr;
    g_goOp();
    g_goSink[9] += v * 5;
    g_goSink[9] ^= v + (int)spr;
}
void RegisterBoostBarTuning() { g_goSink[10] = 0; g_goOp(); }
void RegisterRumbleTuning() { g_goSink[11] = 0; g_goOp(); }
void RegisterScoreTuning() { g_goSink[10] = 1; g_goOp(); }
void UpdateDebugMaxima() { g_goSink[11] = 1; g_goOp(); }
