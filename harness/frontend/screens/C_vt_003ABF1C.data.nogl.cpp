// esc333: data 0x8C920 reads that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/DATA/unres: g_trackVariants 0x39EBC0 + g_unlocked 0x44D068; the others were folded too).
// Non-LTCG definitions: the game's tables are const .rdata, so LTCG must not see (and fold) their values; the
// objects are address-only stand-in layouts.
typedef unsigned __int64 CgsID;
extern const CgsID g_trackVariants[36] = { 1, 2, 3 };
extern const CgsID g_vehicleIds[100] = { 4, 5, 6 };
char g_unlocked[100];
class CScreenMgr { char pad[0x10000]; };
CScreenMgr g_screenMgr;
struct CFeFade { char pad[0x100]; };
CFeFade g_feFade;
void *g_feCurrentScreen;
bool g_feFlag_55927D;
