// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; a /GL definition is folded like a literal, esc150). esc208: every positive degree-to-radian
// multiply in the game reads pi/180 from 0x3A1248 (360.0f * pi/180 stays two multiplies).
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180
// w48j: 2/3 at 0x386EF4 (core/rdataconst.h, incomplete array read as [0]): Slot0 0xC6720 multiplies m_60 by it from
// memory, then by 180.0 (a literal 0.6666667f * 180.0f was folded to 120.0f).
extern const float g_k386EF4[1] = { 0.6666667f };
