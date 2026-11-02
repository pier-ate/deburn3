// esc335: globals the flow_018 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/DATA unres row of 0x6BC40).
// Address-only: non-LTCG, stand-in layouts with the real class-keys (the settings-table ints at 0x44D1C8.. are
// fields of one table in the game, here separate symbols as the source declares them).
class CEventRequest { public: char pad[0x200]; };
struct CFlowMessage { int pad[4]; };
CEventRequest g_eventRequest;           // 0x00463AF0
CFlowMessage  g_flowMessage;            // 0x00463C48
int g_seriesTable[16];                  // 0x00463C1C
int g_gameMode;                         // 0x00463AF4
int g_gameSubMode;                      // 0x00463AF8
int g_language;                         // 0x0045B9BC
int g_fe_44D1C8, g_fe_44D1CC, g_fe_44D1D0, g_fe_44D1DC, g_fe_44D1E0, g_fe_44D1E4;
int g_fe_44D1F0, g_fe_44D1F4, g_fe_44D1F8, g_fe_44D204, g_fe_44D208, g_fe_44D20C;
int g_fe_44D218, g_fe_44D21C, g_fe_44D220, g_fe_44D22C, g_fe_44D230, g_fe_44D234;
