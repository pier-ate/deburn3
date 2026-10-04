p78_prof report
va | size | status | attempts | note
0x0001AF40 | 0x2d | MATCH | 1 | FloorF = out-of-line wrapper `return Floor(x);` (core/maths.h)
0x0001BD50 | 0x5d | MATCH | 2 | SProfileRecord::Stamp; year must be (unsigned)wYear%100 (div, not idiv); GetSystemTime stand-in in driver (stdcall, PIN_FUNC)
0x0001E180 | 0x1b | MATCH | 1 | int __stdcall Func_1E180(int unused) { return Func_1E050()/13; } (pinned in driver)
0x0001E5C0 | 0x2f | NONMATCHING | 7 | callee 0x1E3D0 is custom (flag=EAX, record=EBX, skip=EDI, slot stack, ret 4); stand-in could not get record into EBX (comes ECX/ESI or EDI), so own record/skip regs differ
0x00021BE0 | 0x33 | MATCH | 6 | name copy into buffer 0x4A1C80; declare `d` separately inside each arm (hoisted d put the string pointer in EAX); arm1 uses offset form `*(char*)(q+off)=c` (src walks, dst by difference)
0x00021CE0 | 0x6a | MATCH | 6 | CSaveJob::StartSlot(slot=EAX, name, reset) this=EDX, ret 8

New matching rules
- Stand-in for Start (this=EDX, name=ECX, reset=EAX, slot=EDI): first `g_sink=reset; StartSink((int)name,this)` (pinned __fastcall), then a local n live across calls (takes ESI) and slot used (plain stores only, no arithmetic) twice after a call -> EDI direct.
- Unsigned modulus: `(unsigned)x % 100` gives xor edx/div; short-promoted signed gives cdq/idiv.
- strcpy-like loops: source-walking arm uses `*(char*)(q+off)=c` with off=d-q to get `sub edx,eax; mov [edx+eax],cl`.

Split corrections: none.

Merge items (include/game/savegame.h, additions only)
- CSaveJob::StartSlot(int slot, const unsigned short *name, int resetProfile) declaration added (0x21CE0).

symbols.csv proposed rows
0x0001AF40,FloorF,function,cdecl,high,p78_prof,out-of-line copy of Floor
0x0001E180,Func_1E180,function,stdcall,medium,p78_prof,Func_1E050()/13 (unused stack arg)
0x0001E5C0,Func_1E5C0,function,custom(eax=record edi=skip),medium,p78_prof,any slot other than skip usable (calls 0x1E3D0)
0x00021BE0,CopySlotName,function,custom(eax),medium,p78_prof,copy name or default into buffer 0x4A1C80
0x00021CE0,CSaveJob::StartSlot,function,custom(edx=this eax=slot) ret8,medium,p78_prof,sets m_current then CSaveJob::Start
0x004A1C7C,g_slotDefaultName,data,,medium,p78_prof,const char *
0x004A1C80,g_slotNameBuf,data,,medium,p78_prof,char buffer
0x003C849C,g_slotNames,data,,medium,p78_prof,per-slot name pointers ("Profile 1"...)
0x003C838C,g_slotData,data,,medium,p78_prof,pointer to save slot data base (slot stride 0xEA00)

Pack issues: convprobe lists ecx(fwd 0x1e050) for 0x1E180/1E3D0/1E5C0 though 0x1E050 writes ecx first (false positive). Pack did not give Start's argument-to-register map (name=ECX, reset=EAX).
profile_001 progress: 11/14 matched; profiles 3/3.
