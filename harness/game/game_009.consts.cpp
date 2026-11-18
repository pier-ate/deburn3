// Harness data for src/game/game_009.cpp: the pad-repeat const float objects of the game's .rdata next to
// g_menuButtons (0x384148 0.03f, 0x38414C 0.01f, 0x384150 0.67f, 0x384154 0.2f, 0x384158 0.4f, 0x38415C 0.9f),
// in their own object so LTCG reads them from memory. f4b: CMenuInput::Update 0x19A10 matches only when
// CPadRepeat::UpdateBody's `timer = 0.67f` reads the object (include/game/input.h merge item); unused until then.
extern const float g_k384148 = 0.03f;   // 0x00384148
extern const float g_k384150 = 0.67f;   // 0x00384150
