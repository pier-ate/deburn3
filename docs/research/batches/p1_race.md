Report p1_race (src/race/race_001.cpp, harness/race/race_001.{drv,standins,spheretree}.cpp, new header include/race/flowrecord.h)

va         | size | status       | attempts | note
0x001654C0 | 0x28 | MATCH        | 1 | CFlowPartState::Start(bool) this=EAX ret 4
0x00166D60 | 0x31 | NONMATCHING  | 3 | byte arg in ECX / p in EDX instead of EAX / ECX (push order right)
0x00165EF0 | 0x37 | NONMATCHING  | 7 | movzx into ECX instead of xor ecx / mov cx; store via EDX not ECX. Callback (no direct callers), pinned
0x00164040 | 0x39 | MATCH        | 2 | CFlowRecord::ForCars this=EAX; callee 0x164080 stand-in needs this=EDI (local k takes ESI)
0x00164C30 | 0x4B | MATCH        | 1 | callback (src, msg, arg, float *out), pinned
0x00166C30 | 0x5A | NONMATCHING  | 4 | only load order differs (orig loads idx between the two derefs of the key handle)
0x00165940 | 0x5B | NONMATCHING  | 8 | needs aligned frame (and esp,-8; push ecx); could not make alignment mode propagate
0x00165460 | 0x5C | MATCH        | 1 | CFlowPartState::Init(flow) this=EAX, flow=ECX
0x001648C0 | 0x5E | MATCH        | 1 | CFlowRecord::BestLeaf(node) this=ECX ret 4, recursive
0x00164A60 | 0x6B | MATCH        | 1 | CFlowRecord::SumWeights(node) this=ECX ret 4, returns float (x87 add quirk reproduced by `sum = Rec(child) + sum`)
0x00165F30 | 0x6B | MATCH        | 8 | CFlowPartState::UpdateReplay(dt) this=EBX; see rules
0x001650D0 | 0x6C | MATCH        | 1 | CFlowRecord::Clear this=EDI (record begins with a CSphereTree)

8 matched / 12 attempted / 12 assigned. progress.py race_001: 8/12.

New rules
- A recorded struct that is a CSphereTree base (CFlowRecord : CSphereTree) lets this=EDI be passed straight to RemoveChild (this=ECX).
- 0x165F30: snapshot temp is `__declspec(align(16))` 0xE0 bytes -> frame `and esp,-16; sub esp,0xE8`; its callee stand-ins: Build (this=EDI, stack args, ret 8) as a member with two uses of a local k (takes ESI) so this gets EDI; Apply (dst=EAX, this=ECX) as a member whose stand-in uses `1 << (int)this` (ECX shift count) and writes dst first.
- A callee called as `this=ECX, nothing else, ECX preserved` (0x164920): PIN_METHOD on a leaf stand-in (otherwise the stand-in takes this in EAX and the caller inserts `mov eax,ecx`).
- Two stand-ins with the same body get ICF-folded even when their this-registers differ: make bodies distinct (separate sink globals).
- Adding aligned caller helpers / an aligned local in HarnessEntry changed UpdateReplay's convention (this to the stack, ret 8): do not use them unless the original callee really has stack this.
- KeyLookup 0x175570: ECX is unread by the callee and the game has &idx in ECX at the call (lea ecx,[esp+4]; push ecx): declare the dummy first param as `unsigned short *` (KeyLookupP) so no `xor ecx,ecx` is emitted.
- unsigned short locals fed to `& 0xFF` give movzx; the original's `xor ecx,ecx / mov cx,[m]` was not reproduced for 0x165EF0 (but IS reproduced in 0x166C30 for a ushort that is stored to an address-taken local).

Split corrections: none. (0x165940's callees 0x1659A0 and 0x165FA0 are inside this TU, still undecompiled.)

Merge items (include/)
- New header include/race/flowrecord.h (CFlowRecord 0x1050 bytes at 0x737710, CFlowPartState = real layout of the object at CPlayerFlow+0x18, which race/playerflow.h CPlayerFlowPart only declares to +0x34). Suggest folding CFlowPartState's fields into CPlayerFlowPart.
- Globals declared there, defined only by the harness: g_flowRecords (0x737710), g_flowCars (0x731E90), g_numFlowCars (0x731F9C), g_3F7278 (defined in src/race/race_001.cpp = -1).
- CRaceObj / CPlayerFlow unchanged. CKeyObj (camera/cameratuning.h) is used as a base (CFlowDriver) and untouched.

Proposed config/symbols.csv rows
0x00164040,CFlowRecord::ForCars,function,custom(this=EAX),medium,p1_race,loops g_flowCars matching slot; calls 0x164080 (this=EDI)
0x001648C0,CFlowRecord::BestLeaf,function,thiscall(this=ECX ret 4),medium,p1_race,recursive heaviest-leaf search
0x00164A60,CFlowRecord::SumWeights,function,thiscall(this=ECX ret 4),medium,p1_race,recursive weight sum returns float
0x00164C30,FlowStepCallback,function,cdecl,medium,p1_race,callback (src;msg;arg;float*out)
0x001650D0,CFlowRecord::Clear,function,custom(this=EDI),medium,p1_race,detaches sphere-tree entries
0x001654C0,CFlowPartState::Start,function,custom(this=EAX; ret 4),medium,p1_race,
0x00165460,CFlowPartState::Init,function,custom(this=EAX; flow=ECX),medium,p1_race,
0x00165EF0,FlowKindCallback,function,cdecl,medium,p1_race,callback (obj;bool*out)
0x00165F30,CFlowPartState::UpdateReplay,function,custom(this=EBX; ret 4),medium,p1_race,
0x00165940,CFlowPartState::Update,function,custom(this=EAX; ret 4),medium,p1_race,dispatch 0x165FA0/0x1659A0/0x165F30
0x00166C30,CFlowPartState::Func_166C30,function,custom(this=EAX; ret 4),low,p1_race,
0x00166D60,CFlowPartState::Func_166D60,function,custom(this=EAX; ret 4),low,p1_race,
0x00737710,g_flowRecords,data,,medium,p1_race,CFlowRecord[] stride 0x1050
0x00731E90,g_flowCars,data,,medium,p1_race,CFlowCar*[]
0x00731F9C,g_numFlowCars,data,,medium,p1_race,
0x003F7278,g_3F7278,data,,low,p1_race,init -1; reset to 0 by CFlowPartState::Init

Context pack gaps
- Callee 0x164920 "keeps ECX" hint was right (needed PIN_METHOD); pack gave no hint that 0x165750/0x15B170 are a ctor/copy on the same stack temp.
- Pack's KeyLookup stand-in has a dummy ECX param that forces xor ecx,ecx at the call; pack could note the call-site ECX value.
- Pack did not list the TU's sphere tree RemoveChild as needing a harness copy (no stand-in): I copied its body into harness/race/race_001.spheretree.cpp.
