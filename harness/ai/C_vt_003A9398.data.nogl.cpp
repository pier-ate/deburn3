// esc335: globals the C_vt_003A9398 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/DATA unres row of 0x168380;
// build/agent_esc335/unres.py). Address-only: non-LTCG, stand-in layouts with the real class-keys.
struct CB3EffectsManager { char pad[0x70000]; };
struct CAudioGame { char pad[0x2000]; };
struct CRaceState { char pad[0x10000]; };
struct SGameOptions { char pad[0x100]; };
CB3EffectsManager g_effectsManager;     // 0x005A9A00
CAudioGame g_audioGame40E120;           // 0x0040E120
CRaceState g_raceState;                 // 0x0073A180
SGameOptions g_options;
int   g_audio4D53AC;                    // 0x004D53AC
float g_timeStep;                       // 0x004AE1FC
bool  g_camFlag1;                       // 0x004D53BD
bool  g_camFlag2;                       // 0x004D53BE
float g_audio3EBFD0;                    // 0x003EBFD0
float g_flow411E50;                     // 0x00411E50
bool  g_feFlag_55927E;                  // 0x0055927E
char  g_racerSlotObjs64B38C[0x30 * 8];  // 0x0064B38C
