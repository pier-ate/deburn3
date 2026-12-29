# Matching notes: src/cg1/render2d/viewfrustum.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001C8F70 CLightRig::GetShaderLighting

FUNCTION: 0x001c8f70
m6c 8 -> MATCH: a block border after the third light's first store and one behind that light (either alone 6-8, volatile stores 6-8).
History: (i1c 111 -> 8: the colour through a three-float struct (21; the same as three floats 111) and the alpha
stored through a reference (8). Left: one store of the third light, [out+0x38], two instructions early. No gain from about 2,000 forms:
component and store orders, per-light helpers, references / pointers / inline setters per row. Older notes: esc387 114 -> 111: the game unrolls the light loop and reuses `c` for every light (LightColumn x4 on the same CVec4; a loop is not unrolled, a fresh CVec4 per light shares its slot with the lane copy, frame 0x1c, 132). Left: scheduling only: the game hoists the first three loads of each colour ahead of the stores into the temporary; here each load is followed by its store. Tried esc387: by-value MakeColour(r, g, b, a) helper (287), memcpy for the ambient/sun copies (identical); esc506: a by-value SetColour(l, r, g, b, a) forceinline helper (111, identical), the temporary as a union {SColour4; __m128} with no address taken (111 with Lane() by value; 240 reading the lanes directly): not an aliasing effect; f12c, no gain: `c.v = _mm_set_ps(a, b, g, r)` also alternates load/store (and a loop over the lights is not unrolled: 302-309), an aggregate `SColour4 t = { r, g, b, a }` for ambient/sun (111, identical code), float locals read in the game's order r, g, b, store, a (111), a struct copy of the SRigColour head (180))
