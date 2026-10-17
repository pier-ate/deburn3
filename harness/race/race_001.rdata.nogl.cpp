// .rdata const float objects that race_001's functions read from memory (build/agent_esc203/rdrefs.py lists them
// per function), compiled without /GL so LTCG cannot fold their values: an `extern const` defined in the /GL
// driver is folded like a literal (esc150), which hides the game's single load + register reuse (FlowEntryScore
// 0x164200 loads g_k38994C once into XMM0 and multiplies by the register twice). esc203.
extern const float g_k38994C = 2.2369363f;   // 0x0038994C m/s to mph
extern const float g_k3A2928 = 100.0f;       // 0x003A2928
extern const float g_k3A2808 = 500.0f;       // 0x003A2808
extern const float g_k3A340C = 10000.0f;     // 0x003A340C
extern const float g_k3A3408 = 5000.0f;      // 0x003A3408
extern const float g_k3A7950 = 20.0f;        // 0x003A7950
extern const float g_k3A795C = 25.0f;        // 0x003A795C
extern const float g_k3A7964 = 30.0f;        // 0x003A7964
extern const float g_k3A55F8 = 0.75f;        // 0x003A55F8
extern const float g_k3A1248 = 0.017453292f; // 0x003A1248 pi/180
extern const float g_k3895BC = 1.25f;        // 0x003895BC
extern const float g_k3879E4 = -3.0f;        // 0x003879E4
extern const float g_k3A2D50 = 2.5f;         // 0x003A2D50
extern const float g_k3A5600 = 0.8f;         // 0x003A5600
extern const float g_k3A69B4 = 0.2f;         // 0x003A69B4
