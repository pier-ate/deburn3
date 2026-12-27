// h1c: the two crash rule sets StepPhysics 0x11BE50 compares the session's mode with, and the finish-kind table.
// Undefined here before, so all three resolved to one address under /FORCE:UNRESOLVED ("addresses map
// inconsistently"). Storage only, not /GL: the function takes their addresses and never looks inside.
class CB3StageLogic { char m_storage[0xB0]; };
CB3StageLogic g_teamCrashLogic;               // 0x004D4CF4
CB3StageLogic g_crashRules2P;             // 0x004D4DA4
int         g_envSlotValue[8];          // 0x007353E8
// m15v: the same for the two racer tables DoDrivingWorldCollision 0x11AEF0 reads
char        g_racerSlots73A1A8[8 * 4];      // 0x0073A1A8
char        g_racerSlotObjs64B38C[8 * 0x30]; // 0x0064B38C
