// esc333: free-function callees of 0x15F10 / 0x165F0 that were undefined under /FORCE:UNRESOLVED and so shared
// one address (tools/foldaudit.py FOLD/CALL/unres). Opaque bodies (the game's call out); the declared
// convention (cdecl/stdcall) is the src declaration's, LTCG picks the registers.
struct CTextBank; struct SProfileRecord; struct SRecords; struct CB3Game; struct CTexture; struct CPackedTable;
struct CEATraxSprite; class CGraphicsManager;

static void (*volatile g_goOp)();
static volatile int g_goSink[16];

bool LoadTextBank(CTextBank *bank, CTextBank **out) { g_goSink[0] = (int)bank + (int)out; g_goOp(); return g_goSink[15] != 0; }
bool ResetProfile(SProfileRecord *record) { g_goSink[1] = (int)record; g_goOp(); return true; }
bool ResetRecords(SRecords *records) { g_goSink[2] = (int)records; g_goOp(); return true; }
bool WaitDiscReady(CB3Game *game) { g_goSink[3] = (int)game; g_goOp(); return g_goSink[14] != 0; }
bool __stdcall InitGlassOverlay(CGraphicsManager *gm) { g_goSink[4] = (int)gm; g_goOp(); return g_goSink[13] != 0; }
bool __stdcall LoadWaterTextures(CTexture **tex) { g_goSink[5] = (int)tex; g_goOp(); return g_goSink[12] != 0; }
void CheckVehicleDb() { g_goSink[6] = 0; g_goOp(); }
void CountCourseEvents() { g_goSink[7] = 0; g_goOp(); }
void FixupTextureTable(CPackedTable *table) { g_goSink[8] = (int)table; g_goOp(); }
void InitEATraxSprite(CEATraxSprite *spr) { g_goSink[9] = (int)spr; g_goOp(); }
void RegisterBoostBarTuning() { g_goSink[10] = 0; g_goOp(); }
void RegisterRumbleTuning() { g_goSink[11] = 0; g_goOp(); }
void RegisterScoreTuning() { g_goSink[10] = 1; g_goOp(); }
void UpdateDebugMaxima() { g_goSink[11] = 1; g_goOp(); }
