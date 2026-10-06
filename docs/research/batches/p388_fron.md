p388_fron report
va | size | status | attempts | note
0x00062470 | 0x30f | MATCH | ~8 | RefreshMenuLists, src/frontend/loadscreen.cpp; harness stand-ins in drv replaced (NextOpenCup, Func_1E3D0, Func_1E4C0, flag tables defined+escaped); loadscreen TU 35/40 (was 34/39), no regress
0x0006a480 | 0x340 | NONMATCHING | 4 | size+convention match; this/session register homes swapped (this EBX vs game EBP), frame 0x3c vs 0x44
0x0006a130 | 0x343 | NONMATCHING | 1 | written by analogy with 6A480, 0x2cf bytes vs 0x343, not iterated
0x000717B0 | 0x340 | not-attempted | 0 | out of budget (70 tool calls)

REGRESSION WARNING (C_vt_003AC150 TU): the two real definitions replaced the drv stand-ins (removed from harness/frontend/flow/C_vt_003AC150.drv.cpp, which carried W4A_NEEDS_ALIGNED). TU went from 8 matching to 6/16: Func_6A970 (0x6A970) and UpdateSessionScreen (0x6A8F0) now differ in the harness (callee convention SAME per convprobe; probably alignment context lost: tried CONV_ALIGN_NEED in the targets, no change). Fix options: restore stand-ins (delete the two src defs, or #if 0 them) or find the alignment mode. Needs a follow-up.

New matching rules
- Switch with 12 labels where 9..11 jump straight to the loop increment: write `case 9: case 10: case 11: v = -1; break;` (range 0..11 in table, ja default -> cmp). Case blocks in the order they appear in code (here 0,1,2,3,4,7,6,5,8).
- Stand-in with record in EBX direct: make two locals loaded from globals used >=2x after opaque calls and use `record` fewest times (use count decides ESI/EDI/EBX); then region pinned CONV_STACK.
- Undefined externs in a harness fold to one address ("addresses map inconsistently"): define the tables in the driver and escape them.
- `!profile->m_49A` as an inline helper `if (p->m_49A) return false; return true;` gives mov al/test al/sete al (plain `!x`/`==0` gave dl).

Header changes (include/frontend/loadscreen.h, split of existing pads, offsets unchanged): CFrontEndRequest gets m_listA[21] @+0xE4, m_list7[0x44] @+0x1F8, union m_count[12] @+0x35C (old pad35C/m_n0.. kept inside an anonymous struct), pad368, m_398 @+0x398. No CheckSize exists for it.

Split corrections: none.

Merge items: g_cpuNames (0x39213C "CPU 1".. stride 10, extern const char[][10]) and g_localSlotIdx (0x73BB8C) are declared locally in C_vt_003AC150.cpp, need a definition/header for the final link; flag tables g_44D104/g_44D5F4/g_44D0F0/g_44D5E0/g_44D0FA/g_44D5EA/g_44D608/g_44D122/g_44D612/g_44D127/g_44D617 declared locally in loadscreen.cpp. PackPeer is declared there with forward structs SPeerMsg/SPeerRec (names must match src/net/C_vt_003AC6E8.cpp).

symbols.csv rows
0x0044D104,g_44D104,data,,low,p388_fron,bool[20] read by RefreshMenuLists 0x62470
0x0044D5F4,g_44D5F4,data,,low,p388_fron,bool[20] copy table
0x0044D0F0,g_44D0F0,data,,low,p388_fron,bool[10]
0x0044D5E0,g_44D5E0,data,,low,p388_fron,bool[10] copy
0x0044D0FA,g_44D0FA,data,,low,p388_fron,bool[10]
0x0044D5EA,g_44D5EA,data,,low,p388_fron,bool[10] copy
0x0044D608,g_44D608,data,,low,p388_fron,bool[10] copy of g_goalExtraCopy
0x0044D122,g_44D122,data,,low,p388_fron,bool[5] (g_cupDone)
0x0044D612,g_44D612,data,,low,p388_fron,bool[5] copy
0x0044D127,g_44D127,data,,low,p388_fron,bool[3]
0x0044D617,g_44D617,data,,low,p388_fron,bool[3] copy
0x0039213C,g_cpuNames,data,,low,p388_fron,"CPU 1".. stride 10

Pack gaps: RefreshMenuLists list ids per step were not named; Func_6A130 is (this, screen, bool-as-byte) but the header says int value; 0x6A130 never uses `screen`. Func_1E3D0/Func_1E4C0 in the pack show regs ecx/edi but they are record=EBX, flag=EAX, region on the stack (declared in profile_001.cpp, no header decl).
