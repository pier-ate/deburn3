// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; esc208/esc212: every positive degree-to-radian multiply in the game reads pi/180 from 0x3A1248).
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180
extern const float g_k3A69C4 = 0.1f;          // 0x003A69C4 (UpdateEffects 0x1803C0)
extern const float g_k3B03EC = 1.8f;          // 0x003B03EC (DoVehicleFire 0x181780)
// h3b: a COMDAT (selectany), so /OPT:ICF folds it with the literal's __real@3f7fffef: one address, as in the game.
extern const __declspec(selectany) float g_k384028 = 0.999999f;   // 0x00384028 (JoltLarge's clamp: 0x184590, 0x185360)
