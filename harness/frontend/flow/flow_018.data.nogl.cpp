// esc335: globals the flow_018 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/DATA unres row of 0x6BC40).
// Address-only: non-LTCG, stand-in layouts with the real class-keys.
class CEventRequest { public: char pad[0x200]; };
struct CFlowMessage { int pad[4]; };
CEventRequest g_eventRequest;           // 0x00463AF0
CFlowMessage  g_flowMessage;            // 0x00463C48
int g_seriesTable[16];                  // 0x00463C1C
int g_gameMode;                         // 0x00463AF4
int g_gameSubMode;                      // 0x00463AF8
int g_language;                         // 0x0045B9BC
struct SRegionCount { int byLevel[4]; int total; };
SRegionCount g_regionSplit[6];          // 0x0044D1C4
