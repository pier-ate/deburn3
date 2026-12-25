// esc333: globals 0x1935F0 (and neighbours) read that were undefined under /FORCE:UNRESOLVED and so shared one
// address (tools/foldaudit.py FOLD/DATA/unres: g_playerFlows 0x4CFB20, g_hudManager 0x54F900, g_worldTime
// 0x60EA20 ...). Non-LTCG, address-only definitions (stand-in layouts).
struct CB3HUDManager { char pad[0x400]; };
CB3HUDManager g_hudManager;
float g_scoreStartArg60E5CC;
int   g_scoreAirPoints3A4A00[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
