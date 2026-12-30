// PC version: the original file with one structure made larger. CSoundPlayer::Init 0x1CD200 fills the parameters of a
// RenderWare voice through a local structure of 0x10 bytes, but RenderWare's (RwaVoiceParams) has 0x14: its defaults
// (VoiceDefaultParams 0x20BBD0) write the headroom behind it. On the console that word of the stack is free; here the
// compiler has another variable there. The alignment gives the structure the room.
#define SDspDesc __declspec(align(32)) SDspDesc
#include PORT_ORIGINAL_TU
