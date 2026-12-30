// Constants that could not be defined beside the code that uses them. Data only. No header of the project may be
// included here: with another declaration the names in the object file would change.

// ==== data this file owns (values and order from the XBE) ====
// ONLY-MATCHING: in the game these are plain numbers in the code; some functions must read them by a name. The linker drops a
// selectany object whose address nobody takes, so that the numbers stand among the literals, as in the game.
extern __declspec(selectany) const float g_k3B1684 = 0.5f;                     // 0x003B1684
extern __declspec(selectany) const float g_k3B16A4 = -0.5f;                    // 0x003B16A4
extern __declspec(selectany) const float g_k3B16C0 = -1.0f;                    // 0x003B16C0
extern __declspec(selectany) const float g_k3B16D0 = 0.001f;                   // 0x003B16D0
extern __declspec(selectany) const float g_k3B16E0 = 0.0f;                     // 0x003B16E0
extern __declspec(selectany) const float g_k3B16E8 = 0.4f;                     // 0x003B16E8
extern __declspec(selectany) const float g_k3B174C = 60000.0f;                 // 0x003B174C
extern __declspec(selectany) const float g_k3B1B54 = 0.099999994f;             // 0x003B1B54
extern __declspec(selectany) const float g_k3B1B68 = 17.8816f;                 // 0x003B1B68
// ==== end of data ====
