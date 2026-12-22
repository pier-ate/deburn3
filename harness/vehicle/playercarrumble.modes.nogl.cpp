// h1c: the two crash rule sets Func_11BE50 0x11BE50 compares the session's mode with, and the finish-kind table.
// Undefined here before, so all three resolved to one address under /FORCE:UNRESOLVED ("addresses map
// inconsistently"). Storage only, not /GL: the function takes their addresses and never looks inside.
class CB3GameMode { char m_storage[0xB0]; };
CB3GameMode g_teamRules2;               // 0x004D4CF4
CB3GameMode g_crashRules2P;             // 0x004D4DA4
int         g_envSlotValue[8];          // 0x007353E8
