// esc321: SIB base/index order of `[ptr + idx + disp]` where ptr is a field of `this` (m_pose) and idx an int.
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc321_sib/cse_order.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump "@O@@"
// Results (MSVC 13.10, the 0x4B2 read; i = the loop-found index):
//   Local  pointer local `P *pose = m_pose` at the access .......................... [i + pose]   (index first)
//   Cse    `m_pose->st[i]` reusing the earlier load (CSE'd into the local's reg) ..... [pose + i]   (pointer first)
//   Kill   Cse with a store through m_pose before the local in the same block ........ reload, [i + pose]
//   Br     Kill + an `if` between the store and the local ............................ CSE again, [pose + i]
//   Lbl    Kill + `goto L; L:` between them .......................................... CSE again, [pose + i]
//   Inl    Kill with the store inside a static inline helper ......................... CSE again, [pose + i]
//   Fresh reloads (not CSE'd, R*):
//   R1     no earlier m_pose load in the function ..................................... [pose + i]
//   R2     an earlier m_pose load at the top, killed by a call ........................ [i + pose]
//   R8     the earlier load inside the if arm (|| condition), killed by a call ......... [pose + i]
//   R9     the earlier load before the if, killed by a call, access in the arm ......... [i + pose]
// Rule: a pointer operand that is a CSE'd reuse of an earlier field load is the base; a named pointer local is the
// index. MSVC only CSEs a load whose first occurrence is in an IR block with no store/call before it in that block;
// an inline helper's body, a label or a branch starts a new block (so `SetY(this, y)` instead of two stores lets the
// later m_pose reads reuse the register). Applied: 0x1298B0 5 -> 2 (src/physics/physics_002.cpp SetFlapY/SetPartH).
struct M { char pad[0xC]; signed char count; char pad2[0x264 - 0xD]; float f264; char pad3[0xAC4 - 0x268]; int ids[16]; };
struct P { char pad[0x4B2]; unsigned char st[16]; char pad2[0x8F4 - 0x4C2]; float y; };
volatile int g_id;
volatile float g_f;
void (*volatile g_call)(void *);
struct O {
    char pad[0x14]; P *m_pose; M *m_model;
    void Local(); void Cse(); void Kill(); void Br(); void Lbl(); void Inl();
    void R1(); void R2(); void R8(); void R9();
};
#define FIND(model) int i = -1; for (int k = 0; k < model->count; k++) { if (model->ids[k] == 0) { i = k; break; } }
#define USE(n, p) { unsigned char s = (p)->st[i]; if (s == 0 || s == 1) g_id = n; }
static inline void StoreY(O *o, float y) { o->m_pose->y = y; }
static __forceinline int Find4(O *o) { M *m = o->m_model; for (int i = 0; i < o->m_model->count; i++) { if (m->ids[i] == 4) return i; } return -1; }

__declspec(noinline) void O::Local() { M *model = m_model; P *pose = m_pose; g_f = pose->y / model->f264; FIND(model) if (i >= 0) USE(1, pose) }
__declspec(noinline) void O::Cse()   { M *model = m_model; P *pose = m_pose; g_f = pose->y / model->f264; FIND(model) if (i >= 0) USE(2, m_pose) }
__declspec(noinline) void O::Kill()  { m_pose->y = g_f; M *model = m_model; P *pose = m_pose; g_f = pose->y / model->f264; FIND(model) if (i >= 0) USE(3, m_pose) }
__declspec(noinline) void O::Br()    { m_pose->y = g_f; if (g_id) g_id = 0; M *model = m_model; P *pose = m_pose; g_f = pose->y / model->f264; FIND(model) if (i >= 0) USE(4, m_pose) }
__declspec(noinline) void O::Lbl()   { m_pose->y = g_f; goto L; L: M *model = m_model; P *pose = m_pose; g_f = pose->y / model->f264; FIND(model) if (i >= 0) USE(5, m_pose) }
__declspec(noinline) void O::Inl()   { StoreY(this, g_f); M *model = m_model; P *pose = m_pose; g_f = pose->y / model->f264 + 1.0f; FIND(model) if (i >= 0) USE(6, m_pose) }

__declspec(noinline) void O::R1() { g_call(this); int i = Find4(this); USE(11, m_pose) }
__declspec(noinline) void O::R2() { g_f = m_pose->y; g_call(this); int i = Find4(this); USE(12, m_pose) }
__declspec(noinline) void O::R8() { g_call(this); if (pad[4] == 0 || pad[4] == 1) { g_f = m_pose->y; g_call(this); int i = Find4(this); USE(18, m_pose) } }
__declspec(noinline) void O::R9() { g_f = m_pose->y; g_call(this); if (pad[4] == 0 || pad[4] == 1) { g_call(this); int i = Find4(this); USE(19, m_pose) } }

O *volatile g_o;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_o->Local(); g_o->Cse(); g_o->Kill(); g_o->Br(); g_o->Lbl(); g_o->Inl();
    g_o->R1(); g_o->R2(); g_o->R8(); g_o->R9();
}
