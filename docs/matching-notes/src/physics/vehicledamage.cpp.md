# Matching notes: src/physics/vehicledamage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001270D0 CCarView::Func_1270D0

FUNCTION: 0x001270d0
esc559 MATCH (1 -> 0): no source change; the SpawnDebrisPiece stand-in now lets `pos` escape (stores the
pointer, as the game's 0x12FA40 hands it to TransformPoint's asm) and only reads `dir`, so the first return
temp can no longer share pos's slot and takes d's, as in the game. History: (esc250: ddc's body (lerp written inline, d declared first, m_matrix read into a local for the first transform) 21 -> 1: left only the TransformPoint return slot, the game uses a shared temp at esp+0x20 for both transforms and copies to pos, ours writes pos directly; pos/d declaration swap no change. sv62_05: SpawnDebrisPiece stand-in now takes damage in EAX (used before the ECX shift), 36 -> 21; operand-order variants of the lerp, decl orders, block scope: no change; suspect: the out-of-line TransformPoint/TransformDirection COMDAT copies or the CallPiece driver shape decide the frac-first load order and EAX for m_matrix. esc52: frame now 0x3c as the game (the SpawnDebrisPiece stand-in no longer pins pos/dir with CONV_STACK, which escaped them and stopped the return-slot sharing). Left: the TransformPoint return slot is shared with pos here but with d in the game; the game loads *a first and m_matrix before the first push; damage is pushed here but passed in EAX (via EDI) in the game; tried: copy-construct vs assign, direct init (drops the copies), __m128 frac, d/pos declaration orders, d reused as the point temp, block-scoped local, const& binding, inlT65; esc316, all 1: pos declared first, d as the point temp then pos = d, store through a CVec4 *pp)
Spawns one debris piece at a point of the car given as fractions (a) between its two corner
points (+0x1D0 / +0x1E0), moving along dir, both taken to world space by the car's matrix.
