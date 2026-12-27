// Harness data for src/input/menurepeat.cpp: the pad-repeat const float objects of the game's .rdata next to
// g_menuButtons (0x384148 0.03f, 0x38414C 0.01f, 0x384150 0.67f, 0x384154 0.2f, 0x384158 0.4f, 0x38415C 0.9f),
// in their own object so LTCG reads them from memory. f4b: CMenuInput::Update 0x19A10 matches only when
// CPadRepeat::UpdateBody's timer start reads the object (include/game/input.h, applied by m3c).
// q13x: src/input/menurepeat.cpp defines both itself now (the game's file does), so nothing is left here.
