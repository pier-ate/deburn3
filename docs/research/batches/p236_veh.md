p236_veh report (4 assigned, 0 MATCH, 4 NONMATCHING)

va         | size  | status      | attempts | note
0x0011AC30 | 0x2bf | NONMATCHING | 2        | AddContactTriangle(car=EAX, tri, surface, acc) ret 0xC (free __stdcall in src). Prologue + replay check match. Game uses an EBP frame for locals (push ebx; mov ebx,esp; push ecx; and esp,-16; add esp,4; push ebp; mov ebp,esp; sub esp,0x158) where ours addresses from ESP; transform loop pointer-walk (dest ptr spilled to [ebp-4]) and tail not compared.
0x00117240 | 0x2d8 | NONMATCHING | 5        | PackQuat(const CQuat*) cdecl. Everything through the Length block, branch layout (len < 0.001 first), clamp chain and atan chain match. Left: -1.0 clamp bound loaded before the 1/len multiply in the game (xmm3), and the final x87 chain (game: fld az; fmul 2/pi; fimul 2k; ours: fild 2k; fld az; fmul; fmulp).
0x00111340 | 0x2e0 | NONMATCHING | 4        | CarMgrFind. Unrolled scan, switch, slot update, call shapes match; only register allocation (game: lo/hi mask in ESI/EDI, mgr EBP, all 4 pushes at entry; ours hi in EBP, mgr in EDX/stack, EDI pushed lazily).
0x0011FFA0 | 0x2fa | NONMATCHING | 7        | CVehicle::Func_11FFA0 (this=ESI). Layout/branches/Length/Abs/Normalise+Dot out-of-line/VelocityAt via EAX all match; left: saved speed lives in xmm3 (game xmm0, reloaded at the 29.0 test, no loop-bottom reload) and drag type arg movzx vs game xor ecx/mov cl/and ecx,0xFF.

progress.py: surfaces 15/24 (was 15/23), playercarrumble 20/37 (was 20/34): no regressions.

New matching rules
- Under #pragma inline_depth(0) every static-inline helper is out-lined, including template accessors such as CarAt<T> (a `call ext` appeared). Use a macro (FAT) for field access and hand-expand Abs (HAND-ASM fld/fabs/fstp) and CVec4::Length (intrinsics) in such a function.
- `CVec4 v; v.v = f().v;` (member read of the call result, not a named NRVO local) reads the returned vector through EAX (`movaps xmm0,[eax]`) like the game; `CVec4 at = f();` reads the slot directly (0x11FFA0).
- `if (A || B) S1 else S2` where the game puts S1 right after the tests (cmp 2; je S1; cmp 1; jne S2; S1:) : `if (x==2) goto S1; if (x==1) { S1: ... } else { S2 }` reproduces it (0x11FFA0).
- `int slow = 0; if (c) slow = 1;` gives a dword flag in [esp+N]; `bool` gives a byte (0x11FFA0).
- `if (racer->f != 0) {main} else {simple}` vs `== 0` swaps which arm falls through; the game put the 'main' arm first (je to the simple arm).
- 64-bit `used == ~0ULL` compiles to mov/and/cmp -1 (matches the game's `mov eax,esi; and eax,edi; cmp eax,-1`); copying the mask to a local first spills it (0x111340).
- Uninitialised local `int idx;` assigned in a loop gets its pre-loop "value" from the mgr stack slot exactly like the game (0x111340): write it uninitialised.
- float->unsigned `(unsigned)(v.w * 1023.0f)` -> fld/fmul/_ftol2 matches; `(int)(az*c*(k*2))` goes x87 but orders as fild first (game fimul last): unsolved.

Split corrections: none. (0x111340 sits before 0x111620 AddCrashedCar in surfaces.cpp; inserted there.)

Merge items (headers)
- include/race/placement.h: ADDED `unsigned PackQuat(const CQuat *q);` (0x117240).
- src/vehicle/surfaces.cpp: new file-local structs CMgrObj, CMgrView and `void __stdcall BindMgrObj(int part, CCarObject *car, char kind, CMgrObj *obj);` (0x1069C0, not decompiled; ESI=obj). CarMgrFind's existing declaration (traffic/carview.h) unchanged.
- src/vehicle/playercarrumble.cpp: new includes cg1/math_001.h, vehicle/collisionhull.h; new file-local SWheelView, CContactTri, CContactAccum, and free `AddContactTriangle` (declared only in the driver).
- harness: removed the CVehicle::Func_11FFA0 stand-in from harness/vehicle/playercarrumble.standins.cpp (now real in src); added CPlayerCar::VelocityAt and ClipTriangleToBox stand-ins there; added harness/vehicle/playercarrumble.ftol2.nogl.cpp (copy of the ai_016 one); drivers: surfaces.drv.cpp HarnessEntry15 + BindMgrObj stand-in; playercarrumble.drv.cpp HarnessEntry40 (PackQuat), HarnessEntry41 (Func_11FFA0), HarnessEntry43 (AddContactTriangle). Other harnesses that #include src/vehicle/playercarrumble.cpp (none found by grep) would need VelocityAt/ClipTriangleToBox/_ftol2 stand-ins.

Proposed config/symbols.csv rows
0x00117240,PackQuat,function,cdecl,medium,p236_veh,inverse of UnpackQuat 0x117520; packs |w|*1023 + signs + two grid angles into 32 bits
0x0011AC30,AddContactTriangle,function,custom(eax=car; stack tri/surface/acc; ret 0xC),medium,p236_veh,adds a world-mesh triangle to the car's contact sums
0x001069C0,BindMgrObj,function,custom(eax=part ecx=car esi=obj; stack kind; ret 4),low,p236_veh,binds a CarMgr object to a car (called by CarMgrFind 0x111340)

Context pack gaps / errors
- 0x1069C0 listed with "no decl" and no hint that ESI is the object (this); had to read the disassembly.
- 0x11FFA0's header comment says "not decompiled" in vehiclesim.h and a stand-in existed in playercarrumble.standins.cpp that conflicts once the real body lands; pack did not warn to remove it.
- Pack gave no entry-point (driver call site) for 0x117240/0x11AC30; the stack-arg order for 0x11AC30 had to be derived from [ebx+8..0x10].
- tryfn needs the annotation symbol in mangled form for members (`?Func_11FFA0@CVehicle@@`); plain `CVehicle::Func_11FFA0` gave "symbol not found".
