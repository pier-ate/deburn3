p515_near
va | size | status | attempts | note
0x1A5680 | 0x10F | NONMATCHING | 1 | CRoadNode::Init. Real diff is only: m_scripted store (game loads AL, test al,3, branchy xor eax,eax / mov eax,1 join, then store; ours test mem + setne), the +0x94 pair stored through lea eax,[edi+0x94] with ECX (the loop counter 0), and loop base +0x50 vs ours +0x54. A hoisted `int i=0` used for the pair stores plus an if/else join for scripted compiled to the same bytes as the old body (optimizer folds both); body reverted. (Earlier tryfn output shown after the header belongs to the NEXT function; the body precedes its header line.)
0x1A13F0 | 0x9F3 | NONMATCHING | 5 | CTrafficWorld::UpdateLoad. Lock loop now walks pointers with a signed compare against the end: fixes `mov edi,locks` before `lea ebx,held` and the jl. Still differs: lock pick shape (game jne -> mov ecx,edi, fall-through lea+jmp), frame sub esp,0x14 vs push ecx, later homes. Tried ternary, if/else, int delta (worse).

TU count: world\trafficmodels.cpp 31/66 before, 31/66 after (no change).

New rule (weak): a pointer-walk loop over a global array plus a parallel pointer, compared via (int) casts, reproduces the game's `mov edi,array / lea ebx,other / ... jl` ordering where an index loop does not.
Changed files: src/world/trafficmodels.cpp only (UpdateLoad lock loop and note). No declaration changes.
Merge items: none. symbols.csv rows: none.
Pack/tool note: tryfn prints a function's diff BEFORE its header line, which is easy to misread.
