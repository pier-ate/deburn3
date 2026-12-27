// StartValue(v) is v, stored at start-up and not kept in the file.
//
// Hundreds of the game's layout numbers (0x54F3xx, 0x56xxxx, 0x57xxxx) lie in .bss and get their plain number from a start-up
// function each. `float g_x = 26.0f;` would put the bytes into .data; `float g_x = StartValue(26.0f);` gives the start-up function.
// Other compilers may fold it; the value is the same.
#ifndef CORE_STARTVALUE_H
#define CORE_STARTVALUE_H

inline float StartValue(float v) { return v; }
inline int StartValue(int v) { return v; }

#endif
