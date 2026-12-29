# ta3: second reading of cg1, the header constants, core and profile

90 files read whole and recorded in `build/coord/reviews_ta3.json`; 8 of them had no reader before (marked FIRST). Only comments changed, in 27 files; `commentcheck.py` lists none of them. No file was held back.

## False claims corrected

- Places of the header constants: worldaxes.h ("must stand in front of"), fifty.h ("physics files directly behind frametime.h": 17 of 422), smallranges.h, fardistance.h, objectaxes.h ("only in files that also have speeds.h": two have not).
- streambuffer.h: m_used is set when the buffer gets its memory, not by the first request. zerodata.cpp: also holds g_appCallback, which nothing reads.
- gtcamera.h: the cameras of a race are CGtCameras too, without a list. viewcamera.h: 0x4D6200 is only the first of the views.
- batch2d.cpp: Draw2DRects with count 0 draws nothing. sprites.cpp: the draw callback of 0x1C3A80 is 0x1C23E0; "glyph width scale", "anchored-rect sprite"; set A and set B are now explained.
- audioengine.cpp: "slot handle" is an address; "placeholder names" of RenderWare calls now give the real ones.
- Outside the area, not changed: `src/vehicle/vehiclemodel.cpp:370`, `used` "set by the first request", wrong as in streambuffer.h.

## Wishes for names

| Address | Now | Better | Why |
|---|---|---|---|
| moviesprite.cpp | SetTexelBiasInline | SetDepthInline | sets z and w (Set2DDepth 0x1C8650) |
| audioengine.cpp | HexDigitValueInline | Base36DigitValueInline | base 36, as Base36DigitValue 0x1CC230 |
| 0x1B35F0 on a list | LobbyRequestGetId | LobbyListTotal | the number of entries (lobbyclient.cpp, joingame.cpp) |
| lobbyclient.cpp | m_gameName + 0x20, + 0x40 | m_gamePassword, m_loginName | the members exist; a change of code, needs the full link |
| 0x1BBB60 | GetRequestStatus2(a, b) | GetLobbyStatusAgain | the arguments are ignored |
| intersection.h | CAabb::a, b | upper, lower | the order is the reverse of what one expects |
| 0x1B1050 TriangleSphereTest, WalkMeshSphere | parameter `const CAabb *` for a sphere | `const CVec4 *` | it is a centre and a radius |
| audioengine.cpp | RwSoundSetPan, RwBankOpen and others | the names of src/renderware/audio | one function, two names |
| xnetlink.h | ReadDatagram | remove | not defined, not called |

## Possible mistakes of the original (not in original-bugs.md; only read in the code)

| Address | What the code does | What a player would notice | How sure |
|---|---|---|---|
| 0x1CCED0 PoolVoiceUpdate | multiplies the volume that is already faded by the fade again, each frame; after a pause the first factor is 0, so the volume stays 0 for the five frames | sounds fade out faster than evenly before a pause, and after it come back at once instead of fading in | fairly; not tested whether new settings of a sound hide it |
| 0x1B5EE0 UpInterface | the text of the address takes octet 4, past the end, for octet 2 | nothing: the next step writes the text again | sure |
| 0x1BBF20 LobbyOnlineCallback | a reply without a game number (G) sets the error but never calls the callback of the request | perhaps a search for a friend that never reports its end; the server would have to send such a reply | the code is clear, the effect is not known |
