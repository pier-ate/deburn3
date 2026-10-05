Batch p270_net report

va | size | status | attempts | note
0x000FA840 | 0x428 | NONMATCHING | 9 | DrawFePanel (src/net/net_002.cpp). Structure, colour/corner globals, constants and the 3 calls agree; CVec2 temporary stack slots (a/v0/v1, corner temps) are allocated differently (~158 diff lines). Best form: direct g_2dCorners[18]/[19] stores, a/v0/v1 with a scoped. Permuter candidate.
0x000FCE80 | 0x57c | NONMATCHING | 5 | CNetSession::Func_FCE80(bool) (src/net/netsession.cpp). Logic follows the asm block for block; register allocation differs everywhere (game: this in EBX at entry then reloaded from [esp+0x78] in loops, refId in EDI; ours this in EDI). Permuter candidate.

Counts: 0 matched / 2 attempted / 2 assigned.

New rules / observations
- Func_FCE80's flag param is a bool (read as `mov dl,[esp+0x7c]` for FCC90) and its stack slot is reused for the chosen id (`target`).
- 0x1B7E70 FindPlayer is inlined in 0xFCE80 (three sites, `id == m_localPlayerId` check first); written as a file-static __forceinline FindPlayerInline in netsession.cpp.
- 0xFA840 draws with pointers into g_2dCorners: corners at g_2dCorners[12..17] and [18..19], six per-vertex CVec4 colours stored at g_2dCorners[0..] (0x49FAD0), passed to 0x1C7EC0 DrawFeColouredQuad(corners=0x49FB30, origin, 6, colours=0x49FAD0).
- Delayed `add esp,0xc` after a 3-push call shifts later [esp+N] offsets by 0xC (misled the first reading of the pseudo-C).

Split corrections: none.

Merge items (header owners)
- include/net/netsession_min.h: CNetPlayer padce4[0xd2c-0xce4] replaced by m_voteMsg (CNetMsgHeader @0xCE4), m_voteId (@0xCF4), m_orderMsg (@0xCF8), m_orderFirst (@0xD08), m_orderIds[8] (@0xD0C); sizes add up to 0xD2C. No offset assert added.
- include/net/netsession_min.h: CNetSession::Func_FCE80(int) changed to Func_FCE80(bool); stand-ins updated in harness/gamemodes/gamemodes_013.drv.cpp and harness/gamemodes/modec.v02.standins.h. Added Func_FCD60(int id) (this=ESI, id=EAX; stand-in in harness/net/netsession.drv.cpp).
- src/net/net_002.cpp has file-local externs for g_feListColour (0x557980, also extern in online_004.cpp), g_fePanelColourA (0x5579A0), g_fePanelColourB (0x5579B0), g_fePanelUV (0x572748), DrawFeColouredQuad (0x1C7EC0; declared in widgets_001.cpp and render2d_006.cpp too). g_feIconTextures[0x93] = the 0x464664 texture.
- harness/net/net_002.drv.cpp: removed the DrawFePanel stub; added stand-ins for Draw2DRects, DrawFeColouredQuad, globals.

Proposed symbols.csv rows
0x000FA840,DrawFePanel,function,cdecl,medium,p270_net,sprite draw callback (textured body + gradient strip + end cap)
0x000FCD60,CNetSession::Func_FCD60,function,custom(this=ESI;id=EAX),low,p270_net,sets host id and notifies the active screen; not decompiled
0x00557980,g_feListColour,data,CVec4,medium,p270_net,
0x005579A0,g_fePanelColourA,data,CVec4,low,p270_net,panel colour table
0x005579B0,g_fePanelColourB,data,CVec4,low,p270_net,panel colour table
0x00572748,g_fePanelUV,data,CVec2[2],low,p270_net,UVs of the panel body quad

Pack gaps: ctxpack did not show the CNetPlayer fields 0xCE4/0xCF8/0xD08 as a message pair; 0xFCD60 was "not yet decompiled" with no hint of its (EAX id, ESI this) role; the 0x1C7EC0 callee had no decl in the pack although DrawFeColouredQuad exists in render2d_006.cpp.
