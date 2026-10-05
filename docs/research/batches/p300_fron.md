Batch p300_fron report
======================
va | size | status | attempts | note
0x000720B0 | 0x1e0 | NONMATCHING | 4 | C_vt_003AC044::Func_720B0. Control flow written from disasm. Ours gets `this` on the stack and caches m_state/m_pos in EBX/EBP across the Release/SetHelpOne calls; game keeps this in EDI and reloads. Tried g_feLobby vs g_widgetMgr.m_w61C0 views, escaping g_widgetMgr/g_feLobby, call through a pointer variable.
0x00074750 | 0x1ce (batch said 0x1e4) | NONMATCHING | 4 | C_vt_003AC0D8::Func_74750(bool state, bool title). Structure close (switch jump table, ids in ESI/EAX, uninit-id default arms reproduce `mov esi,[esp+N]`). Differs: game's `push ecx; push ebx` frame (alignment, ALIGN_PROVIDER direct and via noinline helper did not give it) and text-bank lookups tail-duplicated into each switch arm (explicit per-arm lookups fold ids to constants).
0x00074450 | 0x1e8 | NONMATCHING | 6 | C_vt_003ABEBC::Slot0. Everything matches except the two Func_D5DA0 tails: game loads lo (+0x10) into EDX then hi (+0x14) into EAX; we load hi->EDX, lo->EAX (push order identical). Tried arg-expression loads, lo/hi locals per arm / hoisted, hi-then-lo, u64 flags.
0x00074940 | 0x304 (batch said 0x318) | not-attempted | 0 | budget; needs stand-ins for 0xB9620, 0xC5B20, 0xD8530, 0x1E3D0, 0x158920 and the music player (harness/frontend/flow/flow_013.music.cpp has several). Signature guess: bool C_vt_003AC0D8::Func_74940(int a, int mode, int b) (this + 3 on stack, ret 0x10, returns true, ends `mov [screen+0xC], (int)(char)g_widgetMgr+0x954`). Declared in screenmgr.h but NOT defined (no src body).

New matching rules / observations
- Func_D5DA0(a,b,c) = the 64-bit prompt mask at widget+0x10 split {lo,hi} + c; the call after `m_items[pos].locked` is written once per arm.
- 0x74750 default arms reading an uninitialised `int idA, idB` reproduce the game's `mov esi,[esp+0x14]` quirk (the compiler aliases them to the param slot).
- Stand-in for a ret-0xC callee with this=ESI: read this twice after the call through `((volatile int *)this)[1]`, `[2]` (not `(int)this + 4`) to keep it in ESI.

Split corrections
- 0x74750 ends at 0x7491E (size 0x1CE); 0x74940 ends at 0x74C44 (size 0x304); 0x74C44-0x74C60 is the jump table of 0x74940 (not part of the batch sizes).

Merge items for header owners (include/frontend/screenmgr.h, all replacing padding, size checks added)
- C_vt_003ABEBC: replaced m_data[0x4c8] with int m_04 (+4), char m_08[2], CFeListPos m_list (+0xA), char m_0E[6], struct Item {bool locked; char pad1[7];} m_items[0x97] (+0x14); CheckSize 0x4cc added.
- C_vt_003AC0D8: replaced m_04[0xC]/m_10/m_11[0x2c-0xD] with int m_04, int m_08, char m_0C[4], bool m_10, char m_11, bool m_12, char m_13[0x1D]; added Func_74750(bool,bool) and Func_74940(int,int,int) (declared only). CheckSize 0x30.
- C_vt_003AC044: replaced m_data[0x34] with char m_04[0xC], unsigned __int64 m_id (+0x10), char m_18[0x1D], bool m_35, char m_36[2]; added Func_720B0(). CheckSize 0x38.
- Anything that used the removed private m_data / m_04[0xC] of these classes (grep found none in src/).

Harness changes
- harness/frontend/screens/C_vt_003ABEBC.drv.cpp: now uses screen_standins.h (SS_GLOBALS, SS_PLAY), removed its own g_textBank, added CInput/CFeListPos/Func_D5DA0/Func_141400 stand-ins, Slot1.
- harness/frontend/screens/C_vt_003AC0D8.drv.cpp rewritten (existing Slot0/Slot1 harness kept) with SS_SETTEXT/SS_CA090/SS_R7B and stand-ins for 0xE2840, 0x157C20, 0x1585F0, 0xCAD00.
- harness/frontend/screens/C_vt_003AC044.drv.cpp: added stand-ins for 0xBEA70, 0x158A60, 0xBEAE0, 0xBDF10, 0xBDF90, 0xCAD90, 0xC9F50, 0xC9F10 and SS_D4700.
- progress.py: C_vt_003AC044 1/3, C_vt_003AC0D8 1/2, C_vt_003ABEBC 1/3: no regression (previously matching functions still MATCH).

Proposed symbols.csv rows
0x000720B0,C_vt_003AC044::Func_720B0,func,this=eax,likely,p300_fron,lobby prompt overlay flag refresh
0x00074750,C_vt_003AC0D8::Func_74750,func,this=eax state=cl title stack ret 4,likely,p300_fron,page header/help text
0x00074940,C_vt_003AC0D8::Func_74940,func,this+3 stack ret 0x10 returns true,likely,p300_fron,screen activation (opens page mode 0/1/4/other)
0x00074450,C_vt_003ABEBC::Slot0,func,this=ecx virtual slot 0,likely,p300_fron,car-select screen update

Context pack gaps
- Pack listed 0x74750 as in-batch callee with no decl and gave wrong sizes (0x1e4/0x318); real extents are 0x1ce/0x304.
- Pack did not say g_feLobby (0x5560F0) == g_widgetMgr.m_w61C0, so the two views alias differently in the harness.
- Pack's convprobe for 0x720B0 says this=EAX; the C_vt_003AC044 class had no fields (m_data only), so field offsets had to be added by hand.
