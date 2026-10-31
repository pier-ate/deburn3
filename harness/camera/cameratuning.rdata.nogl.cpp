// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; esc208/esc212: every positive degree-to-radian multiply in the game reads pi/180 from 0x3A1248).
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180
// esc250: RAD_TO_DEG opaque too: V04 0x160080 keeps `0.0f - x * k` (a known k lets VC fold the negation into it).
extern const float g_k395D78 = 57.29578f;     // 0x00395D78
