// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; esc208/esc212: every positive degree-to-radian multiply in the game reads pi/180 from 0x3A1248).
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180
extern const float g_k3A69C4 = 0.1f;          // 0x003A69C4 (UpdateEffects 0x1803C0)
extern const float g_k3B03EC = 1.8f;          // 0x003B03EC (DoVehicleFire 0x181780)
