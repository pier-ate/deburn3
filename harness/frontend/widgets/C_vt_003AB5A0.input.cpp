// The menu input queries (game_001/game_002) as stand-ins: the real bodies give the real
// conventions (MenuAccept/MenuSelect: this=ESI; MenuUp/MenuDown: this=EDX; player=AL).
#include "../../../src/game/game_001.cpp"
#include "../../../src/game/game_002.cpp"
#include "../../../src/app/app_006.cpp"
float volatile g_timeNow;
