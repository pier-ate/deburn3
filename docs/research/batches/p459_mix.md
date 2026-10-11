Batch p459_mix report

va | size | status | attempts | note
0x0003FEE0 | 0x3e0 | NONMATCHING | 6 compile-and-compare runs | Promoted from the B3_MVP draft Mvp_SetupViewCamera_3FEE0 to real harness-visible source RenderLobbyCube (src/render/water.cpp). Calls, arguments and the callee conventions agree. Left: the game's frame is 0x64 against our 0x34, because it hoists every gm+K address (0x500, 0x6E0, 0x660, 0x9D0, 0x540, 0x680, 0xA10, 0xA50, 0x580, 0x5C0, 0x620) into stack slots, and it loads gm into EBX after the screen-offset block where we load it at entry. About 220 diff lines, but most of them are the shifted frame. water TU: 7/15 matched (was 7 of 14; no regression).
0x001020A0 | 0x3b5 (disassembly ends at 0x102455) | not-attempted | 0 | Budget went to 0x3FEE0. Notes below.
0x00057FA0 | 0x3a5 (disassembly ends at 0x58345) | not-attempted | 0 | Same. Notes below.

Counts: matched 0 / attempted 1 / assigned 3.

Files changed
- src/render/water.cpp: added RenderLobbyCube (0x3FEE0); moved the shared declarations (BeginEffectPass, EndEffectPass, DrawEffectStrip, g_meshRenderer, EntityMgr_DrawMeshLists, frustum.h and environment.h includes) out of the B3_MVP block; the B3_MVP block keeps the 0x3FA20 draft (Mvp_CubeFaces now only has the stream path). Mvp_SetupViewCamera_3FEE0 stays as a 3-line B3_MVP forwarder to RenderLobbyCube, because src/debug/entitymgr.cpp:2033 calls it.
- include/render/water.h: added `void __stdcall RenderLobbyCube(class CGraphicsManager *gm, const CVec4 *pos);`
- harness/render/water.drv.cpp: includes world/environment.h, defines g_meshRenderer (struct CMeshRenderer, 0x7397B0) and g_environment, and adds the noinline LobbyCubeAligned helper (ALIGN_PROVIDER, zeroed CVec4, as the caller 0x1AE6F0 does), called from HarnessEntry.
- harness/render/water.d3d.cpp: added the inlined D3DDevice_GetScreenSpaceOffset/SetScreenSpaceOffset (device+0xEF8/+0xEFC, +0.53125 bias) with the lib-internal helpers as stand-ins: D3D_CommonSetPassthroughProgram (0x34F5B0, dev=ESI) and D3D_CommonSetViewport (0x3558A0, push ptr=EAX, dev=ESI, returns EAX).
- harness/render/water.lobby.cpp (new): stand-ins for D3DDevice_Clear, D3DDevice_SetVertexShaderConstant1 (ECX/EDX), BeginEffectPass, EndEffectPass, DrawEffectStrip (EBX), CEnvironment::SpawnFlareB, EntityMgr_DrawMeshLists (PIN_FUNC), BuildFrustumPlanes (cam=ECX, EDX vector, out/offset/near/far on the stack).
- Behaviour change in the MVP build (both cube passes, the lobby 0x3FEE0 and the race 0x3FA20 draft):
  1. The BuildFrustumPlanes call had its two CVec2 arguments swapped. The game passes (EDX = (0,0), stack = (1,1)). Under the declaration (out, cam, window, offset, near, far), window = (0,0) and offset = (1,1). The draft passed window = (1,1) and offset = (0,0). Fixed in both places.
  2. The lobby pass now also saves, zeroes and restores the screen-space offset around the faces, as the original does.

New matching rules / findings
- An inlined D3DDevice_SetScreenSpaceOffset(x,y) in game code = `dev+0xEF8/0xEFC = x/y + 0.53125`, then CommonSetPassthroughProgram (0x34F5B0, ESI=dev), then the push-buffer test + MakeRequestedSpace(size/2, size), then `[dev] = CommonSetViewport(eax=push ptr, esi=dev)` (0x3558A0). GetScreenSpaceOffset is the inverse (-0.53125). Zero/restore pattern: Get, Set(0,0), ..., Set(saved). Stand-in recipe: ESI param = two plain `g_sink = (DWORD)dev` stores with an opaque call between them (no arithmetic on the param). A value use `(DWORD)dev + 1` pushed it into EAX/ECX, and memory-operand first uses put it on the stack. A pointer param that is returned (`return p`) gets EDI, so return a global instead.
- BuildFrustumPlanes 0x1AF280 call sites (0x3FC28, 0x400CC): cam=ECX, EDX=pointer to a (0,0) vec, stack = out, pointer to a (1,1) vec, near 0.1, far 200. The stand-in in harness/race/race_001.standins.cpp names the EDX one `window`; that matches the decl.
- A `do { ... face++; } while (face < 6)` form and one named `char *` per gm+K address changed nothing in the frame of 0x3FEE0.

0x1020A0 (CNetPlayer::Func_1020A0, caller 0xFC9AE, this on the stack, ret 4) notes
- `and esp,-16` frame with sub esp,0xC4. Gate: this->m_5D4 && !this->m_5D5, g_netClockBase != -1, car = slot car of g_raceState+0x1A08, Func_101FA0(&stamp) (esi=this) true, session vcall slot 37 != 3.
- Then a switch on a second vcall result (jump table 0x102458, 6 entries; the first two cases store (int)(g_raceState+0x1710 * 255.0) into [esp+0x34], case 1 ORs bits from g_raceState+0x11BE/+0x11BD into [esp+0x38]).
- Then it packs input bytes from this+0x4D8D..0x4D9C and car+0x210/0x1446/0x1524/0x1528 into a 0x4C-byte block and calls PackFull 0x103950 (6 stack args, eax = &g_raceState+0x5C... see disassembly), tests IsShowingReplay 0x17310, and loops over g_flowCars[0..g_numFlowCars) (0x731E90/0x731F9C) calling FindFreeSlot 0x1B7E40 on the session, comparing car+0x242B, copying CVec4 via GetRecD0 0xFFC50 and 0x116A0, and pushing records with PushRec 0x103F50 (ecx, edx + 2 stack). Ends with PostMsg08 0x103F80 and Func_1B73F0.
- The existing stand-in is harness/net/netsession.drv.cpp:38 (CNetPlayer::Func_1020A0 sink). Needs ALIGN_NEED in 0x103950's stand-in (already a real callee in this TU), and the driver call must come from a function that is not an aligned context (caller 0xFC990 is plain).

0x57FA0 (hud_012, this=EBX entry, text=EAX, stack: owner, type, dt, bool; ret 0x10) notes
- Entry struct (EBX): +0 CFeSpriteDef* (set to pos (0,0), size (1,1), colour (1,1,1,1) after Alloc), +4 CFeTexDict*, +8 wchar[64] text (WStrNCpy(entry+8, text, 0x40)), +0x88 y = owner->m_progress(+0xCC)->[+0xC] + kBar_bec (0x54FBEC), +0x8C timer = kBar_bec, +0x90 copy of *sprite, +0x98 short layer. Alloc(parent = owner->m_table(+4) + (signed char)owner[+0x1C]*0x70 + 0x14, layer = (short)entry+0x98) when entry->sprite is null.
- switch (type-1): jump table 0x58348 (5 entries), byte index table 0x5835C over 0x18 values: type 1 -> 0x5806E (Lerp(g_hudColourLo, g_hudColourHi, 0.25) colour, SetText with height 28, scale 1.25, flags 0x11, maxWidth kBar_bb8 0x54FBB8); type 9 -> 0x580E4 and types 10-12 -> 0x5810F (FormatTitleText(0x463A50, ...) then SetPromptText with g_hudBarColour 0x54FA00, font g_font 0x4D6180); type 24 -> 0x5817D (width compare of the two strings, one-time static init of the block 0x754C48..0x754C5F, then SetupTextBox(height kBar 560.0) on the sprite); everything else -> default 0x582C1. Tail 0x582D0: if sprite: fresh ? timer = kBar_c20 (0x54FC20), PlaceBarGauge(owner, entry) : timer -= dt, and when it reaches <= 0, Free(sprite) and sprite = 0.
- Callers: 0x57DFB in 0x57C40 (not decompiled). Callee 0x340E0 is the CVec4 Lerp (header inline called out of line, result via hidden slot in EAX).

Split corrections: none.

Merge items for header owners
- include/render/water.h: added RenderLobbyCube declaration (above). Nothing removed or changed.

Proposed config/symbols.csv rows (only addresses not already in the file)
0x0003FEE0,RenderLobbyCube,func,stdcall,medium,p459_mix,lobby/car-select environment cube map (six faces + screen-space offset save/restore); caller 0x1AE6F0
0x0034F5B0,D3D_CommonSetPassthroughProgram,func,custom,medium,p459_mix,lib-internal; esi=device; called by the inlined D3DDevice_SetScreenSpaceOffset
0x003558A0,D3D_CommonSetViewport,func,custom,medium,p459_mix,lib-internal; eax=push pointer esi=device returns new push pointer; called by the inlined SetScreenSpaceOffset

Context pack gaps
- ctxpack lists 0x34F5B0/0x3558A0 as "no decl, no stand-in" and does not say they are the halves of an inlined D3DDevice_SetScreenSpaceOffset; a hint for "dev+0xEF8 stores + 0x34F5B0" would have saved a lookup.
- The BuildFrustumPlanes decl comment says "window=EDX" but the pack's callers' set-up is the only evidence of which vector (0,0)/(1,1) goes where; the MVP draft had them swapped.
- ctxpack gave the sizes 0x3d0/0x3d4/0x3e0 from the config; the real disassembly ends at 0x102455 / 0x58345 (it already notes this for the first two).
- It did not say that 0x3FEE0's MVP draft (Mvp_SetupViewCamera_3FEE0) is called from src/debug/entitymgr.cpp (a forwarder had to stay).
