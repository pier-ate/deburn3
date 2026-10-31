// Data the unit reads from the game's constant pool (0x003B168C = 1.0f, read as g_k3B168C[0]: an incomplete
// array in core/rdataconst.h, esc240). Compiled without /GL so the value is not folded into the unit's code.
extern const float g_k3B168C[1] = { 1.0f };
