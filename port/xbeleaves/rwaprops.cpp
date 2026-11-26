// PC port: RenderWare Audio's property accessors (RW 0x1F7290..0x20E9B0) in C (port/xbeleaves/xbeleaves.h).
//
// RenderWare Audio describes each object class's properties with GUID-keyed tables in .data (0x3C1150.. the
// listener, 0x3C127C.. the listener object, 0x3C14BC.. the stream, 0x3C1764.. the sound, 0x3C36DC.. the device's
// I3DL2 listener, 0x3C38A4..0x3C3D84 the 3D voice; rows {GUID *, 0, 0, type GUID *, 1, accessor}). Every accessor
// is cdecl `void *f(void *object, int, void *value)`: a setter copies the value into the object and sets the
// field's dirty bit, a getter copies the field out; all return the object (EAX). The linker folded identical
// bodies across classes (0x1FB290 `get the 3 words at +0x30` serves the listener and the sound), so the names say
// what the body does, not which class owns it. The port's own RenderWare Audio (port/rw/audio) does not walk these
// tables; the slots still hold these functions so no XBE x86 code is left behind them.
#include "xbeleaves.h"

using namespace xbeleaf;

#define RWA extern "C" void *__cdecl

// ---- shared shapes ----------------------------------------------------------------------------------------------

// field <- 3 words of the value, then the dirty bit (`or [obj+flags], bit`); bit 0 = no flag word
static inline void *SetVec(void *o, const void *v, unsigned off, unsigned flags, unsigned bit)
{
    CopyWords((char *)o + off, v, 3);
    if (bit)
        U32(o, flags) |= bit;
    return o;
}

static inline void *GetVec(void *o, void *v, unsigned off)
{
    CopyWords(v, (char *)o + off, 3);
    return o;
}

static inline void *Set32(void *o, const void *v, unsigned off, unsigned flags, unsigned bit)
{
    U32(o, off) = U32((void *)v, 0);
    if (bit)
        U32(o, flags) |= bit;
    return o;
}

static inline void *Get32(void *o, void *v, unsigned off)
{
    U32(v, 0) = U32(o, off);
    return o;
}

// a direction stored with x negated (the 3D voice keeps RenderWare's right-handed x as DirectSound's left-handed)
static inline void *SetVecNegX(void *o, const void *v, unsigned off, unsigned flags, unsigned bit)
{
    F32(o, off) = -F32((void *)v, 0);          // x87 fld / fchs / fstp
    U32(o, off + 4) = U32((void *)v, 4);
    U32(o, off + 8) = U32((void *)v, 8);
    U32(o, flags) |= bit;
    return o;
}

static inline void *GetVecNegX(void *o, void *v, unsigned off)
{
    F32(v, 0) = -F32(o, off);
    U32(v, 4) = U32(o, off + 4);
    U32(v, 8) = U32(o, off + 8);
    return o;
}

// orientation {at, up, right} at base, base+0xC, base+0x18 from / to the value's {right +0, at +0x10, up +0x20}
static inline void *SetOrient(void *o, const void *v, unsigned base, unsigned flags)
{
    CopyWords((char *)o + base, (const char *)v + 0x10, 3);
    CopyWords((char *)o + base + 0xC, (const char *)v + 0x20, 3);
    CopyWords((char *)o + base + 0x18, v, 3);
    U32(o, flags) |= 0xC;
    return o;
}

static inline void *GetOrient(void *o, void *v, unsigned base)
{
    CopyWords((char *)v + 0x10, (char *)o + base, 3);
    CopyWords((char *)v + 0x20, (char *)o + base + 0xC, 3);
    CopyWords(v, (char *)o + base + 0x18, 3);
    return o;
}

// right = at x up (x87 at 53-bit precision), the stores in the original's order with the flag word third
static inline void UpdateRight(void *o, unsigned base, unsigned flags, unsigned bit)
{
    const unsigned f = base, t = base + 0xC, r = base + 0x18;
    F32(o, r) = CrossTerm(F32(o, f + 4), F32(o, t + 8), F32(o, f + 8), F32(o, t + 4));
    F32(o, r + 4) = CrossTerm(F32(o, t), F32(o, f + 8), F32(o, f), F32(o, t + 8));
    U32(o, flags) |= bit;
    F32(o, r + 8) = CrossTerm(F32(o, f), F32(o, t + 4), F32(o, t), F32(o, f + 4));
}

// a byte of the object as a 0..1 float (x87 fild / fmul / fstp: one rounding of the exact product)
static inline void *GetByteUnit(void *o, void *v, unsigned off)
{
    const float k = 1.0f / 255.0f;   // .rdata 0x3B16AC (0x3B808081)
    F32(v, 0) = (float)((double)U8(o, off) * k);
    return o;
}

// ---- the listener (property table 0x3C1150..; flags +0x6C) ---------------------------------------------------------

// PORT 0x1F7290 RwaListenerSetPosition
RWA RwaListenerSetPosition(void *o, int, void *v) { return SetVec(o, v, 0x30, 0x6C, 1); }
// PORT 0x1F72C0 RwaListenerSetVelocity
RWA RwaListenerSetVelocity(void *o, int, void *v) { return SetVec(o, v, 0x3C, 0x6C, 2); }
// get the 3 words at +0x3C (the listener's velocity)
// PORT 0x1F72F0 RwaGetVec3C
RWA RwaGetVec3C(void *o, int, void *v) { return GetVec(o, v, 0x3C); }
// PORT 0x1F7310 RwaListenerSetOrientation
RWA RwaListenerSetOrientation(void *o, int, void *v) { return SetOrient(o, v, 0x48, 0x6C); }
// PORT 0x1F7370 RwaListenerGetOrientation
RWA RwaListenerGetOrientation(void *o, int, void *v) { return GetOrient(o, v, 0x48); }
// PORT 0x1F73C0 RwaListenerSetFront
RWA RwaListenerSetFront(void *o, int, void *v)
{
    CopyWords((char *)o + 0x48, v, 3);
    UpdateRight(o, 0x48, 0x6C, 8);
    return o;
}
// get the 3 words at +0x48 (the listener's front)
// PORT 0x1F7420 RwaGetVec48
RWA RwaGetVec48(void *o, int, void *v) { return GetVec(o, v, 0x48); }
// PORT 0x1F7440 RwaListenerSetTop
RWA RwaListenerSetTop(void *o, int, void *v)
{
    CopyWords((char *)o + 0x54, v, 3);
    UpdateRight(o, 0x48, 0x6C, 4);
    return o;
}
// PORT 0x1F74A0 RwaListenerGetRight
RWA RwaListenerGetRight(void *o, int, void *v) { return GetVec(o, v, 0x60); }

// ---- the listener object (0x3C127C..; flags +0x70) -----------------------------------------------------------------

// PORT 0x1F7F60 RwaListenerObjSetPosition
RWA RwaListenerObjSetPosition(void *o, int, void *v) { return SetVec(o, v, 0x28, 0x70, 1); }
// PORT 0x1F7F90 RwaListenerObjGetPosition
RWA RwaListenerObjGetPosition(void *o, int, void *v) { return GetVec(o, v, 0x28); }
// PORT 0x1F7FB0 RwaListenerObjSetVelocity
RWA RwaListenerObjSetVelocity(void *o, int, void *v) { return SetVec(o, v, 0x34, 0x70, 2); }
// PORT 0x1F7FE0 RwaListenerObjGetVelocity
RWA RwaListenerObjGetVelocity(void *o, int, void *v) { return GetVec(o, v, 0x34); }
// PORT 0x1F8000 RwaListenerObjSetOrientation
RWA RwaListenerObjSetOrientation(void *o, int, void *v) { return SetOrient(o, v, 0x40, 0x70); }
// PORT 0x1F8060 RwaListenerObjGetOrientation
RWA RwaListenerObjGetOrientation(void *o, int, void *v) { return GetOrient(o, v, 0x40); }
// PORT 0x1F80B0 RwaListenerObjSetFront
RWA RwaListenerObjSetFront(void *o, int, void *v)
{
    CopyWords((char *)o + 0x40, v, 3);
    UpdateRight(o, 0x40, 0x70, 8);
    return o;
}
// PORT 0x1F8110 RwaListenerObjGetFront
RWA RwaListenerObjGetFront(void *o, int, void *v) { return GetVec(o, v, 0x40); }
// PORT 0x1F8130 RwaListenerObjSetTop
RWA RwaListenerObjSetTop(void *o, int, void *v)
{
    CopyWords((char *)o + 0x4C, v, 3);
    UpdateRight(o, 0x40, 0x70, 4);
    return o;
}
// PORT 0x1F8190 RwaListenerObjGetTop
RWA RwaListenerObjGetTop(void *o, int, void *v) { return GetVec(o, v, 0x4C); }
// PORT 0x1F81B0 RwaListenerObjGetRight
RWA RwaListenerObjGetRight(void *o, int, void *v) { return GetVec(o, v, 0x58); }
// three scalars at +0x64 / +0x68 / +0x6C with dirty bits 0x10 / 0x20 / 0x40
// PORT 0x1F81D0 RwaListenerObjSet68
RWA RwaListenerObjSet68(void *o, int, void *v) { return Set32(o, v, 0x68, 0x70, 0x20); }
// PORT 0x1F81F0 RwaGet68
RWA RwaGet68(void *o, int, void *v) { return Get32(o, v, 0x68); }
// PORT 0x1F8200 RwaListenerObjSet6C
RWA RwaListenerObjSet6C(void *o, int, void *v) { return Set32(o, v, 0x6C, 0x70, 0x40); }
// PORT 0x1F8220 RwaListenerObjGet6C
RWA RwaListenerObjGet6C(void *o, int, void *v) { return Get32(o, v, 0x6C); }
// PORT 0x1F8230 RwaListenerObjSet64
RWA RwaListenerObjSet64(void *o, int, void *v) { return Set32(o, v, 0x64, 0x70, 0x10); }
// PORT 0x1F8250 RwaGet64
RWA RwaGet64(void *o, int, void *v) { return Get32(o, v, 0x64); }

// ---- the stream (0x3C14BC..) ---------------------------------------------------------------------------------------

// PORT 0x1F9770 RwaStreamGet234
RWA RwaStreamGet234(void *o, int, void *v) { return Get32(o, v, 0x234); }
// PORT 0x1F9790 RwaStreamGet238
RWA RwaStreamGet238(void *o, int, void *v) { return Get32(o, v, 0x238); }
// PORT 0x1F97B0 RwaStreamGet23C
RWA RwaStreamGet23C(void *o, int, void *v) { return Get32(o, v, 0x23C); }
// value = {index, out}: out = the word at +0x174 + index * 4 (a per-voice table)
// PORT 0x1F9820 RwaStreamGetIndexed174
RWA RwaStreamGetIndexed174(void *o, int, void *v)
{
    U32(v, 4) = ((unsigned *)((char *)o + 0x174))[I32(v, 0)];
    return o;
}
// PORT 0x1F9890 RwaStreamGet120
RWA RwaStreamGet120(void *o, int, void *v) { return Get32(o, v, 0x120); }

// ---- the sound (0x3C1764..) ----------------------------------------------------------------------------------------

// PORT 0x1FB1F0 RwaSoundGetByte84
RWA RwaSoundGetByte84(void *o, int, void *v) { return GetByteUnit(o, v, 0x84); }
// PORT 0x1FB230 RwaSoundGetByte87
RWA RwaSoundGetByte87(void *o, int, void *v) { return GetByteUnit(o, v, 0x87); }
// get the 3 words at +0x30 (the listener's and the sound's position)
// PORT 0x1FB290 RwaGetVec30
RWA RwaGetVec30(void *o, int, void *v) { return GetVec(o, v, 0x30); }
// get the 3 words at +0x54 (the listener's top, a sound vector)
// PORT 0x1FB370 RwaGetVec54
RWA RwaGetVec54(void *o, int, void *v) { return GetVec(o, v, 0x54); }
// PORT 0x1FB3C0 RwaSoundGet7C
RWA RwaSoundGet7C(void *o, int, void *v) { return Get32(o, v, 0x7C); }
// PORT 0x1FB400 RwaSoundGet80
RWA RwaSoundGet80(void *o, int, void *v) { return Get32(o, v, 0x80); }
// PORT 0x1FB450 RwaSoundGet78
RWA RwaSoundGet78(void *o, int, void *v) { return Get32(o, v, 0x78); }
// PORT 0x1FB4A0 RwaSoundGetByte85
RWA RwaSoundGetByte85(void *o, int, void *v) { return GetByteUnit(o, v, 0x85); }
// bits 1 and 2 of the flag byte +0x8A as 0 / 1
// PORT 0x1FB500 RwaSoundGetBit8A1
RWA RwaSoundGetBit8A1(void *o, int, void *v)
{
    U32(v, 0) = (U8(o, 0x8A) >> 1) & 1;
    return o;
}
// PORT 0x1FB5E0 RwaSoundGetBit8A2
RWA RwaSoundGetBit8A2(void *o, int, void *v)
{
    U32(v, 0) = (U8(o, 0x8A) >> 2) & 1;
    return o;
}
// the signed byte +0x8B as a -1..1 float
// PORT 0x1FB660 RwaSoundGetSByte8B
RWA RwaSoundGetSByte8B(void *o, int, void *v)
{
    const float k = 1.0f / 127.0f;   // .rdata 0x3B1700 (0x3C010204)
    F32(v, 0) = (float)((double)S8(o, 0x8B) * k);
    return o;
}
// a property that always reads 0
// PORT 0x1FB680 RwaGetZero
RWA RwaGetZero(void *o, int, void *v)
{
    U32(v, 0) = 0;
    return o;
}
// PORT 0x1FB6D0 RwaSoundGetByte86
RWA RwaSoundGetByte86(void *o, int, void *v) { return GetByteUnit(o, v, 0x86); }

// ---- stream / voice graph nodes (0x3C302C.., 0x3C3204.., 0x3C32AC.., 0x3C3F14..): fields of the node's owner +0x20

// PORT 0x202130 RwaOwnerGet28
RWA RwaOwnerGet28(void *o, int, void *v)
{
    U32(v, 0) = U32(PTR(o, 0x20), 0x28);
    return o;
}
// value word 1 = the object's +0x38 (an embedded sub-object)
// PORT 0x2021E0 RwaGetSub38
RWA RwaGetSub38(void *o, int, void *v)
{
    PTR(v, 4) = (char *)o + 0x38;
    return o;
}
// PORT 0x208260 RwaOwnerGetAC
RWA RwaOwnerGetAC(void *o, int, void *v)
{
    U32(v, 0) = U32(PTR(o, 0x20), 0xAC);
    return o;
}
// value = {out, ?, index}: out = &owner's entry `index` (0x218-byte records at owner+0x98, +0x5C), or 0 if out of
// range; an owner with one entry ignores the index
// PORT 0x208280 RwaOwnerGetEntry
RWA RwaOwnerGetEntry(void *o, int, void *v)
{
    void *owner = PTR(o, 0x20);
    unsigned n = U32(owner, 0x9C);
    unsigned i = n == 1 ? 0 : U32(v, 8);
    if (i < n)
        U32(v, 0) = U32(owner, 0x98) + i * 0x218u + 0x5C;
    else
        U32(v, 0) = 0;
    return o;
}
// a property with nothing to do (the object back)
// PORT 0x2087B0 RwaNop
RWA RwaNop(void *o, int, void *) { return o; }
// bit 0x8000 of +0x1FC from / to a bool
// PORT 0x2093B0 RwaSetFlag1FC
RWA RwaSetFlag1FC(void *o, int, void *v)
{
    if (U32(v, 0))
        U32(o, 0x1FC) |= 0x8000;
    else
        U32(o, 0x1FC) &= ~0x8000u;
    return o;
}
// PORT 0x2093F0 RwaGetFlag1FC
RWA RwaGetFlag1FC(void *o, int, void *v)
{
    U32(v, 0) = U32(o, 0x1FC) & 0x8000;
    return o;
}
// PORT 0x209410 RwaGet188
RWA RwaGet188(void *o, int, void *v) { return Get32(o, v, 0x188); }

// ---- the device's I3DL2 listener (0x3C36DC..; flags +0x68) ---------------------------------------------------------

// PORT 0x20A2B0 RwaDeviceSet2C
RWA RwaDeviceSet2C(void *o, int, void *v) { return Set32(o, v, 0x2C, 0, 0); }
// PORT 0x20A2C0 RwaDeviceGet2C
RWA RwaDeviceGet2C(void *o, int, void *v) { return Get32(o, v, 0x2C); }
// the value itself (not a pointer) into +0x30
// PORT 0x20A2D0 RwaDeviceSet30
RWA RwaDeviceSet30(void *o, int, void *v)
{
    PTR(o, 0x30) = v;
    return o;
}
// PORT 0x20A2E0 RwaDeviceGet30
RWA RwaDeviceGet30(void *o, int, void *v) { return Get32(o, v, 0x30); }
// the 48-byte I3DL2 listener parameters at +0x34 (`rep movsd`, 12 words)
// PORT 0x20A2F0 RwaDeviceSetI3DL2
RWA RwaDeviceSetI3DL2(void *o, int, void *v)
{
    CopyWords((char *)o + 0x34, v, 12);
    U32(o, 0x68) |= 2;
    return o;
}
// PORT 0x20A310 RwaDeviceGetI3DL2
RWA RwaDeviceGetI3DL2(void *o, int, void *v)
{
    CopyWords(v, (char *)o + 0x34, 12);
    return o;
}

// ---- the 3D voice (0x3C38A4..0x3C3D84; flags +0x28) ----------------------------------------------------------------

// PORT 0x20C2F0 RwaVoiceSetVec44
RWA RwaVoiceSetVec44(void *o, int, void *v) { return SetVec(o, v, 0x44, 0, 0); }
// PORT 0x20C310 RwaVoiceGetVec44
RWA RwaVoiceGetVec44(void *o, int, void *v) { return GetVec(o, v, 0x44); }
// PORT 0x20C330 RwaVoiceSetDirE4
RWA RwaVoiceSetDirE4(void *o, int, void *v) { return SetVecNegX(o, v, 0xE4, 0x28, 0x10); }
// PORT 0x20C360 RwaVoiceGetDirE4
RWA RwaVoiceGetDirE4(void *o, int, void *v) { return GetVecNegX(o, v, 0xE4); }
// PORT 0x20C390 RwaVoiceSetDC
RWA RwaVoiceSetDC(void *o, int, void *v) { return Set32(o, v, 0xDC, 0x28, 0x10); }
// PORT 0x20C3B0 RwaVoiceGetDC
RWA RwaVoiceGetDC(void *o, int, void *v) { return Get32(o, v, 0xDC); }
// PORT 0x20C3D0 RwaVoiceSetE0
RWA RwaVoiceSetE0(void *o, int, void *v) { return Set32(o, v, 0xE0, 0x28, 0x10); }
// PORT 0x20C3F0 RwaVoiceGetE0
RWA RwaVoiceGetE0(void *o, int, void *v) { return Get32(o, v, 0xE0); }
// five scalars +0x90..+0xA0 with dirty bit 0x40
// PORT 0x20C470 RwaVoiceSet90
RWA RwaVoiceSet90(void *o, int, void *v) { return Set32(o, v, 0x90, 0x28, 0x40); }
// PORT 0x20C490 RwaVoiceGet90
RWA RwaVoiceGet90(void *o, int, void *v) { return Get32(o, v, 0x90); }
// PORT 0x20C4B0 RwaVoiceSet94
RWA RwaVoiceSet94(void *o, int, void *v) { return Set32(o, v, 0x94, 0x28, 0x40); }
// PORT 0x20C4D0 RwaVoiceGet94
RWA RwaVoiceGet94(void *o, int, void *v) { return Get32(o, v, 0x94); }
// PORT 0x20C4F0 RwaVoiceSet98
RWA RwaVoiceSet98(void *o, int, void *v) { return Set32(o, v, 0x98, 0x28, 0x40); }
// PORT 0x20C510 RwaVoiceGet98
RWA RwaVoiceGet98(void *o, int, void *v) { return Get32(o, v, 0x98); }
// PORT 0x20C530 RwaVoiceSet9C
RWA RwaVoiceSet9C(void *o, int, void *v) { return Set32(o, v, 0x9C, 0x28, 0x40); }
// PORT 0x20C550 RwaVoiceGet9C
RWA RwaVoiceGet9C(void *o, int, void *v) { return Get32(o, v, 0x9C); }
// PORT 0x20C570 RwaVoiceSetA0
RWA RwaVoiceSetA0(void *o, int, void *v) { return Set32(o, v, 0xA0, 0x28, 0x40); }
// PORT 0x20C590 RwaVoiceGetA0
RWA RwaVoiceGetA0(void *o, int, void *v) { return Get32(o, v, 0xA0); }
// 48 bytes at +0x60 (`rep movsd`), dirty bit 0x40
// PORT 0x20C5B0 RwaVoiceSetBlock60
RWA RwaVoiceSetBlock60(void *o, int, void *v)
{
    CopyWords((char *)o + 0x60, v, 12);
    U32(o, 0x28) |= 0x40;
    return o;
}
// PORT 0x20C5D0 RwaVoiceGetBlock60
RWA RwaVoiceGetBlock60(void *o, int, void *v)
{
    CopyWords(v, (char *)o + 0x60, 12);
    return o;
}
// PORT 0x20C5F0 RwaVoiceSetVec2C
RWA RwaVoiceSetVec2C(void *o, int, void *v) { return SetVec(o, v, 0x2C, 0, 0); }
// PORT 0x20C610 RwaVoiceGetVec2C
RWA RwaVoiceGetVec2C(void *o, int, void *v) { return GetVec(o, v, 0x2C); }
// PORT 0x20C630 RwaVoiceSetVec38
RWA RwaVoiceSetVec38(void *o, int, void *v) { return SetVec(o, v, 0x38, 0, 0); }
// PORT 0x20C650 RwaVoiceGetVec38
RWA RwaVoiceGetVec38(void *o, int, void *v) { return GetVec(o, v, 0x38); }
// PORT 0x20C670 RwaVoiceSetDirC4
RWA RwaVoiceSetDirC4(void *o, int, void *v) { return SetVecNegX(o, v, 0xC4, 0x28, 0x10); }
// PORT 0x20C6A0 RwaVoiceGetDirC4
RWA RwaVoiceGetDirC4(void *o, int, void *v) { return GetVecNegX(o, v, 0xC4); }
// PORT 0x20C6D0 RwaVoiceSetDirD0
RWA RwaVoiceSetDirD0(void *o, int, void *v) { return SetVecNegX(o, v, 0xD0, 0x28, 0x10); }
// PORT 0x20C700 RwaVoiceGetDirD0
RWA RwaVoiceGetDirD0(void *o, int, void *v) { return GetVecNegX(o, v, 0xD0); }
// PORT 0x20C730 RwaVoiceSetF4
RWA RwaVoiceSetF4(void *o, int, void *v) { return Set32(o, v, 0xF4, 0x28, 0x10); }
// PORT 0x20C750 RwaVoiceGetF4
RWA RwaVoiceGetF4(void *o, int, void *v) { return Get32(o, v, 0xF4); }
// PORT 0x20C770 RwaVoiceSetF8
RWA RwaVoiceSetF8(void *o, int, void *v) { return Set32(o, v, 0xF8, 0x28, 0x10); }
// PORT 0x20C790 RwaVoiceGetF8
RWA RwaVoiceGetF8(void *o, int, void *v) { return Get32(o, v, 0xF8); }
// PORT 0x20C7B0 RwaVoiceSet50
RWA RwaVoiceSet50(void *o, int, void *v) { return Set32(o, v, 0x50, 0x28, 0x80); }
// PORT 0x20C7D0 RwaVoiceGet50
RWA RwaVoiceGet50(void *o, int, void *v) { return Get32(o, v, 0x50); }
// PORT 0x20C7E0 RwaVoiceSet54
RWA RwaVoiceSet54(void *o, int, void *v) { return Set32(o, v, 0x54, 0x28, 0x100); }
// PORT 0x20C800 RwaVoiceGet54
RWA RwaVoiceGet54(void *o, int, void *v) { return Get32(o, v, 0x54); }
// flag 0x800 from a bool, and always dirty bit 0x400
// PORT 0x20C810 RwaVoiceSetFlag800
RWA RwaVoiceSetFlag800(void *o, int, void *v)
{
    unsigned on = U32(v, 0), f = U32(o, 0x28);
    f = on ? f | 0x800 : f & ~0x800u;
    U32(o, 0x28) = f;
    U32(o, 0x28) = f | 0x400;
    return o;
}
// PORT 0x20C850 RwaVoiceGetFlag800
RWA RwaVoiceGetFlag800(void *o, int, void *v)
{
    U32(v, 0) = (U32(o, 0x28) >> 11) & 1;
    return o;
}
// PORT 0x20C890 RwaVoiceGetA8
RWA RwaVoiceGetA8(void *o, int, void *v) { return Get32(o, v, 0xA8); }
// flag 0x2000 from / to a bool
// PORT 0x20C8B0 RwaVoiceSetFlag2000
RWA RwaVoiceSetFlag2000(void *o, int, void *v)
{
    unsigned on = U32(v, 0), f = U32(o, 0x28);
    U32(o, 0x28) = on ? f | 0x2000 : f & ~0x2000u;
    return o;
}
// PORT 0x20C8E0 RwaVoiceGetFlag2000
RWA RwaVoiceGetFlag2000(void *o, int, void *v)
{
    U32(v, 0) = (U32(o, 0x28) & 0x2000) ? 1 : 0;
    return o;
}
// PORT 0x20C920 RwaVoiceGetA4
RWA RwaVoiceGetA4(void *o, int, void *v) { return Get32(o, v, 0xA4); }
// PORT 0x20C940 RwaVoiceSet58
RWA RwaVoiceSet58(void *o, int, void *v) { return Set32(o, v, 0x58, 0x28, 0x200); }
// PORT 0x20C960 RwaVoiceGet58
RWA RwaVoiceGet58(void *o, int, void *v) { return Get32(o, v, 0x58); }
// a bool: with a source object (+0xA4) its flag bit 1 clear; else, with flag 0x8000, none of the low 3 flag bits
// PORT 0x20C970 RwaVoiceGetState
RWA RwaVoiceGetState(void *o, int, void *v)
{
    void *src = PTR(o, 0xA4);
    if (src) {
        U32(v, 0) = ~(U32(src, 0x54) >> 1) & 1;
        return o;
    }
    unsigned f = U32(o, 0x28);
    if (f & 0x8000) {
        U32(v, 0) = (f & 7) == 0 ? 1 : 0;
        return o;
    }
    U32(v, 0) = 0;
    return o;
}
// the value itself into +0xB4, dirty bit 0x800000
// PORT 0x20CA10 RwaVoiceSetB4
RWA RwaVoiceSetB4(void *o, int, void *v)
{
    PTR(o, 0xB4) = v;
    U32(o, 0x28) |= 0x800000;
    return o;
}
// PORT 0x20CA30 RwaVoiceGetB4
RWA RwaVoiceGetB4(void *o, int, void *v) { return Get32(o, v, 0xB4); }

// ---- the owner's flag word +0xE8 (0x3C3F14..) ----------------------------------------------------------------------

// PORT 0x20E940 RwaOwnerSetFlagE8
RWA RwaOwnerSetFlagE8(void *o, int, void *v)
{
    void *owner = PTR(o, 0x20);
    unsigned on = U32(v, 0), f = U32(owner, 0xE8);
    U32(owner, 0xE8) = on ? f | 1 : f & ~1u;
    return o;
}
// PORT 0x20E970 RwaOwnerGetFlagE8
RWA RwaOwnerGetFlagE8(void *o, int, void *v)
{
    U32(v, 0) = U32(PTR(o, 0x20), 0xE8) & 1;
    return o;
}
// PORT 0x20E9B0 RwaOwnerGetSub34
RWA RwaOwnerGetSub34(void *o, int, void *v)
{
    PTR(v, 0) = (char *)PTR(o, 0x20) + 0x34;
    return o;
}
