// esc333: 0x4D4CF4 / 0x4D4D4C / 0x4D4DFC (the rules objects 0x61FC0 compares g_game.current->mode against) were
// undefined under /FORCE:UNRESOLVED and so shared one address (tools/foldaudit.py FOLD/DATA/unres). Address-only
// use: non-LTCG definitions with a stand-in layout (the real class has virtuals; only the address is read).
class CB3GameMode { char pad[0x58]; };
CB3GameMode g_modeNoGoalsA;
CB3GameMode g_modeNoGoalsB;
CB3GameMode g_modeNoGoalsC;
